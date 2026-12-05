#include <cerrno>
#include <cstddef>
#include <csignal>
#include <exception>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include <unistd.h>
#include "circle.hpp"
#include "geometry.hpp"
#include "workers.hpp"

namespace
{
  using Circles = std::map< std::string, makarov::Circle >;
  using Sets = std::map< std::string, std::vector< makarov::Circle > >;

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

  long long parseInteger(const std::string& word)
  {
    std::size_t parsed = 0;
    const long long value = std::stoll(word, std::addressof(parsed));
    if (parsed != word.size())
    {
      throw std::invalid_argument("expected an integer");
    }
    return value;
  }

  int parseInt(const std::string& word)
  {
    const long long value = parseInteger(word);
    if (value < std::numeric_limits< int >::min() || value > std::numeric_limits< int >::max())
    {
      throw std::out_of_range("integer out of range");
    }
    return static_cast< int >(value);
  }

  bool addCircle(const std::vector< std::string >& words, Circles& circles)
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

  void printCircle(const makarov::Circle& circle)
  {
    std::cout << circle.r << " (" << circle.x << ' ' << circle.y << ")\n";
  }

  bool showCircle(const std::vector< std::string >& words, const Circles& circles)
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
    printCircle(it->second);
    return true;
  }

  bool addSet(const std::vector< std::string >& words, const Circles& circles, Sets& sets)
  {
    const std::size_t nameIndex = 1;
    const std::size_t sizeIndex = 2;
    const std::size_t firstCircle = sizeIndex + 1;
    if (words.size() <= firstCircle || !isName(words[nameIndex]))
    {
      return false;
    }

    int size = 0;
    try
    {
      size = parseInt(words[sizeIndex]);
    }
    catch (const std::logic_error&)
    {
      return false;
    }
    if (size <= 0 || static_cast< std::size_t >(size) != words.size() - firstCircle)
    {
      return false;
    }

    std::vector< makarov::Circle > group;
    for (std::size_t i = firstCircle; i < words.size(); ++i)
    {
      const auto it = circles.find(words[i]);
      if (it == circles.end())
      {
        return false;
      }
      group.push_back(it->second);
    }
    return sets.emplace(words[nameIndex], std::move(group)).second;
  }

  bool showSet(const std::vector< std::string >& words, const Sets& sets)
  {
    const std::size_t nameIndex = 1;
    if (words.size() != nameIndex + 1)
    {
      return false;
    }
    const auto it = sets.find(words[nameIndex]);
    if (it == sets.end())
    {
      return false;
    }
    for (const makarov::Circle& circle : it->second)
    {
      printCircle(circle);
    }
    return true;
  }

  void printBox(const makarov::Box& box)
  {
    std::cout << '(' << box.left << ' ' << box.bottom << ") (" << box.right << ' ' << box.top << ")\n";
  }

  bool showFrame(const std::vector< std::string >& words, const Circles& circles)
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
    printBox(makarov::getBox(it->second));
    return true;
  }

  bool showSetFrame(const std::vector< std::string >& words, const Sets& sets)
  {
    const std::size_t nameIndex = 1;
    if (words.size() != nameIndex + 1)
    {
      return false;
    }
    const auto it = sets.find(words[nameIndex]);
    if (it == sets.end())
    {
      return false;
    }
    printBox(makarov::getBox(it->second));
    return true;
  }

  bool spawnWorker(const std::vector< std::string >& words, makarov::Workers& workers)
  {
    const std::size_t nameIndex = 1;
    const std::size_t seedIndex = 2;
    if (words.size() != seedIndex + 1 || !isName(words[nameIndex]))
    {
      return false;
    }
    long long seed = 0;
    try
    {
      seed = parseInteger(words[seedIndex]);
    }
    catch (const std::logic_error&)
    {
      return false;
    }
    if (seed < 0 || static_cast< unsigned long long >(seed) > std::mt19937::max())
    {
      return false;
    }
    return workers.spawn(words[nameIndex], static_cast< std::mt19937::result_type >(seed));
  }

  bool isCount(long long value)
  {
    return value > 0 && static_cast< unsigned long long >(value) <= std::numeric_limits< std::size_t >::max();
  }

  bool startArea(const std::vector< std::string >& words, const Sets& sets, makarov::Workers& workers)
  {
    const std::size_t processIndex = 1;
    const std::size_t calcIndex = 2;
    const std::size_t setIndex = 3;
    const std::size_t threadsIndex = 4;
    const std::size_t triesIndex = 5;
    if (words.size() != triesIndex + 1 || !isName(words[calcIndex]))
    {
      return false;
    }
    const auto it = sets.find(words[setIndex]);
    if (it == sets.end())
    {
      return false;
    }

    long long threads = 0;
    long long tries = 0;
    try
    {
      threads = parseInteger(words[threadsIndex]);
      tries = parseInteger(words[triesIndex]);
    }
    catch (const std::logic_error&)
    {
      return false;
    }
    if (!isCount(threads) || !isCount(tries))
    {
      return false;
    }

    return workers.submit(words[processIndex], words[calcIndex], it->second, static_cast< std::size_t >(threads),
        static_cast< std::size_t >(tries));
  }

  bool showArea(const std::vector< std::string >& words, makarov::Workers& workers, bool wait)
  {
    const std::size_t nameIndex = 1;
    if (words.size() != nameIndex + 1)
    {
      return false;
    }
    const makarov::Result* const result = workers.getResult(words[nameIndex], wait);
    if (!result || result->state == makarov::State::failed)
    {
      return false;
    }
    if (result->state == makarov::State::pending)
    {
      std::cout << result->process << " <IN PROGRESS>\n";
      return true;
    }

    const int precision = 3;
    std::cout << std::fixed << std::setprecision(precision);
    std::cout << result->process << ' ' << result->time << ' ' << result->area << '\n';
    return true;
  }

  void runCommand(const std::string& line, Circles& circles, Sets& sets, makarov::Workers& workers)
  {
    const auto words = splitLine(line);
    if (words.empty())
    {
      return;
    }
    const std::string& command = words.front();
    bool ok = true;
    if (command == "circle")
    {
      ok = addCircle(words, circles);
    }
    else if (command == "show")
    {
      ok = showCircle(words, circles);
    }
    else if (command == "set")
    {
      ok = addSet(words, circles, sets);
    }
    else if (command == "showset")
    {
      ok = showSet(words, sets);
    }
    else if (command == "frame")
    {
      ok = showFrame(words, circles);
    }
    else if (command == "frameset")
    {
      ok = showSetFrame(words, sets);
    }
    else if (command == "spawn")
    {
      ok = spawnWorker(words, workers);
    }
    else if (command == "area-on")
    {
      ok = startArea(words, sets, workers);
    }
    else if (command == "wait")
    {
      ok = showArea(words, workers, true);
    }
    else if (command == "status")
    {
      ok = showArea(words, workers, false);
    }
    else
    {
      std::cout << "<UNKNOWN COMMAND>\n";
    }
    if (!ok)
    {
      std::cout << "<INVALID COMMAND>\n";
    }
  }

  void readCommands(makarov::Workers& workers)
  {
    Circles circles;
    Sets sets;
    const std::size_t bufferSize = 4096;
    char buffer[bufferSize]{};
    std::string input;
    while (true)
    {
      if (!workers.update(true))
      {
        continue;
      }
      const ssize_t count = read(STDIN_FILENO, buffer, sizeof(buffer));
      if (count < 0)
      {
        if (errno == EINTR)
        {
          continue;
        }
        throw std::runtime_error("unable to read commands");
      }
      if (count == 0)
      {
        break;
      }

      input.append(buffer, static_cast< std::size_t >(count));
      std::size_t start = 0;
      std::size_t end = input.find('\n');
      while (end != std::string::npos)
      {
        runCommand(input.substr(start, end - start), circles, sets, workers);
        std::cout.flush();
        start = end + 1;
        end = input.find('\n', start);
      }
      input.erase(0, start);
    }
    runCommand(input, circles, sets, workers);
    std::cout.flush();
    workers.finish();
  }
}

int main()
{
  try
  {
    if (std::signal(SIGPIPE, SIG_IGN) == SIG_ERR)
    {
      throw std::runtime_error("unable to handle a closed channel");
    }
    makarov::Workers workers;
    readCommands(workers);
  }
  catch (const std::exception& error)
  {
    const int internalError = 2;
    std::cerr << "Error: " << error.what() << '\n';
    return internalError;
  }
}
