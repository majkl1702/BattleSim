// Created in 2025-2026 by Michal Strièko.

#include "Include/Application.h"

#include <QApplication>

#include <iostream>

int main(int argc, char* argv[])
{
  QApplication QApp(argc, argv);

  Application app;

  return app.Run();
}
