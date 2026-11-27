// Created in 2025 by Michal Strièko.
#pragma once
#include "../Include/Application.h"

#pragma warning(push)
#pragma warning(disable: 4251)
#include "antlr4-runtime.h"
#pragma warning(pop)

#include "../Antlr/Generated/BattleSimLexer.h";
#include "../Antlr/Generated/BattleSimParser.h";

#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QFileInfoList>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>

#include <fstream>
#include <iostream>
#include <set>

int Application::Run()
{
  SetupUI();
  return QApplication::exec();
}

void Application::SetupUI()
{
  _mainWindow = new QWidget();
  _mainWindow->setWindowTitle("BattleSim");
  _mainWindow->setMinimumWidth(420);

  auto* layout = new QVBoxLayout(_mainWindow);
  layout->addWidget(new QLabel("Select a scenario:"));

  _scenarioSelector = new QComboBox(_mainWindow);

  std::set<QString> scenarioPaths;
  const QStringList exampleDirectories = {
    QDir::current().filePath("Examples"),
    QDir(QApplication::applicationDirPath()).filePath("Examples"),
    QDir(QApplication::applicationDirPath()).filePath("../Examples"),
    QDir(QApplication::applicationDirPath()).filePath("../../Examples")
  };

  for (const QString& directoryPath : exampleDirectories)
  {
    const QFileInfoList files = QDir(directoryPath).entryInfoList(
      { "*.txt" }, QDir::Files, QDir::Name);

    for (const QFileInfo& file : files)
    {
      scenarioPaths.insert(file.absoluteFilePath());
    }
  }

  for (const QString& path : scenarioPaths)
  {
    _scenarioSelector->addItem(QFileInfo(path).fileName(), path);
  }

  layout->addWidget(_scenarioSelector);

  _runButton = new QPushButton("Run simulation", _mainWindow);
  layout->addWidget(_runButton);

  QObject::connect(_runButton, &QPushButton::clicked, [this]() { StartSimulation(); });

  _mainWindow->show();
}

void Application::StartSimulation()
{
  if (!_scenarioSelector || _scenarioSelector->currentData().toString().isEmpty())
  {
    QMessageBox::warning(_mainWindow, "No scenario", "No example scenarios were found.");
    return;
  }

  _runButton->setEnabled(false);
  _simulator.reset();

  const QByteArray filePath = _scenarioSelector->currentData().toString().toLocal8Bit();

  // Read the game configuration from file.
  std::ifstream stream;
  stream.open(filePath.constData());
  if (!stream.good())
  {
    QMessageBox::critical(_mainWindow, "Unable to open scenario",
      QString("Could not open %1.").arg(QString::fromLocal8Bit(filePath)));
    _runButton->setEnabled(true);
    return;
  }

  // ANTL parsing.
  antlr4::ANTLRInputStream input(stream);
  BattleSimLexer lexer(&input);
  antlr4::CommonTokenStream tokens(&lexer);
  BattleSimParser parser(&tokens);

  BattleSimParser::BattleSimContext* tree = parser.battleSim();

  if (!tree)
  {
    QMessageBox::critical(_mainWindow, "Invalid scenario",
      "The selected scenario could not be parsed.");
    _runButton->setEnabled(true);
    return;
  }

  // Instantiate game simulator with the parse tree.
  try
  {
    _simulator = std::make_unique<GameSimulator>(tree);

    // Run the game simulation. The visualizer keeps the Qt event loop responsive.
    _simulator->SimulateGame();
  }
  catch (const std::exception& exception)
  {
    QMessageBox::critical(_mainWindow, "Simulation error", exception.what());
  }

  _runButton->setEnabled(true);
}
