#pragma once

#include <LiquidCrystal_I2C.h>

#include "core/types.h"

namespace iop {

void renderMainScreen(LiquidCrystal_I2C& display, const LocalNodeStatus& status);

}  // namespace iop

