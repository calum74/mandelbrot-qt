#include "ViewerWidget.h"

#include <QApplication>
#include <QClipboard>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QImageWriter>
#include <QMetaMethod>
#include <QMimeData>
#include <QPainter>
#include <QResizeEvent>
#include <QStandardPaths>
#include <QWheelEvent>

#include "json.hpp"
#include "nlohmann/json.hpp"
#include "rotational_center.hpp"

#include <algorithm>
#include <cassert>
#include <chrono>
#include <cmath>
#include <numbers>
#include <sstream>
#include <stdexcept>
#include <thread>

using namespace std::literals::chrono_literals;

ViewerWidget::ViewerWidget(QWidget *parent)
    : QWidget{parent}, renderer(*this), controlPanel(this),
      orbit_task(this), center_task(this), clone_task(this) {
  setFastAnimation();

  renderingTimer.setInterval(33ms);
  connect(&renderingTimer, &QTimer::timeout, this, &ViewerWidget::updateFrame);
  // Emitted on a separate thread, but timers must be started on this thread
  connect(this, &ViewerWidget::startCalculating, this,
          &ViewerWidget::startProgressUpdates);
  // The number of iterations can change at the end of a calculation
  connect(this, &ViewerWidget::completed, this, &ViewerWidget::scheduleUpdate);

  connect(&controlPanel, &ControlPanel::updateParameters, this,
          &ViewerWidget::shadingParametersChanged);
  connect(&controlPanel, &ControlPanel::rescalePalette, this,
          &ViewerWidget::scalePalette);
}

void ViewerWidget::paintEvent(QPaintEvent *) { draw(); }

void ViewerWidget::calculate() {
  assert(image.width() > 0);
  renderer.calculate_async();
}

void ViewerWidget::draw() {
  // Before reading the image, so that later changes request another repaint
  pending_redraw = false;
  QPainter painter(this);

  std::uint32_t *image_data = (std::uint32_t *)image.bits();

  std::vector<fractals::RGB> row(image.width());
  for (int j = 0; j < image.height(); ++j) {
    renderer.get_colours(j, true, row.data());
    for (int i = 0; i < image.width(); ++i)
      image_data[j * image.width() + i] = 0xff000000 | row[i];
  }

  painter.drawImage(this->rect(), image);

  if (!current_orbit.empty()) {
    // Convert from the pixels of the image to the widget
    auto position = [this](const fractals::orbital_point &p) {
      return QPointF(p.x / imageScale, p.y / imageScale);
    };

    painter.setPen(QColorConstants::White);
    auto previous = position(current_orbit.front());
    for (auto &point : current_orbit) {
      auto next = position(point);
      painter.drawLine(previous, next);
      previous = next;
    }

    QPen pen(QColorConstants::Red);
    pen.setWidth(4);
    pen.setCapStyle(Qt::RoundCap);
    painter.setPen(pen);
    for (auto &point : current_orbit)
      painter.drawPoint(position(point));

    // The first point is at the cursor. Label the next one with the number of
    // iterations until the orbit came back into the view.
    if (current_orbit.size() > 1) {
      auto &point = current_orbit[1];
      painter.drawText(position(point), QString::number(point.iteration));
    }
  }
}

void ViewerWidget::doResize(int w, int h) {
  w *= imageScale;
  h *= imageScale;

  renderer.resize(w, h, 1.0, int(imageScale));

  image = QImage(w, h, QImage::Format_RGB32);
  pending_resize = false;
}

void ViewerWidget::resizeEvent(QResizeEvent *event) {
  // Resizing would stop the animation, so updateFrame() does this afterwards.
  // Until then, the image is stretched. Don't use is_animating() because it's
  // false between the steps of an animation.
  if (renderer.get_progress().animating) {
    pending_resize = true;
    return;
  }
  doResize(event->size().width(), event->size().height());
  calculate();
}

void ViewerWidget::wheelEvent(QWheelEvent *event) {
  // A power, so that one large scroll zooms as far as several small ones. 0.992
  // was chosen by experiment, and a smaller number zooms faster.
  double r = std::clamp(std::pow(0.992, event->angleDelta().y()), 0.5, 2.0);
  if (r != 1.0) {
    renderer.zoom(r, imageScale * event->position().x(),
                  imageScale * event->position().y(), false);
  }
}

