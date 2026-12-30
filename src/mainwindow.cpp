#include "mainwindow.h"
#include "addbookmark.h"
#include "gotodialog.h"
#include "json.hpp"
#include "ui_mainwindow.h"
#include "view_coords.hpp"
#include <QDir>
#include <QFile>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QProgressBar>
#include <QSaveFile>
#include <QStackedWidget>
#include <QStandardPaths>
#include <cmath>
#include <iomanip>
#include <nlohmann/json.hpp>
#include <sstream>
#include <stdexcept>

MainWindow::MainWindow(const std::shared_ptr<SharedBookmarks> &bookmarks0,
                       QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow), bookmarks(bookmarks0),
      fractalsActionGroup(this), zoomSpeedActionGroup(this),
      threadingActionGroup(this) {
  ui->setupUi(this);
  setupStatusBar();
  connect(ui->centralwidget, &ViewerWidget::startCalculating, this,
          &MainWindow::startCalculating);
  connect(ui->centralwidget, &ViewerWidget::completed, this,
          &MainWindow::completed);
  connect(ui->centralwidget, &ViewerWidget::progressChanged, this,
          &MainWindow::progressChanged);
  connect(ui->actionCopy, &QAction::triggered, ui->centralwidget,
          &ViewerWidget::copyCoords);
  connect(ui->actionPaste_coords, &QAction::triggered, ui->centralwidget,
          &ViewerWidget::pasteCoords);
  connect(ui->actionGoTo, &QAction::triggered, this,
          &MainWindow::openGoToDialog);
  connect(ui->actionControl_panel, &QAction::triggered, ui->centralwidget,
          &ViewerWidget::showOptions);

  connect(ui->actionIncrease_iterations, &QAction::triggered, ui->centralwidget,
          &ViewerWidget::increaseIterations);
  connect(ui->actionDecrease_iterations, &QAction::triggered, ui->centralwidget,
          &ViewerWidget::decreaseIterations);

  ui->actionCopy->setShortcut(QKeySequence::Copy);
  ui->actionQuit->setShortcut(QKeySequence::Quit);

  connect(ui->actionRandomize_palette, &QAction::triggered, ui->centralwidget,
          &ViewerWidget::recolourPalette);
  connect(ui->actionHome, &QAction::triggered, ui->centralwidget,
          &ViewerWidget::resetCurrentFractal);

  connect(ui->actionMultithreading, &QAction::triggered, ui->centralwidget,
          &ViewerWidget::enableThreading);
  connect(ui->actionMax_threads, &QAction::triggered, ui->centralwidget,
          &ViewerWidget::maxThreading);
  connect(ui->actionSingle_threaded, &QAction::triggered, ui->centralwidget,
          &ViewerWidget::singleThreaded);

  connect(ui->actionUse_symmetry, &QAction::triggered, ui->centralwidget,
          &ViewerWidget::enableSymmetry);
  connect(ui->actionOrbit_tree, &QAction::triggered, ui->centralwidget,
          &ViewerWidget::enableOrbitTree);
  // The defaults of the renderer are different
  ui->centralwidget->enableSymmetry(ui->actionUse_symmetry->isChecked());
  ui->centralwidget->enableOrbitTree(ui->actionOrbit_tree->isChecked());

  connect(ui->actionOversampling, &QAction::triggered, ui->centralwidget,
          &ViewerWidget::enableOversampling);
  connect(ui->actionAutomatic_gradient, &QAction::triggered, ui->centralwidget,
          &ViewerWidget::enableAutoGradient);
  connect(ui->actionShading, &QAction::triggered, ui->centralwidget,
          &ViewerWidget::enableShading);

  connect(ui->actionAuto_iterations, &QAction::triggered, ui->centralwidget,
          &ViewerWidget::enableAutoDepth);
  connect(ui->actionQuick_save, &QAction::triggered, ui->centralwidget,
          &ViewerWidget::quickSave);
  connect(ui->actionScale_palette, &QAction::triggered, ui->centralwidget,
          &ViewerWidget::scalePalette);
  connect(ui->actionOpen, &QAction::triggered, ui->centralwidget,
          &ViewerWidget::open);
  connect(ui->actionNew_window, &QAction::triggered, this,
          &MainWindow::newWindow);
  connect(ui->actionSave, &QAction::triggered, ui->centralwidget,
          &ViewerWidget::save);
  connect(ui->actionZoom_in, &QAction::triggered, ui->centralwidget,
          &ViewerWidget::smoothZoomIn);
  connect(ui->actionZoom_out, &QAction::triggered, ui->centralwidget,
          &ViewerWidget::zoomOut);
  connect(ui->actionCenter, &QAction::triggered, ui->centralwidget,
          &ViewerWidget::center);
  connect(ui->actionLocate_shallow_clone, &QAction::triggered,
          ui->centralwidget, &ViewerWidget::locateShallowClone);
  connect(ui->centralwidget, &ViewerWidget::showMessage, ui->statusbar,
          &QStatusBar::showMessage);
  connect(ui->actionAutozoom, &QAction::triggered, ui->centralwidget,
          &ViewerWidget::autoZoom);
  connect(ui->actionZoom_continuously, &QAction::triggered, ui->centralwidget,
          &ViewerWidget::zoomAtCursor);

  connect(ui->actionAnimate_to_here, &QAction::triggered, ui->centralwidget,
          &ViewerWidget::animateToHere);
  connect(ui->actionQuality_animation, &QAction::triggered, ui->centralwidget,
          &ViewerWidget::setQualityAnimation);
  connect(ui->actionFast_animation, &QAction::triggered, ui->centralwidget,
          &ViewerWidget::setFastAnimation);
  connect(ui->actionVery_fast_animation, &QAction::triggered, ui->centralwidget,
          &ViewerWidget::setFastestAnimation);
  connect(ui->centralwidget, &ViewerWidget::fractalChanged, this,
          &MainWindow::fractalChanged);
  connect(ui->actionAdd_bookmark, &QAction::triggered, this,
          &MainWindow::addBookmark);
  connect(ui->centralwidget, &ViewerWidget::shadingChanged, this,
          &MainWindow::shadingChanged);
  connect(ui->actionShow_orbits, &QAction::triggered, ui->centralwidget,
          &ViewerWidget::showOrbits);

  connect(ui->menuBookmarks_2, &QMenu::aboutToShow, this,
          &MainWindow::reloadBookmarks);

  zoomSpeedActionGroup.setExclusionPolicy(
      QActionGroup::ExclusionPolicy::Exclusive);
  zoomSpeedActionGroup.addAction(ui->actionQuality_animation);
  zoomSpeedActionGroup.addAction(ui->actionFast_animation);
  zoomSpeedActionGroup.addAction(ui->actionVery_fast_animation);

  threadingActionGroup.setExclusionPolicy(
      QActionGroup::ExclusionPolicy::Exclusive);
  threadingActionGroup.addAction(ui->actionMultithreading);
  threadingActionGroup.addAction(ui->actionMax_threads);
  threadingActionGroup.addAction(ui->actionSingle_threaded);

#ifndef Q_OS_MACOS
  // On macOS this would replace the Dock icon with the raw square image. The
  // bundle icon (icon.icns) is used instead, which macOS masks correctly.
  QIcon icon(":/new/prefix1/icon.ico");
  QApplication::setWindowIcon(icon);
#endif

  initialBookmarksMenuSize = ui->menuBookmarks_2->actions().size();

  if (!bookmarks) {
    bookmarks = std::make_shared<SharedBookmarks>();
    loadBookmarks(QFile(":/new/prefix1/bookmarks.json"), false, true);
    loadBookmarks(QFile(findBookmarksFile()), true, false);
  } else {
    loadBookmarks(QFile(":/new/prefix1/bookmarks.json"), false, false);
    for (auto &bm : bookmarks->userAddedBookmarks)
      addBookmarkToList(bm, false, false);
  }

  fractalsActionGroup.setExclusionPolicy(
      QActionGroup::ExclusionPolicy::Exclusive);

  // Dynamically populate the fractals menu
  bool first = true;
  for (auto &[name, f] : ui->centralwidget->listFractals()) {
    auto *action = new ChangeFractalAction(name.c_str(), f, first);
    first = false;
    connect(action, &ChangeFractalAction::changeFractal, this,
            &MainWindow::changeFractal);
    ui->menuFractal->addAction(action);
    fractalsActionGroup.addAction(action);
  }
}

