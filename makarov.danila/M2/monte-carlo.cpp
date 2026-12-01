#include "monte-carlo.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <future>
#include <random>
#include <vector>
#include "circle.hpp"
#include "geometry.hpp"

namespace
{
  using Circles = std::vector< makarov::Circle >;

  struct Region
  {
    double left;
    double right;
    double bottom;
    double top;
  };

  bool isInside(const makarov::Circle& circle, double x, double y)
  {
    const double dx = x - circle.x;
    const double dy = y - circle.y;
    const double r = circle.r;
    return dx * dx + dy * dy <= r * r;
  }

  std::size_t countRegion(const Circles& circles, const Region& region, std::size_t tries, std::mt19937& gen)
  {
    bool overlaps = false;
    for (const makarov::Circle& circle : circles)
    {
      const double near_x = std::max(0.0, std::max(region.left - circle.x, circle.x - region.right));
      const double near_y = std::max(0.0, std::max(region.bottom - circle.y, circle.y - region.top));
      const double r = circle.r;
      const double radius_squared = r * r;
      if (near_x * near_x + near_y * near_y > radius_squared)
      {
        continue;
      }
      overlaps = true;
      const double far_x = std::max(std::abs(region.left - circle.x), std::abs(region.right - circle.x));
      const double far_y = std::max(std::abs(region.bottom - circle.y), std::abs(region.top - circle.y));
      if (far_x * far_x + far_y * far_y <= radius_squared)
      {
        return tries;
      }
    }
    if (!overlaps)
    {
      return 0;
    }
    if (tries == 1)
    {
      std::uniform_real_distribution< double > get_x(region.left, region.right);
      std::uniform_real_distribution< double > get_y(region.bottom, region.top);
      const double x = get_x(gen);
      const double y = get_y(gen);
      const auto inside = [x, y](const makarov::Circle& circle)
      {
        return isInside(circle, x, y);
      };
      return std::any_of(circles.begin(), circles.end(), inside) ? 1 : 0;
    }

    const std::size_t halves = 2;
    const std::size_t part = tries / halves;
    const double ratio = static_cast< double >(part) / tries;
    const double width = region.right - region.left;
    const double height = region.top - region.bottom;
    Region first = region;
    Region second = region;
    if (width >= height)
    {
      const double middle = region.left + width * ratio;
      first.right = middle;
      second.left = middle;
    }
    else
    {
      const double middle = region.bottom + height * ratio;
      first.top = middle;
      second.bottom = middle;
    }
    const std::size_t hits = countRegion(circles, first, part, gen);
    return hits + countRegion(circles, second, tries - part, gen);
  }

  std::size_t countHits(const Circles& circles, const Region& region, std::size_t tries, std::mt19937::result_type seed)
  {
    if (tries == 0)
    {
      return 0;
    }
    std::mt19937 gen(seed);
    return countRegion(circles, region, tries, gen);
  }
}

double makarov::getArea(const std::vector< Circle >& circles, std::size_t threads, std::size_t tries, std::mt19937& gen)
{
  const Box box = getBox(circles);
  const Region region{static_cast< double >(box.left), static_cast< double >(box.right),
      static_cast< double >(box.bottom), static_cast< double >(box.top)};
  const std::size_t part = tries / threads;
  const std::size_t rest = tries % threads;
  std::vector< std::future< std::size_t > > tasks;
  tasks.reserve(threads);
  for (std::size_t i = 0; i < threads; ++i)
  {
    const std::size_t count = (i < rest) ? part + 1 : part;
    tasks.push_back(std::async(std::launch::async, countHits, std::cref(circles), std::cref(region), count, gen()));
  }
  std::size_t hits = 0;
  for (auto& task : tasks)
  {
    hits += task.get();
  }
  const double width = box.right - box.left;
  const double height = box.top - box.bottom;
  return width * height * (static_cast< double >(hits) / tries);
}
