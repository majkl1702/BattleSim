#pragma once
#include "../Include/Map.h"

#include <utility>
#include <vector>

enum class AttackVisualizationType
{
  Ranged,
  InFront,
  Around
};

class Visualizer
{
public:
  explicit Visualizer(const std::shared_ptr<Map>& map, const std::list<std::shared_ptr<Unit>>& allUnits)
    : _map(map)
    , _allUnits(allUnits)
  {}

  virtual ~Visualizer() = default;
  virtual void DisplayLoop() = 0;
  virtual void DisplayAttack(
    const Unit& attacker,
    const std::vector<std::pair<int, int>>& cells,
    AttackVisualizationType type) = 0;
  virtual void ParseEvent(const std::string& event) = 0;
  virtual void EndGame(Team team) = 0;
  virtual bool IsClosed() const { return false; }

protected:
  std::shared_ptr<Map> _map;
  const std::list<std::shared_ptr<Unit>>& _allUnits;
};