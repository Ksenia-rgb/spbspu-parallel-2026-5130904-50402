#ifndef GEOMETRY_HPP
#define GEOMETRY_HPP

#include <vector>
#include "circle.hpp"

namespace makarov
{
  struct Box
  {
    long long left;
    long long right;
    long long bottom;
    long long top;
  };

  Box getBox(const Circle& circle);
  Box getBox(const std::vector< Circle >& circles);
}

#endif