MainWindow::~MainWindow() { delete ui; }

// Sets the text of a fixed-width label. The label only ever gets wider, to
// avoid clipping unusually long values without the layout moving around.
static void setFixedText(QLabel *label, const QString &text) {
  label->setText(text);
  int width = label->fontMetrics().horizontalAdvance(text);
  if (width > label->minimumWidth())
    label->setFixedWidth(width);
}

static QString formatDepth(double depth) {
  if (depth < 10000)
    return QString::number((int)depth);
  return numbers::to_string(numbers::radius{depth}, 1).c_str();
}

static QString formatEta(std::optional<double> seconds) {
  if (!seconds)
    return "--:--";
  int s = std::ceil(std::min(*seconds, 99 * 60 + 59.0));
  return QString("%1:%2")
      .arg(s / 60, 2, 10, QChar('0'))
      .arg(s % 60, 2, 10, QChar('0'));
}

void MainWindow::setupStatusBar() {
  auto font = ui->statusbar->font();
  font.setPointSizeF(font.pointSizeF() - 1);

  // The status text is left-aligned and takes up all of the spare width.
  // Ignore its size hint so that long text can't force the window to be wider.
  statusLabel = new QLabel;
  statusLabel->setFont(font);
  statusLabel->setContentsMargins(8, 0, 0, 0);
  statusLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
  ui->statusbar->addWidget(statusLabel, 1);

  // The other sections have a fixed width, and stay on the right.
  auto addFixedLabel = [&](const char *widestText) {
    auto *label = new QLabel;
    label->setFont(font);
    ui->statusbar->addPermanentWidget(label);
    label->setFixedWidth(label->fontMetrics().horizontalAdvance(widestText));
    return label;
  };

  depthLabel = addFixedLabel("Depth 0.0e0-0.0e0");
  radiusLabel = addFixedLabel("Radius 0.0e-000");

  progressBar = new QProgressBar;
  progressBar->setRange(0, 1000);
  progressBar->setTextVisible(false);

  etaLabel = new QLabel;
  etaLabel->setFont(font);
  etaLabel->setFixedWidth(etaLabel->fontMetrics().horizontalAdvance("00:00"));

  progressPage = new QWidget;
  auto *layout = new QHBoxLayout(progressPage);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->addWidget(progressBar, 1);
  layout->addWidget(etaLabel);

  completedLabel = new QLabel;
  completedLabel->setFont(font);
  blankPage = new QWidget;

  progressStack = new QStackedWidget;
  progressStack->addWidget(blankPage);
  progressStack->addWidget(progressPage);
  progressStack->addWidget(completedLabel);
  progressStack->setFixedWidth(completedLabel->fontMetrics().horizontalAdvance(
      "Completed in 0000.00 seconds"));
  // Don't let the pages make the status bar taller
  progressStack->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Ignored);
  ui->statusbar->addPermanentWidget(progressStack);

  setStatusText();
}

