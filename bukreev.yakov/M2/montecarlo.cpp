#include "montecarlo.hpp"
#include <algorithm>

bukreev::Frame bukreev::Circle::getFrame() noexcept
{
  return {
    x - r, y - r,
    x + r, y + r
  };
}

bukreev::Frame bukreev::getSetFrame(Figure* set, size_t size) noexcept
{
  Frame f = set[0].getFrame();

  for (size_t i = 1; i < size; i++)
  {
    Frame currentFrame = set[i].getFrame();
    f.left   = std::min(f.left, currentFrame.left);
    f.bottom = std::min(f.bottom, currentFrame.bottom);
    f.right  = std::max(f.right, currentFrame.right);
    f.top    = std::max(f.top, currentFrame.top);
  }

  return f;
}
