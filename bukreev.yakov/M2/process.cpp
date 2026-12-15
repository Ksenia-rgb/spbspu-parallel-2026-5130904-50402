#include "process.hpp"
#include <stdexcept>
#include <sys/wait.h>
#include <cstring>
#include <iostream>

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

    worker();

    close(mRd);
    close(mWr);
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

void bukreev::Process::worker() noexcept
{
  while (true)
  {
    TaskHeader* task;

    try
    {
      task = readTask();
      processTask(task);
    }
    catch (...)
    {
      writeTo("<IC>", 4);
      delete[] task;
      continue;
    }

    delete[] task;
  }
}

void bukreev::Process::processTask(const TaskHeader* task)
{
  switch (task->type)
  {
  default:
    throw std::invalid_argument("unknown task type");
  }
}

void bukreev::Process::sendTask(const TaskHeader* task)
{
  writeTo(reinterpret_cast< const char* >(task), task->size);
}

bukreev::Process::TaskHeader* bukreev::Process::readTask()
{
  TaskHeader hdr;
  readFrom(reinterpret_cast< char* >(std::addressof(hdr)), sizeof(hdr));

  char* task = new char[hdr.size];
  memmove(task, std::addressof(hdr), sizeof(hdr));

  try
  {
    readFrom(task + sizeof(hdr), hdr.size - sizeof(hdr));
  }
  catch (...)
  {
    delete[] task;
    throw;
  }

  return reinterpret_cast< TaskHeader* >(task);
}

void bukreev::Process::writeTo(const char* buf, size_t count)
{
  size_t r = 0;
  while (r < count)
  {
    ssize_t err = write(mWr, buf + r, count - r);
    if (err < 0)
    {
      throw std::runtime_error("write() operation failed");
    }

    r += err;
  }
}

void bukreev::Process::readFrom(char* buf, size_t count)
{
  size_t r = 0;
  while (r < count)
  {
    ssize_t err = read(mRd, buf + r, count - r);
    if (err < 0)
    {
      throw std::runtime_error("write() operation failed");
    }

    r += err;
  }
}
