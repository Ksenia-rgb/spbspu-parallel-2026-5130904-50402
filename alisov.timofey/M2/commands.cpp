#include "commands.hpp"

#include <cstddef>
#include <iomanip>
#include <ios>
#include <ostream>
#include <stdexcept>
#include <utility>

#include "command_parser.hpp"

namespace
{
  constexpr std::size_t SINGLE_ARG_TOKENS = 2;
  constexpr std::size_t SPAWN_TOKENS = 3;
  constexpr std::size_t SET_HEADER_TOKENS = 3;
  constexpr std::size_t CIRCLE_TOKENS = 5;
  constexpr std::size_t AREA_ON_TOKENS = 6;
  constexpr std::size_t ARG_FOURTH_INDEX = 4;
  constexpr std::size_t ARG_FIFTH_INDEX = 5;
  constexpr int OUTPUT_PRECISION = 3;

  class StreamFormatGuard
  {
  public:
    StreamFormatGuard(const StreamFormatGuard&) = delete;
    explicit StreamFormatGuard(std::ostream& stream):
      stream_(stream),
      flags_(stream.flags()),
      precision_(stream.precision())
    {}
    ~StreamFormatGuard()
    {
      stream_.flags(flags_);
      stream_.precision(precision_);
    }

    StreamFormatGuard& operator=(const StreamFormatGuard&) = delete;

  private:
    std::ostream& stream_;
    std::ios::fmtflags flags_;
    std::streamsize precision_;
  };

  void printCalcResult(std::ostream& out, const std::string& process_name, const alisov::CalcResult& result)
  {
    const StreamFormatGuard guard(out);
    out << process_name << ' ' << std::fixed << std::setprecision(OUTPUT_PRECISION) << result.elapsed_ms << ' '
        << result.area << '\n';
  }
}

std::map< std::string, alisov::CommandHandler > alisov::createCommandTable()
{
  std::map< std::string, CommandHandler > table;
  table["circle"] = handleCircle;
  table["set"] = handleSet;
  table["show"] = handleShow;
  table["showset"] = handleShowSet;
  table["frame"] = handleFrame;
  table["frameset"] = handleFrameSet;
  table["spawn"] = handleSpawn;
  table["area-on"] = handleAreaOn;
  table["status"] = handleStatus;
  table["wait"] = handleWait;
  return table;
}

void alisov::handleCircle(const std::vector< std::string >& tokens, AppState& state, std::ostream&)
{
  if (tokens.size() != CIRCLE_TOKENS)
  {
    throw std::invalid_argument("Invalid circle argument count");
  }
  const std::string& name = tokens[1];
  if (!isValidIdentifier(name) || (state.circles.count(name) != 0))
  {
    throw std::invalid_argument("Invalid or duplicate circle name");
  }
  int radius = 0;
  int coord_x = 0;
  int coord_y = 0;
  if (!parseInt(tokens[2], radius) || (radius <= 0) || !parseInt(tokens[3], coord_x)
      || !parseInt(tokens[ARG_FOURTH_INDEX], coord_y))
  {
    throw std::invalid_argument("Invalid circle parameters");
  }
  state.circles[name] = {radius, coord_x, coord_y};
}

void alisov::handleSet(const std::vector< std::string >& tokens, AppState& state, std::ostream&)
{
  if (tokens.size() <= SET_HEADER_TOKENS)
  {
    throw std::invalid_argument("Invalid set argument count");
  }
  const std::string& name = tokens[1];
  if (!isValidIdentifier(name) || (state.sets.count(name) != 0))
  {
    throw std::invalid_argument("Invalid or duplicate set name");
  }
  std::size_t set_size = 0;
  if (!parsePositiveSize(tokens[2], set_size) || ((tokens.size() - SET_HEADER_TOKENS) != set_size))
  {
    throw std::invalid_argument("Invalid set size");
  }
  std::vector< Circle > shapes;
  shapes.reserve(set_size);
  for (std::size_t i = 0; i < set_size; ++i)
  {
    const auto it = state.circles.find(tokens[SET_HEADER_TOKENS + i]);
    if (it == state.circles.end())
    {
      throw std::invalid_argument("Unknown shape in set");
    }
    shapes.push_back(it->second);
  }
  state.sets[name] = std::move(shapes);
}

void alisov::handleShow(const std::vector< std::string >& tokens, AppState& state, std::ostream& out)
{
  if (tokens.size() != SINGLE_ARG_TOKENS)
  {
    throw std::invalid_argument("Invalid show argument count");
  }
  const auto it = state.circles.find(tokens[1]);
  if (it == state.circles.end())
  {
    throw std::invalid_argument("Unknown shape");
  }
  printCircle(out, it->second);
}

void alisov::handleShowSet(const std::vector< std::string >& tokens, AppState& state, std::ostream& out)
{
  if (tokens.size() != SINGLE_ARG_TOKENS)
  {
    throw std::invalid_argument("Invalid showset argument count");
  }
  const auto it = state.sets.find(tokens[1]);
  if (it == state.sets.end())
  {
    throw std::invalid_argument("Unknown set");
  }
  const std::vector< Circle >& shapes = it->second;
  for (std::size_t i = 0; i < shapes.size(); ++i)
  {
    printCircle(out, shapes[i]);
  }
}

