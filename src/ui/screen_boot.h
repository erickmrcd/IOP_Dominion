#pragma once

#include <U8x8lib.h>

namespace iop {

void renderBootScreen(U8X8& display, const char* title, const char* line1, const char* line2);

}  // namespace iop