void ViewerWidget::mouseMoveEvent(QMouseEvent *event) {
  int x = event->pos().x() * imageScale;
  int y = event->pos().y() * imageScale;
  if (event->buttons() & Qt::LeftButton) {
    renderer.scroll(press_x - x, press_y - y);
    press_x = x;
    press_y = y;
  }
  move_x = x;
  move_y = y;

  renderer.set_cursor(move_x, move_y);

  if (show_orbits)
    updateOrbit();
}

void ViewerWidget::autoZoom() { renderer.auto_navigate(); }

void ViewerWidget::mousePressEvent(QMouseEvent *event) {
  if (event->button() == Qt::LeftButton) {
    int x = event->pos().x() * imageScale;
    int y = event->pos().y() * imageScale;
    start_x = press_x = x;
    start_y = press_y = y;

    release_can_start_zooming = !renderer.is_animating();

    if (renderer.is_animating())
      stopAnimations();
  }
}

void ViewerWidget::mouseReleaseEvent(QMouseEvent *event) {
  if (event->button() == Qt::LeftButton) {
    if (release_can_start_zooming && start_x == move_x && start_y == move_y) {
      zoomAtCursor();
    }
  }
}

void ViewerWidget::values_changed() {
  // Widgets can only be updated on the GUI thread. This is called very often, so
  // don't queue another update if there is one already.
  if (!pending_redraw.exchange(true))
    QMetaObject::invokeMethod(
        this, [this] { update(); }, Qt::QueuedConnection);
}

void ViewerWidget::calculation_started(numbers::radius radius, int iterations) {
  startCalculating(radius, iterations);
}

void ViewerWidget::calculation_finished(
    const fractals::calculation_metrics &metrics) {
  if (metrics.fully_evaluated)
    completed(metrics);
}

void ViewerWidget::increaseIterations() {
  renderer.cancel_animations();
  renderer.increase_iterations();
  calculate();
}

void ViewerWidget::decreaseIterations() {
  renderer.cancel_animations();
  renderer.decrease_iterations();
  calculate();
}

void ViewerWidget::pasteCoords() {
  // The format used by copyCoords()
  fractals::view_parameters params;
  try {
    auto text = QApplication::clipboard()->text().toStdString();
    params = read_json(nlohmann::json::parse(text));
  } catch (const std::exception &) {
    showMessage("The clipboard doesn't contain valid coordinates", 10000);
    return;
  }
  goTo(params);
}

void ViewerWidget::goTo(const fractals::view_parameters &params) {
  // Otherwise the animation would carry on from the new position
  if (renderer.get_progress().animating)
    renderer.cancel_animations();

  renderer.load(params);
  fractalChanged(renderer.fractal_name().c_str()); // Updates the menu
  updateColourControls();
}

void ViewerWidget::copyCoords() {
  fractals::view_parameters params;
  getCoords(params);
  auto js = write_json(params);
  std::string str = js.dump(4);

  QClipboard *clipboard = QApplication::clipboard();

  QMimeData *data = new QMimeData;
  data->setImageData(image);
  data->setText(str.c_str());
  clipboard->setMimeData(data);
}

void ViewerWidget::getCoords(fractals::view_parameters &params) const {
  // An animation could be changing the coordinates on another thread
  fractals::view_coords coords;
  renderer.view.copy_coords(coords, true);
  coords.write(params);
  params.algorithm = renderer.fractal_name();
  renderer.colourMap->save(params);
}

QString ViewerWidget::fractalName() const {
  return QString::fromStdString(renderer.fractal_name());
}

void ViewerWidget::setCoords(const fractals::view_parameters &params) {
  // Otherwise the animation would carry on from the new position
  if (renderer.get_progress().animating)
    renderer.cancel_animations();

  // The text is rounded, so keep the exact values of any coordinates that
  // haven't changed. Otherwise the view would drift each time.
  fractals::view_coords current;
  renderer.view.copy_coords(current, true);
  fractals::view_parameters current_params;
  current.write(current_params);

  renderer.load(params);

  fractals::view_coords coords = params;
  if (params.x == current_params.x)
    coords.x = current.x;
  if (params.y == current_params.y)
    coords.y = current.y;
  if (params.r == current_params.r)
    coords.r = current.r;
  if (params.rotation == current_params.rotation)
    coords.rotation = current.rotation;
  renderer.set_coords(coords);
}

