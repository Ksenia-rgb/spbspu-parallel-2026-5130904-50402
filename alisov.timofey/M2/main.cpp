#include <csignal>
#include <exception>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

#include "command_parser.hpp"
#include "commands.hpp"

namespace
{
  void ignoreSigpipe(int)
  {}
}

int main()
{
  std::signal(SIGPIPE, ignoreSigpipe);
  const std::map< std::string, alisov::CommandHandler > commands = alisov::createCommandTable();
  alisov::AppState state;
  std::string line;

  while (std::getline(std::cin, line))
  {
    const std::vector< std::string > tokens = alisov::splitTokens(line);
    if (tokens.empty())
    {
      continue;
    }
    const auto cmd_it = commands.find(tokens[0]);
    if (cmd_it == commands.end())
    {
      std::cout << "<UNKNOWN COMMAND>\n";
      std::cout.flush();
      continue;
    }
    try
    {
      cmd_it->second(tokens, state, std::cout);
    }
    catch (const std::invalid_argument&)
    {
      std::cout << "<INVALID COMMAND>\n";
    }
    catch (const std::exception& err)
    {
      std::cerr << err.what() << '\n';
    }
    std::cout.flush();
  }
}
