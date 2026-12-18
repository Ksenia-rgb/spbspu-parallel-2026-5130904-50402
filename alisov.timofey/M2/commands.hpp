#ifndef COMMANDS_HPP
#define COMMANDS_HPP

#include <functional>
#include <iosfwd>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "geometry.hpp"
#include "worker_process.hpp"

namespace alisov
{
  struct AppState
  {
    std::map< std::string, Circle > circles;
    std::map< std::string, std::vector< Circle > > sets;
    std::map< std::string, std::unique_ptr< WorkerProcess > > processes;
    std::map< std::string, std::string > calc_to_process;
  };

  using CommandHandler = std::function< void(const std::vector< std::string >&, AppState&, std::ostream&) >;

  std::map< std::string, CommandHandler > createCommandTable();

  void handleCircle(const std::vector< std::string >& tokens, AppState& state, std::ostream& out);
  void handleSet(const std::vector< std::string >& tokens, AppState& state, std::ostream& out);
  void handleShow(const std::vector< std::string >& tokens, AppState& state, std::ostream& out);
  void handleShowSet(const std::vector< std::string >& tokens, AppState& state, std::ostream& out);
  void handleFrame(const std::vector< std::string >& tokens, AppState& state, std::ostream& out);
  void handleFrameSet(const std::vector< std::string >& tokens, AppState& state, std::ostream& out);
  void handleSpawn(const std::vector< std::string >& tokens, AppState& state, std::ostream& out);
  void handleAreaOn(const std::vector< std::string >& tokens, AppState& state, std::ostream& out);
  void handleStatus(const std::vector< std::string >& tokens, AppState& state, std::ostream& out);
  void handleWait(const std::vector< std::string >& tokens, AppState& state, std::ostream& out);
}

#endif
