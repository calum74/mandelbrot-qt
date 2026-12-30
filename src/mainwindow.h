#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "calculation_metrics.hpp"
#include "calculation_progress.hpp"
#include "mandelbrot_fwd.hpp"
#include "view_parameters.hpp"
#include <QAction>
#include <QActionGroup>
#include <QEvent>
#include <QFile>
#include <QMainWindow>
#include <QPointer>

class Bookmark;
class GoToDialog;
class QLabel;
class QProgressBar;
class QStackedWidget;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

struct SharedBookmarks {
  std::vector<fractals::view_parameters> userAddedBookmarks;
  std::vector<fractals::view_parameters> builtinBookmarks;

  // Some of the user's bookmarks couldn't be read, so keep a copy of the file
  // before saving over it
  bool backupNeeded = false;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
  MainWindow(const std::shared_ptr<SharedBookmarks> &bookmarks = {},
             QWidget *parent = nullptr);
  ~MainWindow();
  void closeEvent(QCloseEvent *) override;

public slots:
  void startCalculating(numbers::radius r, int i);
  void completed(fractals::calculation_metrics metrics);
  void progressChanged(fractals::calculation_progress progress);
  void openGoToDialog();
  void changeFractal(class ChangeFractalAction *src,
                     const fractals::fractal &fractal);
  void fractalChanged(const char *name);
  void cancelAnimations();
  void addBookmark();
  void newWindow();

  void shadingChanged(bool checked);
  void reloadBookmarks();

private:
  Ui::MainWindow *ui;
  QPointer<GoToDialog> goToDialog; // Null unless the dialog is open
  QActionGroup fractalsActionGroup;
  QActionGroup zoomSpeedActionGroup;
  QActionGroup threadingActionGroup;
  qsizetype initialBookmarksMenuSize;  // Used when constructing the bookmarks menu

  void addBookmarkToList(const fractals::view_parameters &params, bool isUser,
                     bool isBuiltin);
  void addBookmarkToMenu(const fractals::view_parameters &params);

  std::shared_ptr<SharedBookmarks> bookmarks;

  void loadBookmarks(QFile &&file, bool isUser, bool isBuiltin);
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

class ChangeFractalAction : public QAction {
  Q_OBJECT
public:
  ChangeFractalAction(const char *name,
                      const fractals::fractal &fractal, bool checked);

signals:
  void changeFractal(ChangeFractalAction *src,
                     const fractals::fractal &);

private slots:
  void select(bool checked);

private:
  const fractals::fractal &fractal;
};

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
