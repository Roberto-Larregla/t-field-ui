// T-Field UI — pantalla de arranque
#pragma once

#include "lvgl.h"

namespace tfield {

// Curvas de nivel como las del banner, el nombre y "Iniciando…": se ve mientras arranca
// Meshtastic. Devuelve la pantalla (se borra con lv_obj_delete al pasar al inicio).
lv_obj_t *splash_create();

} // namespace tfield
