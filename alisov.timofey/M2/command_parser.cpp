#include "command_parser.hpp"

#include <cctype>
#include <exception>
#include <limits>

namespace
{
  bool isAsciiDigit(const char ch)
  {
    return (ch >= '0') && (ch <= '9');
  }

  bool isAsciiLetter(const char ch)
  {
    return ((ch >= 'a') && (ch <= 'z')) || ((ch >= 'A') && (ch <= 'Z'));
  }

  bool hasOnlyDigits(const std::string& token, const std::size_t start_pos)
  {
    if (start_pos >= token.size())
    {
      return false;
    }
    for (std::size_t i = start_pos; i < token.size(); ++i)
    {
      if (!isAsciiDigit(token[i]))
      {
        return false;
      }
    }
    return true;
  }
}

std::vector< std::string > alisov::splitTokens(const std::string& line)
{
  std::vector< std::string > tokens;
  std::size_t pos = 0;
  const std::size_t len = line.size();
  while (pos < len)
  {
    while ((pos < len) && (std::isspace(static_cast< unsigned char >(line[pos])) != 0))
    {
      ++pos;
    }
    if (pos >= len)
    {
      break;
    }
    const std::size_t start = pos;
    while ((pos < len) && (std::isspace(static_cast< unsigned char >(line[pos])) == 0))
    {
      ++pos;
    }
    tokens.push_back(line.substr(start, pos - start));
  }
  return tokens;
}

bool alisov::isValidIdentifier(const std::string& name)
{
  if (name.empty())
  {
    return false;
  }
  return isAsciiLetter(name[0]);
}

bool alisov::parseInt(const std::string& token, int& value)
{
  if (token.empty())
  {
    return false;
  }
  const std::size_t start = ((token[0] == '-') || (token[0] == '+')) ? 1 : 0;
  if (!hasOnlyDigits(token, start))
  {
    return false;
  }
  try
  {
    std::size_t end_pos = 0;
    const long long parsed = std::stoll(token, &end_pos);
    const long long min_val = static_cast< long long >(std::numeric_limits< int >::min());
    const long long max_val = static_cast< long long >(std::numeric_limits< int >::max());
    if ((end_pos != token.size()) || (parsed < min_val) || (parsed > max_val))
    {
      return false;
    }
    value = static_cast< int >(parsed);
    return true;
  }
  catch (const std::exception&)
  {
    return false;
  }
}

bool alisov::parsePositiveSize(const std::string& token, std::size_t& value)
{
  if (!hasOnlyDigits(token, 0))
  {
    return false;
  }
  try
  {
    std::size_t end_pos = 0;
    const unsigned long long parsed = std::stoull(token, &end_pos);
    const unsigned long long max_val = static_cast< unsigned long long >(std::numeric_limits< std::size_t >::max());
    if ((end_pos != token.size()) || (parsed == 0) || (parsed > max_val))
    {
      return false;
    }
    value = static_cast< std::size_t >(parsed);
    return true;
  }
  catch (const std::exception&)
  {
    return false;
  }
}

bool alisov::parseNonNegativeUint(const std::string& token, unsigned int& value)
{
  if (!hasOnlyDigits(token, 0))
  {
    return false;
  }
  try
  {
    std::size_t end_pos = 0;
    const unsigned long long parsed = std::stoull(token, &end_pos);
    const unsigned long long max_val = static_cast< unsigned long long >(std::numeric_limits< unsigned int >::max());
    if ((end_pos != token.size()) || (parsed > max_val))
    {
      return false;
    }
    value = static_cast< unsigned int >(parsed);
    return true;
  }
  catch (const std::exception&)
  {
    return false;
  }
}
