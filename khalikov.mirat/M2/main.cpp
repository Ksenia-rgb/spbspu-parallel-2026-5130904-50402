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
#include <chrono>
#include <csignal>
#include <iomanip>
#include <poll.h>
#include <sys/wait.h>

#include "Circle.hpp"
#include "Process.hpp"
#include "Pipe.hpp"
#include "MonteCarlo.hpp"

namespace khalikov
{
  using circles_t = std::map< std::string, khalikov::Circle >;
  using sets_t = std::map< std::string, std::vector< std::string > >;
  using pcs_t = std::map< std::string, khalikov::Process >;
  using cmd_t = void (*)(
      std::ostream&, std::istream&, khalikov::circles_t&, khalikov::sets_t&, khalikov::pcs_t&);

  struct Parameters
  {
    size_t threads;
    size_t tries;
    size_t count;
  };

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

  void childProcess(int readFd, int writeFd, size_t seed)
  {
    int err = 0;
    Parameters params;

    while (recv(err, readFd, reinterpret_cast< char* >(&params), sizeof(params)) == sizeof(params))
    {
      std::vector< Circle > circles(params.count);
      size_t bytes = params.count * sizeof(Circle);
      if (recv(err, readFd, reinterpret_cast< char* >(circles.data()), bytes) != bytes)
      {
        break;
      }

      using clock = std::chrono::steady_clock;
      auto start = clock::now();
      double area = paralleling(circles, params.threads, params.tries, seed).first;
      std::chrono::duration< double, std::milli > elapsed = clock::now() - start;
      Result result{elapsed.count(), area};

      if (send(err, writeFd, reinterpret_cast< const char* >(&result), sizeof(result)) != sizeof(result))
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

      try
      {
        childProcess(parent_to_child.releaseRead(), child_to_parent.releaseWrite(), seed);
      }
      catch (...)
      {
        _exit(1);
      }
    }

    process = {pid, parent_to_child.releaseWrite(), child_to_parent.releaseRead(), seed, {}, {}};
  }

  void areaOn(std::ostream&, std::istream& in, circles_t& circles, sets_t& sets, pcs_t& processes)
  {
    std::string worker, name, setName;
    size_t threads, tries;
    if (!(in >> worker >> name >> setName) ||
        (in >> std::ws).peek() == '-' || !(in >> threads) || !threads ||
        (in >> std::ws).peek() == '-' || !(in >> tries) || !tries)
    {
      throw std::invalid_argument("Invalid arguments");
    }

    Process& process = processes.at(worker);
    const auto& shapes = sets.at(setName);
    for (const auto& item : processes)
    {
      const auto& names = item.second.calculations;
      if (std::find(names.begin(), names.end(), name) != names.end())
      {
        throw std::invalid_argument("Duplicate calculation");
      }
    }

    std::vector< Circle > data;
    data.reserve(shapes.size());
    for (const auto& shape : shapes)
    {
      data.push_back(circles.at(shape));
    }

    Parameters params{threads, tries, data.size()};
    size_t bytes = data.size() * sizeof(Circle);
    int err = 0;
    int fd = process.toChild;
    process.calculations.push_back(name);
    if (send(err, fd, reinterpret_cast< const char* >(&params), sizeof(params)) != sizeof(params) ||
        send(err, fd, reinterpret_cast< const char* >(data.data()), bytes) != bytes)
    {
      process.calculations.pop_back();
      throw std::runtime_error("Pipe write failed");
    }
  }

  void getResult(std::ostream& out, std::istream& in, pcs_t& processes, int timeout)
  {
    std::string name;
    in >> name;
    for (auto& item : processes)
    {
      Process& process = item.second;
      const auto& names = process.calculations;
      auto it = std::find(names.begin(), names.end(), name);
      if (it == names.end())
      {
        continue;
      }

      size_t index = it - names.begin();
      while (process.results.size() <= index)
      {
        pollfd fd{process.fromChild, POLLIN, 0};
        int ready = poll(&fd, 1, timeout);
        if (ready == 0)
        {
          out << item.first << " <IN PROGRESS>\n";
          return;
        }
        if (ready < 0 || !(fd.revents & POLLIN))
        {
          throw std::runtime_error("Pipe error");
        }

        int err = 0;
        Result result;
        if (recv(err, fd.fd, reinterpret_cast< char* >(&result), sizeof(result)) != sizeof(result))
        {
          throw std::runtime_error("Pipe read failed");
        }
        process.results.push_back(result);
      }

      const Result& result = process.results[index];
      out << item.first << ' ' << std::fixed << std::setprecision(3)
          << result.milliseconds << ' ' << result.area << '\n';
      return;
    }
    throw std::invalid_argument("Unknown calculation");
  }

  void status(std::ostream& out, std::istream& in, circles_t&, sets_t&, pcs_t& processes)
  {
    getResult(out, in, processes, 0);
  }

  void wait(std::ostream& out, std::istream& in, circles_t&, sets_t&, pcs_t& processes)
  {
    getResult(out, in, processes, -1);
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

  void closeProcesses(const pcs_t& processes)
  {
    for (const auto& item : processes)
    {
      close(item.second.toChild);
      close(item.second.fromChild);
    }

    for (const auto& item : processes)
    {
      waitpid(item.second.pid, nullptr, 0);
    }
  }

  bool hasCommand(const std::map< std::string, cmd_t >& cmds, const std::string& cmd)
  {
    return cmds.find(cmd) != cmds.end();
  }

}

int main()
{
  std::signal(SIGPIPE, SIG_IGN);
  std::map< std::string, khalikov::cmd_t > cmds;
  cmds["circle"] = khalikov::circle;
  cmds["set"] = khalikov::set;
  cmds["show"] = khalikov::show;
  cmds["showset"] = khalikov::showset;
  cmds["frame"] = khalikov::frame;
  cmds["frameset"] = khalikov::frameset;
  cmds["spawn"] = khalikov::spawn;
  cmds["area-on"] = khalikov::areaOn;
  cmds["status"] = khalikov::status;
  cmds["wait"] = khalikov::wait;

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
  khalikov::closeProcesses(processes);
  if (!std::cin.eof())
  {
    std::cerr << "Invalid input\n";
    return 1;
  }
}
