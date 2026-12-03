// T-Field UI — pantalla de arranque: las curvas de nivel del volcán Antuco (fonts/topo.py), el
// nombre y "Iniciando…".
#include "tfield/splash.h"
#include "tfield/i18n.h"
#include "tfield/theme.h"
#include "tfield/ui.h"
#include "tfield/version.h"

LV_IMAGE_DECLARE(tfield_logo_ink); // el logo en dos capas (fonts/logo.py): letras y antena,
LV_IMAGE_DECLARE(tfield_logo_acc); // y la punta con las ondas
LV_IMAGE_DECLARE(tfield_topo_antuco);

namespace tfield {

using namespace ui;

// franjas turquesa en las esquinas, como en el banner
static void draw_stripes(lv_event_t *e)
{
    lv_layer_t *layer = lv_event_get_layer(e);
    lv_draw_line_dsc_t d;
    lv_draw_line_dsc_init(&d);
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

lv_obj_t *splash_create(lv_obj_t *parent)
{
    lv_obj_t *scr = box(parent, 0, 0, SCREEN_W, SCREEN_H, col::BG);

    topo(scr, &tfield_topo_antuco); // el volcán Antuco y la Laguna del Laja (fonts/topo.py)
    lv_obj_t *bg = box(scr, 0, 0, SCREEN_W, SCREEN_H, col::BG);
    lv_obj_set_style_bg_opa(bg, LV_OPA_TRANSP, 0);
    lv_obj_add_event_cb(bg, draw_stripes, LV_EVENT_DRAW_MAIN, nullptr);

    // logo, "UI para Meshtastic", la línea y los colores de los accesos: un bloque centrado en la
    // pantalla (el logo es una antena que transmite: dos capas, letras y ondas)
    const int32_t sq = 12, gap = 6, w = 5 * sq + 4 * gap;
    const int32_t logo_h = tfield_logo_ink.header.h, sub_h = lv_font_get_line_height(&tfield_font_14b);
    const int32_t block_h = logo_h + 8 + sub_h + 6 + 2 + 12 + sq;
    int32_t y = (SCREEN_H - block_h) / 2;
    lv_obj_t *title = lv_image_create(scr);
    lv_image_set_src(title, &tfield_logo_ink);
    lv_obj_set_style_image_recolor(title, c(col::INK), 0);
    lv_obj_set_style_image_recolor_opa(title, LV_OPA_COVER, 0);
    ui::align(title, LV_ALIGN_TOP_MID, 0, y);
    lv_obj_t *waves = lv_image_create(scr);
    lv_image_set_src(waves, &tfield_logo_acc);
    lv_obj_set_style_image_recolor(waves, c(col::BLUE), 0);
    lv_obj_set_style_image_recolor_opa(waves, LV_OPA_COVER, 0);
    ui::align(waves, LV_ALIGN_TOP_MID, 0, y);
    y += logo_h + 8;
    lv_obj_t *sub = label(scr, &tfield_font_14b, col::BLUE, tr("UI para Meshtastic"));
    ui::align(sub, LV_ALIGN_TOP_MID, 0, y);
    y += sub_h + 6;
    lv_obj_t *rule = box(scr, 0, 0, 150, 2, col::BLUE);
    ui::align(rule, LV_ALIGN_TOP_MID, 0, y);
    y += 2 + 12;
    lv_obj_t *row = box(scr, 0, 0, w, sq, col::BG);
    lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, 0);
    ui::align(row, LV_ALIGN_TOP_MID, 0, y);
    const uint32_t tiles[] = {col::BLUE, col::PURPLE, col::GREEN, col::SLATE, col::RED};
    for (int i = 0; i < 5; i++) {
        lv_obj_t *t = box(row, i * (sq + gap), 0, sq, sq, tiles[i]);
        lv_obj_set_style_radius(t, 3, 0);
    }
    lv_obj_t *st = label(scr, &tfield_font_12, col::INK2, tr("Iniciando\xE2\x80\xA6"));
    ui::align(st, LV_ALIGN_BOTTOM_MID, 0, -14);
    lv_obj_t *ver = label(scr, &tfield_font_12, col::INK2, "v" TFIELD_VERSION);
    ui::align(ver, LV_ALIGN_BOTTOM_RIGHT, -8, -6);
    return scr;
}

} // namespace tfield
