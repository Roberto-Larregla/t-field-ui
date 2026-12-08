// T-Field UI — paleta, fuentes y medidas comunes.
// Pantalla T-Deck Plus: 320x240 px, IPS LCD, RGB565.
#pragma once

#include "lvgl.h"
#include <cstdint>

LV_FONT_DECLARE(tfield_font_12)
LV_FONT_DECLARE(tfield_font_12b)
LV_FONT_DECLARE(tfield_font_14)
LV_FONT_DECLARE(tfield_font_14b)
LV_FONT_DECLARE(tfield_font_24b)
LV_FONT_DECLARE(tfield_font_48b) // solo números y ":" (reloj de la pantalla de bloqueo, PIN)

namespace tfield {

// Tema claro "Atacama": arena, turquesa de salar (Mensajes), vino de cerro (Equipo), oliva
// (Mapa) y café (Ajustes). El modo oscuro, "Noche ámbar", la traduce color por color
// (theme.cpp). En una LCD los colores no cambian el consumo: el modo oscuro es para la noche
// (no encandila), no para ahorrar.
namespace col {
constexpr uint32_t BG       = 0xEFE7DA; // fondo de franjas y encabezados
constexpr uint32_t SURF     = 0xFFFCF7; // superficies
constexpr uint32_t INK      = 0x2A1C12; // texto principal y bordes fuertes
constexpr uint32_t INK2     = 0x67523F; // texto secundario
constexpr uint32_t LINE     = 0xD9C9B5; // bordes suaves
constexpr uint32_t LINE2    = 0xEADFD0; // separadores de filas
constexpr uint32_t MUTED    = 0xA69580; // desactivado
constexpr uint32_t BLUE     = 0x146A72; // Mensajes (el nombre es el papel, no el tono)
constexpr uint32_t BLUE_DK  = 0x0E5258; // Mensajes presionado
constexpr uint32_t BLUE_BG  = 0xE0F0EE; // selección suave
constexpr uint32_t GREEN    = 0x58641C; // Mapa
constexpr uint32_t GREEN_DK = 0x414A12; // Mapa presionado
constexpr uint32_t PURPLE   = 0x7D3550; // Equipo
constexpr uint32_t PURPLE_DK = 0x5E2740; // Equipo presionado
constexpr uint32_t SLATE    = 0x5A4636; // Ajustes
constexpr uint32_t SLATE_DK = 0x423328; // Ajustes presionado
constexpr uint32_t AMBER    = 0x935700; // dato antiguo
constexpr uint32_t AMBER_BG = 0xFCEFD6;
constexpr uint32_t RED      = 0xC81E1E; // batería crítica
constexpr uint32_t GPS      = 0x2F5A93; // sección GPS de Ajustes; el satélite que busca señal
constexpr uint32_t GOOD     = 0x2E7D3A; // señal buena y GPS preciso (verde: no es el oliva del Mapa)
} // namespace col

// Modo oscuro: los mismos nombres de color, con su par oscuro (theme.cpp). Cambiar de modo
// rehace las pantallas (App::rebuild_ui), así que basta con elegir el color al crearlas.
extern bool g_dark;
uint32_t dark_of(uint32_t hex);
inline lv_color_t c(uint32_t hex) { return lv_color_hex(g_dark ? dark_of(hex) : hex); }

// Curvas de nivel de fondo (arranque y pantallas vacías): el color de texto secundario, tenue
constexpr lv_opa_t TOPO_OPA = 80;

constexpr int32_t SCREEN_W = 320;
constexpr int32_t SCREEN_H = 240;

// Límites de texto. Meshtastic mide en bytes (UTF-8): "ñ" o "á" usan 2.
constexpr uint32_t QUICK_MAX_CHARS = 14;   // respuestas rápidas (caracteres): caben en los botones del inicio
constexpr uint32_t MSG_MAX_BYTES = 200;    // mensaje de texto (el paquete admite ~230 bytes)
constexpr uint32_t WP_NAME_MAX_BYTES = 29; // nombre de punto (Waypoint.name)
constexpr uint32_t WP_NOTE_MAX_BYTES = 99; // nota de punto (Waypoint.description)
constexpr uint32_t SHORT_NAME_MAX_BYTES = 4;
constexpr uint32_t LONG_NAME_MAX_BYTES = 39;
constexpr uint32_t CHANNEL_NAME_MAX_BYTES = 11;
constexpr size_t CHAT_KEEP_MESSAGES = 60;   // por chat, en memoria
constexpr size_t CHAT_TOTAL_MESSAGES = 600; // entre todos los chats (~300 B cada uno: ~180 KB)
constexpr size_t CHAT_SHOW_MESSAGES = 15;   // burbujas al abrir un chat (cada una son 4–7 objetos);
                                            // "Mensajes anteriores" suma de a 15
constexpr size_t TRAIL_TEAM_POINTS = 200;   // rastro de cada compañero
constexpr size_t TRAIL_OTHER_POINTS = 10;   // rastro de los nodos ajenos (pueden ser 240)
// Red grande (Meshtastic guarda hasta 250 nodos en el ESP32-S3)
constexpr size_t TEAM_LIST_OTHERS = 50;   // "Toda la red": los ajenos más cercanos
constexpr size_t SHARE_OTHERS = 20;       // al compartir: los ajenos más cercanos
// Mapa: marcadores solo para lo que se ve (cada uno son 2 objetos LVGL)
constexpr size_t MAP_NODE_MARKS = 40; // nodos ajenos a la vista (mi equipo, siempre)
constexpr size_t MAP_WP_MARKS = 40;   // puntos a la vista, los más cercanos al centro
constexpr size_t MAP_WP_LABELS = 12;  // con nombre

} // namespace tfield