void ViewerWidget::recolourPalette() {
  renderer.recolour_palette();
  updateColourControls();
  scheduleUpdate();
  QWidget::update();
}

void ViewerWidget::resetCurrentFractal() {
  // This stops the calculation, which can also change the colours
  renderer.view.set_coords(renderer.initial_coords(), false);
  resetColours();

  calculate();
  scheduleUpdate();
  QWidget::update();
}

void ViewerWidget::resetColours() {
  // Keep the shading options
  fractals::shader_parameters params;
  renderer.colourMap->getParameters(params);
  params.colour_scheme = fractals::shader_parameters{}.colour_scheme;
  renderer.colourMap->setParameters(params);
  renderer.reset_palette();
  updateColourControls();
}

void ViewerWidget::changeFractal(const fractals::fractal &fractal) {
  // goTo() updates the menu, which calls this after the fractal has already
  // changed. Keep the colours that it loaded.
  if (fractal.name() == renderer.fractal_name())
    return;

  // Keep the position only if the new fractal has the same coordinates.
  // This stops the calculation, which can also change the colours.
  renderer.view.set_fractal(
      fractal, renderer.fractal_family() != fractal.family(), false);
  resetColours();

  calculate();
  scheduleUpdate();
  QWidget::update();
}

std::vector<std::pair<std::string, const fractals::fractal &>>
ViewerWidget::listFractals() {
  return renderer.registry->listFractals();
}

void ViewerWidget::enableAutoDepth(bool value) {
  renderer.enable_auto_depth(value);
}

void ViewerWidget::enableThreading(bool value) {
  if (value)
    renderer.set_threading(4);
}

void ViewerWidget::singleThreaded(bool value) {
  if (value)
    renderer.set_threading(1);
}

void ViewerWidget::maxThreading(bool value) {
  if (value)
    renderer.set_threading(std::thread::hardware_concurrency());
}

void ViewerWidget::quickSave() {
  // The Mac App Store version is sandboxed, so it can't write to the desktop
  auto location = qEnvironmentVariableIsSet("APP_SANDBOX_CONTAINER_ID")
                      ? QStandardPaths::PicturesLocation
                      : QStandardPaths::DesktopLocation;
  QDir dir(QStandardPaths::writableLocation(location));

  QString filename;
  int file_counter = 0;
  do {
    filename = dir.filePath(QString("fractal %1.png").arg(file_counter++));
  } while (QFile::exists(filename));

  saveToFile(filename);
}

void ViewerWidget::saveToFile(const QString &image_filename) {
  fractals::view_parameters params;
  renderer.save(params);

  // Store the position in the image, so that open() can go back to it
  image.setText("MandelbrotQtjson", write_json(params).dump().c_str());

  // Don't show the path of the sandbox
  QFileInfo info(image_filename);
  auto name = info.dir().dirName() + "/" + info.fileName();
  QImageWriter writer(image_filename, "png");
  if (writer.write(image))
    showMessage("Saved " + name, 5000);
  else
    showMessage("Could not save " + name + ": " + writer.errorString(), 10000);
}

void ViewerWidget::scalePalette() {
  renderer.scale_palette();
  updateColourControls();
  scheduleUpdate();
  QWidget::update();
}

