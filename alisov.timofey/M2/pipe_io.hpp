#ifndef PIPE_IO_HPP
#define PIPE_IO_HPP

#include <cstddef>

namespace alisov
{
  class PipeDescriptor
  {
  public:
    PipeDescriptor();
    PipeDescriptor(const PipeDescriptor&) = delete;
    PipeDescriptor(PipeDescriptor&& other) noexcept;
    explicit PipeDescriptor(int fd);
    ~PipeDescriptor();

    PipeDescriptor& operator=(const PipeDescriptor&) = delete;
    PipeDescriptor& operator=(PipeDescriptor&& other) noexcept;

    int get() const;
    bool isValid() const;
    void closeDescriptor();
    void reset(int fd);
    int release();

  private:
    int fd_;
  };

  bool writeAll(int fd, const void* buffer, std::size_t count);
  bool readAll(int fd, void* buffer, std::size_t count);
  bool hasPendingData(int fd);
}

#endif
