#include <cstddef>
#include <iostream>
#include <string>

int main()
{
  const std::string spaces = " \t\r\v\f";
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
    std::cout << command << "\n";
  }
}
