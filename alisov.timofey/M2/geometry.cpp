#include "geometry.hpp"

#include <algorithm>
#include <ostream>
#include <stdexcept>

bool alisov::operator==(const Circle& lhs, const Circle& rhs)
{
  return (lhs.radius == rhs.radius) && (lhs.x == rhs.x) && (lhs.y == rhs.y);
}

bool alisov::operator!=(const Circle& lhs, const Circle& rhs)
{
  return !(lhs == rhs);
}

bool alisov::operator==(const BoundingBox& lhs, const BoundingBox& rhs)
{
  return (lhs.min_x == rhs.min_x) && (lhs.min_y == rhs.min_y) && (lhs.max_x == rhs.max_x) && (lhs.max_y == rhs.max_y);
}

bool alisov::operator!=(const BoundingBox& lhs, const BoundingBox& rhs)
{
  return !(lhs == rhs);
}

alisov::BoundingBox alisov::computeFrame(const Circle& circle)
{
  const long long cx = static_cast< long long >(circle.x);
  const long long cy = static_cast< long long >(circle.y);
  const long long rad = static_cast< long long >(circle.radius);
  return {cx - rad, cy - rad, cx + rad, cy + rad};
}

alisov::BoundingBox alisov::computeSetFrame(const std::vector< Circle >& circles)
{
  if (circles.empty())
  {
    throw std::invalid_argument("Circle set is empty");
  }
  BoundingBox result = computeFrame(circles.front());
  for (std::size_t i = 1; i < circles.size(); ++i)
  {
    const BoundingBox current = computeFrame(circles[i]);
    result.min_x = std::min(result.min_x, current.min_x);
    result.min_y = std::min(result.min_y, current.min_y);
    result.max_x = std::max(result.max_x, current.max_x);
    result.max_y = std::max(result.max_y, current.max_y);
  }
  return result;
}

bool alisov::containsPoint(const Circle& circle, const double px, const double py)
{
  const double dx = px - static_cast< double >(circle.x);
  const double dy = py - static_cast< double >(circle.y);
  const double rad = static_cast< double >(circle.radius);
  return ((dx * dx) + (dy * dy)) <= (rad * rad);
}

bool alisov::isPointCovered(const std::vector< Circle >& circles, const double px, const double py)
{
  for (std::size_t i = 0; i < circles.size(); ++i)
  {
    if (containsPoint(circles[i], px, py))
    {
      return true;
    }
  }
  return false;
}

void alisov::printCircle(std::ostream& out, const Circle& circle)
{
  out << circle.radius << " (" << circle.x << ' ' << circle.y << ")\n";
}

void alisov::printBoundingBox(std::ostream& out, const BoundingBox& box)
{
  out << '(' << box.min_x << ' ' << box.min_y << ") (" << box.max_x << ' ' << box.max_y << ")\n";
}
