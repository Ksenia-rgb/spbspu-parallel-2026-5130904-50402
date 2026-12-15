#ifndef MONTECARLO_HPP
#define MONTECARLO_HPP

#include <cstddef>

namespace bukreev
{
  struct Frame
  {
    int left;
    int bottom;
    int right;
    int top;
  };

  struct Circle
  {
    int r;
    int x, y;
    Frame getFrame() noexcept;
  };

  using Figure = Circle;

  Frame getSetFrame(Figure* set, size_t size) noexcept;
}

#endif
