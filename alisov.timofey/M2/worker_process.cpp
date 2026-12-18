#include "worker_process.hpp"

#include <cerrno>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <utility>

#include <sys/wait.h>
#include <unistd.h>

#include "monte_carlo.hpp"

namespace
{
  constexpr int INVALID_FD = -1;
  constexpr pid_t INVALID_PID = -1;

  struct TaskHeader
  {
    std::size_t threads;
    std::size_t tries;
    std::size_t circle_count;
  };

  void closeInheritedFds(const std::vector< int >& fds)
  {
    for (std::size_t i = 0; i < fds.size(); ++i)
    {
      if (fds[i] >= 0)
      {
        close(fds[i]);
      }
    }
  }

  void runWorkerLoop(const int read_fd, const int write_fd, const unsigned int seed)
  {
    TaskHeader header = {0, 0, 0};
    while (alisov::readAll(read_fd, &header, sizeof(header)))
    {
      try
      {
        std::vector< alisov::Circle > circles(header.circle_count);
        if (header.circle_count > 0)
        {
          const std::size_t payload_bytes = header.circle_count * sizeof(alisov::Circle);
          if (!alisov::readAll(read_fd, circles.data(), payload_bytes))
          {
            break;
          }
        }
        const auto start_time = std::chrono::steady_clock::now();
        const double area = alisov::calculateCoverageArea(circles, header.threads, header.tries, seed);
        const auto end_time = std::chrono::steady_clock::now();
        const std::chrono::duration< double, std::milli > elapsed = end_time - start_time;
        const alisov::CalcResult result = {elapsed.count(), area};
        if (!alisov::writeAll(write_fd, &result, sizeof(result)))
        {
          break;
        }
      }
      catch (...)
      {
        break;
      }
    }
  }
}

alisov::WorkerProcess::WorkerProcess(const unsigned int seed, const std::vector< int >& inherited_fds):
  pid_(INVALID_PID)
{
  int parent_to_child[2] = {INVALID_FD, INVALID_FD};
  if (pipe(parent_to_child) != 0)
  {
    throw std::runtime_error("Failed to create input pipe");
  }
  PipeDescriptor child_read(parent_to_child[0]);
  PipeDescriptor parent_write(parent_to_child[1]);

  int child_to_parent[2] = {INVALID_FD, INVALID_FD};
  if (pipe(child_to_parent) != 0)
  {
    throw std::runtime_error("Failed to create output pipe");
  }
  PipeDescriptor parent_read(child_to_parent[0]);
  PipeDescriptor child_write(child_to_parent[1]);

  std::cout.flush();
  std::cerr.flush();

  const pid_t child_pid = fork();
  if (child_pid < 0)
  {
    throw std::runtime_error("Failed to fork worker process");
  }
  if (child_pid == 0)
  {
    closeInheritedFds(inherited_fds);
    parent_write.closeDescriptor();
    parent_read.closeDescriptor();
    runWorkerLoop(child_read.get(), child_write.get(), seed);
    child_read.closeDescriptor();
    child_write.closeDescriptor();
    std::_Exit(0);
  }

  child_read.closeDescriptor();
  child_write.closeDescriptor();
  pid_ = child_pid;
  to_child_ = std::move(parent_write);
  from_child_ = std::move(parent_read);
}

alisov::WorkerProcess::~WorkerProcess()
{
  shutdown();
}

void alisov::WorkerProcess::submitTask(const std::string& calc_name, const std::vector< Circle >& circles,
    const std::size_t threads, const std::size_t tries)
{
  const TaskHeader header = {threads, tries, circles.size()};
  if (!writeAll(to_child_.get(), &header, sizeof(header)))
  {
    throw std::runtime_error("Failed to write task header");
  }
  if (!circles.empty())
  {
    const std::size_t payload_bytes = circles.size() * sizeof(Circle);
    if (!writeAll(to_child_.get(), circles.data(), payload_bytes))
    {
      throw std::runtime_error("Failed to write task circles");
    }
  }
  pending_calcs_.push_back(calc_name);
}

bool alisov::WorkerProcess::tryGetResult(const std::string& calc_name, CalcResult& out_result)
{
  drainAvailableResults();
  const auto it = completed_calcs_.find(calc_name);
  if (it == completed_calcs_.end())
  {
    return false;
  }
  out_result = it->second;
  return true;
}

alisov::CalcResult alisov::WorkerProcess::waitForResult(const std::string& calc_name)
{
  drainAvailableResults();
  while (completed_calcs_.find(calc_name) == completed_calcs_.end())
  {
    if (pending_calcs_.empty() || !readNextResult())
    {
      throw std::runtime_error("Worker process closed before completing task");
    }
  }
  return completed_calcs_.at(calc_name);
}

void alisov::WorkerProcess::collectOpenFds(std::vector< int >& fds) const
{
  if (to_child_.isValid())
  {
    fds.push_back(to_child_.get());
  }
  if (from_child_.isValid())
  {
    fds.push_back(from_child_.get());
  }
}

void alisov::WorkerProcess::drainAvailableResults()
{
  while (!pending_calcs_.empty() && hasPendingData(from_child_.get()))
  {
    if (!readNextResult())
    {
      break;
    }
  }
}

bool alisov::WorkerProcess::readNextResult()
{
  CalcResult result = {0.0, 0.0};
  if (!readAll(from_child_.get(), &result, sizeof(result)))
  {
    return false;
  }
  const std::string finished_name = pending_calcs_.front();
  pending_calcs_.pop_front();
  completed_calcs_[finished_name] = result;
  return true;
}

void alisov::WorkerProcess::shutdown()
{
  to_child_.closeDescriptor();
  from_child_.closeDescriptor();
  if (pid_ > 0)
  {
    while (waitpid(pid_, nullptr, 0) < 0)
    {
      if (errno != EINTR)
      {
        break;
      }
    }
    pid_ = INVALID_PID;
  }
}
