#pragma once

#include "core/mission_types.h"

namespace iop::config::mission {

// SOLO BANCADA: sustituir por las coordenadas/contraseñas de la organizacion.
// Coordenadas numericas sin separadores; conservar los ceros iniciales del plano.
// Una ubicacion del plano no representa un nodo fisico de la red LoRa.
constexpr DownloadMissionConfig kDemoMission = {
    3, 15UL * 60UL * 1000UL, true,
    {{"101", "1111", "Oficina"}, {"202", "2222", "Bunker"},
     {"303", "3333", "Centro de mando"}}};

// Configuracion de campo indicada por el usuario. NVS valida conserva prioridad.
constexpr DownloadMissionConfig kFieldMission = {
    3, 15UL * 60UL * 1000UL, false,
    {{"40825557", "7971", "Oficina"}, {"40835556", "3782", "Bunker"},
     {"40885555", "7219", "C. Mando."}}};

}  // namespace iop::config::mission
