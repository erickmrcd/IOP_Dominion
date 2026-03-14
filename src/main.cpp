#include <Arduino.h>

#include "app/app.h"

namespace {
iop::App app;
}

void setup() {
  app.begin();
}

void loop() {
  app.update();
}