void MainWindow::changeFractal(ChangeFractalAction *src,
                               const fractals::fractal &fractal) {
  ui->centralwidget->changeFractal(fractal);
}

#ifndef NDEBUG
static const char *const statusPrefix = "DEBUG BUILD ";
#else
static const char *const statusPrefix = "";
#endif

void MainWindow::setStatusText(const QString &extra) {
  // The widget is deleted when the window closes
  if (ui->centralwidget)
    statusLabel->setText(statusPrefix + ui->centralwidget->fractalName() +
                         extra);
}

void MainWindow::updateProgressStack() {
  progressStack->setCurrentWidget(animating              ? blankPage
                                  : calculationCompleted ? completedLabel
                                                         : progressPage);
}

void MainWindow::startCalculating(numbers::radius, int) {
  // The next progressChanged() updates the progress section
  calculationCompleted = false;
  setStatusText();
}

void MainWindow::progressChanged(fractals::calculation_progress progress) {
  setFixedText(depthLabel, "Depth " + formatDepth(progress.min_depth) + "-" +
                               formatDepth(progress.max_depth));
  setFixedText(radiusLabel,
               QString("Radius ") +
                   numbers::to_string(progress.radius, 1).c_str());
  if (progress.points_total > 0)
    progressBar->setValue(static_cast<int>(progressBar->maximum() *
                                           progress.points_completed /
                                           progress.points_total));
  etaLabel->setText(formatEta(estimated_seconds_remaining(progress)));

  animating = progress.animating;
  updateProgressStack();
}

