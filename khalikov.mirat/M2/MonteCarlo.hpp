#ifndef MONTECARLO_HPP
#define MONTECARLO_HPP

#include <vector>
#include <utility>
#include <algorithm>
#include <random>
#include <future>
#include <functional>
#include <cstddef>

#include "Circle.hpp"

namespace khalikov
{
  struct Frame
  {
    int min_x;
    int max_x;
    int min_y;
    int max_y;
  };

  struct Point
  {
    int x;
    int y;
  };

  Frame findFrame(const std::vector< Circle >& circles)
  {
    Frame frame;

    frame.min_x = circles[0].x - circles[0].r;
    frame.max_x = circles[0].x + circles[0].r;
    frame.min_y = circles[0].y - circles[0].r;
    frame.max_y = circles[0].y + circles[0].r;

    for (size_t i = 1; i < circles.size(); ++i)
    {
      frame.min_x = std::min(frame.min_x, circles[i].x - circles[i].r);
      frame.max_x = std::max(frame.max_x, circles[i].x + circles[i].r);
      frame.min_y = std::min(frame.min_y, circles[i].y - circles[i].r);
      frame.max_y = std::max(frame.max_y, circles[i].y + circles[i].r);
    }

    return frame;
  }

  Point genPoint(const Frame& frame, std::default_random_engine& gen)
  {
    std::uniform_int_distribution< int > dist_x(frame.min_x, frame.max_x);
    std::uniform_int_distribution< int > dist_y(frame.min_y, frame.max_y);

    return {dist_x(gen), dist_y(gen)};
  }

  bool isInUnion(const std::vector< Circle >& circles, const Point& pt)
  {
    for (const auto& circle : circles)
    {
      int dx = pt.x - circle.x;
      int dy = pt.y - circle.y;

      if (dx * dx + dy * dy <= circle.r * circle.r)
      {
        return true;
      }
    }

    return false;
  }

  bool isInIntersection(const std::vector< Circle >& circles, const Point& pt)
  {
    for (const auto& circle : circles)
    {
      int dx = pt.x - circle.x;
      int dy = pt.y - circle.y;

      if (dx * dx + dy * dy > circle.r * circle.r)
      {
        return false;
      }
    }

    return true;
  }

  double getFrameArea(const khalikov::Frame &frame)
  {
    return (frame.max_x - frame.min_x) * (frame.max_y - frame.min_y);
  }

  double getUnionArea(size_t tries, size_t union_hits, double frame_area)
  {
    return frame_area * union_hits / tries;
  }

  double getIntersectionArea(size_t tries, size_t intersection_hits, double frame_area)
  {
    return frame_area * intersection_hits / tries;
  }

  std::pair< size_t, size_t > calculate(const std::vector< Circle > &shapes, const Frame &frame, size_t tries, size_t seed)
  {
    std::default_random_engine gen(seed);
    size_t union_hits = 0;
    size_t intersection_hits = 0;
    for (size_t i = 0; i < tries; i++)
    {
      const Point example = genPoint(frame, gen);
      intersection_hits += isInIntersection(shapes, example);
      union_hits += isInUnion(shapes, example);
    }
    return {union_hits, intersection_hits};
  }

  std::pair< double, double > paralleling(const std::vector< Circle >& circles, size_t threads, size_t tries, size_t seed)
  {
    const Frame frame = findFrame(circles);

    const size_t base_tries = tries / threads;
    const size_t remainder = tries % threads;

    std::vector< std::future< std::pair< size_t, size_t > > > futures;

    for (size_t i = 0; i < threads; ++i)
    {
      const size_t local_tries = base_tries + (i < remainder ? 1 : 0);
      const size_t local_seed = seed + i;

      futures.push_back(std::async(
          std::launch::async,
          calculate,
          std::cref(circles),
          std::cref(frame),
          local_tries,
          local_seed));
    }

    size_t union_hits = 0;
    size_t intersection_hits = 0;

    for (auto& future : futures)
    {
      auto result = future.get();

      union_hits += result.first;
      intersection_hits += result.second;
    }

    const double frame_area = getFrameArea(frame);

    return { getUnionArea(tries, union_hits, frame_area), getIntersectionArea(tries, intersection_hits, frame_area) };
  }
}

#endif
