#include "gotodialog.h"
#include "ui_gotodialog.h"
#include <QPushButton>
#include <iomanip>
#include <sstream>

GoToDialog::GoToDialog(QWidget *parent)
    : QDialog(parent), ui(new Ui::GoToDialog) {
  ui->setupUi(this);
  connect(ui->okButton, &QPushButton::clicked, this, &GoToDialog::accept);
  connect(ui->cancelButton, &QPushButton::clicked, this, &GoToDialog::reject);
  connect(ui->applyButton, &QPushButton::clicked, this, &GoToDialog::apply);
}

GoToDialog::~GoToDialog() { delete ui; }

void GoToDialog::accept() {
  apply();
  QDialog::accept();
}

void GoToDialog::apply() {
  // Forget the old values, so that the next update shows what was really
  // applied, even if that is the same as before.
  x = y = size = maxIterations = colour = gradient = rotation = QString();
  applied();
}

template <typename T> QString to_qstring(const T &t) {
  std::stringstream ss;
  ss << t;
  return {ss.str().c_str()};
}

template <typename T> void read(const QString &src, T &result) {
  std::stringstream ss(src.toStdString());
  ss >> result;
}

void GoToDialog::getCoords(fractals::view_parameters &params) const {
  read(ui->xCoord->toPlainText(), params.x);
  read(ui->yCoord->toPlainText(), params.y);
  read(ui->sizeCoord->toPlainText(), params.r);
  read(ui->maxIterations->toPlainText(), params.max_iterations);
  read(ui->colour->toPlainText(), params.shader.colour_scheme);
  read(ui->gradient->toPlainText(), params.shader.colour_gradient);
  // The text is rounded, so only read this if it was edited
  if (ui->rotation->toPlainText() != to_qstring(params.rotation))
    read(ui->rotation->toPlainText(), params.rotation);
}

template <typename TextEdit>
void update_field(TextEdit *field, QString &current, const QString &value) {
  if (current != value) {
    current = value;
    if (field->toPlainText() != value)
      field->setPlainText(value);
  }
}

void GoToDialog::setCoords(const fractals::view_parameters &params) {
  update_field(ui->xCoord, x, params.x.c_str());
  update_field(ui->yCoord, y, params.y.c_str());
  update_field(ui->sizeCoord, size, params.r.c_str());

  update_field(ui->maxIterations, maxIterations,
               to_qstring(params.max_iterations));
  update_field(ui->colour, colour, to_qstring(params.shader.colour_scheme));
  update_field(ui->gradient, gradient,
               to_qstring(params.shader.colour_gradient));
  update_field(ui->rotation, rotation, to_qstring(params.rotation));
}
