#ifndef PROCESS_HPP
#define PROCESS_HPP

#include <sys/types.h>
#include <unistd.h>
#include <cstddef>
#include <string>
#include <vector>

namespace khalikov
{
  struct Result
  {
    double milliseconds;
    double area;
  };

  struct Process
  {
    pid_t pid;
    int toChild;
    int fromChild;
    size_t seed;
    std::vector< std::string > calculations;
    std::vector< Result > results;
  };
};

#endif
