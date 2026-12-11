// Pantalla de inicio "Mosaico": cabecera con hora y barra de luz del día, y fichas de color
// que a la vez son los accesos (1 Mensajes, 2 Equipo, 3 Mapa, 4 Ajustes) más el SOS.
//
//   0 ┌  14:32         ╭──☀───╮          EQ1 ┐   de día: el arco del sol, de la salida a la
//     │              ╭╯ 5 h 54 ╰╮                │   puesta; el sol marca la hora (ámbar lo que
//     │ vie 20 nov  06:28 de luz 20:26 ▭ 82% GPS 9│   queda). De noche el arco se da vuelta (valle)
//     │                                            │   y lo recorre la luna.
//  42 ├ 1 Mensajes ─────────────┬ 2 Equipo ─────────┤
//     │ chats (3 a la vista)     │ equipo (3 a la    │
//     │                          │ vista)            │
// 160 ├ Responder a …  ──────────┼ 3 Mapa ─┬ 4 Ajus ─┤
//     │ [resp. 1]   [resp. 2]    │ (dibujo)├─────────┤
//     │ [resp. 3]   [resp. 4]    │         │   SOS   │
// 238 └──────────────────────────┴─────────┴─────────┘
#include "tfield/app.h"
#include "tfield/i18n.h"
#include "tfield/format.h"
#include "tfield/ui.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

LV_IMAGE_DECLARE(tfield_picto_lock); // el candado de la cabecera
LV_IMAGE_DECLARE(tfield_picto_mail);
LV_IMAGE_DECLARE(tfield_picto_users);
LV_IMAGE_DECLARE(tfield_picto_map);
LV_IMAGE_DECLARE(tfield_picto_settings);
LV_IMAGE_DECLARE(tfield_picto_arrow);