void ViewerWidget::open() {
  auto str =
      QFileDialog::getOpenFileName(this, "Open file", {}, "Images (*.png)");
  if (!str.isEmpty()) {
    QImage image;
    fractals::view_parameters params{};
    try {
      if (!image.load(str))
        throw std::runtime_error("it isn't a valid image");

      auto text = image.text("MandelbrotQt").trimmed();
      if (!text.isEmpty()) {
        // The format used by older versions
        std::stringstream ss(text.toStdString());
        ss >> params;
        check_parameters(params);
      } else {
        text = image.text("MandelbrotQtjson");
        if (text.isEmpty())
          throw std::runtime_error("it doesn't contain a position");
        params = read_json(nlohmann::json::parse(text.toStdString()));
      }
    } catch (const nlohmann::json::exception &) {
      showMessage("Could not open " + QFileInfo(str).fileName() +
                      ": the position in it is damaged",
                  10000);
      return;
    } catch (const std::exception &e) {
      showMessage("Could not open " + QFileInfo(str).fileName() + ": " +
                      e.what(),
                  10000);
      return;
    }

    goTo(params);
  }
}

void ViewerWidget::openBookmark(const fractals::view_parameters *params) {
  goTo(*params);
}

void ViewerWidget::save() {
  auto str = QFileDialog::getSaveFileName(this, "Save file", "fractal.png",
                                          "PNG (*.png)");
  if (!str.isEmpty()) {
    saveToFile(str);
  }
}

void ViewerWidget::smoothZoomIn() { renderer.smooth_zoom_in(); }

void ViewerWidget::center() {
  fractals::view_coords coords;
  renderer.view.copy_coords(coords, true);

  // Don't restart the search if the key is held down
  if (center_search && center_search->same_view(coords))
    return;

  center_task.cancel();
  center_search = coords;
  // The reference is null if it's still being calculated, which is slower
  center_task.submit([this, coords, power = renderer.view.get_fractal_power(),
                      reference = renderer.view.get_reference_orbit()](
                         std::atomic<bool> &stop) {
    auto center =
        fractals::find_rotational_center(coords, power, stop, reference);
    return [this, coords, power, center] {
      center_search.reset();
      // Does nothing if the view has changed in the meantime
      if (center && power == renderer.view.get_fractal_power())
        renderer.zoom_to(coords, *center);
    };
  });
}

void ViewerWidget::locateShallowClone() {
  fractals::view_coords coords;
  renderer.view.copy_coords(coords, true);

  clone_task.cancel();
  showMessage("Locating shallow clone...", 0);
  clone_task.submit([this, coords, power = renderer.view.get_fractal_power()](
                        std::atomic<bool> &stop) {
    auto clone = fractals::find_shallow_clone(coords, power, stop);
    // A separate function because MSVC finds the wrong `this` in nested lambdas
    return [this, coords, power, clone] {
      shallowCloneLocated(coords, power, clone);
    };
  });
}

void ViewerWidget::shallowCloneLocated(
    const fractals::view_coords &coords, int power,
    const std::optional<fractals::shallow_clone> &clone) {
  constexpr int timeout = 10000;
  // Do nothing if the view has changed in the meantime
  fractals::view_coords current;
  renderer.view.copy_coords(current, true);
  if (power != renderer.view.get_fractal_power() ||
      !current.same_view(coords)) {
    showMessage({}, 1);
  } else if (!clone) {
    showMessage("No shallow clone found", timeout);
  } else {
    renderer.go_to_clone(clone->coords);
    showMessage(
        QString("Clone: -%1 iterations, x%2, %3°")
            .arg(clone->skipped)
            .arg(clone->scale, 0, 'g', 4)
            .arg(clone->rotation * 180 / std::numbers::pi, 0, 'f', 1),
        timeout);
  }
}

void ViewerWidget::updateOrbit() {
  // If the view is changing right now, then we'll be called again when the new
  // calculation starts.
  fractals::view_coords coords;
  if (!renderer.view.copy_coords(coords, false))
    return;

  // Let the current orbit finish, otherwise slow orbits would never be
  // displayed while the mouse is moving.
  orbit_task.submit([this, coords, power = renderer.view.get_fractal_power(),
                     w = renderer.view.width(), h = renderer.view.height(),
                     x = move_x, y = move_y](std::atomic<bool> &stop) {
    auto orbit = fractals::calculate_orbit(coords, power, w, h, x, y, stop);
    return [this, orbit = std::move(orbit)] {
      current_orbit = orbit;
      QWidget::update();
    };
  });
}

void ViewerWidget::scheduleUpdate() {
  if (!renderingTimer.isActive())
    renderingTimer.start();
}

