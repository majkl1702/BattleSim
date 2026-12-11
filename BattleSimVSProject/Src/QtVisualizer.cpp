#include "../Include/QtVisualizer.h"
#include "../Include/Unit.h"

#include <QMainWindow>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QGraphicsRectItem>
#include <QGraphicsEllipseItem>
#include <QGraphicsPolygonItem>
#include <QGraphicsSimpleTextItem>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QWidget>
#include <QMessageBox>
#include <QEventLoop>
#include <QCloseEvent>
#include <QTimer>
#include <QString>
#include <algorithm>
#include <functional>
#include <vector>

#define DELAY_MS 500

namespace
{

int GetOrientationAngle (Orientation orientation)
  {
    switch (orientation)
    {
      case Orientation::N: return 0.0;
      case Orientation::NE: return 45.0;
      case Orientation::E: return 90.0;
      case Orientation::SE: return 135.0;
      case Orientation::S: return 180.0;
      case Orientation::SW: return 225.0;
      case Orientation::W: return 270.0;
      case Orientation::NW: return 315.0;
    }
    return 0.0;
  };

  //! A custom QMainWindow that allows us to execute a callback when the window is closed.
  class SimulationWindow : public QMainWindow
  {
  public:
    //! Constructor that takes a callback function to be called when the window is closed.
    explicit SimulationWindow(std::function<void()> onClose)
      : _onClose(std::move(onClose))
    {
    }

  protected:

    //! Override the closeEvent to call the provided callback when the window is closed.
    void closeEvent(QCloseEvent* event) override
    {
      _onClose();
      event->accept();
    }

  private:
    //! Callback function to be called when the window is closed.
    std::function<void()> _onClose;
  };
}

QtVisualizer::QtVisualizer(
  const std::shared_ptr<Map>& map,
  const std::list<std::shared_ptr<Unit>>& allUnits)
  : Visualizer(map, allUnits)
  , _tileSize(40)
{
  SetupUI();
  DrawMap();
  UpdateStats();

  _mainWindow->show();
}

QtVisualizer::~QtVisualizer()
{
  // Qt will handle the deletion of child widgets, but we need to delete the main window explicitly.
  delete _mainWindow;
}

void QtVisualizer::SetupUI()
{
  _mainWindow = new SimulationWindow([this]() { _closed = true; });
  _mainWindow->setWindowTitle("BattleSim");
  _mainWindow->resize(1200, 800);

  // Main widget.
  QWidget* centralWidget = new QWidget(_mainWindow);
  _mainWindow->setCentralWidget(centralWidget);

  // Layout of the window - horizontal (left map, right panels)
  QHBoxLayout* mainLayout = new QHBoxLayout(centralWidget);

  // --- Left side: Map ---
  _scene = new QGraphicsScene(_mainWindow);
  _view = new QGraphicsView(_scene);
  mainLayout->addWidget(_view, 2); // Stretch factor 2

  // --- Right side: Logs and Statistics ---
  QVBoxLayout* rightLayout = new QVBoxLayout();

  // Statistics view (top)
  _statsView = new QTextEdit();
  _statsView->setReadOnly(true);
  _statsView->setStyleSheet("QTextEdit { color: #202020; font-family: monospace; font-size: 10pt; }");
  rightLayout->addWidget(_statsView, 1);

  // Event log view (bottom)
  _eventLog = new QTextEdit();
  _eventLog->setReadOnly(true);
  _eventLog->setStyleSheet("font-family: monospace;");
  rightLayout->addWidget(_eventLog, 1);

  mainLayout->addLayout(rightLayout, 1);
}

void QtVisualizer::DrawMap()
{
  DrawGrid();
  AddUnits();
}

void QtVisualizer::DrawGrid()
{
  const auto width = _map->GetWidth();
  const auto height = _map->GetHeight();

  // Draw the grid of the map using squares. Each square represents a tile on the map.
  for (int y = 0; y < height; ++y)
  {
    for (int x = 0; x < width; ++x)
    {
      _scene->addRect(
        x * _tileSize,
        y * _tileSize,
        _tileSize,
        _tileSize,
        QPen(Qt::darkGray),
        QBrush(Qt::darkGreen)
      );
    }
  }

  // Draw coordinate labels above the columns and beside the rows.
  constexpr qreal legendMargin = 25.0;
  const QFont legendFont("Arial", 10);
  for (int x = 0; x < width; ++x)
  {
    QGraphicsSimpleTextItem* label = _scene->addSimpleText(QString::number(x), legendFont);
    label->setBrush(Qt::white);
    label->setPos(
      x * _tileSize + (_tileSize - label->boundingRect().width()) / 2.0,
      -legendMargin + (legendMargin - label->boundingRect().height()) / 2.0);
  }

  for (int y = 0; y < height; ++y)
  {
    QGraphicsSimpleTextItem* label = _scene->addSimpleText(QString::number(y), legendFont);
    label->setBrush(Qt::white);
    label->setPos(
      -legendMargin + (legendMargin - label->boundingRect().width()) / 2.0,
      y * _tileSize + (_tileSize - label->boundingRect().height()) / 2.0);
  }

  _scene->setSceneRect(
    -legendMargin,
    -legendMargin,
    width * _tileSize + legendMargin,
    height * _tileSize + legendMargin);

}

