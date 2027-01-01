#include "mainwindow.h"

#include <QApplication>

#include <cstdio>

int main(int argc, char *argv[])
{
  // macOS writes a lot of irrelevant messages to stderr. This hides all errors, on
  // every platform, including Qt's warnings, so remove it when debugging.
  fclose(stderr);
  QApplication a(argc, argv);
#ifdef Q_OS_MACOS
  // This names the directory of the user's bookmarks. It defaults to the name
  // of the bundle, so keep the original name, otherwise they would be lost.
  a.setApplicationName("Deep Mandelbrot Explorer");
  a.setApplicationDisplayName("Mandelview");
#endif
  MainWindow w;
  w.show();
  return a.exec();
}
