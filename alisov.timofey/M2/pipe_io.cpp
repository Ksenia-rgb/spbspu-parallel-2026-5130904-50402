#include "pipe_io.hpp"

#include <cerrno>

#include <poll.h>
#include <unistd.h>

namespace
{
  constexpr int INVALID_FD = -1;
}

alisov::PipeDescriptor::PipeDescriptor():
  fd_(INVALID_FD)
{}

alisov::PipeDescriptor::PipeDescriptor(PipeDescriptor&& other) noexcept:
  fd_(other.fd_)
{
  other.fd_ = INVALID_FD;
}

alisov::PipeDescriptor::PipeDescriptor(const int fd):
  fd_(fd)
{}

alisov::PipeDescriptor::~PipeDescriptor()
{
  closeDescriptor();
}

alisov::PipeDescriptor& alisov::PipeDescriptor::operator=(PipeDescriptor&& other) noexcept
{
  if (this != &other)
  {
    closeDescriptor();
    fd_ = other.fd_;
    other.fd_ = INVALID_FD;
  }
  return *this;
}

int alisov::PipeDescriptor::get() const
{
  return fd_;
}

bool alisov::PipeDescriptor::isValid() const
{
  return fd_ >= 0;
}

void alisov::PipeDescriptor::closeDescriptor()
{
  if (fd_ >= 0)
  {
    close(fd_);
    fd_ = INVALID_FD;
  }
}

void alisov::PipeDescriptor::reset(const int fd)
{
  if (fd_ != fd)
  {
    closeDescriptor();
    fd_ = fd;
  }
}

int alisov::PipeDescriptor::release()
{
  const int released = fd_;
  fd_ = INVALID_FD;
  return released;
}

bool alisov::writeAll(const int fd, const void* const buffer, const std::size_t count)
{
  const char* const bytes = static_cast< const char* >(buffer);
  std::size_t total = 0;
  while (total < count)
  {
    const ssize_t written = write(fd, bytes + total, count - total);
    if (written < 0)
    {
      if (errno == EINTR)
      {
        continue;
      }
      return false;
    }
    if (written == 0)
    {
      return false;
    }
    total += static_cast< std::size_t >(written);
  }
  return true;
}

bool alisov::readAll(const int fd, void* const buffer, const std::size_t count)
{
  char* const bytes = static_cast< char* >(buffer);
  std::size_t total = 0;
  while (total < count)
  {
    const ssize_t received = read(fd, bytes + total, count - total);
    if (received < 0)
    {
      if (errno == EINTR)
      {
        continue;
      }
      return false;
    }
    if (received == 0)
    {
      return false;
    }
    total += static_cast< std::size_t >(received);
  }
  return true;
}

bool alisov::hasPendingData(const int fd)
{
  pollfd descriptor = {fd, POLLIN, 0};
  while (true)
  {
    const int ready = poll(&descriptor, 1, 0);
    if (ready < 0)
    {
      if (errno == EINTR)
      {
        continue;
      }
      return false;
    }
    if (ready == 0)
    {
      return false;
    }
    return (descriptor.revents & POLLIN) != 0;
  }
}