void MainWindow::completed(fractals::calculation_metrics metrics) {
  completedLabel->setText(
      QString("Completed in %1 seconds")
          .arg(metrics.render_time_seconds, 0, 'f', 2));
  calculationCompleted = true;
  updateProgressStack();

  // Extra metrics
  if (ui->actionDeveloper_mode->isChecked()) {
    setStatusText(QString(" (skipped %1%, copied %2%)")
                      .arg(100.0 * metrics.average_skipped_iterations /
                               metrics.average_iterations,
                           0, 'f', 2)
                      .arg(100.0 * metrics.points_copied /
                               std::max<double>(metrics.points_calculated, 1),
                           0, 'f', 0));
  }
}

void MainWindow::openGoToDialog() {
  if (!goToDialog) {
    goToDialog = new GoToDialog(this);
    goToDialog->setAttribute(Qt::WA_DeleteOnClose);

    auto showCoords = [this] {
      fractals::view_parameters params;
      ui->centralwidget->getCoords(params);
      goToDialog->setCoords(params);
    };
    connect(ui->centralwidget, &ViewerWidget::viewChanged, goToDialog,
            &GoToDialog::setCoords);
    connect(goToDialog, &GoToDialog::applied, this, [this, showCoords] {
      fractals::view_parameters params;
      ui->centralwidget->getCoords(params);
      goToDialog->getCoords(params);
      ui->centralwidget->setCoords(params);
      showCoords();
    });
    showCoords();
  }

  goToDialog->show();
  goToDialog->raise();
  goToDialog->activateWindow();
}

ChangeFractalAction::ChangeFractalAction(const char *name,
                                         const fractals::fractal &fractal,
                                         bool checked)
    : QAction{name}, fractal{fractal} {
  setCheckable(true);
  setChecked(checked);

  connect(this, &QAction::toggled, this, &ChangeFractalAction::select);
}

void ChangeFractalAction::select(bool checked) {
  if (checked) {
    changeFractal(this, fractal);
  }
}

void MainWindow::cancelAnimations() {}

void MainWindow::fractalChanged(const char *name) {
  for (auto *action : fractalsActionGroup.actions()) {
    action->setChecked(action->text() == name);
  }
}

Bookmark::Bookmark(const fractals::view_parameters &params) : params(params) {
  connect(this, &QAction::triggered, this, &Bookmark::triggered);
  auto last = params.title.rfind('/');

  setText(params.title.c_str() + (last >= 0 ? last + 1 : 0));
}

void Bookmark::triggered(bool checked) { selected(&params); }

void MainWindow::addBookmarkToMenu(const fractals::view_parameters &params) {
  // Split the name of the parameter
  std::string_view name = params.title;
  QMenu *menu = ui->menuBookmarks_2;

  for (auto p = name.find('/'); p != name.npos; p = name.find('/')) {
    QString first = std::string(name.substr(0, p)).c_str();
    name = name.substr(p + 1);
    QMenu *sub = 0;
    for (auto *action : menu->actions()) {
      if (action->menu() && action->text() == first) {
        sub = action->menu();
        break;
      }
    }
    if (!sub) {
      sub = new QMenu(first, menu);
      menu->addMenu(sub);
    }
    menu = sub;
  }

  auto *bookmark = new Bookmark(params);
  connect(bookmark, &Bookmark::selected, ui->centralwidget,
          &ViewerWidget::openBookmark);
  menu->addAction(bookmark);
}

