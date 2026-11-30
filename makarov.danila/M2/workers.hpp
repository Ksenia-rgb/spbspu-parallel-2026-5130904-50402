#ifndef WORKERS_HPP
#define WORKERS_HPP

#include <map>
#include <string>
#include <sys/types.h>

namespace makarov
{
  class Workers
  {
  public:
    Workers() = default;
    Workers(const Workers&) = delete;
    Workers& operator=(const Workers&) = delete;

    bool spawn(const std::string& name);

  private:
    struct Process
    {
      int fd = -1;
      pid_t pid = -1;

      ~Process();
    };

    std::map< std::string, Process > processes_;
  };
}

#endif
