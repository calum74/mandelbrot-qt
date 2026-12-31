#include "mainwindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
  fclose(stderr); // Get rid of unacceptable Apple stderr noise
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
