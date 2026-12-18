#ifndef COMMAND_PARSER_HPP
#define COMMAND_PARSER_HPP

#include <cstddef>
#include <string>
#include <vector>

namespace alisov
{
  std::vector< std::string > splitTokens(const std::string& line);
  bool isValidIdentifier(const std::string& name);
  bool parseInt(const std::string& token, int& value);
  bool parsePositiveSize(const std::string& token, std::size_t& value);
  bool parseNonNegativeUint(const std::string& token, unsigned int& value);
}

#endif
