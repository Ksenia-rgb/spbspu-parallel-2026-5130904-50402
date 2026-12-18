#ifndef GEOMETRY_HPP
#define GEOMETRY_HPP

#include <iosfwd>
#include <vector>

namespace alisov
{
  struct Circle
  {
    int radius;
    int x;
    int y;
  };

  struct BoundingBox
  {
    long long min_x;
    long long min_y;
    long long max_x;
    long long max_y;
  };

  bool operator==(const Circle& lhs, const Circle& rhs);
  bool operator!=(const Circle& lhs, const Circle& rhs);
  bool operator==(const BoundingBox& lhs, const BoundingBox& rhs);
  bool operator!=(const BoundingBox& lhs, const BoundingBox& rhs);

  BoundingBox computeFrame(const Circle& circle);
  BoundingBox computeSetFrame(const std::vector< Circle >& circles);
  bool containsPoint(const Circle& circle, double px, double py);
  bool isPointCovered(const std::vector< Circle >& circles, double px, double py);
  void printCircle(std::ostream& out, const Circle& circle);
  void printBoundingBox(std::ostream& out, const BoundingBox& box);
}

#endif