void alisov::handleFrame(const std::vector< std::string >& tokens, AppState& state, std::ostream& out)
{
  if (tokens.size() != SINGLE_ARG_TOKENS)
  {
    throw std::invalid_argument("Invalid frame argument count");
  }
  const auto it = state.circles.find(tokens[1]);
  if (it == state.circles.end())
  {
    throw std::invalid_argument("Unknown shape");
  }
  printBoundingBox(out, computeFrame(it->second));
}

void alisov::handleFrameSet(const std::vector< std::string >& tokens, AppState& state, std::ostream& out)
{
  if (tokens.size() != SINGLE_ARG_TOKENS)
  {
    throw std::invalid_argument("Invalid frameset argument count");
  }
  const auto it = state.sets.find(tokens[1]);
  if (it == state.sets.end())
  {
    throw std::invalid_argument("Unknown set");
  }
  printBoundingBox(out, computeSetFrame(it->second));
}

void alisov::handleSpawn(const std::vector< std::string >& tokens, AppState& state, std::ostream&)
{
  if (tokens.size() != SPAWN_TOKENS)
  {
    throw std::invalid_argument("Invalid spawn argument count");
  }
  const std::string& process_name = tokens[1];
  if (!isValidIdentifier(process_name) || (state.processes.count(process_name) != 0))
  {
    throw std::invalid_argument("Invalid or duplicate process name");
  }
  unsigned int seed = 0;
  if (!parseNonNegativeUint(tokens[2], seed))
  {
    throw std::invalid_argument("Invalid seed");
  }
  std::vector< int > inherited_fds;
  for (const auto& entry : state.processes)
  {
    entry.second->collectOpenFds(inherited_fds);
  }
  std::unique_ptr< WorkerProcess > worker = std::make_unique< WorkerProcess >(seed, inherited_fds);
  state.processes[process_name] = std::move(worker);
}

void alisov::handleAreaOn(const std::vector< std::string >& tokens, AppState& state, std::ostream&)
{
  if (tokens.size() != AREA_ON_TOKENS)
  {
    throw std::invalid_argument("Invalid area-on argument count");
  }
  const std::string& process_name = tokens[1];
  const std::string& calc_name = tokens[2];
  const std::string& set_name = tokens[3];
  const auto proc_it = state.processes.find(process_name);
  if (proc_it == state.processes.end())
  {
    throw std::invalid_argument("Unknown process");
  }
  if (!isValidIdentifier(calc_name) || (state.calc_to_process.count(calc_name) != 0))
  {
    throw std::invalid_argument("Invalid or duplicate calculation name");
  }
  const auto set_it = state.sets.find(set_name);
  if (set_it == state.sets.end())
  {
    throw std::invalid_argument("Unknown set");
  }
  std::size_t threads = 0;
  std::size_t tries = 0;
  if (!parsePositiveSize(tokens[ARG_FOURTH_INDEX], threads) || !parsePositiveSize(tokens[ARG_FIFTH_INDEX], tries))
  {
    throw std::invalid_argument("Invalid threads or tries");
  }
  proc_it->second->submitTask(calc_name, set_it->second, threads, tries);
  state.calc_to_process[calc_name] = process_name;
}

void alisov::handleStatus(const std::vector< std::string >& tokens, AppState& state, std::ostream& out)
{
  if (tokens.size() != SINGLE_ARG_TOKENS)
  {
    throw std::invalid_argument("Invalid status argument count");
  }
  const std::string& calc_name = tokens[1];
  const auto calc_it = state.calc_to_process.find(calc_name);
  if (calc_it == state.calc_to_process.end())
  {
    throw std::invalid_argument("Unknown calculation");
  }
  const std::string& process_name = calc_it->second;
  const auto proc_it = state.processes.find(process_name);
  if (proc_it == state.processes.end())
  {
    throw std::invalid_argument("Unknown process");
  }
  CalcResult result = {0.0, 0.0};
  if (proc_it->second->tryGetResult(calc_name, result))
  {
    printCalcResult(out, process_name, result);
  }
  else
  {
    out << process_name << " <IN PROGRESS>\n";
  }
}

void alisov::handleWait(const std::vector< std::string >& tokens, AppState& state, std::ostream& out)
{
  if (tokens.size() != SINGLE_ARG_TOKENS)
  {
    throw std::invalid_argument("Invalid wait argument count");
  }
  const std::string& calc_name = tokens[1];
  const auto calc_it = state.calc_to_process.find(calc_name);
  if (calc_it == state.calc_to_process.end())
  {
    throw std::invalid_argument("Unknown calculation");
  }
  const std::string& process_name = calc_it->second;
  const auto proc_it = state.processes.find(process_name);
  if (proc_it == state.processes.end())
  {
    throw std::invalid_argument("Unknown process");
  }
  const CalcResult result = proc_it->second->waitForResult(calc_name);
  printCalcResult(out, process_name, result);
}
