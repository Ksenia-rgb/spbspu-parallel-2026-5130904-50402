#ifndef MONTECARLO_HPP
#define MONTECARLO_HPP

#include <cstddef>

namespace bukreev
{
  struct Circle
  {
    int r;
    int x, y;
  };

  using Figure = Circle;

  struct TaskHeader
  {
    size_t size;
    size_t threads;
    size_t tries;
  };
}

#endif
