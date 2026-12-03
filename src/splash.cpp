// T-Field UI — pantalla de arranque: curvas de nivel como las del banner, el nombre y
// "Iniciando…". Las curvas salen de un relieve inventado (unos cerros en los bordes) por
// "marching squares" en una grilla de 8 px: se calculan una vez y se dibujan como segmentos.
#include "tfield/splash.h"
#include "tfield/i18n.h"
#include "tfield/theme.h"
#include "tfield/ui.h"
#include "tfield/version.h"

#include <cmath>
#include <vector>

LV_IMAGE_DECLARE(tfield_logo_ink); // el logo en dos capas (fonts/logo.py): letras y antena,
LV_IMAGE_DECLARE(tfield_logo_acc); // y la punta con las ondas

namespace tfield {

using namespace ui;

using Segments = std::vector<lv_point_precise_t>; // de a pares: inicio y fin

// cerros en los bordes: el centro, donde va el nombre, queda casi plano
static float relief(float x, float y)
{
    struct Hill {
        float x, y, h, s;
    };
    static const Hill hills[] = {{285, 45, 1.0f, 62}, {35, 205, 0.85f, 58}, {300, 225, 0.5f, 40},
                                 {20, 25, 0.6f, 48}, {175, -30, 0.55f, 55}, {150, 275, 0.5f, 50}};
    float z = 0;
    for (auto &h : hills) {
        float dx = x - h.x, dy = y - h.y;
        z += h.h * std::exp(-(dx * dx + dy * dy) / (2 * h.s * h.s));
    }
    return z;
}

static Segments contours()
{
    Segments seg;
    const int S = 8, NX = SCREEN_W / S + 1, NY = SCREEN_H / S + 1;
    std::vector<float> z(NX * NY);
    for (int j = 0; j < NY; j++)
        for (int i = 0; i < NX; i++)
            z[j * NX + i] = relief((float)(i * S), (float)(j * S));
    for (int l = 0; l < 10; l++) {
        float lev = 0.12f + l * 0.1f;
        auto at = [&](float x0, float y0, float v0, float x1, float y1, float v1) {
            float t = (lev - v0) / (v1 - v0);
            return lv_point_precise_t{(lv_value_precise_t)std::lround(x0 + t * (x1 - x0)),
                                      (lv_value_precise_t)std::lround(y0 + t * (y1 - y0))};
        };
        for (int j = 0; j < NY - 1; j++)
            for (int i = 0; i < NX - 1; i++) {
                // a b
                // d c
                float a = z[j * NX + i], b = z[j * NX + i + 1], c = z[(j + 1) * NX + i + 1], d = z[(j + 1) * NX + i];
                int k = (a > lev) | (b > lev) << 1 | (c > lev) << 2 | (d > lev) << 3;
                if (k == 0 || k == 15)
                    continue;
                float x = (float)(i * S), y = (float)(j * S);
                lv_point_precise_t top = at(x, y, a, x + S, y, b), right = at(x + S, y, b, x + S, y + S, c),
                                   bottom = at(x, y + S, d, x + S, y + S, c), left = at(x, y, a, x, y + S, d);
                auto add = [&](lv_point_precise_t p, lv_point_precise_t q) {
                    seg.push_back(p);
                    seg.push_back(q);
                };
                switch (k) {
                case 1: case 14: add(left, top); break;
                case 2: case 13: add(top, right); break;
                case 3: case 12: add(left, right); break;
                case 4: case 11: add(right, bottom); break;
                case 6: case 9: add(top, bottom); break;
                case 7: case 8: add(left, bottom); break;
                case 5: add(left, top); add(right, bottom); break;
                case 10: add(top, right); add(left, bottom); break;
                }
            }
    }
    return seg;
}

static void draw_background(lv_event_t *e)
{
    auto *seg = static_cast<Segments *>(lv_event_get_user_data(e));
    lv_layer_t *layer = lv_event_get_layer(e);
    lv_draw_line_dsc_t d;
    lv_draw_line_dsc_init(&d);
    d.color = c(col::LINE);
    d.width = 1;
    for (size_t i = 0; i + 1 < seg->size(); i += 2) {
        d.p1 = (*seg)[i];
        d.p2 = (*seg)[i + 1];
        lv_draw_line(layer, &d);
    }
    // franjas turquesa en las esquinas, como en el banner
    d.color = c(col::BLUE);
    d.width = 16;
    d.p1 = {-20, 168};
    d.p2 = {92, 280};
    lv_draw_line(layer, &d);
    d.width = 7;
    d.opa = LV_OPA_60;
    d.p1 = {-20, 202};
    d.p2 = {58, 280};
    lv_draw_line(layer, &d);
    d.width = 12;
    d.opa = LV_OPA_COVER;
    d.p1 = {262, -20};
    d.p2 = {340, 58};
    lv_draw_line(layer, &d);
}

lv_obj_t *splash_create()
{
    lv_obj_t *scr = lv_obj_create(nullptr);
    lv_obj_remove_style_all(scr);
    set_bg(scr, col::BG);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *bg = box(scr, 0, 0, SCREEN_W, SCREEN_H, col::BG);
    lv_obj_set_style_bg_opa(bg, LV_OPA_TRANSP, 0);
    auto *seg = new Segments(contours());
    lv_obj_add_event_cb(bg, draw_background, LV_EVENT_DRAW_MAIN, seg);
    lv_obj_add_event_cb(
        bg, [](lv_event_t *e) { delete static_cast<Segments *>(lv_event_get_user_data(e)); }, LV_EVENT_DELETE, seg);

    // logo: la i de Field es una antena que transmite
    lv_obj_t *title = lv_image_create(scr);
    lv_image_set_src(title, &tfield_logo_ink);
    lv_obj_set_style_image_recolor(title, c(col::INK), 0);
    lv_obj_set_style_image_recolor_opa(title, LV_OPA_COVER, 0);
    ui::align(title, LV_ALIGN_TOP_MID, 0, 50);
    lv_obj_t *waves = lv_image_create(scr);
    lv_image_set_src(waves, &tfield_logo_acc);
    lv_obj_set_style_image_recolor(waves, c(col::BLUE), 0);
    lv_obj_set_style_image_recolor_opa(waves, LV_OPA_COVER, 0);
    ui::align(waves, LV_ALIGN_TOP_MID, 0, 50);
    lv_obj_t *sub = label(scr, &tfield_font_14b, col::BLUE, tr("para Meshtastic"));
    lv_obj_align_to(sub, title, LV_ALIGN_OUT_BOTTOM_MID, 0, 8);
    lv_obj_t *rule = box(scr, 0, 0, 150, 2, col::BLUE);
    lv_obj_align_to(rule, sub, LV_ALIGN_OUT_BOTTOM_MID, 0, 6);
    // los colores de los accesos, de firma
    const uint32_t tiles[] = {col::BLUE, col::PURPLE, col::GREEN, col::SLATE, col::RED};
    const int32_t sq = 12, gap = 6, w = 5 * sq + 4 * gap;
    lv_obj_t *row = box(scr, 0, 0, w, sq, col::BG);
    lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, 0);
    lv_obj_align_to(row, rule, LV_ALIGN_OUT_BOTTOM_MID, 0, 12);
    for (int i = 0; i < 5; i++) {
        lv_obj_t *t = box(row, i * (sq + gap), 0, sq, sq, tiles[i]);
        lv_obj_set_style_radius(t, 3, 0);
    }
    lv_obj_t *st = label(scr, &tfield_font_12, col::INK2, tr("Iniciando\xE2\x80\xA6"));
    ui::align(st, LV_ALIGN_BOTTOM_MID, 0, -26);
    lv_obj_t *ver = label(scr, &tfield_font_12, col::INK2, "v" TFIELD_VERSION);
    ui::align(ver, LV_ALIGN_BOTTOM_RIGHT, -8, -6);
    return scr;
}

} // namespace tfield
