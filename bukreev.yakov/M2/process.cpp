#include "process.hpp"
#include <stdexcept>
#include <sys/wait.h>

bukreev::Process::Process(size_t seed)
{
  int input[2];
  int output[2];

  if (pipe(input) < 0)
  {
    throw std::runtime_error("input pipe");
  }

  if (pipe(output) < 0)
  {
    close(input[0]);
    close(input[1]);
    throw std::runtime_error("output pipe");
  }

  const pid_t pid = fork();
  if (pid < 0)
  {
    close(input[0]);
    close(input[1]);
    close(output[0]);
    close(output[1]);
    throw std::runtime_error("fork");
  }

  if (pid == 0)
  {
    close(input[1]);
    close(output[0]);

    mRd = input[0];
    mWr = output[1];
    mSeed = seed;
    _exit(0);
  }

  close(input[0]);
  close(output[1]);

  mPid = pid;
  mRd = output[0];
  mWr = input[1];
}

bukreev::Process::~Process()
{
  close(mRd);
  close(mWr);
  waitpid(mPid, nullptr, 0);
}

ssize_t bukreev::Process::writeTo(const char* buf, size_t count)
{
  size_t r = 0;
  while (r < count)
  {
    ssize_t err = write(mWr, buf + r, count - r);
    if (err < 0)
    {
      return err;
    }

    r += err;
  }

  return r;
}

ssize_t bukreev::Process::readFrom(char* buf, size_t count)
{
  size_t r = 0;
  while (r < count)
  {
    ssize_t err = read(mRd, buf + r, count - r);
    if (err <= 0)
    {
      return err;
    }

    r += err;
  }

  return r;
}
