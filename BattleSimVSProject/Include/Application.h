// Created in 2025 by Michal Strièko.
#pragma once

#include "../Include/GameSimulator.h"

#include <memory>

class QComboBox;
class QPushButton;
class QWidget;

class Application
{
public:
  int Run();

private:
  void SetupUI();
  void StartSimulation();

  QWidget* _mainWindow = nullptr;
  QComboBox* _scenarioSelector = nullptr;
  QPushButton* _runButton = nullptr;
  std::unique_ptr<GameSimulator> _simulator;
};
