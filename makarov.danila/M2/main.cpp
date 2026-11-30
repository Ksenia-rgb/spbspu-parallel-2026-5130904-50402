#include <algorithm>
#include <cstddef>
#include <iostream>
#include <iterator>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>
#include "circle.hpp"

namespace
{
  std::vector< std::string > splitLine(const std::string& line)
  {
    const std::string spaces = " \t\r\v\f";
    std::vector< std::string > words;
    std::size_t start = line.find_first_not_of(spaces);
    while (start != std::string::npos)
    {
      const std::size_t end = line.find_first_of(spaces, start);
      const std::size_t size = (end == std::string::npos) ? std::string::npos : end - start;
      words.push_back(line.substr(start, size));
      start = line.find_first_not_of(spaces, end);
    }
    return words;
  }

  bool isName(const std::string& name)
  {
    if (name.empty())
    {
      return false;
    }
    const char first = name.front();
    return (first >= 'a' && first <= 'z') || (first >= 'A' && first <= 'Z');
  }

  int parseInt(const std::string& word)
  {
    std::size_t parsed = 0;
    const int value = std::stoi(word, std::addressof(parsed));
    if (parsed != word.size())
    {
      throw std::invalid_argument("expected an integer");
    }
    return value;
  }

  bool addCircle(const std::vector< std::string >& words, std::map< std::string, makarov::Circle >& circles)
  {
    const std::size_t nameIndex = 1;
    const std::size_t radiusIndex = 2;
    const std::size_t xIndex = 3;
    const std::size_t yIndex = 4;
    if (words.size() != yIndex + 1 || !isName(words[nameIndex]))
    {
      return false;
    }

    makarov::Circle circle{};
    try
    {
      circle = {parseInt(words[radiusIndex]), parseInt(words[xIndex]), parseInt(words[yIndex])};
    }
    catch (const std::logic_error&)
    {
      return false;
    }
    return circle.r > 0 && circles.emplace(words[nameIndex], circle).second;
  }

  bool showCircle(const std::vector< std::string >& words, const std::map< std::string, makarov::Circle >& circles)
  {
    const std::size_t nameIndex = 1;
    if (words.size() != nameIndex + 1)
    {
      return false;
    }
    const auto it = circles.find(words[nameIndex]);
    if (it == circles.end())
    {
      return false;
    }
    const makarov::Circle& circle = it->second;
    std::cout << circle.r << " (" << circle.x << ' ' << circle.y << ")\n";
    return true;
  }
}

int main()
{
  const std::string commands[]
      = {"circle", "set", "show", "showset", "frame", "frameset", "spawn", "area-on", "status", "wait"};
  std::map< std::string, makarov::Circle > circles;
  std::string line;
  while (std::getline(std::cin, line))
  {
    const auto words = splitLine(line);
    if (words.empty())
    {
      continue;
    }
    const std::string& command = words.front();
    const bool isCircle = command == "circle";
    if (isCircle || command == "show")
    {
      const bool ok = isCircle ? addCircle(words, circles) : showCircle(words, circles);
      if (!ok)
      {
        std::cout << "<INVALID COMMAND>\n";
      }
      continue;
    }
    if (std::find(std::begin(commands), std::end(commands), command) == std::end(commands))
    {
      std::cout << "<UNKNOWN COMMAND>\n";
      continue;
    }
    std::cout << command << "\n";
  }
}
