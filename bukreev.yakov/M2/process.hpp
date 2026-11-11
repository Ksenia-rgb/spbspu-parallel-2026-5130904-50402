#ifndef PROCESS_H
#define PROCESS_H

#include <unistd.h>
#include "montecarlo.hpp"

namespace bukreev
{
  class Process
  {
  public:
    Process(size_t seed);
    ~Process();
    void sendTask(const TaskHeader* task);

  private:
    void worker();
    TaskHeader* readTask();
    void writeTo(const char* buf, size_t count);
    void readFrom(char* buf, size_t count);

  private:
    pid_t mPid;
    int mRd, mWr;
    size_t mSeed;
  };
}

#endif
