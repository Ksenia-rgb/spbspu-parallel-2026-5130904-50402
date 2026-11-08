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
    ssize_t writeTo(const char* buf, size_t count);
    ssize_t readFrom(char* buf, size_t count);

  private:
    pid_t mPid;
    int mRd, mWr;
    size_t mSeed;
  };
}

#endif
