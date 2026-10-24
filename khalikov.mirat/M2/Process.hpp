#ifndef PROCESS_HPP
#define PROCESS_HPP

#include <sys/types.h>
#include <unistd.h>
#include <cstddef>

namespace khalikov
{
  struct Process
  {
    pid_t pid;
    int toChild;
    int fromChild;
    size_t seed;
  };
};

#endif