namespace tfield {

using namespace ui;

static constexpr int32_t TOP_H = 40;   // cabecera (incluye línea)
static constexpr int32_t GAP = 3;      // separación entre fichas
static constexpr int32_t ROW1_Y = TOP_H + 2, ROW1_H = 115;
static constexpr int32_t ROW2_Y = ROW1_Y + ROW1_H + GAP, ROW2_H = 78;
static constexpr int32_t LEFT_W = 196;                // Mensajes y respuestas
static constexpr int32_t RIGHT_X = GAP + LEFT_W + GAP; // Equipo, Mapa, Ajustes, SOS
static constexpr int32_t RIGHT_W = SCREEN_W - GAP - RIGHT_X;
static constexpr int32_t MAP_W = 62;
static constexpr int32_t SIDE_X = RIGHT_X + MAP_W + GAP, SIDE_W = SCREEN_W - GAP - SIDE_X;
static constexpr int32_t BAND_H = 18; // franja de color con número, dibujo y nombre
static constexpr int32_t ROW_H = 32;  // fila de chat o de equipo (2 renglones)
static constexpr int32_t CLOCK_X = 4, CLOCK_W = 72;  // hora (la más ancha mide 68 px), fecha debajo
static constexpr int32_t BAR_X = 78, BAR_W = 134;    // columna del arco de luz
static constexpr int32_t SKY_CX = BAR_X + BAR_W / 2; // centro del arco
static constexpr int32_t SKY_HALF = 58;              // media cuerda: los extremos tocan el horizonte
static constexpr int32_t SKY_RISE = 18;              // altura del arco sobre (o bajo) el horizonte
static constexpr int32_t SKY_R = (SKY_HALF * SKY_HALF + SKY_RISE * SKY_RISE) / (2 * SKY_RISE);
static constexpr int32_t DAY_HZ = 23;   // horizonte de día: arco arriba; horas y "de luz" debajo (y=25)
static constexpr int32_t NIGHT_HZ = 16; // de noche: horas y "de noche" arriba; valle debajo
static constexpr int32_t SUN_D = 11;    // diámetro del sol (o la luna), con un anillo del fondo

static const lv_image_dsc_t *picto(int i)
{
    static const lv_image_dsc_t *p[] = {&tfield_picto_mail, &tfield_picto_users, &tfield_picto_map,
                                        &tfield_picto_settings};
    return p[i];
}

// Dibujo A8: toma el color de image_recolor (sirve igual en modo claro y oscuro)
static lv_obj_t *picto_img(lv_obj_t *parent, int i, int32_t x, int32_t y, uint32_t color)
{
    lv_obj_t *img = lv_image_create(parent);
    lv_image_set_src(img, picto(i));
    lv_obj_set_pos(img, x, y);
    lv_obj_set_style_image_recolor(img, c(color), 0);
    lv_obj_set_style_image_recolor_opa(img, LV_OPA_COVER, 0);
    lv_obj_remove_flag(img, LV_OBJ_FLAG_CLICKABLE);
    return img;
}

// Cuadrito blanco con el número del acceso (la tecla que lo abre)
static void num_square(lv_obj_t *parent, int32_t x, int32_t y, const char *num, uint32_t color)
{
    lv_obj_t *sq = box(parent, x, y, 13, 13, col::SURF);
    lv_obj_set_style_radius(sq, 2, 0);
    lv_obj_center(label(sq, &tfield_font_12b, color, num));
}

// Destinos de las fichas, en el orden de sus números
static const ScreenId TARGETS[4] = {ScreenId::Messages, ScreenId::Team, ScreenId::Map, ScreenId::Settings};

// Ficha con franja de color arriba (la franja es el acceso; el cuerpo, una lista)
lv_obj_t *HomeScreen::tile(int i, int32_t x, int32_t y, int32_t w, int32_t h, uint32_t color, const char *num,
                           const char *title, lv_obj_t **right)
{
    lv_obj_t *t = box(screen, x, y, w, h, color);
    lv_obj_set_style_radius(t, 4, 0);
    lv_obj_t *band = button(t, 0, 0, w, BAND_H, color, 0, nullptr);
    lv_obj_set_style_radius(band, 4, 0);
    lv_obj_set_style_bg_color(band, c(color == col::BLUE ? col::BLUE_DK : col::PURPLE_DK), LV_STATE_PRESSED);
    num_square(band, 3, 2, num, color);
    picto_img(band, i, 19, 2, col::SURF);
    lv_obj_t *l = label(band, &tfield_font_12b, col::SURF, title);
    lv_obj_set_pos(l, 36, 1);
    if (right) {
        *right = label(band, &tfield_font_12b, col::SURF, "");
        ui::align(*right, LV_ALIGN_TOP_RIGHT, -5, 1);
    }
    lv_obj_set_user_data(band, (void *)(intptr_t)i);
    lv_obj_add_event_cb(band, on_tab, LV_EVENT_CLICKED, this);
    tabs_[i] = band;
    lv_obj_t *body = box(t, 1, BAND_H, w - 2, h - BAND_H - 1, col::SURF);
    lv_obj_set_style_radius(body, 3, 0);
    return body;
}

void HomeScreen::create(App *app)
{
    app_ = app;
    screen = lv_obj_create(nullptr);
    lv_obj_remove_style_all(screen);
    set_bg(screen, col::BG);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    group = lv_group_create();

    // --- Cabecera: hora, fecha, luz del día, nodo propio
    lv_obj_t *top = box(screen, 0, 0, SCREEN_W, TOP_H, col::SURF);
    border(top, col::INK, 1, LV_BORDER_SIDE_BOTTOM);
    // columna 1: hora y, centrada debajo, la fecha
    clock_ = label(top, &tfield_font_24b, col::INK, "--:--");
    lv_obj_set_pos(clock_, CLOCK_X, 3);
    lv_obj_set_width(clock_, CLOCK_W);
    lv_label_set_long_mode(clock_, LV_LABEL_LONG_MODE_CLIP); // nunca en dos renglones
    lv_obj_set_style_text_align(clock_, LV_TEXT_ALIGN_CENTER, 0);
    date_ = label(top, &tfield_font_12, col::INK2, "");
    lv_obj_set_pos(date_, CLOCK_X - 2, 25);
    lv_obj_set_width(date_, CLOCK_W + 4);
    lv_obj_set_style_text_align(date_, LV_TEXT_ALIGN_CENTER, 0);
    // columna 2: el arco del día (o de la noche), lo que queda de luz dentro y las horas en
    // los extremos. Un arco de LVGL de radio grande: el borde de la cabecera recorta el resto.
    sky_ = lv_arc_create(top);
    lv_obj_remove_style_all(sky_);
    lv_obj_remove_flag(sky_, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(sky_, 2 * SKY_R, 2 * SKY_R);
    for (lv_part_t part : {LV_PART_MAIN, LV_PART_INDICATOR}) {
        lv_obj_set_style_arc_width(sky_, 3, part);
        lv_obj_set_style_arc_rounded(sky_, true, part);
    }
    lv_obj_set_style_arc_color(sky_, c(col::LINE), LV_PART_MAIN);
    horizon_ = box(top, SKY_CX - SKY_HALF - 6, DAY_HZ, 2 * SKY_HALF + 12, 1, col::LINE);
    sun_ = box(top, 0, 0, SUN_D, SUN_D, col::AMBER);
    lv_obj_set_style_radius(sun_, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(sun_, 2, 0);
    lv_obj_set_style_border_color(sun_, c(col::SURF), 0);
    moon_cut_ = box(sun_, 3, -1, SUN_D - 5, SUN_D - 5, col::SURF); // la sombra que hace la media luna
    lv_obj_set_style_radius(moon_cut_, LV_RADIUS_CIRCLE, 0);
    daylight_ = label(top, &tfield_font_14b, col::AMBER, "");
    dl_unit_ = label(top, &tfield_font_12, col::INK2, "");
    rise_ = label(top, &tfield_font_12, col::INK2, "");
    set_ = label(top, &tfield_font_12, col::INK2, "");
    lv_obj_set_width(set_, BAR_W);
    lv_obj_set_style_text_align(set_, LV_TEXT_ALIGN_RIGHT, 0);
    // columna 3: nodo propio, batería y GPS
    name_ = label(top, &tfield_font_12b, col::INK, "");
    ui::align(name_, LV_ALIGN_TOP_RIGHT, -6, 3);
    gps_ = label(top, &tfield_font_12b, col::INK, "");
    ui::align(gps_, LV_ALIGN_TOP_RIGHT, -6, 24);
    for (lv_obj_t *&d : gps_dots_) { // GPS buscando: se encienden por turno junto a "GPS"
        d = box(top, 0, 0, 4, 4, col::LINE);
        lv_obj_set_style_radius(d, LV_RADIUS_CIRCLE, 0);
        show(d, false);
    }
    search_timer_ = lv_timer_create([](lv_timer_t *t) { static_cast<HomeScreen *>(lv_timer_get_user_data(t))->search_tick(); },
                                    250, this);
    lv_timer_pause(search_timer_);
    bat_pct_ = label(top, &tfield_font_12b, col::INK, "");
    bat_ = battery(top, 0, 0);
    // el candado: tocarlo bloquea la pantalla (con la bola: mantenerla 1 s)
    lock_btn_ = box(top, 0, 0, 26, 22, col::SURF);
    lv_obj_set_style_bg_opa(lock_btn_, LV_OPA_TRANSP, 0);
    lv_obj_add_flag(lock_btn_, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_t *lk = lv_image_create(lock_btn_);
    lv_image_set_src(lk, &tfield_picto_lock);
    lv_obj_set_style_image_recolor(lk, c(col::INK2), 0);
    lv_obj_set_style_image_recolor_opa(lk, LV_OPA_COVER, 0);
    lv_obj_remove_flag(lk, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_center(lk);
    lv_obj_add_event_cb(
        lock_btn_, [](lv_event_t *e) { static_cast<HomeScreen *>(lv_event_get_user_data(e))->app_->lock(); },
        LV_EVENT_CLICKED, this);
    ui::align_to(lock_btn_, name_, LV_ALIGN_OUT_LEFT_MID, -2, 0);

    // --- 1 Mensajes
    lv_obj_t *msg = tile(0, GAP, ROW1_Y, LEFT_W, ROW1_H, col::BLUE, "1", tr("Mensajes"), &chat_badge_);
    chat_list_ = box(msg, 0, 0, LEFT_W - 2, ROW1_H - BAND_H - 1, col::SURF);
    lv_obj_set_style_bg_opa(chat_list_, LV_OPA_TRANSP, 0);
    lv_obj_add_flag(chat_list_, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scrollbar_mode(chat_list_, LV_SCROLLBAR_MODE_ACTIVE);
    lv_obj_set_flex_flow(chat_list_, LV_FLEX_FLOW_COLUMN);

    // --- 2 Equipo
    lv_obj_t *team = tile(1, RIGHT_X, ROW1_Y, RIGHT_W, ROW1_H, col::PURPLE, "2", tr("Equipo"), &team_count_);
    team_list_ = box(team, 0, 0, RIGHT_W - 2, ROW1_H - BAND_H - 1, col::SURF);
    lv_obj_set_style_bg_opa(team_list_, LV_OPA_TRANSP, 0);
    lv_obj_add_flag(team_list_, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scrollbar_mode(team_list_, LV_SCROLLBAR_MODE_ACTIVE);
    lv_obj_set_flex_flow(team_list_, LV_FLEX_FLOW_COLUMN);
    // sin equipo todavía (primer encendido): cómo armarlo
    team_empty_ = label(team, &tfield_font_12, col::INK2, tr("Sin equipo todav\xC3\xAD" "a.\nM\xC3\xA1rcalo en Equipo \xE2\x80\xBA Toda la red \xE2\x80\xBA ficha del nodo."));
    lv_obj_set_pos(team_empty_, 5, 4);
    lv_obj_set_width(team_empty_, RIGHT_W - 12);
    lv_label_set_long_mode(team_empty_, LV_LABEL_LONG_MODE_WRAP);
    show(team_empty_, false);

    // --- Respuestas rápidas (máximo QUICK_MAX_CHARS: caben completas en el botón)
    lv_obj_t *q = box(screen, GAP, ROW2_Y, LEFT_W, ROW2_H, col::SURF);
    lv_obj_set_style_radius(q, 4, 0);
    border(q, col::BLUE, 1);
    quick_label_ = label(q, &tfield_font_12b, col::INK2, tr("Elige un chat para responder"));
    lv_obj_set_pos(quick_label_, 5, 2);
    lv_obj_set_size(quick_label_, LEFT_W - 10, 14);
    lv_label_set_long_mode(quick_label_, LV_LABEL_LONG_MODE_DOTS);
    for (int i = 0; i < 4; i++) {
        int32_t x = (i % 2) ? 98 : 2, y = (i / 2) ? 47 : 18, w = 94;
        chips_[i] = button(q, x, y, w, 26, col::SURF, col::BLUE, nullptr);
        lv_obj_set_style_bg_color(chips_[i], c(col::BLUE), LV_STATE_PRESSED);
        lv_obj_set_style_border_color(chips_[i], c(col::LINE), LV_STATE_DISABLED);
        chip_labels_[i] = label(chips_[i], &tfield_font_12b, col::BLUE, "");
        lv_obj_set_size(chip_labels_[i], w - 4, 14);
        lv_obj_set_style_text_align(chip_labels_[i], LV_TEXT_ALIGN_CENTER, 0);
        lv_label_set_long_mode(chip_labels_[i], LV_LABEL_LONG_MODE_DOTS);
        lv_obj_center(chip_labels_[i]);
        lv_obj_set_style_text_color(chip_labels_[i], c(col::SURF), LV_STATE_PRESSED);
        lv_obj_add_event_cb(chips_[i], on_chip, LV_EVENT_CLICKED, this);
    }

    // --- 3 Mapa: ficha entera; avisa si hay una ruta grabándose
    lv_obj_t *map = button(screen, RIGHT_X, ROW2_Y, MAP_W, ROW2_H, col::GREEN, 0, nullptr);
    lv_obj_set_style_radius(map, 4, 0);
    lv_obj_set_style_bg_color(map, c(col::GREEN_DK), LV_STATE_PRESSED);
    num_square(map, 4, 4, "3", col::GREEN);
    picto_img(map, 2, (MAP_W - 28) / 2, 13, col::SURF);
    lv_obj_t *ml = label(map, &tfield_font_12b, col::SURF, tr("Mapa"));
    ui::align(ml, LV_ALIGN_TOP_MID, 0, 42);
    rec_label_ = label(map, &tfield_font_12, col::SURF, tr("Grabando"));
    ui::align(rec_label_, LV_ALIGN_TOP_MID, 0, 58);
    rec_dot_ = box(map, MAP_W - 13, 4, 9, 9, col::RED);
    lv_obj_set_style_radius(rec_dot_, LV_RADIUS_CIRCLE, 0);
    border(rec_dot_, col::SURF, 2);
    show(rec_label_, false);
    show(rec_dot_, false);
    lv_obj_set_user_data(map, (void *)(intptr_t)2);
    lv_obj_add_event_cb(map, on_tab, LV_EVENT_CLICKED, this);
    tabs_[2] = map;

    // --- 4 Ajustes
    int32_t side_h = (ROW2_H - GAP) / 2;
    lv_obj_t *set = button(screen, SIDE_X, ROW2_Y, SIDE_W, side_h, col::SLATE, 0, nullptr);
    lv_obj_set_style_radius(set, 4, 0);
    lv_obj_set_style_bg_color(set, c(col::SLATE_DK), LV_STATE_PRESSED);
    num_square(set, 4, 3, "4", col::SLATE);
    picto_img(set, 3, SIDE_W - 21, 2, col::SURF);
    lv_obj_t *sl = label(set, &tfield_font_12b, col::SURF, tr("Ajustes"));
    ui::align(sl, LV_ALIGN_TOP_MID, 0, 20);
    lv_obj_set_user_data(set, (void *)(intptr_t)3);
    lv_obj_add_event_cb(set, on_tab, LV_EVENT_CLICKED, this);
    tabs_[3] = set;

    // --- SOS: mantener 2 s
    sos_ = hold_button(screen, SIDE_X, ROW2_Y + side_h + GAP, SIDE_W, ROW2_H - side_h - GAP, col::RED, 0x7A1712,
                       col::SURF, "SOS", 2000, [](void *u) { static_cast<App *>(u)->trigger_sos(); }, app, nullptr);
    lv_obj_set_style_radius(sos_, 4, 0);
    rebuild_focus();
    refresh_chips();
}

// "HH:MM" → minutos desde medianoche (-1 si no viene)
static int hhmm_min(const std::string &s)
{
    if (s.size() < 5 || s[2] != ':')
        return -1;
    return std::atoi(s.substr(0, 2).c_str()) * 60 + std::atoi(s.substr(3, 2).c_str());
}

void HomeScreen::set_status(const Status &s)
{
    char buf[32];
    if (s.epoch) // sin hora (aún sin GPS ni red): no inventar "00:00"
        snprintf(buf, sizeof(buf), "%02u:%02u", s.hour, s.minute);
    else
        snprintf(buf, sizeof(buf), "--:--");
    set_text(clock_, buf);
    set_text(date_, s.day.empty() ? std::string() : s.day + " " + s.month);

    // Luz o noche que queda, y debajo su barra: de día va de la salida a la puesta del sol
    // (ámbar lo que queda); de noche, de la puesta a la salida (color de Ajustes lo que queda).
    // Gris lo que ya pasó; la marca es la hora actual.
    int rise = hhmm_min(s.sunrise), set = hhmm_min(s.sunset), now = s.hour * 60 + s.minute;
    bool sun = s.daylight_min >= 0 && s.epoch && rise >= 0 && set > rise;
    bool day = s.daylight_min > 0;
    int32_t span = 0, left = 0; // minutos del tramo (día o noche) y los que quedan
    if (sun && day) {
        span = set - rise;
        left = s.daylight_min;
    } else if (sun) {
        span = 1440 - set + rise;
        left = now >= set ? 1440 - now + rise : rise - now;
        left = LV_CLAMP(0, left, span);
    }
    // sin posición todavía y el GPS encendido: la cúpula sin luz, que un satélite cruza
    bool searching = s.gps_on && !s.gps_fix;
    search_sky_ = !sun && s.daylight_min < 0 && searching;
    if (sun) {
        set_text(daylight_, format_daylight(left));
        set_color(daylight_, day ? col::AMBER : col::SLATE);
        set_text(dl_unit_, day ? tr("de luz") : tr("de noche"));
        set_text(rise_, day ? s.sunrise : s.sunset); // extremos del tramo
        set_text(set_, day ? s.sunset : s.sunrise);
    } else if (search_sky_) {
        set_text(daylight_, "GPS");
        set_color(daylight_, col::INK2);
        set_text(dl_unit_, tr("buscando"));
    } else {
        set_text(daylight_, s.daylight_min == 0 ? tr("Noche") : tr("Sin posici\xC3\xB3n"));
        set_color(daylight_, col::INK2);
        ui::align(daylight_, LV_ALIGN_TOP_MID, SKY_CX - SCREEN_W / 2, 11); // sin dibujo: al medio
        sky_mode_ = -1; // lo que vuelva a dibujarse se ubica de nuevo
    }
    for (lv_obj_t *o : {sky_, horizon_, sun_, dl_unit_})
        show(o, sun || search_sky_);
    for (lv_obj_t *o : {rise_, set_})
        show(o, sun);
    if (sun)
        place_sky(day, span, left);
    else if (search_sky_)
        place_search();

    set_text(name_, s.short_name);
    ui::align_to(lock_btn_, name_, LV_ALIGN_OUT_LEFT_MID, -2, 0);
    // GPS: "GPS 9" con posición; buscando, "GPS" y tres puntos que se encienden por turno;
    // apagado en Ajustes, "GPS --"
    snprintf(buf, sizeof(buf), s.gps_fix ? "GPS %u" : searching ? "GPS" : "GPS --", s.sats);
    set_text(gps_, buf);
    set_color(gps_, searching ? col::INK2 : col::INK);
    ui::align(gps_, LV_ALIGN_TOP_RIGHT, searching ? -6 - 20 : -6, 24);
    for (int k = 0; k < 3; k++) {
        show(gps_dots_[k], searching);
        if (searching)
            ui::align_to(gps_dots_[k], gps_, LV_ALIGN_OUT_RIGHT_MID, 4 + k * 6, 1);
    }
    if (searching && lv_timer_get_paused(search_timer_)) {
        search_step_ = 0;
        search_tick();
        lv_timer_resume(search_timer_);
    } else if (!searching)
        lv_timer_pause(search_timer_);
    if (charging(s.battery)) // enchufada: solo el rayo
        set_text(bat_pct_, "");
    else if (s.battery >= 0) {
        snprintf(buf, sizeof(buf), "%d%%", s.battery);
        set_text(bat_pct_, buf);
    } else
        set_text(bat_pct_, "--");
    battery_set(bat_, s.battery, col::INK);
    ui::align_to(bat_pct_, gps_, LV_ALIGN_OUT_LEFT_MID, -6, 0);
    if (charging(s.battery))
        ui::align_to(bat_, gps_, LV_ALIGN_OUT_LEFT_MID, -6, 0);
    else
        ui::align_to(bat_, bat_pct_, LV_ALIGN_OUT_LEFT_MID, -3, 0);
    set_color(bat_pct_, battery_ink(s.battery, col::INK));
}

// Ubica el arco, el sol (o la luna) y los textos. De día una cúpula sobre el horizonte, de la
// salida (izquierda) a la puesta; de noche un valle bajo él, de la puesta a la salida. Ámbar (o
// el color de Ajustes) lo que queda; gris lo que pasó.
void HomeScreen::place_sky(bool day, int32_t span, int32_t left)
{
    static const float HALF = std::asin((float)SKY_HALF / SKY_R) * 180.0f / 3.14159265f; // grados
    int mode = day ? 1 : 0;
    int32_t hz = day ? DAY_HZ : NIGHT_HZ;
    int32_t cy = day ? hz - SKY_RISE + SKY_R : hz + SKY_RISE - SKY_R; // centro del círculo
    float a0 = day ? 270.0f - HALF : 90.0f + HALF;                 // extremo izquierdo
    float a1 = day ? 270.0f + HALF : 90.0f - HALF;                 // extremo derecho
    if (mode != sky_mode_) {
        sky_mode_ = mode;
        lv_obj_set_pos(sky_, SKY_CX - SKY_R, cy - SKY_R);
        if (day)
            lv_arc_set_bg_angles(sky_, (int32_t)a0, (int32_t)a1 + 1);
        else
            lv_arc_set_bg_angles(sky_, (int32_t)a1, (int32_t)a0 + 1);
        lv_obj_set_style_arc_color(sky_, c(day ? col::AMBER : col::SLATE), LV_PART_INDICATOR);
        lv_obj_set_y(horizon_, hz);
        set_bg(sun_, day ? col::AMBER : col::SLATE);
        show(moon_cut_, !day);
        // textos: de día el número dentro de la cúpula y debajo "06:28  de luz  20:26";
        // de noche "20:26  de noche  06:28" arriba y el número dentro del valle
        int32_t row = day ? 25 : 0;
        lv_obj_set_pos(rise_, BAR_X, row);
        lv_obj_set_pos(set_, BAR_X, row);
        ui::align(dl_unit_, LV_ALIGN_TOP_MID, SKY_CX - SCREEN_W / 2, row);
        ui::align(daylight_, LV_ALIGN_TOP_MID, SKY_CX - SCREEN_W / 2, day ? 8 : 14);
    }
    float f = span > 0 ? 1.0f - (float)LV_CLAMP(0, left, span) / span : 0.0f; // fracción que pasó
    float a = a0 + f * (a1 - a0);
    if (day)
        lv_arc_set_angles(sky_, (int32_t)a, (int32_t)a1 + 1);
    else
        lv_arc_set_angles(sky_, (int32_t)a1, (int32_t)a + 1);
    put_sun(day, f);
}

void HomeScreen::put_sun(bool day, float f)
{
    static const float HALF = std::asin((float)SKY_HALF / SKY_R) * 180.0f / 3.14159265f;
    int32_t hz = day ? DAY_HZ : NIGHT_HZ;
    int32_t cy = day ? hz - SKY_RISE + SKY_R : hz + SKY_RISE - SKY_R;
    float a0 = day ? 270.0f - HALF : 90.0f + HALF, a1 = day ? 270.0f + HALF : 90.0f - HALF;
    float rad = (a0 + f * (a1 - a0)) * 3.14159265f / 180.0f;
    int32_t sx = SKY_CX + (int32_t)std::lround(SKY_R * std::cos(rad));
    int32_t sy = cy + (int32_t)std::lround(SKY_R * std::sin(rad));
    lv_obj_set_pos(sun_, sx - SUN_D / 2, sy - SUN_D / 2);
}

// GPS buscando, sin posición todavía: la cúpula del día sin luz (todo gris), "GPS" dentro y
// "buscando" bajo el horizonte; el satélite (color del GPS) la cruza (search_tick)
void HomeScreen::place_search()
{
    if (sky_mode_ == 2)
        return;
    sky_mode_ = -1;
    place_sky(true, 1, 1); // la geometría y los textos del día
    sky_mode_ = 2;         // el próximo place_sky vuelve a poner sus colores
    lv_obj_set_style_arc_color(sky_, c(col::LINE), LV_PART_INDICATOR);
    set_bg(sun_, col::GPS);
    put_sun(true, 0.08f + 0.84f * (float)(search_step_ % 24) / 23.0f);
}

// cada 1/4 s mientras busca: los puntos cambian cada 1/2 s; el satélite cruza en 6 s
void HomeScreen::search_tick()
{
    int lit = (int)((search_step_ / 2) % 3);
    for (int k = 0; k < 3; k++)
        set_bg(gps_dots_[k], k == lit ? col::GPS : col::LINE);
    if (search_sky_ && sky_mode_ == 2)
        put_sun(true, 0.08f + 0.84f * (float)(search_step_ % 24) / 23.0f);
    search_step_++;
}

void HomeScreen::release()
{
    if (search_timer_) {
        lv_timer_delete(search_timer_);
        search_timer_ = nullptr;
    }
}

void HomeScreen::set_recording(bool on)
{
    show(rec_label_, on);
    show(rec_dot_, on);
}

void HomeScreen::set_team(const std::vector<TeamNode> &team)
{
    char buf[32];
    snprintf(buf, sizeof(buf), "%u", (unsigned)team.size());
    set_text(team_count_, team.empty() ? "" : buf);

    // Crear o eliminar filas solo si cambia la cantidad.
    int32_t rw = RIGHT_W - 2;
    while (team_rows_.size() < team.size()) {
        TeamRow r{};
        r.row = button(team_list_, 0, 0, rw, ROW_H, col::SURF, 0, nullptr);
        lv_obj_set_style_radius(r.row, 0, 0);
        border(r.row, col::LINE2, 1, LV_BORDER_SIDE_BOTTOM);
        lv_obj_set_style_bg_color(r.row, c(col::BG), LV_STATE_PRESSED);
        lv_obj_add_event_cb(
            r.row, [](lv_event_t *e) { // abre la ficha del nodo
                auto *self = static_cast<HomeScreen *>(lv_event_get_user_data(e));
                uint32_t num = (uint32_t)(uintptr_t)lv_obj_get_user_data((lv_obj_t *)lv_event_get_current_target(e));
                self->app_->show_node(num);
            },
            LV_EVENT_CLICKED, this);
        // renglón 1: color · nombre ……… señal · batería %
        r.dot = box(r.row, 4, 5, 7, 7, col::INK);
        lv_obj_set_style_radius(r.dot, LV_RADIUS_CIRCLE, 0);
        r.name = label(r.row, &tfield_font_12b, col::INK, "");
        lv_obj_set_pos(r.name, 14, 1);
        lv_obj_set_size(r.name, 34, 14);
        lv_label_set_long_mode(r.name, LV_LABEL_LONG_MODE_CLIP);
        r.pct = label(r.row, &tfield_font_12, col::INK, "");
        r.bat = battery(r.row, 0, 0);
        r.bars = signal_bars(r.row, 0, 0);
        // renglón 2: distancia y rumbo · desnivel
        r.dist = label(r.row, &tfield_font_12b, col::INK, "");
        lv_obj_set_pos(r.dist, 4, 16);
        r.arrow = lv_image_create(r.row); // hacia dónde está, girada según el rumbo
        lv_image_set_src(r.arrow, &tfield_picto_arrow);
        lv_image_set_pivot(r.arrow, 10, 10);
        lv_image_set_scale(r.arrow, 150); // 20 px → 12 px
        lv_obj_set_style_image_recolor_opa(r.arrow, LV_OPA_COVER, 0);
        r.alt = label(r.row, &tfield_font_12, col::INK, "");
        r.heard = nullptr;
        team_rows_.push_back(r);
    }
    while (team_rows_.size() > team.size()) {
        lv_obj_delete(team_rows_.back().row);
        team_rows_.pop_back();
    }
    show(team_empty_, team.empty());

    for (size_t i = 0; i < team.size(); i++) {
        const TeamNode &n = team[i];
        TeamRow &r = team_rows_[i];
        lv_obj_set_user_data(r.row, (void *)(uintptr_t)n.num);
        set_bg(r.row, n.stale ? col::AMBER_BG : col::SURF); // sin noticias hace rato: ámbar
        set_bg(r.dot, n.color);
        set_text(r.name, n.name);
        set_color(r.name, n.stale ? col::AMBER : col::INK);
        if (charging(n.battery)) // enchufado: solo el rayo
            set_text(r.pct, "");
        else if (n.battery >= 0) {
            snprintf(buf, sizeof(buf), "%d%%", n.battery);
            set_text(r.pct, buf);
        } else
            set_text(r.pct, "--");
        bool bat_old = battery_old(n); // de hace rato: en gris
        battery_set(r.bat, n.battery, col::INK, bat_old);
        ui::align(r.pct, LV_ALIGN_TOP_RIGHT, -4, 1);
        if (charging(n.battery))
            ui::align(r.bat, LV_ALIGN_TOP_RIGHT, -4, 3);
        else
            ui::align_to(r.bat, r.pct, LV_ALIGN_OUT_LEFT_MID, -2, 1);
        ui::align_to(r.bars, r.bat, LV_ALIGN_OUT_LEFT_MID, -4, charging(n.battery) ? 0 : -1);
        set_color(r.pct, bat_old ? col::MUTED : battery_ink(n.battery, col::INK));
        signal_set(r.bars, n.stale ? 0 : n.signal, n.stale ? 0xE3D3B5 : col::LINE);
        if (n.dist_m >= 0)
            set_text(r.dist, format_distance(n.dist_m));
        else
            set_text(r.dist, tr("sin posici\xC3\xB3n"));
        show(r.arrow, n.dist_m >= 0);
        if (n.dist_m >= 0) {
            int32_t rot = (int32_t)(((n.bearing_deg % 360) + 360) % 360) * 10;
            if (lv_image_get_rotation(r.arrow) != rot)
                lv_image_set_rotation(r.arrow, rot);
            uint32_t ac = n.stale ? col::AMBER : n.color;
            if (lv_color_to_u32(lv_obj_get_style_image_recolor(r.arrow, LV_PART_MAIN)) != lv_color_to_u32(c(ac)))
                lv_obj_set_style_image_recolor(r.arrow, c(ac), 0); // solo si cambia (redibuja)
            ui::align_to(r.arrow, r.dist, LV_ALIGN_OUT_RIGHT_MID, -2, 0);
        }
        set_text(r.alt, n.has_alt && n.dist_m >= 0 ? format_alt_diff(n.alt_diff_m) : "");
        ui::align_to(r.alt, n.dist_m >= 0 ? r.arrow : r.dist, LV_ALIGN_OUT_RIGHT_MID, n.dist_m >= 0 ? -2 : 4, 0);
    }
    rebuild_focus();
}

void HomeScreen::set_chats(const std::vector<Chat> &chats)
{
    // con el teclado sobre un chat, el foco sigue a ese chat aunque cambie de lugar
    std::string focus_id;
    lv_obj_t *f = lv_group_get_focused(group);
    for (size_t i = 0; i < chat_rows_.size() && i < chats_.size(); i++)
        if (chat_rows_[i].row == f)
            focus_id = chats_[i].id;
    // recordar el chat elegido por id
    std::string sel_id = (selected_ >= 0 && selected_ < (int)chats_.size()) ? chats_[selected_].id : "";
    chats_ = chats;
    selected_ = -1;
    for (size_t i = 0; i < chats_.size(); i++)
        if (chats_[i].id == sel_id)
            selected_ = (int)i;

    unsigned unread = 0;
    for (auto &ch : chats_)
        unread += ch.unread ? 1 : 0;
    char buf[24];
    if (unread)
        snprintf(buf, sizeof(buf), unread == 1 ? tr("1 nuevo") : tr("%u nuevos"), unread);
    else
        buf[0] = 0;
    set_text(chat_badge_, buf);

    int32_t cw = LEFT_W - 2;
    while (chat_rows_.size() < chats_.size()) {
        ChatRow r{};
        r.row = button(chat_list_, 0, 0, cw, ROW_H, col::SURF, 0, nullptr);
        lv_obj_set_style_radius(r.row, 0, 0);
        border(r.row, col::LINE2, 1, LV_BORDER_SIDE_BOTTOM);
        r.dot = box(r.row, 5, 5, 6, 6, col::BLUE);
        lv_obj_set_style_radius(r.dot, LV_RADIUS_CIRCLE, 0);
        r.name = label(r.row, &tfield_font_12b, col::INK, "");
        lv_obj_set_pos(r.name, 14, 1);
        r.tag = label(r.row, &tfield_font_12, col::INK2, "");
        r.time = label(r.row, &tfield_font_12, col::INK2, "");
        ui::align(r.time, LV_ALIGN_TOP_RIGHT, -5, 1);
        r.preview = label(r.row, &tfield_font_12, col::INK, "");
        lv_obj_set_pos(r.preview, 5, 16);
        lv_obj_set_size(r.preview, cw - 10, 14);
        lv_label_set_long_mode(r.preview, LV_LABEL_LONG_MODE_DOTS);
        lv_obj_set_user_data(r.row, (void *)(intptr_t)chat_rows_.size());
        lv_obj_add_event_cb(r.row, on_chat, LV_EVENT_CLICKED, this);
        chat_rows_.push_back(r);
    }
    while (chat_rows_.size() > chats_.size()) {
        lv_obj_delete(chat_rows_.back().row);
        chat_rows_.pop_back();
    }
    rebuild_focus();
    for (size_t i = 0; i < chats_.size(); i++) {
        const Chat &ch = chats_[i];
        ChatRow &r = chat_rows_[i];
        set_text(r.name, ch.name);
        set_text(r.tag, ch.is_channel ? tr("canal") : tr("directo"));
        ui::align_to(r.tag, r.name, LV_ALIGN_OUT_RIGHT_BOTTOM, 4, 0);
        set_text(r.time, ch.time);
        set_text(r.preview, ch.preview);
        restyle_chat_row((int)i);
    }
    if (!focus_id.empty())
        for (size_t i = 0; i < chats_.size(); i++)
            if (chats_[i].id == focus_id && lv_group_get_focused(group) != chat_rows_[i].row)
                lv_group_focus_obj(chat_rows_[i].row);
    refresh_chips();
}

// Orden de foco con teclado/trackball: chats → respuestas → fichas 1-4 → equipo → SOS.
// (lo más usado es responder; ↑ desde el primer chat llega al SOS, el último)
void HomeScreen::rebuild_focus()
{
    std::vector<lv_obj_t *> objs;
    for (auto &r : chat_rows_)
        objs.push_back(r.row);
    for (auto *chip : chips_)
        objs.push_back(chip);
    for (auto *tab : tabs_)
        objs.push_back(tab);
    for (auto &r : team_rows_)
        objs.push_back(r.row);
    objs.push_back(sos_);
    regroup(group, objs);
}

void HomeScreen::restyle_chat_row(int i)
{
    ChatRow &r = chat_rows_[i];
    const Chat &ch = chats_[i];
    bool on = i == selected_;
    uint32_t fg = on ? col::SURF : col::INK, fg2 = on ? col::SURF : col::INK2;
    set_bg(r.row, on ? col::BLUE : col::SURF);
    set_border_color(r.row, on ? col::BLUE : col::LINE2);
    set_color(r.name, fg);
    set_color(r.tag, fg2);
    set_color(r.time, fg2);
    set_color(r.preview, fg);
    set_font(r.preview, ch.unread ? &tfield_font_12b : &tfield_font_12);
    set_bg(r.dot, on ? col::SURF : col::BLUE);
    show(r.dot, ch.unread);
}

void HomeScreen::set_quick(const QuickReplies &q)
{
    quick_ = q;
    for (int i = 0; i < 4; i++)
        set_text(chip_labels_[i], q.text[i].empty() ? tr("(vac\xC3\xAD" "a)") : q.text[i]);
    refresh_chips();
}

void HomeScreen::select_chat(int index)
{
    int prev = selected_;
    selected_ = (index == selected_) ? -1 : index;
    sent_shown_ = false;
    if (prev >= 0 && prev < (int)chat_rows_.size())
        restyle_chat_row(prev);
    if (selected_ >= 0)
        restyle_chat_row(selected_);
    refresh_chips();
}

void HomeScreen::refresh_chips()
{
    bool on = selected_ >= 0 && selected_ < (int)chats_.size();
    for (int i = 0; i < 4; i++) {
        bool enabled = on && !quick_.text[i].empty();
        if (enabled)
            lv_obj_remove_state(chips_[i], LV_STATE_DISABLED);
        else
            lv_obj_add_state(chips_[i], LV_STATE_DISABLED);
        set_color(chip_labels_[i], enabled ? col::BLUE : col::MUTED);
    }
    if (sent_shown_)
        return;
    if (on) {
        const Chat &ch = chats_[selected_];
        set_text(quick_label_, tr("Responder a ") + ch.name + (ch.is_channel ? tr(" (canal):") : ":"));
        set_color(quick_label_, col::BLUE);
    } else {
        set_text(quick_label_, tr("Elige un chat para responder"));
        set_color(quick_label_, col::INK2);
    }
}

void HomeScreen::clear_sent()
{
    sent_shown_ = false;
    refresh_chips();
}

std::string HomeScreen::selected_id() const
{
    return (selected_ >= 0 && selected_ < (int)chats_.size()) ? chats_[selected_].id : "";
}

void HomeScreen::notify_sent(const std::string &to, const std::string &text)
{
    sent_shown_ = true;
    set_text(quick_label_, tr("Enviado a ") + to + ": \xC2\xAB" + text + "\xC2\xBB");
    set_color(quick_label_, col::GREEN);
}

void HomeScreen::on_chat(lv_event_t *e)
{
    auto *self = static_cast<HomeScreen *>(lv_event_get_user_data(e));
    lv_obj_t *row = static_cast<lv_obj_t *>(lv_event_get_current_target(e));
    self->select_chat((int)(intptr_t)lv_obj_get_user_data(row));
}

void HomeScreen::on_chip(lv_event_t *e)
{
    auto *self = static_cast<HomeScreen *>(lv_event_get_user_data(e));
    lv_obj_t *chip = static_cast<lv_obj_t *>(lv_event_get_current_target(e));
    if (self->selected_ < 0 || lv_obj_has_state(chip, LV_STATE_DISABLED))
        return;
    for (int i = 0; i < 4; i++) {
        if (self->chips_[i] == chip) {
            Chat ch = self->chats_[self->selected_];
            std::string text = self->quick_.text[i];
            self->app_->send(ch.id, text);
            self->notify_sent(ch.name, text);
        }
    }
}

void HomeScreen::on_tab(lv_event_t *e)
{
    auto *self = static_cast<HomeScreen *>(lv_event_get_user_data(e));
    lv_obj_t *tab = static_cast<lv_obj_t *>(lv_event_get_current_target(e));
    int i = (int)(intptr_t)lv_obj_get_user_data(tab);
    self->app_->show(TARGETS[i]);
}

} // namespace tfield
