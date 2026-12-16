#ifndef PIPE_HPP
#define PIPE_HPP

#include <unistd.h>
#include <stdexcept>

namespace khalikov
{
  struct Pipe
  {
  public:
    Pipe()
    {
      int fd[2];

      if (pipe(fd) == -1)
      {
        throw std::runtime_error("Pipe error");
      }

      readFd_ = fd[0];
      writeFd_ = fd[1];
    }

    ~Pipe()
    {
      closeRead();
      closeWrite();
    }

    Pipe(const Pipe&) = delete;
    Pipe& operator=(const Pipe&) = delete;

    Pipe(Pipe&& other) noexcept:
      readFd_(other.readFd_),
      writeFd_(other.writeFd_)
    {
      other.readFd_ = -1;
      other.writeFd_ = -1;
    }

    Pipe& operator=(Pipe&& other) noexcept
    {
      if (this != &other)
      {
        closeRead();
        closeWrite();

        readFd_ = other.readFd_;
        writeFd_ = other.writeFd_;

        other.readFd_ = -1;
        other.writeFd_ = -1;
      }

      return *this;
    }

    int releaseWrite()
    {
      int fd = writeFd_;
      writeFd_ = -1;
      return fd;
    }

    int releaseRead()
    {
      int fd = readFd_;
      readFd_ = -1;
      return fd;
    }

    int readFd() const
    {
      return readFd_;
    }

    int writeFd() const
    {
      return writeFd_;
    }

    void closeRead()
    {
      if (readFd_ != -1)
      {
        close(readFd_);
        readFd_ = -1;
      }
    }

    void closeWrite()
    {
      if (writeFd_ != -1)
      {
        close(writeFd_);
        writeFd_ = -1;
      }
    }

  private:
    int readFd_ = -1;
    int writeFd_ = -1;
  };
}

#endif
