#include <vector>
#include <string>
#include <map>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <cstddef>
#include <utility>
#include <algorithm>
#include <unistd.h>

#include "Circle.hpp"
#include "Process.hpp"
#include "Pipe.hpp"

namespace khalikov
{
  using circles_t = std::map< std::string, khalikov::Circle >;
  using sets_t = std::map< std::string, std::vector< std::string > >;
  using pcs_t = std::map< std::string, khalikov::Process >;
  using cmd_t = void (*)(
      std::ostream&, std::istream&, khalikov::circles_t&, khalikov::sets_t&, khalikov::pcs_t&);

  size_t send(int &err, int wr, const char* b, size_t k)
  {
    size_t r = 0;

    while (r < k)
    {
      err = write(wr, b + r, k - r);
      if (err <= 0)
      {
        break;
      }
      r += err;
    }

    return r;
  }

  size_t recv(int &err, int rd, char* b, size_t k)
  {
    size_t r = 0;

    while (r < k)
    {
      err = read(rd, b + r, k - r);
      if (err <= 0)
      {
        break;
      }
      r += err;
    }

    return r;
  }

  void childProcess(int readFd, int writeFd)
  {
    int err = 0;
    int cmd = 0;

    while (recv(err, readFd, reinterpret_cast< char* >(&cmd), sizeof(cmd)) == sizeof(cmd))
    {
      if (cmd == -1)
      {
        break;
      }

      if (send(err, writeFd, reinterpret_cast< const char* >(&cmd), sizeof(cmd)) != sizeof(cmd))
      {
        break;
      }
    }

    close(readFd);
    close(writeFd);
    _exit(0);
  }

  void spawn(std::ostream&, std::istream& in, circles_t&, sets_t&, pcs_t& processes)
  {
    std::string name;
    size_t seed = 0;

    if (!(in >> name >> seed) || processes.count(name))
    {
      throw std::runtime_error("Invalid arguments");
    }

    Pipe parent_to_child;
    Pipe child_to_parent;

    Process& process = processes[name];
    const pid_t pid = fork();

    if (pid == -1)
    {
      processes.erase(name);
      throw std::runtime_error("Fork error");
    }

    if (pid == 0)
    {
      for (const auto& item : processes)
      {
        if (item.first != name)
        {
          close(item.second.toChild);
          close(item.second.fromChild);
        }
      }
      parent_to_child.closeWrite();
      child_to_parent.closeRead();

      childProcess(parent_to_child.releaseRead(), child_to_parent.releaseWrite());
    }

    process = {pid, parent_to_child.releaseWrite(), child_to_parent.releaseRead(), seed};
  }

  void frameset(std::ostream& out, std::istream& in, circles_t& circles, sets_t& sets, pcs_t&)
  {
    std::string name;

    if (!(in >> name))
    {
      throw std::invalid_argument("Invalid set");
    }

    auto it = sets.find(name);

    if (it == sets.end())
    {
      throw std::invalid_argument("Unknown set");
    }

    auto cit = circles.find(it->second[0]);

    int minX = cit->second.x - cit->second.r;
    int minY = cit->second.y - cit->second.r;
    int maxX = cit->second.x + cit->second.r;
    int maxY = cit->second.y + cit->second.r;

    for (size_t i = 1; i < it->second.size(); ++i)
    {
      cit = circles.find(it->second[i]);

      minX = std::min(minX, cit->second.x - cit->second.r);
      minY = std::min(minY, cit->second.y - cit->second.r);
      maxX = std::max(maxX, cit->second.x + cit->second.r);
      maxY = std::max(maxY, cit->second.y + cit->second.r);
    }

    out << '(' << minX << ' ' << minY << ") ("
        << maxX << ' ' << maxY << ')' << '\n';
  }

  void frame(std::ostream& out, std::istream& in, circles_t& circles, sets_t&, pcs_t&)
  {
    std::string name;

    if (!(in >> name))
    {
      throw std::invalid_argument("Invalid circle");
    }

    auto it = circles.find(name);
    if (it == circles.end())
    {
      throw std::invalid_argument("Unknown circle");
    }

    out << '(' << it->second.x - it->second.r << ' '
        << it->second.y - it->second.r << ") ("
        << it->second.x + it->second.r << ' '
        << it->second.y + it->second.r << ')' << '\n';
  }

  void showset(std::ostream& out, std::istream& in, circles_t& circles, sets_t& sets, pcs_t&)
  {
    std::string name;
    if (!(in >> name))
    {
      throw std::invalid_argument("Invalid set");
    }

    auto it = sets.find(name);
    if (it == sets.end())
    {
      throw std::invalid_argument("Unknown set");
    }

    for (size_t i = 0; i < it->second.size(); ++i)
    {
      auto cit = circles.find(it->second[i]);
      out << cit->second.r << " (" << cit->second.x << ' ' << cit->second.y << ')' << '\n';
    }
  }

  void show(std::ostream& out, std::istream& in, circles_t& circles, sets_t&, pcs_t&)
  {
    std::string shape;

    if (!(in >> shape))
    {
      throw std::invalid_argument("Invalid shape");
    }

    auto it = circles.find(shape);
    if (it == circles.end())
    {
      throw std::invalid_argument("Unknown shape");
    }
    out << it->second.r << " (" << it->second.x << ' ' << it->second.y << ')' << '\n';
  }

  void set(std::ostream&, std::istream& in, circles_t& circles, sets_t& sets, pcs_t&)
  {
    std::string name;
    size_t size;

    if (!(in >> name >> size) || size == 0 || sets.count(name))
    {
      throw std::invalid_argument("Invalid set");
    }

    std::vector< std::string > shapes;
    shapes.reserve(size);

    for (size_t i = 0; i < size; ++i)
    {
      std::string shape;
      if (!(in >> shape) || !circles.count(shape))
      {
        throw std::invalid_argument("Invalid shape");
      }

      shapes.push_back(shape);
    }

    sets[name] = std::move(shapes);
  }

  void circle(std::ostream&, std::istream& in, circles_t& circles, sets_t&, pcs_t&)
  {
    std::string name;
    khalikov::Circle circle;

    if (!(in >> name >> circle.r >> circle.x >> circle.y) || circle.r < 0 || circles.count(name))
    {
      throw std::invalid_argument("Invalid circle");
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
  cmds["set"] = khalikov::set;
  cmds["show"] = khalikov::show;
  cmds["showset"] = khalikov::showset;
  cmds["frame"] = khalikov::frame;
  cmds["frameset"] = khalikov::frameset;
  cmds["spawn"] = khalikov::spawn;

  khalikov::circles_t circles;
  khalikov::sets_t sets;
  khalikov::pcs_t processes;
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
        cmds.at(cmd)(std::cout, std::cin, circles, sets, processes);
      }
      catch (...)
      {
        std::cout << "<INVALID COMMAND>\n";
        std::cin.clear();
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
