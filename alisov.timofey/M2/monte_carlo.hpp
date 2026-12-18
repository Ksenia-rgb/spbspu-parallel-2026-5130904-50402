#ifndef MONTE_CARLO_HPP
#define MONTE_CARLO_HPP

#include <cstddef>
#include <vector>

#include "geometry.hpp"

namespace alisov
{
  double calculateCoverageArea(
      const std::vector< Circle >& circles, std::size_t threads, std::size_t tries, unsigned int seed);
}

#endif
