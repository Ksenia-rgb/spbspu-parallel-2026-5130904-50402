#ifndef WORKERS_HPP
#define WORKERS_HPP

#include <cstddef>
#include <deque>
#include <map>
#include <random>
#include <string>
#include <vector>
#include <sys/types.h>
#include "circle.hpp"

namespace makarov
{
  enum class State
  {
    pending,
    done,
    failed
  };

  struct Result
  {
    std::string process;
    State state;
    double time;
    double area;
  };

  class Workers
  {
  public:
    Workers() = default;
    Workers(const Workers&) = delete;
    Workers& operator=(const Workers&) = delete;

    bool spawn(const std::string& name, std::mt19937::result_type seed);
    bool submit(const std::string& process, const std::string& name, const std::vector< Circle >& circles,
        std::size_t threads, std::size_t tries);
    const Result* getResult(const std::string& name, bool wait);
    bool update(bool watch_input, int timeout = -1);
    void finish();

  private:
    struct Reply
    {
      double time;
      double area;
    };

    struct Job
    {
      Result* result;
      std::string data;
    };

    struct Process
    {
      int fd = -1;
      pid_t pid = -1;
      std::deque< Job > jobs;
      std::size_t sent = 0;
      std::size_t received = 0;
      Reply reply{};

      ~Process();
    };

    std::map< std::string, Result > results_;
    std::map< std::string, Process > processes_;

    static void runWorker(int fd, std::mt19937::result_type seed);
    static void exchange(Process& process, short events);
    static void fail(Process& process);
  };
}

#endif
