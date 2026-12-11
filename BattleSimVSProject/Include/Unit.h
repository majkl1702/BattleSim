#pragma once
#include "../Common.h"
#include "../Antlr/Generated/BattleSimParser.h"
#include "UnitTask.h"

#include <string>
#include <optional>

class Map;

struct ExecutionFrame
{
  enum class Type
  {
    Sequence,
    While
  };

  Type type;

  BattleSimParser::UnitLogicSequenceContext* sequence = nullptr;
  BattleSimParser::WhileCycleContext* whileCtx = nullptr;

  std::size_t instructionPointer = 0;

  BattleSimParser::LogicCommandContext* GetNextCommand()
  {
    if (type == Type::Sequence)
    {
      if (instructionPointer < sequence->logicCommand().size())
      {
        return sequence->logicCommand()[instructionPointer++];
      }
    }
    else if (type == Type::While)
    {
      if (instructionPointer < whileCtx->unitLogicSequence()->logicCommand().size())
      {
        return whileCtx->unitLogicSequence()->logicCommand()[instructionPointer++];
      }
    }
    return nullptr;
  }

  bool IsFrameFinished() const
  {
    if (type == Type::Sequence)
    {
      return instructionPointer >= sequence->logicCommand().size();
    }
    else if (type == Type::While)
    {
      return instructionPointer >= whileCtx->unitLogicSequence()->logicCommand().size();
    }
    return true;
  }
};

enum Team : uint8_t
{
  Red,
  Blue,
  None
};

class Unit
{
public:
  Unit() = delete;
  ~Unit() = default;
  Unit(const Unit&) = default;
  Unit& operator=(const Unit&) = default;
  Unit(Unit&&) = default;
  Unit& operator=(Unit&&) = default;

  //! Constructor with unit properties.
  explicit Unit(const std::string& name, int health, int attack, Team team, BattleSimParser::UnitLogicSequenceContext* unitLogic, Map& map);

  //! Get unit name.
  [[nodiscard]] const std::string& GetName() const { return _name; }

  //! Get unit health.
  [[nodiscard]] int GetHealth() const { return _health; }

  //! Get unit maximum health.
  [[nodiscard]] int GetMaxHealth() const { return _maxHealth; }

  //! Get unit attack power.
  [[nodiscard]] int GetAttack() const { return _attack; }

  //! Get unit logic parse tree context.
  [[nodiscard]] auto GetUnitLogic() { return _unitLogic; }

  void SetPosition(uint32_t x, uint32_t y) { _x = x; _y = y; }
  [[nodiscard]] uint32_t GetX() const { return _x; }
  [[nodiscard]] uint32_t GetY() const { return _y; }

  void SetOrientation(Orientation orientation) { _orientation = orientation; }
  [[nodiscard]] Orientation GetOrientation() const { return _orientation; }

  bool IsUnitFrontBlocked() const;

  bool IsAlive() const { return _health > 0; }

  //! Returns true if damage was applied and unit is still alive, false if unit is dead.
  bool SetDamage(int damage);

  Team GetTeam() const { return _team;  }

  //! Coroutines
  void ResetTokens(int amount = 6) { _tokens = amount; }

  int GetTokens() const { return _tokens; }

  bool ConsumeToken()
  {
    if (_tokens <= 0) return false;
    _tokens--;
    return true;
  }

  //! Coroutine management.
  std::optional<UnitTask>& GetLogicTask() { return _logicTask; }
  void SetLogicTask(UnitTask&& task)
  {
    _logicTask.emplace(std::move(task));
  }

  std::vector<ExecutionFrame>& GetExecutionStack()
  {
    return _executionStack;
  }

private:

  //! Unit properties.
  std::string _name;
  int _health = 0;
  int _maxHealth = 0;
  int _attack = 0;
  BattleSimParser::UnitLogicSequenceContext* _unitLogic;

  //! Unit coordinates on the map.
  uint32_t _x = 0;
  uint32_t _y = 0;
  Orientation _orientation = Orientation::N;

  Team _team = Team::Red;

  // ! Reference to the game map for unit interactions.
  Map& _map;

  //! Tokens for unit logic execution, can be used to limit the number of actions a unit can perform in a turn.
  int _tokens = 0;

  //! Current task for the unit, represented as a coroutine. This allows us to pause and resume unit actions across turns.
  std::optional<UnitTask> _logicTask;

  //! Execution stack for managing the execution state of unit logic.
  //! Each frame represents a point in the unit's logic sequence or while loop,
  //! allowing for nested execution and proper resumption of tasks.
  std::vector<ExecutionFrame> _executionStack;
};

