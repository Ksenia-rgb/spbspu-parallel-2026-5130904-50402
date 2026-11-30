#include "geometry.hpp"
#include <algorithm>
#include <vector>
#include "circle.hpp"

makarov::Box makarov::getBox(const Circle& circle)
{
  const long long x = circle.x;
  const long long y = circle.y;
  return {x - circle.r, x + circle.r, y - circle.r, y + circle.r};
}

makarov::Box makarov::getBox(const std::vector< Circle >& circles)
{
  if (circles.empty())
  {
    return {};
  }
  Box box = getBox(circles.front());
  for (const Circle& circle : circles)
  {
    const Box part = getBox(circle);
    box.left = std::min(box.left, part.left);
    box.right = std::max(box.right, part.right);
    box.bottom = std::min(box.bottom, part.bottom);
    box.top = std::max(box.top, part.top);
  }
  return box;
}
