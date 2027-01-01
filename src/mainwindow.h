#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "calculation_metrics.hpp"
#include "calculation_progress.hpp"
#include "fractal.hpp"
#include "view_parameters.hpp"
#include <QAction>
#include <QActionGroup>
#include <QFile>
#include <QMainWindow>
#include <QPointer>

#include <memory>
#include <vector>

class GoToDialog;
class QLabel;
class QProgressBar;
class QStackedWidget;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

// The bookmarks, which are shared by all windows
struct SharedBookmarks {
  std::vector<fractals::view_parameters> userAddedBookmarks;
  std::vector<fractals::view_parameters> builtinBookmarks;

  // Some of the user's bookmarks couldn't be read, so keep a copy of the file
  // before saving over it
  bool backupNeeded = false;
};

/*
  A window with the menus, bookmarks and status bar. Its central widget is a
  ViewerWidget, which displays the fractal and does most of the menu commands.
*/
class MainWindow : public QMainWindow {
  Q_OBJECT

public:
  // `bookmarks` are from an existing window, or null to load them from files
  MainWindow(const std::shared_ptr<SharedBookmarks> &bookmarks = {},
             QWidget *parent = nullptr);
  ~MainWindow();
  void closeEvent(QCloseEvent *) override;

public slots:
  void startCalculating(numbers::radius r, int i);
  void completed(fractals::calculation_metrics metrics);
  void progressChanged(fractals::calculation_progress progress);
  void openGoToDialog();
  // The user chose a fractal from the menu
  void changeFractal(const fractals::fractal &fractal);
  // The viewer has changed the fractal, so update the menu
  void fractalChanged(const char *name);
  void addBookmark();
  void newWindow();

  void shadingChanged(bool checked);
  // Recreates the bookmarks menu, because other windows can add bookmarks
  void reloadBookmarks();

private:
  Ui::MainWindow *ui;
  QPointer<GoToDialog> goToDialog; // Null unless the dialog is open
  QActionGroup fractalsActionGroup;
  QActionGroup zoomSpeedActionGroup;
  QActionGroup threadingActionGroup;
  // The number of items in the bookmarks menu that aren't bookmarks
  qsizetype initialBookmarksMenuSize;

  // Creates submenus for the parts of the title that are separated by '/'
  void addBookmarkToMenu(const fractals::view_parameters &params);

  std::shared_ptr<SharedBookmarks> bookmarks;

  // Adds the bookmarks in a file to the user's bookmarks, or to the builtin ones.
  // Does nothing if the file doesn't exist.
  void loadBookmarks(QFile &&file, bool isUser);
  void saveBookmarks();
  // Copies the bookmarks file if needed. Returns false if there was an error.
  bool backupBookmarks();

  // Where the user's bookmarks are saved
  static QString getBookmarksPath();
  // Where to load the user's bookmarks from
  static QString findBookmarksFile();

  // Status bar sections, owned by the status bar
  QLabel *statusLabel;
  QLabel *depthLabel;
  QLabel *radiusLabel;
  // Shows one of: nothing, the progress bar and ETA, or the completed text
  QStackedWidget *progressStack;
  QWidget *blankPage;
  QWidget *progressPage;
  QProgressBar *progressBar;
  QLabel *etaLabel;
  QLabel *completedLabel;

  bool animating = false;
  bool calculationCompleted = false;

  void setupStatusBar();
  void setStatusText(const QString &extra = {});
  void updateProgressStack();
};

// A menu item that selects a fractal
class ChangeFractalAction : public QAction {
  Q_OBJECT
public:
  ChangeFractalAction(const char *name, const fractals::fractal &fractal,
                      bool checked);

signals:
  void changeFractal(const fractals::fractal &);

private slots:
  void select(bool checked);

private:
  const fractals::fractal &fractal;
};

// A menu item that goes to a bookmark
class Bookmark : public QAction {
  Q_OBJECT
public:
  Bookmark(const fractals::view_parameters &);

private slots:
  void triggered(bool);

signals:
  void selected(const fractals::view_parameters *);

private:
  fractals::view_parameters params;
};

#endif // MAINWINDOW_H
