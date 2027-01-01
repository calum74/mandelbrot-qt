#include "json.hpp"
#include "nlohmann/json.hpp"
#include <cmath>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {
// The parser of the high precision numbers doesn't report errors, so check the
// text first. Returns whether the number is positive.
bool check_number(std::string_view text, const char *name) {
  auto invalid = [&] {
    return std::runtime_error(std::string("invalid value for ") + name);
  };
  std::size_t i = 0;
  auto is_digit = [&] {
    return i < text.size() && text[i] >= '0' && text[i] <= '9';
  };

  bool negative = i < text.size() && text[i] == '-';
  if (negative)
    ++i;

  bool any_digits = false, nonzero = false;
  int magnitude = 0; // Digits before the point, without leading zeros
  for (; is_digit(); ++i) {
    any_digits = true;
    nonzero |= text[i] != '0';
    magnitude += nonzero;
  }
  if (i < text.size() && text[i] == '.') {
    for (++i; is_digit(); ++i) {
      any_digits = true;
      nonzero |= text[i] != '0';
    }
  }
  if (!any_digits)
    throw invalid();

  if (i < text.size() && text[i] == 'e') {
    ++i;
    bool negative_exponent = i < text.size() && text[i] == '-';
    if (i < text.size() && (text[i] == '-' || text[i] == '+'))
      ++i;
    if (!is_digit())
      throw invalid();
    int exponent = 0;
    for (; is_digit(); ++i) {
      exponent = exponent * 10 + (text[i] - '0');
      if (exponent > 1000000)
        throw invalid();
    }
    magnitude += negative_exponent ? -exponent : exponent;
  }

  // Larger numbers would overflow
  if (i != text.size() || magnitude > 15)
    throw invalid();
  return nonzero && !negative;
}
} // namespace

void check_parameters(fractals::view_parameters &params) {
  check_number(params.x, "Re");
  check_number(params.y, "Im");
  if (!check_number(params.r, "Radius"))
    throw std::runtime_error("invalid value for Radius");
  if (!std::isfinite(params.rotation))
    params.rotation = 0;
  if (params.max_iterations <= 0)
    params.max_iterations = 500;
  if (!std::isfinite(params.shader.colour_gradient) ||
      params.shader.colour_gradient <= 0)
    params.shader.colour_gradient = fractals::shader_parameters{}.colour_gradient;
}

fractals::view_parameters read_json(const nlohmann::json &js) {
  fractals::view_parameters params{};
  if (js.contains("Name"))
    params.title = js["Name"].get<std::string>();
  if (js.contains("Re"))
    params.x = js["Re"].get<std::string>();
  if (js.contains("Im"))
    params.y = js["Im"].get<std::string>();
  if (js.contains("Radius"))
    params.r = js["Radius"].get<std::string>();
  if (js.contains("Rotation"))
    params.rotation = js["Rotation"].get<double>();
  if (js.contains("DepthOffset"))
    params.depth_offset = js["DepthOffset"].get<int>();
  if (js.contains("Iterations"))
    params.max_iterations = js["Iterations"].get<int>();
  if (js.contains("Gradient"))
    params.shader.colour_gradient = js["Gradient"].get<double>();
  if (js.contains("Colour"))
    params.shader.colour_scheme = js["Colour"].get<int>();
  if (js.contains("Algorithm"))
    params.algorithm = js["Algorithm"].get<std::string>();
  check_parameters(params);
  return params;
}

nlohmann::json write_json(const fractals::view_parameters &params) {
  nlohmann::json js = {};
  js["Name"] = params.title;
  js["Colour"] = params.shader.colour_scheme;
  js["Gradient"] = params.shader.colour_gradient;
  js["Iterations"] = params.max_iterations;
  js["Algorithm"] = params.algorithm;
  js["Re"] = params.x;
  js["Im"] = params.y;
  js["Radius"] = params.r;
  if (params.rotation != 0)
    js["Rotation"] = params.rotation;
  if (params.depth_offset != 0)
    js["DepthOffset"] = params.depth_offset;
  return js;
}
