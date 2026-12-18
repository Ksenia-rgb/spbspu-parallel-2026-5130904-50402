#ifndef WORKER_PROCESS_HPP
#define WORKER_PROCESS_HPP

#include <cstddef>
#include <deque>
#include <map>
#include <string>
#include <vector>

#include <sys/types.h>

#include "geometry.hpp"
#include "pipe_io.hpp"

namespace alisov
{
  struct CalcResult
  {
    double elapsed_ms;
    double area;
  };

  class WorkerProcess
  {
  public:
    WorkerProcess(const WorkerProcess&) = delete;
    WorkerProcess(unsigned int seed, const std::vector< int >& inherited_fds);
    ~WorkerProcess();

    WorkerProcess& operator=(const WorkerProcess&) = delete;

    void submitTask(
        const std::string& calc_name, const std::vector< Circle >& circles, std::size_t threads, std::size_t tries);
    bool tryGetResult(const std::string& calc_name, CalcResult& out_result);
    CalcResult waitForResult(const std::string& calc_name);
    void collectOpenFds(std::vector< int >& fds) const;

  private:
    pid_t pid_;
    PipeDescriptor to_child_;
    PipeDescriptor from_child_;
    std::deque< std::string > pending_calcs_;
    std::map< std::string, CalcResult > completed_calcs_;

    void drainAvailableResults();
    bool readNextResult();
    void shutdown();
  };
}

#endif
