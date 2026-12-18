#include "monte_carlo.hpp"

#include <algorithm>
#include <cstdint>
#include <functional>
#include <random>
#include <thread>

namespace
{
  constexpr std::uint64_t SEED_STRIDE = 1000003ULL;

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

  void runWorkerBatch(const std::vector< alisov::Circle >& circles, const alisov::BoundingBox& box,
      const std::size_t batch_tries, const std::uint64_t worker_seed, std::size_t& hit_count)
  {
    std::mt19937_64 generator(worker_seed);
    std::uniform_real_distribution< double > dist_x(static_cast< double >(box.min_x), static_cast< double >(box.max_x));
    std::uniform_real_distribution< double > dist_y(static_cast< double >(box.min_y), static_cast< double >(box.max_y));
    std::size_t local_hits = 0;
    for (std::size_t i = 0; i < batch_tries; ++i)
    {
      const double px = dist_x(generator);
      const double py = dist_y(generator);
      if (alisov::isPointCovered(circles, px, py))
      {
        ++local_hits;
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
  const std::size_t effective_threads = (threads == 0) ? 1 : threads;
  const std::size_t worker_count = std::min(effective_threads, tries);
  const std::size_t base_tries = tries / worker_count;
  const std::size_t remainder = tries % worker_count;

  std::vector< std::size_t > hits(worker_count, 0);
  if (worker_count == 1)
  {
    runWorkerBatch(circles, box, tries, static_cast< std::uint64_t >(seed), hits[0]);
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
            runWorkerBatch, std::cref(circles), std::cref(box), batch_tries, worker_seed, std::ref(hits[idx]));
      }
      const std::size_t main_tries = base_tries + ((remainder > 0) ? 1 : 0);
      runWorkerBatch(circles, box, main_tries, static_cast< std::uint64_t >(seed), hits[0]);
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
