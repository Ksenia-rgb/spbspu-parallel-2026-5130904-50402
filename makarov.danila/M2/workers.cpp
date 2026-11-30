#include "workers.hpp"
#include <array>
#include <cerrno>
#include <chrono>
#include <cstddef>
#include <exception>
#include <memory>
#include <ratio>
#include <stdexcept>
#include <utility>
#include <fcntl.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include "monte-carlo.hpp"

namespace
{
  struct Request
  {
    std::size_t threads;
    std::size_t tries;
    std::size_t size;
  };

  const double failedTime = -1.0;

  bool readAll(int fd, void* const data, std::size_t size)
  {
    char* bytes = static_cast< char* >(data);
    while (size != 0)
    {
      const ssize_t count = read(fd, bytes, size);
      if (count < 0 && errno == EINTR)
      {
        continue;
      }
      if (count <= 0)
      {
        return false;
      }
      bytes += count;
      size -= count;
    }
    return true;
  }

  bool writeAll(int fd, const void* const data, std::size_t size)
  {
    const char* bytes = static_cast< const char* >(data);
    while (size != 0)
    {
      const ssize_t count = write(fd, bytes, size);
      if (count < 0 && errno == EINTR)
      {
        continue;
      }
      if (count <= 0)
      {
        return false;
      }
      bytes += count;
      size -= count;
    }
    return true;
  }

  bool canRetry()
  {
    return errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK;
  }
}

void makarov::Workers::runWorker(int fd, std::mt19937::result_type seed)
{
  std::mt19937 gen(seed);
  Request request{};
  while (readAll(fd, std::addressof(request), sizeof(request)))
  {
    std::vector< Circle > circles(request.size);
    if (!readAll(fd, circles.data(), circles.size() * sizeof(Circle)))
    {
      return;
    }

    Reply reply{failedTime, 0.0};
    try
    {
      const auto start = std::chrono::steady_clock::now();
      reply.area = getArea(circles, request.threads, request.tries, gen);
      const auto elapsed = std::chrono::steady_clock::now() - start;
      reply.time = std::chrono::duration< double, std::milli >(elapsed).count();
    }
    catch (const std::exception&)
    {
      reply.time = failedTime;
    }
    if (!writeAll(fd, std::addressof(reply), sizeof(reply)))
    {
      return;
    }
  }
}

makarov::Workers::Process::~Process()
{
  if (fd >= 0)
  {
    close(fd);
  }
  if (pid > 0)
  {
    pid_t result = 0;
    do
    {
      result = waitpid(pid, nullptr, 0);
    }
    while (result < 0 && errno == EINTR);
  }
}

bool makarov::Workers::spawn(const std::string& name, std::mt19937::result_type seed)
{
  if (processes_.count(name) != 0)
  {
    return false;
  }
  Process& process = processes_[name];
  const std::size_t parent = 0;
  const std::size_t child = 1;
  const std::size_t ends = 2;
  std::array< int, ends > sockets{};
  if (socketpair(AF_UNIX, SOCK_STREAM, 0, sockets.data()) < 0)
  {
    processes_.erase(name);
    return false;
  }
  process.fd = sockets[parent];
  if (fcntl(process.fd, F_SETFL, O_NONBLOCK) < 0)
  {
    close(sockets[child]);
    processes_.erase(name);
    return false;
  }

  const pid_t pid = fork();
  if (pid == 0)
  {
    for (const auto& item : processes_)
    {
      if (item.second.fd >= 0)
      {
        close(item.second.fd);
      }
    }
    try
    {
      runWorker(sockets[child], seed);
      _exit(0);
    }
    catch (const std::exception&)
    {
      _exit(1);
    }
  }

  close(sockets[child]);
  if (pid < 0)
  {
    processes_.erase(name);
    return false;
  }
  process.pid = pid;
  return true;
}

