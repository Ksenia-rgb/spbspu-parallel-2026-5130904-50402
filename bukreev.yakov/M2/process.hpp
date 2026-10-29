#ifndef PROCESS_H
#define PROCESS_H

#include <unistd.h>

namespace bukreev
{
  class Process
  {
  public:
    Process(size_t seed);
    ~Process();

  private:
    pid_t mPid;
    int mRd, mWr;
  };
}

#endif
