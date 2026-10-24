#include <vector>
#include <string>
#include <map>
#include <iostream>
#include <limits>
#include <stdexcept>

#include "Circle.hpp"

namespace khalikov
{
  using circles_t = std::map< std::string, khalikov::Circle >;
  using sets_t = std::map< std::string, std::vector< std::string > >;
  using cmd_t = void (*)(std::ostream&, std::istream&, khalikov::circles_t&, khalikov::sets_t&);

  void circle(std::ostream&, std::istream& in, circles_t& circles, sets_t&)
  {
    std::string name;
    khalikov::Circle circle;

    if (!(in >> name >> circle.r >> circle.x >> circle.y) || circle.r < 0)
    {
      throw std::invalid_argument("Invalid circle");
    }

    if (circles.count(name))
    {
      throw std::invalid_argument("Circle already exists");
    }

    circles[name] = circle;
  }

  bool hasCommand(const std::map< std::string, cmd_t >& cmds, const std::string& cmd)
  {
    return cmds.find(cmd) != cmds.end();
  }
}



int main()
{
  std::map< std::string, khalikov::cmd_t > cmds;
  cmds["circle"] = khalikov::circle;

  khalikov::circles_t circles;
  khalikov::sets_t sets;
  std::string cmd;

  while (std::cin >> cmd)
  {
    if (!khalikov::hasCommand(cmds, cmd))
    {
      std::cout << "<UNKNOWN COMMAND>\n";
      auto toignore = std::numeric_limits< std::streamsize >::max();
      std::cin.ignore(toignore, '\n');
    }
    else
    {
      try
      {
        cmds.at(cmd)(std::cout, std::cin, circles, sets);
      }
      catch (...)
      {
        std::cout << "<INVALID COMMAND>\n";
        auto toignore = std::numeric_limits< std::streamsize >::max();
        std::cin.ignore(toignore, '\n');
      }
    }
  }
  if (!std::cin.eof())
  {
    std::cerr << "Invalid input\n";
    return 1;
  }
}
