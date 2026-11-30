#include "monte-carlo.hpp"
#include <algorithm>
#include <cstddef>
#include <functional>
#include <future>
#include <random>
#include <vector>
#include "circle.hpp"
#include "geometry.hpp"

namespace
{
  bool isInside(const makarov::Circle& circle, double x, double y)
  {
    const double dx = x - circle.x;
    const double dy = y - circle.y;
    const double r = circle.r;
    return dx * dx + dy * dy <= r * r;
  }

  std::size_t countHits(const std::vector< makarov::Circle >& circles, const makarov::Box& box, std::size_t tries,
      std::mt19937::result_type seed)
  {
    std::mt19937 gen(seed);
    std::uniform_real_distribution< double > get_x(box.left, box.right);
    std::uniform_real_distribution< double > get_y(box.bottom, box.top);
    std::size_t hits = 0;
    for (std::size_t i = 0; i < tries; ++i)
    {
      const double x = get_x(gen);
      const double y = get_y(gen);
      const auto inside = [x, y](const makarov::Circle& circle)
      {
        return isInside(circle, x, y);
      };
      if (std::any_of(circles.begin(), circles.end(), inside))
      {
        ++hits;
      }
    }
    return hits;
  }
}

double makarov::getArea(const std::vector< Circle >& circles, std::size_t threads, std::size_t tries, std::mt19937& gen)
{
  const Box box = getBox(circles);
  const std::size_t part = tries / threads;
  const std::size_t rest = tries % threads;
  std::vector< std::future< std::size_t > > tasks;
  tasks.reserve(threads);
  for (std::size_t i = 0; i < threads; ++i)
  {
    const std::size_t count = (i < rest) ? part + 1 : part;
    tasks.push_back(std::async(std::launch::async, countHits, std::cref(circles), std::cref(box), count, gen()));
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
