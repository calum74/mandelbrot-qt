// Converts views to and from JSON, for bookmarks, saved images and the clipboard.

#pragma once
#include "nlohmann/json_fwd.hpp"
#include "view_parameters.hpp"

// Throws a std::exception if the data isn't valid
fractals::view_parameters read_json(const nlohmann::json &js);

// Throws a std::exception if the view can't be displayed. Fixes any values that
// have a reasonable default.
void check_parameters(fractals::view_parameters &params);

nlohmann::json write_json(const fractals::view_parameters &params);