bool ViewerWidget::reportView() {
  // Formatting the coordinates is slow, so only do this if it's being used
  if (!isSignalConnected(QMetaMethod::fromSignal(&ViewerWidget::viewChanged)))
    return true;

  // Don't hold up the GUI if an animation step is just starting
  fractals::view_coords coords;
  if (!renderer.view.copy_coords(coords, false))
    return false;

  fractals::shader_parameters shader;
  renderer.colourMap->getParameters(shader);

  if (reported_coords && reported_coords->same_view(coords) &&
      reported_coords->max_iterations == coords.max_iterations &&
      reported_shader.colour_scheme == shader.colour_scheme &&
      reported_shader.colour_gradient == shader.colour_gradient)
    return true;

  reported_coords = coords;
  reported_shader = shader;

  fractals::view_parameters params;
  coords.write(params);
  params.algorithm = renderer.fractal_name();
  params.shader = shader;
  viewChanged(params);
  return true;
}

void ViewerWidget::startProgressUpdates() {
  scheduleUpdate();

  if (show_orbits) {
    // The view has changed, so the orbit is out of date
    orbit_task.cancel();
    updateOrbit();
  }
}

void ViewerWidget::updateFrame() {
  auto progress = renderer.get_progress();
  progressChanged(progress);

  if (pending_resize && !progress.animating) {
    doResize(width(), height());
    calculate();
  }

  if (reportView() && !progress.calculating && !progress.animating)
    renderingTimer.stop();
}

void ViewerWidget::zoomOut() {
  renderer.zoom(2.0, move_x, move_y, false);
}

void ViewerWidget::animateToHere() {
  renderer.animate_to_here();
  updateColourControls();
}

void ViewerWidget::zoomAtCursor() { renderer.zoom_at_cursor(); }

void ViewerWidget::stopAnimations() {
  renderer.cancel_animations();
  calculate();
}

void ViewerWidget::setQualityAnimation() {
  renderer.set_animation_speed(750ms, false);
}

void ViewerWidget::setFastAnimation() {
  renderer.set_animation_speed(750ms, true);
}

void ViewerWidget::setFastestAnimation() {
  renderer.set_animation_speed(50ms, true);
}

void ViewerWidget::enableOversampling(bool checked) {
  // The mouse uses the new scale immediately, so the image can't wait for an
  // animation to finish
  if (renderer.get_progress().animating)
    renderer.cancel_animations();
  imageScale = checked ? 2.0 : 1.0;
  doResize(width(), height());
  calculate();
}

void ViewerWidget::enableAutoGradient(bool checked) {
  if (checked)
    renderer.enable_auto_gradient();
  else
    renderer.disable_auto_gradient();
  QWidget::update();
}

void ViewerWidget::enableOrbitTree(bool checked) {
  renderer.enable_orbit_tree(checked);
}

void ViewerWidget::enableShading(bool checked) {
  auto &colourMap = *renderer.colourMap;
  fractals::shader_parameters params;
  colourMap.getParameters(params);
  params.shading = checked;
  colourMap.setParameters(params);
  controlPanel.valuesChanged(&params);
  shadingChanged(checked);
  QWidget::update();
}

void ViewerWidget::showOptions() {
  updateColourControls();
  controlPanel.show();
}

void ViewerWidget::shadingParametersChanged(
    const fractals::shader_parameters *params) {
  renderer.colourMap->setParameters(*params);
  shadingChanged(params->shading);
  scheduleUpdate();
  QWidget::update();
}

void ViewerWidget::updateColourControls() {
  auto &colourMap = *renderer.colourMap;
  fractals::shader_parameters params;
  colourMap.getParameters(params);
  controlPanel.valuesChanged(&params);
}

void ViewerWidget::animation_finished(const fractals::calculation_metrics &) {
  // Required by view_listener, but AnimatedRenderer doesn't pass this on. Use
  // updateFrame() to find out when an animation has finished.
}

void ViewerWidget::showOrbits(bool checked) {
  show_orbits = checked;

  if (show_orbits) {
    updateOrbit();
  } else {
    orbit_task.cancel();
    current_orbit.clear();
    QWidget::update();
  }
}
