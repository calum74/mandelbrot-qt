#ifndef GOTODIALOG_H
#define GOTODIALOG_H

#include "view_parameters.hpp"
#include <QDialog>

namespace Ui {
class GoToDialog;
}

// A modeless dialog that shows the current position, and can change it.
class GoToDialog : public QDialog {
  Q_OBJECT

public:
  explicit GoToDialog(QWidget *parent = nullptr);
  ~GoToDialog();

  void getCoords(fractals::view_parameters &params) const;

public slots:
  // Displays the current position. Only updates the fields whose values have
  // changed since the last call, to preserve anything the user is editing.
  void setCoords(const fractals::view_parameters &params);

signals:
  // The user pressed "OK" or "Apply"
  void applied();

private:
  Ui::GoToDialog *ui;

  // The values most recently passed to setCoords()
  QString x, y, size, maxIterations, colour, gradient, rotation;

  void accept() override;
  void apply();
};

#endif // GOTODIALOG_H
