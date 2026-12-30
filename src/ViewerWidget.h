#ifndef VIEWERWIDGET_H
#define VIEWERWIDGET_H

#include <QImage>
#include <QTimer>
#include <QWidget>

#include "animated_renderer.hpp"
#include "BackgroundTask.hpp"
#include "calculation_metrics.hpp"
#include "calculation_progress.hpp"
#include "shader.hpp"
#include "shallow_clone.hpp"
#include "controlpanel.h"
#include "displayed_orbit.hpp"
#include "fractal.hpp"
#include "registry.hpp"
#include "view_coords.hpp"
#include "view_parameters.hpp"

class ViewerWidget : public QWidget, fractals::view_listener {
  Q_OBJECT
  QImage image;
  QTimer renderingTimer; // Reports progress whilst calculating or animating

  // We can increase the resolution, perhaps to native screen resolution, but
  // it's slower.
  double imageScale = 1.0; // Oversample

  fractals::AnimatedRenderer renderer;

  // Track the previous position of the mouse cursor
  int press_x, press_y, move_x = 0, move_y = 0, start_x, start_y;
  bool release_can_start_zooming;
  bool pending_resize;

  void calculate();
  void draw();

  std::atomic<int> pending_redraw;

  ControlPanel controlPanel;
  void doUpdate();

  bool show_orbits = false;
  fractals::displayed_orbit current_orbit;

  // Calculates `current_orbit` in the background
  void updateOrbit();

  // The view most recently reported by viewChanged()
  std::optional<fractals::view_coords> reported_coords;
  fractals::shader_parameters reported_shader;

  // Calls viewChanged() if needed. Returns false if the view is busy, in which
  // case try again later.
  bool reportView();

  // Makes sure that updateFrame() will be called
  void scheduleUpdate();

  // The view being searched for a center, if any
  std::optional<fractals::view_coords> center_search;

  // Goes to the result of locateShallowClone(), if the view hasn't changed
  void shallowCloneLocated(const fractals::view_coords &coords, int power,
                           const std::optional<fractals::shallow_clone> &clone);

  // These are separate so that a slow search doesn't hold up the orbits
  BackgroundTask orbit_task, center_task, clone_task;

public:
  explicit ViewerWidget(QWidget *parent = nullptr);

  void paintEvent(QPaintEvent *event) override;
  void resizeEvent(QResizeEvent *event) override;

  void wheelEvent(QWheelEvent *event) override;
  void mouseMoveEvent(QMouseEvent *event) override;
  void mousePressEvent(QMouseEvent *event) override;
  void mouseReleaseEvent(QMouseEvent *event) override;

  void increaseIterations();
  void decreaseIterations();

  void getCoords(fractals::view_parameters &params) const;
  QString fractalName() const;
  bool setCoords(const fractals::view_parameters &params);

  std::vector<std::pair<std::string, const fractals::fractal &>> listFractals();

  // Displays a message with the result
  void saveToFile(const QString &image_filename);

  void doResize(int w, int h);
  void updateColourControls();

  void calculation_started(numbers::radius radius, int max_iterations) override;
  void values_changed() override;
  void calculation_finished(const fractals::calculation_metrics &) override;
  void animation_finished(const fractals::calculation_metrics &) override;

public slots:
  void copyCoords();
  void pasteCoords();
  void recolourPalette();
  void resetCurrentFractal();
  void changeFractal(const fractals::fractal &fractal);
  void enableThreading(bool checked);
  void singleThreaded(bool checked);
  void maxThreading(bool checked);
  void enableOversampling(bool checked);
  void enableAutoGradient(bool checked);
  void enableShading(bool checked);
  void enableSymmetry(bool checked);
  void enableOrbitTree(bool checked);

  void enableAutoDepth(bool checked);
  void quickSave();
  void scalePalette();
  void open();
  void save();
  void zoomIn();
  void zoomOut();
  void autoZoom();
  void renderingFinishedSlot();

  void smoothZoomIn();
  void center();
  void locateShallowClone();
  void startProgressUpdates();
  void updateFrame();

  void animateToHere();
  void zoomAtCursor();
  void stopAnimations();

  void setQualityAnimation();
  void setFastAnimation();
  void setFastestAnimation();

  void openBookmark(const fractals::view_parameters *params);
  void showOptions();

  void shadingParametersChanged(const fractals::shader_parameters *params);

  void showOrbits(bool checked);

signals:
  void startCalculating(numbers::radius radius, int maxIterations);
  // Pass by value because this is queued from another thread
  void completed(fractals::calculation_metrics metrics);
  void progressChanged(fractals::calculation_progress progress);
  // The position or colours have changed
  void viewChanged(const fractals::view_parameters &params);
  void renderingFinishedSignal();
  void fractalChanged(const char *name);
  void shadingChanged(bool);
  // Displays a message for a time in ms, or until the next message if it's 0
  void showMessage(const QString &message, int timeout);
};

#endif // VIEWERWIDGET_H