bool makarov::Workers::submit(const std::string& process, const std::string& name, const std::vector< Circle >& circles,
    std::size_t threads, std::size_t tries)
{
  const auto worker = processes_.find(process);
  if (worker == processes_.end() || worker->second.fd < 0 || results_.count(name) != 0)
  {
    return false;
  }

  const Request request{threads, tries, circles.size()};
  std::string data(reinterpret_cast< const char* >(std::addressof(request)), sizeof(request));
  data.append(reinterpret_cast< const char* >(circles.data()), circles.size() * sizeof(Circle));
  const auto entry = results_.emplace(name, Result{process, State::pending, 0.0, 0.0});
  try
  {
    worker->second.jobs.push_back({std::addressof(entry.first->second), std::move(data)});
  }
  catch (...)
  {
    results_.erase(entry.first);
    throw;
  }
  return true;
}

const makarov::Result* makarov::Workers::getResult(const std::string& name, bool wait)
{
  const auto it = results_.find(name);
  if (it == results_.end())
  {
    return nullptr;
  }
  if (!wait && it->second.state == State::pending)
  {
    update(false, 0);
  }
  while (wait && it->second.state == State::pending)
  {
    update(false);
  }
  return std::addressof(it->second);
}

bool makarov::Workers::update(bool watch_input, int timeout)
{
  std::vector< pollfd > fds;
  std::vector< Process* > workers;
  if (watch_input)
  {
    fds.push_back({STDIN_FILENO, POLLIN, 0});
  }
  for (auto& item : processes_)
  {
    Process& process = item.second;
    if (process.fd >= 0 && !process.jobs.empty())
    {
      const short events = (process.sent < process.jobs.front().data.size()) ? POLLOUT : POLLIN;
      fds.push_back({process.fd, events, 0});
      workers.push_back(std::addressof(process));
    }
  }
  if (fds.empty())
  {
    return false;
  }

  int count = 0;
  do
  {
    count = poll(fds.data(), fds.size(), timeout);
  }
  while (count < 0 && errno == EINTR);
  if (count < 0)
  {
    throw std::runtime_error("poll failed");
  }
  const std::size_t offset = watch_input ? 1 : 0;
  for (std::size_t i = 0; i < workers.size(); ++i)
  {
    exchange(*workers[i], fds[i + offset].revents);
  }
  return watch_input && fds.front().revents != 0;
}

void makarov::Workers::exchange(Process& process, short events)
{
  const Job& job = process.jobs.front();
  if (events & POLLOUT)
  {
    const ssize_t count = write(process.fd, job.data.data() + process.sent, job.data.size() - process.sent);
    if (count > 0)
    {
      process.sent += count;
      return;
    }
    if (count == 0 || !canRetry())
    {
      fail(process);
      return;
    }
  }
  if (events & POLLIN)
  {
    char* const bytes = reinterpret_cast< char* >(std::addressof(process.reply));
    const std::size_t size = sizeof(process.reply);
    const ssize_t count = read(process.fd, bytes + process.received, size - process.received);
    if (count > 0)
    {
      process.received += count;
      if (process.received == size)
      {
        job.result->time = process.reply.time;
        job.result->area = process.reply.area;
        job.result->state = (process.reply.time == failedTime) ? State::failed : State::done;
        process.jobs.pop_front();
        process.sent = 0;
        process.received = 0;
      }
      return;
    }
    if (count == 0 || !canRetry())
    {
      fail(process);
      return;
    }
  }
  if (events & (POLLERR | POLLHUP | POLLNVAL))
  {
    fail(process);
  }
}

void makarov::Workers::fail(Process& process)
{
  for (const Job& job : process.jobs)
  {
    job.result->state = State::failed;
  }
  process.jobs.clear();
  close(process.fd);
  process.fd = -1;
}

void makarov::Workers::finish()
{
  for (const auto& item : results_)
  {
    while (item.second.state == State::pending)
    {
      update(false);
    }
  }
}
