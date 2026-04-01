#pragma once

#include <stdint.h>

namespace iop::config::display {

// Pantalla provisional para esta rama del nodo organizador.
// La resolucion final y el bus fisico quedan sujetos a la HMI real seleccionada.
constexpr uint16_t kLogicalWidth = 800;
constexpr uint16_t kLogicalHeight = 480;
constexpr bool kTouchPrimaryInput = true;
constexpr bool kPhysicalPanelValidated = false;
constexpr bool kLvglPlannedBackend = true;
constexpr const char* kRendererBackendName = "hmi_stub";
constexpr const char* kLayoutProfileName = "organizer_tablet_provisional";

}  // namespace iop::config::display