void QtVisualizer::AddUnits()
{
  // Draw the units on the map. Each unit is represented as a colored circle (ellipse) based on its team.
  for (const auto& unit : _allUnits)
  {
    QColor teamColor = (unit->GetTeam() == Team::Blue) ? Qt::blue : Qt::red;

    // Create a circle at coordinates (0,0) in its local system, slightly smaller than the tile (padding 10)
    QGraphicsEllipseItem* sprite = _scene->addEllipse(
      0, 0, _tileSize - 10, _tileSize - 10,
      QPen(Qt::black, 2),
      QBrush(teamColor)
    );

    // The background and fill are children of the sprite, so they move with the unit.
    constexpr qreal healthBarWidth = 30.0;
    constexpr qreal healthBarHeight = 4.0;
    QGraphicsRectItem* healthBarBackground = new QGraphicsRectItem(
      0, -healthBarHeight - 2, healthBarWidth, healthBarHeight, sprite);
    healthBarBackground->setPen(QPen(Qt::black));
    healthBarBackground->setBrush(QBrush(Qt::darkGray));

    QGraphicsRectItem* healthBar = new QGraphicsRectItem(
      0, -healthBarHeight - 2, healthBarWidth, healthBarHeight, sprite);
    healthBar->setPen(Qt::NoPen);
    healthBar->setBrush(QBrush(Qt::green));

    QString initial = QString(unit->GetName()[0]).toUpper();
    QGraphicsSimpleTextItem* text = new QGraphicsSimpleTextItem(initial, sprite);

    text->setBrush(Qt::white);
    text->setFont(QFont("Arial", 11, QFont::Bold));

    QRectF textBounds = text->boundingRect();
    qreal textX = (_tileSize - 10 - textBounds.width()) / 2.0;
    qreal textY = (_tileSize - 10 - textBounds.height()) / 2.0;
    text->setPos(textX, textY);

    // Draw an arrow at the top of the unit and rotate it to show its orientation.
    QPolygonF arrowPolygon;
    const qreal unitCenter = (_tileSize - 10) / 2.0;
    arrowPolygon << QPointF(unitCenter, 1)
                 << QPointF(unitCenter - 6, 9)
                 << QPointF(unitCenter + 6, 9);
    QGraphicsPolygonItem* orientationArrow = new QGraphicsPolygonItem(arrowPolygon, sprite);
    orientationArrow->setPen(QPen(Qt::black, 1));
    orientationArrow->setBrush(QBrush(Qt::white));
    orientationArrow->setTransformOriginPoint(unitCenter, unitCenter);

    orientationArrow->setRotation(GetOrientationAngle(unit->GetOrientation()));

    // Move it to the correct position (centered by adding 5px)
    sprite->setPos(unit->GetX() * _tileSize + 5, unit->GetY() * _tileSize + 5);

    // Store the pointer to the sprite using the raw pointer to the unit
    _unitSprites[unit.get()] = sprite;
    _unitHealthBars[unit.get()] = healthBar;
    _unitOrientationArrows[unit.get()] = orientationArrow;
  }
}

void QtVisualizer::DisplayLoop()
{
  // 1. Update the positions of the units
  for (const auto& unit : _allUnits)
  {
    if (auto it = _unitSprites.find(unit.get()); it != _unitSprites.end())
    {
      if (auto healthBarIt = _unitHealthBars.find(unit.get()); healthBarIt != _unitHealthBars.end())
      {
        const qreal healthRatio = std::clamp(
          static_cast<qreal>(unit->GetHealth()) /  unit->GetMaxHealth(),
          0.0,
          1.0);
        const qreal healthBarWidth = 30.0;
        const qreal healthBarHeight = 4.0;

        healthBarIt->second->setRect(
          0,
          -healthBarHeight - 2,
          healthBarWidth * healthRatio,
          healthBarHeight);
        healthBarIt->second->setBrush(QBrush(QColor(
          static_cast<int>(255 * (1.0 - healthRatio)),
          static_cast<int>(255 * healthRatio),
          0)));
      }

      if (auto orientationArrowIt = _unitOrientationArrows.find(unit.get());
          orientationArrowIt != _unitOrientationArrows.end())
      {
        orientationArrowIt->second->setRotation(GetOrientationAngle(unit->GetOrientation()));
      }

      if (unit->IsAlive())
      {
        // If the unit is alive, update its position on the scene
        it->second->setPos(unit->GetX() * _tileSize + 5, unit->GetY() * _tileSize + 5);
      }
      else
      {
        // If the unit is dead, hide its sprite from the scene
        it->second->setVisible(false);
      }
    }
  }

  // 2. Update the statistics view to reflect the current state of all units.
  UpdateStats();

  // 3. Introduce a delay to allow the user to see the changes before the next turn.
  DelaySimulation(DELAY_MS);
}

