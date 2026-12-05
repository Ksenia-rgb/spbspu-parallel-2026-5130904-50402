#ifndef MONTE_CARLO_HPP
#define MONTE_CARLO_HPP

#include <cstddef>
#include <random>
#include <vector>
#include "circle.hpp"

namespace makarov
{
  double getArea(const std::vector< Circle >& circles, std::size_t threads, std::size_t tries, std::mt19937& gen);
}

#endif
