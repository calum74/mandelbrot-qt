#ifndef CONTROLPANEL_H
#define CONTROLPANEL_H

#include <QDialog>
#include "shader_parameters.hpp"

namespace Ui {
class ControlPanel;
}

// A dialog for changing the colours and lighting, which take effect immediately
class ControlPanel : public QDialog
{
    Q_OBJECT

public:
    explicit ControlPanel(QWidget *parent = nullptr);
    ~ControlPanel();

private:
    // Only enables the lighting controls if there is shading
    void updateSliders();
    Ui::ControlPanel *ui;
    fractals::shader_parameters params; // The values of the controls

signals:
    // The user pressed "Reset gradient"
    void rescalePalette();
    // The user has changed something
    void updateParameters(const fractals::shader_parameters*params);

public slots:
    // Displays new values. This can also emit updateParameters(), because changing
    // a control has the same effect as the user doing it.
    void valuesChanged(const fractals::shader_parameters*params);
};

#endif // CONTROLPANEL_H