void MainWindow::addBookmarkToList(const fractals::view_parameters &params,
                                   bool isUser, bool isBuiltin) {
  if (isUser)
    bookmarks->userAddedBookmarks.push_back(params);
  if (isBuiltin)
    bookmarks->builtinBookmarks.push_back(params);
}

void MainWindow::addBookmark() {
  AddBookmark dialog;
  if (dialog.exec()) {
    fractals::view_parameters params;
    ui->centralwidget->getCoords(params);
    params.title = dialog.getName().toStdString();
    addBookmarkToList(params, true, false);
    saveBookmarks();
  }
}

void MainWindow::loadBookmarks(QFile &&file, bool isUser, bool isBuiltin) {
  if (!file.exists())
    return;

  // Load as many as possible
  int errors = 0;
  QString message;
  if (file.open(QIODevice::ReadOnly)) {
    try {
      QByteArray contents = file.readAll();
      auto data = nlohmann::json::parse(contents.begin(), contents.end());
      if (!data.is_array())
        throw std::runtime_error("not a list of bookmarks");

      for (auto &item : data) {
        try {
          addBookmarkToList(read_json(item), isUser, isBuiltin);
        } catch (const std::exception &) {
          ++errors;
        }
      }
      if (errors > 0)
        message = QString("Could not read %1 of your bookmarks").arg(errors);
    } catch (const std::exception &) {
      message = "Could not read your bookmarks: the file is damaged";
    }
  } else {
    message = "Could not read your bookmarks: " + file.errorString();
  }

  if (isUser && !message.isEmpty()) {
    bookmarks->backupNeeded = true;
    ui->statusbar->showMessage(message, 10000);
  }
}

QString MainWindow::getBookmarksPath() {
  return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) +
         "/bookmarks.json";
}

QString MainWindow::findBookmarksFile() {
  auto path = getBookmarksPath();
  // Older versions used the working directory
  return QFile::exists(path) ? path : QString("bookmarks.json");
}

bool MainWindow::backupBookmarks() {
  auto path = getBookmarksPath();
  if (!bookmarks->backupNeeded || !QFile::exists(path))
    return true;

  QString backup;
  int counter = 0;
  do {
    backup = QFileInfo(path).path() +
             QString("/bookmarks-damaged-%1.json").arg(counter++);
  } while (QFile::exists(backup));

  if (!QFile::copy(path, backup))
    return false;
  bookmarks->backupNeeded = false;
  return true;
}

void MainWindow::saveBookmarks() {
  if (!backupBookmarks()) {
    ui->statusbar->showMessage(
        "Could not save bookmarks: the existing file is damaged, and could "
        "not be backed up",
        10000);
    return;
  }

  nlohmann::json js = nlohmann::json::array();
  for (const auto &bookmark : bookmarks->userAddedBookmarks) {
    js.push_back(write_json(bookmark));
  }
  auto contents = js.dump(4);

  auto path = getBookmarksPath();
  QDir().mkpath(QFileInfo(path).path());
  // Keeps the previous file if there is an error
  QSaveFile file(path);
  if (!file.open(QIODevice::WriteOnly) ||
      file.write(contents.data(), contents.size()) < 0 || !file.commit())
    ui->statusbar->showMessage(
        "Could not save bookmarks: " + file.errorString(), 10000);
}

void MainWindow::newWindow() {
  auto w = new MainWindow(bookmarks);
  w->show();
}

void MainWindow::closeEvent(QCloseEvent *) {
  delete goToDialog; // Uses the central widget
  delete ui->centralwidget;
  ui->centralwidget = 0;
}

void MainWindow::shadingChanged(bool checked) {
  ui->actionShading->setChecked(checked);
}

void MainWindow::reloadBookmarks() {
  // Reconstruct the bookmarks menu
  auto menu = ui->menuBookmarks_2;
  auto actions = menu->actions();
  for (auto i = initialBookmarksMenuSize; i < actions.size(); ++i)
    menu->removeAction(actions[i]);

  for (auto &b : bookmarks->builtinBookmarks)
    addBookmarkToMenu(b);
  for (auto &b : bookmarks->userAddedBookmarks)
    addBookmarkToMenu(b);
}
