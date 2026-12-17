#pragma once

#include "logiccapture.h"
#include <functional>

namespace logic {
// Returning false from progress discards the temporary file.
bool writeCsv(const QString &path, const Capture &capture, const std::function<bool(int)> &progress);
}