void QtVisualizer::DisplayAttack(
  const Unit& /*attacker*/,
  const std::vector<std::pair<int, int>>& cells,
  AttackVisualizationType type)
{
  QColor color;
  switch (type)
  {
  case AttackVisualizationType::Ranged:
    color = QColor(255, 220, 0, 170);
    break;
  case AttackVisualizationType::InFront:
    color = QColor(255, 110, 0, 190);
    break;
  case AttackVisualizationType::Around:
    color = QColor(220, 0, 220, 150);
    break;
  }

  std::vector<QGraphicsRectItem*> highlights;
  highlights.reserve(cells.size());
  for (const auto& [x, y] : cells)
  {
    QGraphicsRectItem* highlight = _scene->addRect(
      x * _tileSize,
      y * _tileSize,
      _tileSize,
      _tileSize,
      QPen(color, 2),
      QBrush(color));
    highlight->setZValue(1);
    highlights.push_back(highlight);
  }

  DelaySimulation(250);

  for (QGraphicsRectItem* highlight : highlights)
  {
    _scene->removeItem(highlight);
    delete highlight;
  }
}

void QtVisualizer::ParseEvent(const std::string& event)
{
  _eventLog->append(QString::fromStdString(event));
}

void QtVisualizer::EndGame(Team team)
{
  assert(team == Team::Red || team == Team::Blue);

  if (_closed)
  {
    return;
  }

  // Show a message box indicating which team has won the game.
  QString winner = (team == Team::Red) ? "Red" : "Blue";
  QMessageBox::information(_mainWindow, "Game Over", winner + " team wins!");
}

bool QtVisualizer::IsClosed() const
{
  return _closed;
}

void QtVisualizer::UpdateStats()
{
  const auto buildTeamStats = [this](Team team, const QString& teamName, const QString& teamColor)
  {
    QString teamStats = QString(
      "<h3 style='color:%1; margin-bottom:4px;'>%2 Team</h3>"
      "<table width='100%' cellspacing='0' cellpadding='4' "
      "style='color:#202020; border:1px solid #b0b0b0; border-collapse:collapse;'>"
      "<tr style='background-color:#e8e8e8;'>"
      "<th align='left'>Unit</th>"
      "<th align='center'>HP</th>"
      "<th align='center'>ATK</th>"
      "<th align='center'>Position</th>"
      "<th align='center'>Status</th>"
      "</tr>").arg(teamColor, teamName);

    bool hasUnits = false;
    for (const auto& unit : _allUnits)
    {
      if (unit->GetTeam() != team)
      {
        continue;
      }

      hasUnits = true;
      const bool alive = unit->IsAlive();
      const QString rowColor = alive ? "white" : "#ffe0e0";
      const QString status = alive
        ? "<span style='color:green;'>Alive</span>"
        : "<span style='color:#c00000; font-weight:bold;'>DEAD</span>";

      teamStats += QString(
        "<tr style='background-color:%1;'>"
        "<td style='border-top:1px solid #d0d0d0;'>%2</td>"
        "<td align='center' style='border-top:1px solid #d0d0d0;'>%3 / %4</td>"
        "<td align='center' style='border-top:1px solid #d0d0d0;'>%5</td>"
        "<td align='center' style='border-top:1px solid #d0d0d0;'>(%6, %7)</td>"
        "<td align='center' style='border-top:1px solid #d0d0d0;'>%8</td>"
        "</tr>")
        .arg(rowColor)
        .arg(QString::fromStdString(unit->GetName()).toHtmlEscaped())
        .arg(unit->GetHealth())
        .arg(unit->GetMaxHealth())
        .arg(unit->GetAttack())
        .arg(unit->GetX())
        .arg(unit->GetY())
        .arg(status);
    }

    if (!hasUnits)
    {
      teamStats += "<tr><td colspan='5' align='center'>No units</td></tr>";
    }

    return teamStats + "</table>";
  };

  const QString statsStr =
    "<style>body { color:#202020; } th { color:#404040; } td, th { padding:4px; }</style>" +
    buildTeamStats(Team::Blue, "Blue", "#0000cc") +
    "<br>" +
    buildTeamStats(Team::Red, "Red", "#cc0000");

  _statsView->setHtml(statsStr);
}

void QtVisualizer::DelaySimulation(int milliseconds)
{
  // This function blocks the execution of the application logic,
  // but the GUI will remain fully responsive.
  QEventLoop loop;
  QTimer::singleShot(milliseconds, &loop, &QEventLoop::quit);
  loop.exec();
}