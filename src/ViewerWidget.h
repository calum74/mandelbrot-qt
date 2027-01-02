#ifndef VIEWERWIDGET_H
#define VIEWERWIDGET_H

#include <QImage>
#include <QTimer>
#include <QWidget>

#include <atomic>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "animated_renderer.hpp"
#include "BackgroundTask.hpp"
#include "calculation_metrics.hpp"
#include "calculation_progress.hpp"
#include "shallow_clone.hpp"
#include "controlpanel.h"
#include "displayed_orbit.hpp"
#include "fractal.hpp"
#include "registry.hpp"
#include "view_coords.hpp"
#include "view_parameters.hpp"

/*
  Displays a fractal, and navigates it using the mouse. The calculation, animation
  and colours are done by `renderer`, which uses other threads.

  Mouse positions and orbits are in pixels of `image`, which can have a higher
  resolution than the widget, see `imageScale`.
*/
class ViewerWidget : public QWidget, fractals::view_listener {
  Q_OBJECT
  QImage image; // Recoloured each time that the widget is painted
  QTimer renderingTimer; // Reports progress whilst calculating or animating

  // The width of `image` relative to the widget. This is 2 for "High quality",
  // which is slower because there are 4 times as many pixels.
  double imageScale = 1.0;

  fractals::AnimatedRenderer renderer;

  // The latest position of the mouse
  int move_x = 0, move_y = 0;
  // While dragging, the position that the image has been scrolled to
  int press_x = 0, press_y = 0;
  // Where the button was pressed, to tell a click from a drag
  int start_x = 0, start_y = 0;
  // False if pressing the button stopped an animation, so that releasing it
  // doesn't start another one
  bool release_can_start_zooming = false;

  // The widget was resized during an animation, so `image` has the wrong size
  // until the animation finishes
  bool pending_resize = false;

  void calculate();
  void draw();

  // Whether a repaint was requested by values_changed() and hasn't started yet
  std::atomic<bool> pending_redraw = false;

  ControlPanel controlPanel;

  // Goes to a saved view, including its fractal and colours
  void goTo(const fractals::view_parameters &params);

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
  void setCoords(const fractals::view_parameters &params);

  std::vector<std::pair<std::string, const fractals::fractal &>> listFractals();

  // Displays a message with the result
  void saveToFile(const QString &image_filename);

  // Replaces `image` with a blank one, for a widget of this size. This stops any
  // animation or calculation, so call calculate() afterwards.
  void doResize(int w, int h);

  // Shows the current colours in the control panel
  void updateColourControls();
  void resetColours(); // Call this when nothing is being calculated

  // These are called on other threads, see view_listener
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
  void enableThreading(bool checked); // Uses 4 threads
  void singleThreaded(bool checked);
  void maxThreading(bool checked);
  void enableOversampling(bool checked);
  void enableAutoGradient(bool checked);
  void enableShading(bool checked);
  void enableOrbitTree(bool checked);

  void enableAutoDepth(bool checked);
  void quickSave();
  void scalePalette();
  void open();
  void save();
  void zoomOut();
  void autoZoom();

  void smoothZoomIn();
  void center();
  void locateShallowClone();
  void startProgressUpdates();
  // Called regularly by `renderingTimer`, until there is nothing left to report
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
  // These are emitted on other threads, so pass their arguments by value
  void startCalculating(numbers::radius radius, int maxIterations);
  void completed(fractals::calculation_metrics metrics);

  void progressChanged(fractals::calculation_progress progress);
  // The position or colours have changed
  void viewChanged(const fractals::view_parameters &params);
  void fractalChanged(const char *name);
  void shadingChanged(bool);
  // Displays a message for a time in ms, or until the next message if it's 0
  void showMessage(const QString &message, int timeout);
};

#endif // VIEWERWIDGET_H
