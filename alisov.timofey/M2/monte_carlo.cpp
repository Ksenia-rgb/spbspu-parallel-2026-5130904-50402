#include "monte_carlo.hpp"

#include <algorithm>
#include <cstdint>
#include <functional>
#include <thread>

namespace
{
  constexpr std::uint64_t SEED_STRIDE = 1000003ULL;
  constexpr std::uint64_t SPLITMIX_ADD = 0x9e3779b97f4a7c15ULL;
  constexpr std::uint64_t SPLITMIX_MUL_A = 0xbf58476d1ce4e5b9ULL;
  constexpr std::uint64_t SPLITMIX_MUL_B = 0x94d049bb133111ebULL;
  constexpr std::uint64_t XORSHIFT_MULT = 0x2545f4914f6cdd1dULL;
  constexpr unsigned int SHIFT_A = 12;
  constexpr unsigned int SHIFT_B = 25;
  constexpr unsigned int SHIFT_C = 27;
  constexpr unsigned int MIX_SHIFT_A = 30;
  constexpr unsigned int MIX_SHIFT_B = 27;
  constexpr unsigned int MIX_SHIFT_C = 31;
  constexpr unsigned int DOUBLE_SHIFT = 11;
  constexpr double INV_DOUBLE_SCALE = 1.0 / 9007199254740992.0;

  struct FastCircle
  {
    double x;
    double y;
    double radius_sq;
  };

  std::uint64_t mixSeed(std::uint64_t value)
  {
    value += SPLITMIX_ADD;
    value = (value ^ (value >> MIX_SHIFT_A)) * SPLITMIX_MUL_A;
    value = (value ^ (value >> MIX_SHIFT_B)) * SPLITMIX_MUL_B;
    return value ^ (value >> MIX_SHIFT_C);
  }

  void joinAllThreads(std::vector< std::thread >& workers)
  {
    for (std::size_t i = 0; i < workers.size(); ++i)
    {
      if (workers[i].joinable())
      {
        workers[i].join();
      }
    }
  }

  void runWorkerBatch(const std::vector< FastCircle >& circles, const alisov::BoundingBox& box,
      const std::size_t batch_tries, const std::uint64_t worker_seed, std::size_t& hit_count)
  {
    std::uint64_t state = mixSeed(worker_seed);
    if (state == 0)
    {
      state = SPLITMIX_ADD;
    }
    const double min_x = static_cast< double >(box.min_x);
    const double min_y = static_cast< double >(box.min_y);
    const double scale_x = static_cast< double >(box.max_x - box.min_x) * INV_DOUBLE_SCALE;
    const double scale_y = static_cast< double >(box.max_y - box.min_y) * INV_DOUBLE_SCALE;
    const FastCircle* const data = circles.data();
    const std::size_t count = circles.size();
    std::size_t local_hits = 0;

    for (std::size_t i = 0; i < batch_tries; ++i)
    {
      state ^= state >> SHIFT_A;
      state ^= state << SHIFT_B;
      state ^= state >> SHIFT_C;
      const std::uint64_t rx = (state * XORSHIFT_MULT) >> DOUBLE_SHIFT;

      state ^= state >> SHIFT_A;
      state ^= state << SHIFT_B;
      state ^= state >> SHIFT_C;
      const std::uint64_t ry = (state * XORSHIFT_MULT) >> DOUBLE_SHIFT;

      const double px = min_x + (static_cast< double >(rx) * scale_x);
      const double py = min_y + (static_cast< double >(ry) * scale_y);

      for (std::size_t j = 0; j < count; ++j)
      {
        const double dx = px - data[j].x;
        const double dy = py - data[j].y;
        if (((dx * dx) + (dy * dy)) <= data[j].radius_sq)
        {
          ++local_hits;
          break;
        }
      }
    }
    hit_count = local_hits;
  }
}

double alisov::calculateCoverageArea(
    const std::vector< Circle >& circles, const std::size_t threads, const std::size_t tries, const unsigned int seed)
{
  if (circles.empty() || (tries == 0))
  {
    return 0.0;
  }
  const BoundingBox box = computeSetFrame(circles);
  std::vector< FastCircle > fast_circles;
  fast_circles.reserve(circles.size());
  for (std::size_t i = 0; i < circles.size(); ++i)
  {
    const double rad = static_cast< double >(circles[i].radius);
    fast_circles.push_back({static_cast< double >(circles[i].x), static_cast< double >(circles[i].y), rad * rad});
  }

  const std::size_t effective_threads = (threads == 0) ? 1 : threads;
  const std::size_t worker_count = std::min(effective_threads, tries);
  const std::size_t base_tries = tries / worker_count;
  const std::size_t remainder = tries % worker_count;

  std::vector< std::size_t > hits(worker_count, 0);
  if (worker_count == 1)
  {
    runWorkerBatch(fast_circles, box, tries, static_cast< std::uint64_t >(seed), hits[0]);
  }
  else
  {
    std::vector< std::thread > workers;
    workers.reserve(worker_count - 1);
    try
    {
      for (std::size_t idx = 1; idx < worker_count; ++idx)
      {
        const std::size_t batch_tries = base_tries + ((idx < remainder) ? 1 : 0);
        const std::uint64_t worker_seed = static_cast< std::uint64_t >(seed) + (idx * SEED_STRIDE);
        workers.emplace_back(
            runWorkerBatch, std::cref(fast_circles), std::cref(box), batch_tries, worker_seed, std::ref(hits[idx]));
      }
      const std::size_t main_tries = base_tries + ((remainder > 0) ? 1 : 0);
      runWorkerBatch(fast_circles, box, main_tries, static_cast< std::uint64_t >(seed), hits[0]);
    }
    catch (...)
    {
      joinAllThreads(workers);
      throw;
    }
    joinAllThreads(workers);
  }

  std::size_t total_hits = 0;
  for (std::size_t i = 0; i < hits.size(); ++i)
  {
    total_hits += hits[i];
  }
  const double width = static_cast< double >(box.max_x - box.min_x);
  const double height = static_cast< double >(box.max_y - box.min_y);
  const double frame_area = width * height;
  return (frame_area * static_cast< double >(total_hits)) / static_cast< double >(tries);
}
