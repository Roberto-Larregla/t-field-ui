// T-Field UI — pantalla de arranque
#pragma once

#include "lvgl.h"

namespace tfield {

// Curvas de nivel como las del banner, el logo y "Iniciando…": se ve mientras arranca
// Meshtastic. Crea un objeto de pantalla completa dentro de "parent" (la capa superior);
// se borra con lv_obj_delete.
lv_obj_t *splash_create(lv_obj_t *parent);

} // namespace tfield
