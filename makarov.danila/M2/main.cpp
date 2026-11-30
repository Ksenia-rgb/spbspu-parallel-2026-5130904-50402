#include <algorithm>
#include <cstddef>
#include <iostream>
#include <iterator>
#include <string>

int main()
{
  const std::string spaces = " \t\r\v\f";
  const std::string commands[]
      = {"circle", "set", "show", "showset", "frame", "frameset", "spawn", "area-on", "status", "wait"};
  std::string line;
  while (std::getline(std::cin, line))
  {
    const std::size_t start = line.find_first_not_of(spaces);
    if (start == std::string::npos)
    {
      continue;
    }
    const std::size_t end = line.find_first_of(spaces, start);
    const std::string command = line.substr(start, end - start);
    if (std::find(std::begin(commands), std::end(commands), command) == std::end(commands))
    {
      std::cout << "<UNKNOWN COMMAND>\n";
      continue;
    }
    std::cout << command << "\n";
  }
}
