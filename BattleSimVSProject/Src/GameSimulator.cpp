#include "../Include/GameSimulator.h"

#include "../Include/CmdVisualizer.h"
#include "../Include/QtVisualizer.h"

#include <chrono>
#include <thread>

GameSimulator::GameSimulator(BattleSimParser::BattleSimContext* context)
{
  if (PrepareGame(context) < 0)
  {
    throw std::runtime_error("Failed to prepare game for simulation.");
  }
}

int GameSimulator::PrepareGame(BattleSimParser::BattleSimContext* context)
{
  // Prepare map from config.
  _map = _visitor.CreateGameMap(context);

  if (!_map->IsValid())
  {
    return -1;
  }

  // Create units from config.
  auto unitsPair = _visitor.CreateUnits(context);
  _blueUnits = std::move(unitsPair.first);
  _redUnits = std::move(unitsPair.second);

  if (_blueUnits.empty() || _redUnits.empty())
  {
    throw std::runtime_error("Both teams must have at least one unit defined.");
    return -1;
  }

  // Prepare all units list for simulation queue by alternating units from both teams.
  for (auto i = 0 ; i < _blueUnits.size() || i < _redUnits.size(); ++i)
  {
    if (i < _blueUnits.size())
    {
      _allUnitsOrdered.push_back(_blueUnits[i]);
    }

    if (i < _redUnits.size())
    {
      _allUnitsOrdered.push_back(_redUnits[i]);
    }
  }

  // Prepare visualizer.
  //_visualizer = std::make_shared<CmdVisualizer>(_map, _allUnitsOrdered);
  _visualizer = std::make_shared<QtVisualizer>(_map, _allUnitsOrdered);
  _visitor.SetVisualizer(_visualizer);

  return 0;
}

int GameSimulator::SimulateGame()
{
  auto winningTeam = Team::None;

  // Run game simulation until one team is defeated.
  while (winningTeam == Team::None)
  {
    if (SimulateTurn() < 0)
    {
      // Turn failed.
      return -1;
    }

    winningTeam = IsGameDone();
  }

  // Show end game state.
  _visualizer->EndGame(winningTeam);
  return 0;
}

int GameSimulator::SimulateTurn()
{
  // Simulate a turn for all units.
  for (auto unitIter = _allUnitsOrdered.begin(); unitIter != _allUnitsOrdered.end(); ++unitIter)
  {
    if (!(*unitIter)->IsAlive())
    {
      continue;
    }

    (*unitIter)->ResetTokens(3);

    // Simulate unit turn.
    _visitor.SimulateUnitTurn(*unitIter);

    // Show map state after unit's turn.
    _visualizer->DisplayLoop();

    // Check if the visualizer window has been closed by the user.
    if (_visualizer->IsClosed())
    {
      return -1;
    }

    if (IsGameDone() != Team::None)
    {
      // Game is done, exit the turn simulation early.
      return 0;
    }
  }

  return 0;
}

Team GameSimulator::IsGameDone() const
{
  // Check if either team has no alive units left.
  bool blueTeamAlive = std::any_of(_blueUnits.begin(), _blueUnits.end(), [](const std::shared_ptr<Unit>& unit) { return unit->IsAlive(); });
  bool redTeamAlive = std::any_of(_redUnits.begin(), _redUnits.end(), [](const std::shared_ptr<Unit>& unit) { return unit->IsAlive(); });

  if (blueTeamAlive && redTeamAlive)
  {
    return Team::None;
  }

  return blueTeamAlive ? Team::Blue : Team::Red;
}
