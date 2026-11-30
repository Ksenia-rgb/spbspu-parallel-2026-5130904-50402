#include "workers.hpp"
#include <array>
#include <cerrno>
#include <cstddef>
#include <memory>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

namespace
{
  [[noreturn]] void runWorker(int fd)
  {
    char byte = 0;
    ssize_t count = 0;
    do
    {
      count = read(fd, std::addressof(byte), sizeof(byte));
    }
    while (count > 0 || (count < 0 && errno == EINTR));
    _exit(count == 0 ? 0 : 1);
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

bool makarov::Workers::spawn(const std::string& name)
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

  const pid_t pid = fork();
  if (pid == 0)
  {
    for (const auto& item : processes_)
    {
      close(item.second.fd);
    }
    runWorker(sockets[child]);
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
