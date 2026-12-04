// T-Field UI — modo oscuro "Noche ámbar": cada color del tema claro (Atacama) tiene su par oscuro.
// Los accesos van en tonos claros (ámbar, lavanda, azul lago) con el texto oscuro encima.
#include "tfield/theme.h"

namespace tfield {

bool g_dark = false;

static uint32_t mix(uint32_t a, uint32_t b, float t) // t = cuánto de b
{
    auto ch = [&](int s) {
        int x = (a >> s) & 0xFF, y = (b >> s) & 0xFF;
        return (uint32_t)(x + (y - x) * t + 0.5f) << s;
    };
    return ch(16) | ch(8) | ch(0);
}

uint32_t dark_of(uint32_t h)
{
    switch (h) {
    case col::BG: return 0x0A0D0F;
    case col::SURF: return 0x15191C;
    case col::INK: return 0xF1E9DC;
    case col::INK2: return 0xB5A996;
    case col::LINE: return 0x3B4044;
    case col::LINE2: return 0x262B2F;
    case col::MUTED: return 0x70757A;
    case col::BLUE: return 0xF0A83A; // ámbar
    case col::BLUE_DK: return 0xD58F24;
    case col::BLUE_BG: return 0x3A2A10;
    case col::GREEN: return 0x6FA8C8; // azul lago
    case col::GREEN_DK: return 0x5A90B0;
    case col::PURPLE: return 0xB4A5F0; // lavanda
    case col::PURPLE_DK: return 0x9787DC;
    case col::SLATE: return 0xAEA79C;
    case col::SLATE_DK: return 0x948D82;
    case col::AMBER: return 0xF6C756;
    case col::AMBER_BG: return 0x392C11;
    case col::RED: return 0xFF6A5C;
    case col::GPS: return 0x86C489;
    case col::GOOD: return 0x7CCB7F;
    case 0xF4F2EC: return 0x161B1F; // mapa sin mapa base
    case 0xD8D3C4: return 0x2F3A41; // su cuadrícula
    }
    // otros (colores de cada nodo, rojo del SOS, marcadores): los claros pasan a un tono oscuro
    // y los demás se aclaran, para leer texto oscuro sobre ellos y verlos sobre el fondo oscuro
    int r = (h >> 16) & 0xFF, g = (h >> 8) & 0xFF, b = h & 0xFF;
    float luma = (0.2126f * r + 0.7152f * g + 0.0722f * b) / 255.0f;
    if (luma > 0.8f)
        return mix(h, 0x15191C, 0.86f);
    return mix(h, 0xFFFFFF, 0.38f);
}

} // namespace tfield
