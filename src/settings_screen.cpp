// Pantalla de ajustes: arriba los modos (Terreno, Ahorro, Noche, Campamento: un toque cambia
// varios ajustes) y abajo "Configuración", con una página por sección.
// Cada fila es un interruptor, una opción (‹ valor ›), un texto o una acción.
// Las opciones que dependen de "mi equipo" llevan una barra del color de Equipo a la izquierda.
#include "tfield/version.h"
#include "tfield/app.h"
#include "tfield/i18n.h"
#include "tfield/format.h"
#include "tfield/ui.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <utility>

// pictogramas (fonts/tfield_pictos.c, C): fuera del namespace
LV_IMAGE_DECLARE(tfield_picto_settings);
LV_IMAGE_DECLARE(tfield_picto_sun);
LV_IMAGE_DECLARE(tfield_picto_locate14);
LV_IMAGE_DECLARE(tfield_picto_mail);
LV_IMAGE_DECLARE(tfield_picto_map14);
LV_IMAGE_DECLARE(tfield_picto_lock);
LV_IMAGE_DECLARE(tfield_picto_sos);
LV_IMAGE_DECLARE(tfield_picto_badge);
LV_IMAGE_DECLARE(tfield_picto_antenna);
LV_IMAGE_DECLARE(tfield_picto_walk);
LV_IMAGE_DECLARE(tfield_picto_battery);
LV_IMAGE_DECLARE(tfield_picto_moon);
LV_IMAGE_DECLARE(tfield_picto_tent);
LV_IMAGE_DECLARE(tfield_picto_sat24);

namespace tfield {

using namespace ui;

static constexpr int32_t HEAD_H = 22; // franja del color de Ajustes
static constexpr int32_t BODY_H = SCREEN_H - HEAD_H;
static constexpr int32_t MODE_W = 156, MODE_H = 62;
static constexpr int32_t TILE_W = 77, TILE_H = 25;

// Modos: nombre, pictograma y color. Sus valores están en Settings::modes (se cambian
// manteniendo apretado el modo). Si algo se cambia a mano, ninguno calza y el modo queda
// "personalizado" (no se guarda aparte: se deduce de los ajustes).
struct Mode {
    const char *name;
    const lv_image_dsc_t *icon;
    uint32_t color;
};
static const Mode MODES[MODE_COUNT] = {
    {"Terreno", &tfield_picto_walk, col::GREEN},
    {"Ahorro", &tfield_picto_battery, col::AMBER},
    {"Noche", &tfield_picto_moon, col::PURPLE},
    {"Campamento", &tfield_picto_tent, col::BLUE},
};

static bool mode_matches(const ModeValues &m, const Settings &s)
{
    return s.brightness == m.brightness && s.screen_off_s == m.screen_off_s && s.kbd_light == m.kbd_light &&
           (m.theme < 0 || s.theme == m.theme) && s.pos_smart == m.pos_smart && s.pos_every_s == m.pos_every_s &&
           s.track_every_s == m.track_every_s && s.bat_every_s == m.bat_every_s;
}

static void mode_apply(const ModeValues &m, Settings &s)
{
    s.brightness = m.brightness;
    s.screen_off_s = m.screen_off_s;
    s.kbd_light = m.kbd_light;
    if (m.theme >= 0)
        s.theme = (uint8_t)m.theme;
    s.pos_smart = m.pos_smart;
    s.pos_every_s = m.pos_every_s;
    s.track_every_s = m.track_every_s;
    s.bat_every_s = m.bat_every_s;
}

static int mode_in_use(const Settings &s)
{
    for (int i = 0; i < MODE_COUNT; i++)
        if (mode_matches(s.modes[i], s))
            return i;
    return -1;
}

static const lv_image_dsc_t *section_icon(int i)
{
    // todos de 14 px: así el texto queda a la misma distancia en cada botón
    static const lv_image_dsc_t *ic[SettingsScreen::S_COUNT] = {&tfield_picto_sun,   &tfield_picto_locate14, &tfield_picto_mail,
                                                                &tfield_picto_map14, &tfield_picto_lock,     &tfield_picto_sos,
                                                                &tfield_picto_badge, &tfield_picto_antenna};
    return ic[i];
}
static const uint32_t SECTION_COLORS[SettingsScreen::S_COUNT] = {col::AMBER, col::GPS,   col::BLUE,  col::GREEN,
                                                                 col::PURPLE, col::RED, col::SLATE, 0x5F5E5A};

static lv_obj_t *picto(lv_obj_t *parent, const lv_image_dsc_t *src, uint32_t color)
{
    lv_obj_t *img = lv_image_create(parent);
    lv_image_set_src(img, src);
    lv_obj_set_style_image_recolor(img, c(color), 0);
    lv_obj_set_style_image_recolor_opa(img, LV_OPA_COVER, 0);
    lv_obj_remove_flag(img, LV_OBJ_FLAG_CLICKABLE);
    return img;
}

static const char *SECTION_NAMES[SettingsScreen::S_COUNT] = {
    "Pantalla", "GPS y posici\xC3\xB3n", "Mensajes", "Mapa y puntos", "Canal privado", "SOS", "Nodo y hora", "Radio"};
// en Configuración, nombres cortos (76 px por botón)
static const char *TILE_NAMES[SettingsScreen::S_COUNT] = {"Pantalla", "GPS", "Mensajes", "Mapa", "Canal", "SOS",
                                                          "Nodo", "Radio"};

// ------------------------------------------------------------ ayudas
// siguiente/anterior de una lista ordenada; si el valor actual no está (p. ej. 70 %), el
// paso lleva al vecino más cercano en esa dirección (70 → 80 o 70 → 60)
template <typename T> static T pick(const std::vector<T> &v, T cur, int dir, bool wrap)
{
    int n = (int)v.size();
    for (int k = 0; k < n; k++)
        if (v[k] == cur) {
            int j = k + dir;
            j = wrap ? ((j % n) + n) % n : std::clamp(j, 0, n - 1);
            return v[j];
        }
    if (dir > 0) {
        for (int k = 0; k < n; k++)
            if (v[k] > cur)
                return v[k];
        return wrap ? v[0] : v[n - 1];
    }
    for (int k = n - 1; k >= 0; k--)
        if (v[k] < cur)
            return v[k];
    return wrap ? v[n - 1] : v[0];
}

static std::string secs_text(uint32_t s)
{
    if (s == 0)
        return tr("Nunca");
    if (s < 60)
        return std::to_string(s) + tr(" s");
    if (s < 3600)
        return std::to_string(s / 60) + tr(" min");
    return std::to_string(s / 3600) + tr(" h");
}

static std::string pct(int v) { return std::to_string(v) + " %"; }

// Las dos líneas de un modo en su tarjeta: lo que más lo distingue
static std::string mode_line1(const ModeValues &m)
{
    char b[80];
    if (m.theme == 1)
        std::snprintf(b, sizeof(b), tr("tema oscuro \xC2\xB7 brillo %d %%"), m.brightness);
    else if (m.theme == 2)
        std::snprintf(b, sizeof(b), tr("tema auto \xC2\xB7 brillo %d %%"), m.brightness);
    else if (m.screen_off_s == 0)
        std::snprintf(b, sizeof(b), tr("brillo %d %% \xC2\xB7 sin apagar"), m.brightness);
    else
        std::snprintf(b, sizeof(b), tr("brillo %d %% \xC2\xB7 pantalla %s"), m.brightness, secs_text(m.screen_off_s).c_str());
    return b;
}

static std::string mode_line2(const ModeValues &m)
{
    char b[80];
    std::snprintf(b, sizeof(b), tr("posici\xC3\xB3n cada %s"), secs_text(m.pos_every_s).c_str());
    return b;
}

static const char *policy_name(PointPolicy p)
{
    switch (p) {
    case PointPolicy::Auto: return tr("Guardar solos");
    case PointPolicy::Ask: return tr("Preguntar");
    default: return tr("Ignorar");
    }
}

static std::string trim(std::string s)
{
    while (!s.empty() && s.back() == ' ')
        s.pop_back();
    while (!s.empty() && s.front() == ' ')
        s.erase(s.begin());
    return s;
}

// --------------------------------------------------------------- creación
void SettingsScreen::create(App *app)
{
    app_ = app;
    screen = lv_obj_create(nullptr);
    lv_obj_remove_style_all(screen);
    set_bg(screen, col::SURF);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    group = lv_group_create();

    // --- Franja de Ajustes: 4 Ajustes (› sección)
    lv_obj_t *h = box(screen, 0, 0, SCREEN_W, HEAD_H, col::SLATE);
    lv_obj_t *sq = box(h, 6, 4, 14, 14, col::SURF);
    lv_obj_set_style_radius(sq, 2, 0);
    lv_obj_center(label(sq, &tfield_font_12b, col::SLATE, "4"));
    lv_obj_set_pos(picto(h, &tfield_picto_settings, col::SURF), 24, 3);
    title_ = label(h, &tfield_font_14b, col::SURF, "");
    lv_obj_set_pos(title_, 44, 3);
    lv_obj_set_size(title_, SCREEN_W - 50, 16);
    lv_label_set_long_mode(title_, LV_LABEL_LONG_MODE_DOTS);

    // --- Inicio de ajustes: modos y Configuración
    grid_ = box(screen, 0, HEAD_H, SCREEN_W, BODY_H, col::BG);
    lv_obj_t *mh = label(grid_, &tfield_font_12b, col::INK2, tr("Modo"));
    lv_obj_set_pos(mh, 6, 2);
    lv_obj_update_layout(mh);
    lv_obj_set_pos(label(grid_, &tfield_font_12, col::INK2, tr("\xC2\xB7 mant\xC3\xA9n para configurar")),
                   6 + lv_obj_get_width(mh) + 4, 2);
    mode_state_ = label(grid_, &tfield_font_12, col::INK2, "");
    for (int i = 0; i < MODE_COUNT; i++) {
        const Mode &m = MODES[i];
        int32_t x = 3 + (i % 2) * (MODE_W + 2), y = 18 + (i / 2) * (MODE_H + 3);
        lv_obj_t *b = button(grid_, x, y, MODE_W, MODE_H, col::SURF, col::LINE, nullptr);
        lv_obj_set_style_radius(b, 4, 0);
        lv_obj_set_style_bg_color(b, c(col::BG), LV_STATE_PRESSED);
        mode_img_[i] = picto(b, m.icon, m.color);
        lv_obj_set_pos(mode_img_[i], 7, 5);
        mode_name_[i] = label(b, &tfield_font_14b, col::INK, tr(m.name));
        lv_obj_set_pos(mode_name_[i], 30, 5);
        // botón de radio: anillo vacío; relleno en el modo en uso
        mode_on_[i] = box(b, MODE_W - 21, 6, 13, 13, col::SURF);
        lv_obj_set_style_radius(mode_on_[i], LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_border_width(mode_on_[i], 2, 0);
        lv_obj_set_style_border_color(mode_on_[i], c(col::LINE), 0);
        lv_obj_add_flag(mode_on_[i], LV_OBJ_FLAG_EVENT_BUBBLE);
        lv_obj_t *dot = box(mode_on_[i], 0, 0, 5, 5, m.color); // relleno: blanco con el punto del color del modo
        lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
        lv_obj_center(dot);
        lv_obj_add_flag(dot, LV_OBJ_FLAG_EVENT_BUBBLE);
        mode_l1_[i] = label(b, &tfield_font_12, col::INK2, "");
        lv_obj_set_pos(mode_l1_[i], 7, 27);
        mode_l2_[i] = label(b, &tfield_font_12, col::INK2, "");
        lv_obj_set_pos(mode_l2_[i], 7, 42);
        for (lv_obj_t *l : {mode_l1_[i], mode_l2_[i]}) {
            lv_obj_set_size(l, MODE_W - 12, 14);
            lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_DOTS);
        }
        lv_obj_set_user_data(b, (void *)(intptr_t)i);
        lv_obj_add_flag(b, HOLD_ACTS);
        // tocar: usar el modo; mantener apretado: configurarlo
        lv_obj_add_event_cb(
            b, [](lv_event_t *e) {
                auto *s = static_cast<SettingsScreen *>(lv_event_get_user_data(e));
                int i = (int)(intptr_t)lv_obj_get_user_data((lv_obj_t *)lv_event_get_current_target(e));
                switch (lv_event_get_code(e)) {
                case LV_EVENT_PRESSED:
                    s->mode_held_ = false;
                    break;
                case LV_EVENT_LONG_PRESSED:
                    s->mode_held_ = true;
                    // al soltar, nada: si no, la bola "tocaría" la primera fila de la página nueva
                    if (lv_indev_active())
                        lv_indev_wait_release(lv_indev_active());
                    s->app_->show_settings_section(S_MODE0 + i); // Esc vuelve aquí
                    break;
                case LV_EVENT_CLICKED: {
                    if (s->mode_held_) { // el CLICKED que sigue a mantener apretado
                        s->mode_held_ = false;
                        break;
                    }
                    Settings st = s->app_->settings();
                    mode_apply(st.modes[i], st);
                    s->apply(st); // el tema rehace la interfaz después, fuera del evento
                    break;
                }
                default:
                    break;
                }
            },
            LV_EVENT_ALL, this);
        modes_[i] = b;
    }
    lv_obj_set_pos(label(grid_, &tfield_font_12b, col::INK2, tr("Configuraci\xC3\xB3n")), 6, 148);
    for (int i = 0; i < S_COUNT; i++) {
        int32_t x = 3 + (i % 4) * (TILE_W + 2), y = 164 + (i / 4) * (TILE_H + 2);
        tiles_[i] = button(grid_, x, y, TILE_W, TILE_H, col::SURF, col::LINE, nullptr);
        lv_obj_set_style_radius(tiles_[i], 4, 0);
        lv_obj_set_style_bg_color(tiles_[i], c(col::BG), LV_STATE_PRESSED);
        // pictograma y nombre, centrados juntos con 5 px entre ellos (3 si el nombre es largo)
        constexpr int32_t IC = 14, IN = TILE_W - 2;
        lv_obj_t *img = picto(tiles_[i], section_icon(i), SECTION_COLORS[i]);
        lv_obj_t *t = label(tiles_[i], &tfield_font_12b, col::INK, tr(TILE_NAMES[i]));
        lv_obj_update_layout(t);
        int32_t tw = std::min<int32_t>(lv_obj_get_width(t), IN - 2 - IC - 3); // "Messages" cabe justo
        int32_t gap = std::clamp<int32_t>(IN - 4 - IC - tw, 3, 5);
        int32_t x0 = (IN - (IC + gap + tw)) / 2;
        lv_obj_set_pos(img, x0, (TILE_H - 2 - IC) / 2);
        lv_obj_set_pos(t, x0 + IC + gap, 4);
        lv_obj_set_size(t, tw, 15);
        lv_label_set_long_mode(t, LV_LABEL_LONG_MODE_DOTS);
        lv_obj_set_user_data(tiles_[i], (void *)(intptr_t)i);
        lv_obj_add_event_cb(
            tiles_[i], [](lv_event_t *e) {
                auto *s = static_cast<SettingsScreen *>(lv_event_get_user_data(e));
                int i = (int)(intptr_t)lv_obj_get_user_data((lv_obj_t *)lv_event_get_current_target(e));
                s->app_->show_settings_section(i); // queda en el historial: Esc vuelve al inicio de ajustes
            },
            LV_EVENT_CLICKED, this);
    }

    page_ = box(screen, 0, HEAD_H, SCREEN_W, BODY_H, col::SURF);
    scroll_area(page_);
    lv_obj_set_flex_flow(page_, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_scrollbar_mode(page_, LV_SCROLLBAR_MODE_ACTIVE);
    show(page_, false);
    rows_.reserve(40);
    show_home();
}

SettingsScreen::Row &SettingsScreen::add(Kind k, const char *title, const char *desc, bool team)
{
    rows_.emplace_back();
    Row &r = rows_.back();
    r.kind = k;
    r.team = team;
    if (desc && *desc) // segunda línea fija (se puede reemplazar con r.detail)
        r.detail = [d = std::string(desc)] { return d; };
    intptr_t idx = (intptr_t)rows_.size() - 1;
    if (k == NOTE) {
        r.obj = box(page_, 0, 0, SCREEN_W, 10, col::SURF);
        lv_obj_set_height(r.obj, LV_SIZE_CONTENT);
        lv_obj_set_style_pad_ver(r.obj, 6, 0);
        r.title = label(r.obj, &tfield_font_12, col::INK2, title);
        lv_obj_set_width(r.title, SCREEN_W - 20);
        lv_obj_set_x(r.title, 10);
        lv_label_set_long_mode(r.title, LV_LABEL_LONG_MODE_WRAP);
        return r;
    }
    bool focusable = k == TOGGLE || k == CHOICE || k == ACTION;
    int32_t h = k == MEMBER ? 22 : k == CAPTION ? 20 : (*desc || k == TEXT ? 34 : 24);
    if (focusable) {
        r.obj = button(page_, 0, 0, SCREEN_W, h, col::SURF, 0, nullptr);
        lv_obj_set_style_radius(r.obj, 0, 0);
        lv_obj_set_style_bg_color(r.obj, c(col::BG), LV_STATE_PRESSED);
    } else
        r.obj = box(page_, 0, 0, SCREEN_W, h, k == CAPTION ? col::BG : col::SURF);
    border(r.obj, col::LINE2, 1, LV_BORDER_SIDE_BOTTOM);
    lv_obj_set_user_data(r.obj, (void *)idx);
    if (team) { // depende de "mi equipo"
        lv_obj_t *bar = box(r.obj, 0, 0, 3, h - 1, col::PURPLE);
        lv_obj_set_height(bar, LV_PCT(100));
    }
    if (k == CAPTION) {
        r.title = label(r.obj, &tfield_font_12b, col::INK2, title);
        lv_obj_set_pos(r.title, 10, 3);
        return r;
    }
    if (k == MEMBER) {
        r.knob = box(r.obj, 12, 7, 8, 8, col::INK);
        lv_obj_set_style_radius(r.knob, LV_RADIUS_CIRCLE, 0);
        r.title = label(r.obj, &tfield_font_14b, col::INK, title);
        lv_obj_set_pos(r.title, 26, 2);
        r.value = label(r.obj, &tfield_font_12b, col::INK2, "");
        return r;
    }
    r.title = label(r.obj, &tfield_font_14b, col::INK, title);
    lv_obj_set_pos(r.title, 10, 2);
    lv_label_set_long_mode(r.title, LV_LABEL_LONG_MODE_DOTS);
    r.desc = label(r.obj, &tfield_font_12, col::INK2, desc);
    lv_obj_set_pos(r.desc, 10, 18);
    lv_obj_set_size(r.desc, SCREEN_W - 20, 14);
    lv_label_set_long_mode(r.desc, LV_LABEL_LONG_MODE_DOTS);
    switch (k) {
    case TOGGLE:
        r.pill = box(r.obj, SCREEN_W - 10 - 30, 3, 30, 16, col::LINE2);
        lv_obj_set_style_radius(r.pill, 8, 0);
        r.knob = box(r.pill, 2, 2, 12, 12, col::SURF);
        lv_obj_set_style_radius(r.knob, LV_RADIUS_CIRCLE, 0);
        break;
    case CHOICE:
        r.value = label(r.obj, &tfield_font_14b, col::BLUE, "");
        break;
    case ACTION:
        r.pill = box(r.obj, 0, 2, 10, 18, col::SURF);
        lv_obj_set_size(r.pill, LV_SIZE_CONTENT, 18);
        lv_obj_set_style_pad_hor(r.pill, 8, 0);
        lv_obj_set_style_radius(r.pill, 3, 0);
        border(r.pill, col::BLUE, 1);
        r.value = label(r.pill, &tfield_font_12b, col::BLUE, "");
        ui::align(r.value, LV_ALIGN_LEFT_MID, 0, 0);
        break;
    case STATIC:
        r.value = label(r.obj, &tfield_font_12b, col::INK2, "");
        break;
    case TEXT: {
        lv_obj_t *ta = lv_textarea_create(r.obj);
        lv_obj_set_size(ta, 90, 22);
        lv_textarea_set_one_line(ta, true);
        set_font(ta, &tfield_font_14);
        set_color(ta, col::INK);
        set_bg(ta, col::SURF);
        set_border_color(ta, col::LINE);
        lv_obj_set_style_border_color(ta, c(col::BLUE), LV_STATE_FOCUSED);
        lv_obj_set_style_border_width(ta, 1, 0);
        lv_obj_set_style_radius(ta, 3, 0);
        lv_obj_set_style_pad_hor(ta, 4, 0);
        lv_obj_set_style_pad_ver(ta, 2, 0);
        lv_obj_set_style_shadow_width(ta, 0, 0);
        lv_obj_set_style_outline_width(ta, 0, LV_STATE_FOCUS_KEY);
        lv_obj_add_flag(ta, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
        lv_obj_set_user_data(ta, (void *)idx);
        lv_obj_add_event_cb(ta, on_text, LV_EVENT_READY, this);
        lv_obj_add_event_cb(ta, on_text, LV_EVENT_DEFOCUSED, this);
        edit_field(ta);
        r.value = ta;
        break;
    }
    default:
        break;
    }
    if (focusable) {
        lv_obj_add_event_cb(r.obj, on_row, LV_EVENT_CLICKED, this);
        lv_obj_add_event_cb(r.obj, on_row_key, LV_EVENT_KEY, this);
        lv_obj_add_event_cb(
            r.obj, [](lv_event_t *e) { // al salir de la fila, una confirmación pendiente se cancela
                auto *s = static_cast<SettingsScreen *>(lv_event_get_user_data(e));
                intptr_t i = (intptr_t)lv_obj_get_user_data((lv_obj_t *)lv_event_get_current_target(e));
                if (i < (intptr_t)s->rows_.size() && s->rows_[i].armed) {
                    s->rows_[i].armed = false;
                    s->refresh_rows();
                }
            },
            LV_EVENT_DEFOCUSED, this);
    }
    return r;
}

// --------------------------------------------------------------- eventos
void SettingsScreen::on_row(lv_event_t *e)
{
    auto *s = static_cast<SettingsScreen *>(lv_event_get_user_data(e));
    intptr_t i = (intptr_t)lv_obj_get_user_data((lv_obj_t *)lv_event_get_current_target(e));
    if (i >= (intptr_t)s->rows_.size())
        return;
    Row &r = s->rows_[i];
    if (r.enabled && !r.enabled())
        return;
    for (auto &o : s->rows_)
        o.flash.clear();
    switch (r.kind) {
    case TOGGLE:
        if (r.set && !r.set(!r.get()))
            s->refresh_rows(); // no se permitió: queda el aviso en r.flash
        break;
    case CHOICE:
        if (r.step)
            r.step(+1, true);
        break;
    case ACTION:
        if (r.confirm && !r.armed) { // segunda pulsación para confirmar
            for (auto &o : s->rows_)
                o.armed = false;
            r.armed = true;
            s->refresh_rows();
            break;
        }
        r.armed = false;
        // la acción puede reconstruir la página: se ejecuta fuera del evento
        lv_async_call(
            [](void *p) {
                auto *pr = static_cast<std::pair<SettingsScreen *, intptr_t> *>(p);
                SettingsScreen *s = pr->first;
                if (pr->second < (intptr_t)s->rows_.size() && s->rows_[pr->second].act)
                    s->rows_[pr->second].act();
                s->refresh_rows();
                delete pr;
            },
            new std::pair<SettingsScreen *, intptr_t>(s, i));
        break;
    default:
        break;
    }
}

void SettingsScreen::on_row_key(lv_event_t *e)
{
    auto *s = static_cast<SettingsScreen *>(lv_event_get_user_data(e));
    intptr_t i = (intptr_t)lv_obj_get_user_data((lv_obj_t *)lv_event_get_current_target(e));
    uint32_t key = lv_event_get_key(e);
    if (i >= (intptr_t)s->rows_.size())
        return;
    Row &r = s->rows_[i];
    if (r.enabled && !r.enabled())
        return;
    if (r.kind == CHOICE && r.step && (key == LV_KEY_LEFT || key == LV_KEY_RIGHT))
        r.step(key == LV_KEY_RIGHT ? +1 : -1, false); // ← → recorren las opciones sin dar la vuelta
    if (r.kind == TOGGLE && r.set && (key == LV_KEY_LEFT || key == LV_KEY_RIGHT)) {
        bool want = key == LV_KEY_RIGHT;
        if (want != r.get() && !r.set(want))
            s->refresh_rows();
    }
}

void SettingsScreen::on_text(lv_event_t *e)
{
    auto *s = static_cast<SettingsScreen *>(lv_event_get_user_data(e));
    lv_obj_t *ta = (lv_obj_t *)lv_event_get_current_target(e);
    intptr_t i = (intptr_t)lv_obj_get_user_data(ta);
    if (i >= (intptr_t)s->rows_.size())
        return;
    Row &r = s->rows_[i];
    std::string v = trim(lv_textarea_get_text(ta));
    if (r.commit && (!r.current || v != r.current()))
        r.commit(v);
    if (lv_event_get_code(e) == LV_EVENT_READY)
        focus_next_after_enter(s->group);
    s->refresh_rows();
}

void SettingsScreen::commit_texts()
{
    for (auto &r : rows_)
        if (r.kind == TEXT && r.commit && r.value) {
            std::string v = trim(lv_textarea_get_text(r.value));
            if (!r.current || v != r.current())
                r.commit(v);
        }
}

void SettingsScreen::apply(const Settings &s) { app_->update_settings(s); }

// ------------------------------------------------------------ navegación
void SettingsScreen::show_home()
{
    commit_texts();
    stop_gps();
    section_ = -1;
    rows_.clear();
    lv_obj_clean(page_);
    show(page_, false);
    show(grid_, true);
    set_text(title_, tr("Ajustes"));
    refresh_tiles();
    rebuild_group();
}

void SettingsScreen::show_section(int sec)
{
    commit_texts();
    if (sec < 0 || sec >= S_MODE0 + MODE_COUNT) {
        show_home();
        return;
    }
    if (sec == S_RADIO) { // cada visita parte de lo que está aplicado
        p_region_ = app_->settings().region;
        p_preset_ = app_->settings().preset;
        p_hops_ = app_->settings().hops;
    }
    section_ = sec;
    show(grid_, false);
    show(page_, true);
    if (sec >= S_MODE0) {
        char t[64];
        std::snprintf(t, sizeof(t), tr("Modo %s"), tr(MODES[sec - S_MODE0].name));
        set_text(title_, std::string(tr("Ajustes \xE2\x80\xBA ")) + t);
    } else
        set_text(title_, std::string(tr("Ajustes \xE2\x80\xBA ")) + tr(SECTION_NAMES[sec]));
    build_section(sec);
    lv_obj_scroll_to_y(page_, 0, LV_ANIM_OFF);
}

void SettingsScreen::build_section(int sec)
{
    stop_gps();
    rows_.clear();
    lv_obj_clean(page_);
    switch (sec) {
    case S_SCREEN: sec_screen(); break;
    case S_GPS: sec_gps(); break;
    case S_MESSAGES: sec_messages(); break;
    case S_MAP: sec_map(); break;
    case S_CHANNEL: sec_channel(); break;
    case S_SOS: sec_sos(); break;
    case S_NODE: sec_node(); break;
    case S_RADIO: sec_radio(); break;
    default:
        if (sec >= S_MODE0 && sec < S_MODE0 + MODE_COUNT)
            sec_mode(sec - S_MODE0);
        break;
    }
    sig_ = channel_signature();
    refresh_rows();
    rebuild_group();
}

void SettingsScreen::rebuild_group(int focus_index)
{
    lv_group_remove_all_objs(group);
    lv_obj_t *first = nullptr, *want = nullptr;
    if (section_ < 0) {
        for (int i = 0; i < MODE_COUNT; i++)
            lv_group_add_obj(group, modes_[i]);
        for (int i = 0; i < S_COUNT; i++)
            lv_group_add_obj(group, tiles_[i]);
        first = tiles_[0]; // el foco parte en Configuración: Enter no cambia un modo sin querer
    } else {
        for (size_t i = 0; i < rows_.size(); i++) {
            Row &r = rows_[i];
            lv_obj_t *o = r.kind == TEXT ? r.value : (r.kind == TOGGLE || r.kind == CHOICE || r.kind == ACTION) ? r.obj : nullptr;
            if (!o)
                continue;
            lv_group_add_obj(group, o);
            if (!first && !lv_obj_has_state(o, LV_STATE_DISABLED))
                first = o;
            if ((int)i == focus_index)
                want = o;
        }
    }
    if (want || first)
        lv_group_focus_obj(want ? want : first);
    app_->refresh_input_group();
}

std::string SettingsScreen::channel_signature() const
{
    const Settings &st = app_->settings();
    std::string sig = st.channel.on ? "1" : "0";
    for (auto &n : app_->nodes())
        if (n.in_team)
            sig += "," + std::to_string(n.num);
    return sig;
}

void SettingsScreen::refresh()
{
    if (section_ < 0) {
        refresh_tiles();
        return;
    }
    if (section_ == S_CHANNEL && channel_signature() != sig_) {
        // cambió el canal o el equipo: otras filas; se intenta mantener el foco
        lv_obj_t *f = lv_group_get_focused(group);
        int idx = -1;
        for (size_t i = 0; i < rows_.size(); i++)
            if (rows_[i].obj == f || rows_[i].value == f)
                idx = (int)i;
        rows_.clear();
        lv_obj_clean(page_);
        sec_channel();
        sig_ = channel_signature();
        refresh_rows();
        rebuild_group(idx);
        return;
    }
    refresh_rows();
}

// --------------------------------------------------------- dibujo de filas
void SettingsScreen::refresh_rows()
{
    for (auto &r : rows_) {
        bool en = r.enabled ? r.enabled() : true;
        if (r.kind == TOGGLE || r.kind == CHOICE || r.kind == ACTION) {
            if (en)
                lv_obj_remove_state(r.obj, LV_STATE_DISABLED);
            else
                lv_obj_add_state(r.obj, LV_STATE_DISABLED);
        }
        if (r.heading)
            set_text(r.title, r.heading());
        if (r.kind == NOTE) {
            if (r.detail)
                set_text(r.title, r.detail());
            continue;
        }
        if (r.kind == CAPTION)
            continue;
        if (r.kind == MEMBER) {
            set_text(r.value, r.text ? r.text() : "");
            set_color(r.value, r.color ? r.color() : col::INK2);
            ui::align(r.value, LV_ALIGN_RIGHT_MID, -10, 0);
            continue;
        }
        set_color(r.title, en ? col::INK : col::MUTED);
        if (r.desc) {
            if (!r.flash.empty()) {
                set_text(r.desc, r.flash);
                set_color(r.desc, col::RED);
            } else {
                if (r.detail)
                    set_text(r.desc, r.detail());
                set_color(r.desc, en ? col::INK2 : col::MUTED);
            }
        }
        int32_t right = 0; // ancho del control, para que el título no se monte
        switch (r.kind) {
        case TOGGLE: {
            bool on = r.get && r.get();
            set_bg(r.pill, on ? (en ? col::BLUE : col::MUTED) : col::LINE2);
            lv_obj_set_x(r.knob, on ? 16 : 2);
            right = 30;
            break;
        }
        case CHOICE:
            set_text(r.value, "\xE2\x80\xB9 " + (r.text ? r.text() : std::string()) + " \xE2\x80\xBA");
            set_color(r.value, en ? col::BLUE : col::MUTED);
            ui::align(r.value, LV_ALIGN_TOP_RIGHT, -10, 2);
            lv_obj_update_layout(r.value);
            right = lv_obj_get_width(r.value);
            break;
        case ACTION: {
            bool armed = r.armed && en;
            set_text(r.value, armed ? tr("Confirmar") : (r.text ? r.text() : std::string()));
            uint32_t ink = !en ? col::MUTED : (armed ? col::SURF : (r.confirm ? col::RED : col::BLUE));
            set_color(r.value, ink);
            set_bg(r.pill, armed ? col::RED : col::SURF);
            set_border_color(r.pill, !en ? col::LINE : (r.confirm ? col::RED : col::BLUE));
            ui::align(r.pill, LV_ALIGN_TOP_RIGHT, -10, 3);
            lv_obj_update_layout(r.pill);
            right = lv_obj_get_width(r.pill);
            if (armed && r.desc) {
                set_text(r.desc, tr("Pulsa de nuevo para confirmar \xC2\xB7 Borrar cancela"));
                set_color(r.desc, col::RED);
            }
            break;
        }
        case STATIC:
            set_text(r.value, r.text ? r.text() : "");
            ui::align(r.value, LV_ALIGN_TOP_RIGHT, -10, 4);
            lv_obj_update_layout(r.value);
            right = lv_obj_get_width(r.value);
            break;
        case TEXT:
            if (!lv_obj_has_state(r.value, LV_STATE_FOCUSED) && r.current)
                lv_textarea_set_text(r.value, r.current().c_str());
            ui::align(r.value, LV_ALIGN_TOP_RIGHT, -10, 6);
            right = lv_obj_get_width(r.value);
            break;
        default:
            break;
        }
        lv_obj_set_width(r.title, SCREEN_W - 20 - (right ? right + 8 : 0));
        // con segunda línea, fila de 34 px; sin ella, 24
        bool two = r.kind == TEXT || (r.desc && lv_label_get_text(r.desc)[0]);
        if (!r.grow)
            lv_obj_set_height(r.obj, two ? 34 : 24);
        if (r.kind == TEXT) { // la descripción también queda a la izquierda del cuadro
            lv_obj_set_width(r.desc, SCREEN_W - 20 - right - 8);
            lv_obj_set_y(r.title, 1);
        }
    }
}

// El modo en uso: el que calza con los ajustes; si ninguno, "personalizado"
void SettingsScreen::refresh_tiles()
{
    const Settings &st = app_->settings();
    int on = mode_in_use(st);
    for (int i = 0; i < MODE_COUNT; i++) {
        set_text(mode_l1_[i], mode_line1(st.modes[i]));
        set_text(mode_l2_[i], mode_line2(st.modes[i]));
        bool active = i == on;
        uint32_t color = MODES[i].color;
        set_bg(modes_[i], active ? color : col::SURF);
        set_border_color(modes_[i], active ? color : col::LINE);
        set_color(mode_name_[i], active ? col::SURF : col::INK);
        set_color(mode_l1_[i], active ? col::SURF : col::INK2);
        set_color(mode_l2_[i], active ? col::SURF : col::INK2);
        lv_obj_set_style_image_recolor(mode_img_[i], c(active ? col::SURF : color), 0);
        set_border_color(mode_on_[i], active ? col::SURF : col::LINE);
        show(lv_obj_get_child(mode_on_[i], 0), active);
    }
    set_text(mode_state_, on < 0 ? tr("personalizado") : tr("en uso: ") + std::string(tr(MODES[on].name)));
    ui::align(mode_state_, LV_ALIGN_TOP_RIGHT, -6, 2);
}

// ---------------------------------------------------------------- secciones
#define ST app_->settings()
#define EDIT(expr)                                                                                                     \
    do {                                                                                                               \
        Settings s = app_->settings();                                                                                 \
        expr;                                                                                                          \
        apply(s);                                                                                                      \
    } while (0)

void SettingsScreen::sec_screen()
{
    Row &b = add(CHOICE, tr("Brillo"), "");
    b.text = [this] { return pct(ST.brightness); };
    b.step = [this](int d, bool w) { EDIT(s.brightness = pick<uint8_t>({20, 40, 60, 80, 100}, s.brightness, d, w)); };
    Row &o = add(CHOICE, tr("Apagar pantalla tras"), "");
    o.text = [this] { return secs_text(ST.screen_off_s); };
    o.step = [this](int d, bool w) {
        // "Nunca" al final: es lo que más gasta
        static const std::vector<uint32_t> v = {15, 30, 60, 120, 300, 600, 100000};
        uint32_t cur = ST.screen_off_s ? ST.screen_off_s : 100000;
        uint32_t n = pick<uint32_t>(v, cur, d, w);
        EDIT(s.screen_off_s = (uint16_t)(n == 100000 ? 0 : n));
    };
    Row &k = add(TOGGLE, tr("Luz del teclado"), "");
    k.get = [this] { return ST.kbd_light; };
    k.set = [this](bool v) {
        EDIT(s.kbd_light = v);
        return true;
    };
    Row &th = add(CHOICE, tr("Tema"), "");
    th.text = [this] {
        static const char *n[] = {"Claro", "Oscuro", "Autom\xC3\xA1tico"};
        return std::string(tr(n[ST.theme % 3]));
    };
    th.step = [this](int d, bool w) { EDIT(s.theme = (uint8_t)pick<int>({0, 1, 2}, s.theme, d, w)); };
    Row &lg = add(CHOICE, tr("Idioma"), "");
    lg.text = [this] { return std::string(ST.lang ? "English" : "Espa\xC3\xB1ol"); };
    lg.step = [this](int d, bool w) { EDIT(s.lang = (uint8_t)pick<int>({0, 1}, s.lang, d, w)); };
    if (app_->on_calibrate_touch) { // solo donde se puede (no se muestra lo que no funciona)
        Row &t = add(ACTION, tr("Pantalla t\xC3\xA1" "ctil"), "");
        t.text = [] { return std::string(tr("Calibrar")); };
        t.act = [this] { app_->on_calibrate_touch(); };
    }
    add(NOTE, tr("Brillo bajo y apagado r\xC3\xA1pido son lo que m\xC3\xA1s alarga la bater\xC3\xAD" "a. La radio y el GPS gastan mucho menos que la pantalla encendida."));
    add(NOTE, tr("Al apagarse, la pantalla queda bloqueada. Mant\xC3\xA9n la bola 1 s para bloquear o desbloquear; "
                 "tambi\xC3\xA9n bloquea el candado del inicio."));
}

// ------------------------------------------------- estado del GPS (arriba de GPS y posición)
// Un recuadro como los de la ficha de un nodo: etiqueta chica arriba y el valor debajo
static lv_obj_t *gp_tile(lv_obj_t *p, int32_t x, int32_t y, int32_t w, int32_t h, const char *cap, lv_obj_t **val,
                         lv_obj_t **cap_out = nullptr)
{
    lv_obj_t *t = box(p, x, y, w, h, col::SURF);
    lv_obj_set_style_radius(t, 4, 0);
    border(t, col::LINE, 1);
    lv_obj_t *l = label(t, &tfield_font_12, col::INK2, cap);
    lv_obj_set_pos(l, 6, 2);
    lv_obj_set_size(l, w - 12, 14);
    lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_DOTS);
    *val = label(t, &tfield_font_14b, col::INK, "");
    lv_obj_set_pos(*val, 6, h - 20);
    lv_obj_set_size(*val, w - 12, 17);
    lv_label_set_long_mode(*val, LV_LABEL_LONG_MODE_DOTS);
    if (cap_out)
        *cap_out = l;
    return t;
}

// Todo sale de lo que el firmware de Meshtastic ya entrega de su GPS (la última lectura con
// posición): satélites en uso, 2D/3D, HDOP/PDOP y altitud. Mientras busca no informa cuántos
// satélites ve, ni por constelación: eso no se muestra.
void SettingsScreen::gps_panel()
{
    lv_obj_t *p = box(page_, 0, 0, SCREEN_W, 113, col::BG);
    lv_obj_t *big = box(p, 3, 3, 104, 72, col::SURF); // los satélites, en grande
    lv_obj_set_style_radius(big, 4, 0);
    border(big, col::GPS, 2);
    lv_obj_align(picto(big, &tfield_picto_sat24, col::GPS), LV_ALIGN_TOP_MID, 0, 1);
    gp_.sats = label(big, &tfield_font_24b, col::INK, "");
    lv_obj_align(gp_.sats, LV_ALIGN_TOP_MID, 0, 23);
    gp_.sats_cap = label(big, &tfield_font_12b, col::INK, "");
    lv_obj_align(gp_.sats_cap, LV_ALIGN_TOP_MID, 0, 49);
    gp_tile(p, 110, 3, 102, 35, tr("posici\xC3\xB3n"), &gp_.fix);
    gp_tile(p, 215, 3, 102, 35, tr("precisi\xC3\xB3n"), &gp_.prec);
    gp_.age_tile = gp_tile(p, 110, 40, 102, 35, tr("\xC3\xBAltima lectura"), &gp_.age);
    gp_tile(p, 215, 40, 102, 35, tr("altitud"), &gp_.alt);
    lv_obj_t *w = gp_tile(p, 3, 78, 314, 32, "", &gp_.utm, &gp_.utm_cap);
    lv_obj_set_width(gp_.utm_cap, 190);
    gp_.dop = label(w, &tfield_font_12, col::INK2, "");
    ui::align(gp_.dop, LV_ALIGN_TOP_RIGHT, -6, 2);
    refresh_gps();
    gps_timer_ = lv_timer_create([](lv_timer_t *t) { static_cast<SettingsScreen *>(lv_timer_get_user_data(t))->refresh_gps(); },
                                 1000, this); // "hace 12 s" corre
}

void SettingsScreen::stop_gps()
{
    if (gps_timer_)
        lv_timer_delete(gps_timer_);
    gps_timer_ = nullptr;
    gp_ = {};
}

void SettingsScreen::refresh_gps()
{
    if (!gp_.sats)
        return;
    const Position &p = app_->position();
    bool on = app_->settings().gps, fix = on && app_->status().gps_fix && p.valid;
    char b[64];
    auto decimal = [](char *s) { // "1,1" en español
        if (!english())
            for (; *s; s++)
                if (*s == '.')
                    *s = ',';
    };
    // satélites en uso
    if (fix && p.sats)
        std::snprintf(b, sizeof(b), "%u", (unsigned)p.sats);
    else
        std::snprintf(b, sizeof(b), "--");
    set_text(gp_.sats, b);
    set_color(gp_.sats, fix && p.sats ? col::INK : col::MUTED);
    set_text(gp_.sats_cap, !on ? tr("GPS apagado") : fix ? tr("sat\xC3\xA9lites en uso") : tr("buscando\xE2\x80\xA6"));
    set_color(gp_.sats_cap, !on ? col::MUTED : fix ? col::INK : col::GPS);
    // posición: 3D, 2D (sin altura confiable) o, si el receptor no lo dice, "fija"; con SBAS, DGPS
    if (fix) {
        std::snprintf(b, sizeof(b), "%s%s", p.fix_type == 3 ? "3D" : p.fix_type == 2 ? "2D" : tr("fija"),
                      p.fix_quality == 2 ? " \xC2\xB7 DGPS" : "");
        set_text(gp_.fix, b);
        set_color(gp_.fix, p.fix_type == 2 ? col::AMBER : col::GOOD);
    } else {
        set_text(gp_.fix, on ? tr("sin fijar") : "--");
        set_color(gp_.fix, on ? col::AMBER : col::MUTED);
    }
    // precisión estimada: HDOP × 3 m (un receptor de hoy, a cielo abierto); buena hasta HDOP 2
    if (fix && p.hdop) {
        long m = std::max(1L, std::lround(p.hdop * 3 / 100.0));
        bool good = p.hdop <= 200, fair = p.hdop <= 500;
        std::snprintf(b, sizeof(b), "\xC2\xB1%ld m \xC2\xB7 %s", m, good ? tr("buena") : fair ? tr("regular") : tr("mala"));
        set_text(gp_.prec, b);
        set_color(gp_.prec, good ? col::GOOD : fair ? col::AMBER : col::RED);
    } else if (fix && p.acc_m) {
        std::snprintf(b, sizeof(b), "\xC2\xB1%u m", (unsigned)p.acc_m);
        set_text(gp_.prec, b);
        set_color(gp_.prec, col::INK);
    } else {
        set_text(gp_.prec, "--");
        set_color(gp_.prec, col::MUTED);
    }
    // última lectura: sin posición ahora, en ámbar (es lo último que se supo)
    uint32_t age = app_->position_age_s();
    std::string ago = age < 2 ? std::string(tr("ahora")) : age < 60 ? std::string() : ago_text(age);
    if (age >= 2 && age < 60) {
        std::snprintf(b, sizeof(b), english() ? "%u s ago" : "hace %u s", (unsigned)age);
        ago = b;
    }
    set_text(gp_.age, p.valid ? ago.c_str() : "--");
    set_color(gp_.age, !p.valid ? col::MUTED : fix ? col::INK : col::AMBER);
    set_bg(gp_.age_tile, p.valid && !fix ? col::AMBER_BG : col::SURF);
    // altitud y posición UTM
    if (p.valid) {
        int32_t a = p.alt;
        if (a >= 1000 || a <= -1000)
            std::snprintf(b, sizeof(b), "%s%d %03d m", a < 0 ? "\xE2\x88\x92" : "", (int)std::abs(a) / 1000, (int)std::abs(a) % 1000);
        else
            std::snprintf(b, sizeof(b), "%s%d m", a < 0 ? "\xE2\x88\x92" : "", (int)std::abs(a));
        set_text(gp_.alt, b);
        set_text(gp_.utm, format_utm(to_utm(p.lat, p.lon)).c_str());
    } else {
        set_text(gp_.alt, "--");
        set_text(gp_.utm, "--");
    }
    set_color(gp_.alt, !p.valid ? col::MUTED : fix ? col::INK : col::INK2);
    set_color(gp_.utm, !p.valid ? col::MUTED : fix ? col::INK : col::INK2);
    if (p.valid && !fix)
        std::snprintf(b, sizeof(b), tr("\xC3\xBAltima posici\xC3\xB3n UTM \xC2\xB7 %s"), ago.c_str());
    else
        std::snprintf(b, sizeof(b), "%s", tr("mi posici\xC3\xB3n UTM \xC2\xB7 WGS84"));
    set_text(gp_.utm_cap, b);
    // HDOP y PDOP (más bajo, mejor la geometría de los satélites)
    b[0] = 0;
    if (fix && p.hdop && p.pdop)
        std::snprintf(b, sizeof(b), "HDOP %.1f \xC2\xB7 PDOP %.1f", p.hdop / 100.0, p.pdop / 100.0);
    else if (fix && p.hdop)
        std::snprintf(b, sizeof(b), "HDOP %.1f", p.hdop / 100.0);
    decimal(b);
    set_text(gp_.dop, b);
}

void SettingsScreen::sec_gps()
{
    gps_panel();
    Row &g = add(TOGGLE, tr("GPS"), "");
    // la primera fila: al llegar a ella con la bola se ve también el estado de arriba
    lv_obj_add_event_cb(
        g.obj, [](lv_event_t *e) { lv_obj_scroll_to_y(static_cast<lv_obj_t *>(lv_event_get_user_data(e)), 0, LV_ANIM_ON); },
        LV_EVENT_FOCUSED, page_);
    g.get = [this] { return ST.gps; };
    g.set = [this](bool v) {
        EDIT(s.gps = v);
        return true;
    };
    auto gps_on = [this] { return ST.gps; };
    Row &p = add(CHOICE, tr("Enviar mi posici\xC3\xB3n cada"), "");
    p.text = [this] { return secs_text(ST.pos_every_s); };
    p.step = [this](int d, bool w) { EDIT(s.pos_every_s = pick<uint16_t>({60, 120, 300, 600, 900, 1800, 3600}, s.pos_every_s, d, w)); };
    p.enabled = gps_on;
    Row &m = add(TOGGLE, tr("Enviar antes si me muevo"), "");
    m.get = [this] { return ST.pos_smart; };
    m.set = [this](bool v) {
        EDIT(s.pos_smart = v);
        return true;
    };
    m.enabled = gps_on;
    // posición inteligente de Meshtastic: se envía al avanzar esta distancia
    Row &mi = add(CHOICE, tr("Al moverme, enviar cada"), "");
    mi.text = [this] {
        char b[16];
        std::snprintf(b, sizeof(b), "%u m", (unsigned)ST.pos_smart_m);
        return std::string(b);
    };
    mi.step = [this](int d, bool w) { EDIT(s.pos_smart_m = pick<uint16_t>({50, 100, 150}, s.pos_smart_m, d, w)); };
    mi.enabled = [this] { return ST.gps && ST.pos_smart; };
    Row &t = add(CHOICE, tr("Grabar la ruta cada"), "");
    t.text = [this] { return secs_text(ST.track_every_s); };
    t.step = [this](int d, bool w) { EDIT(s.track_every_s = pick<uint8_t>({5, 10, 30, 60}, s.track_every_s, d, w)); };
    t.enabled = gps_on;
    Row &bt = add(CHOICE, tr("Enviar mi bater\xC3\xAD" "a cada"), "");
    bt.text = [this] { return secs_text(ST.bat_every_s); };
    bt.step = [this](int d, bool w) { EDIT(s.bat_every_s = pick<uint16_t>({1800, 3600, 7200}, s.bat_every_s, d, w)); };
    add(NOTE, tr("Tu posici\xC3\xB3n viaja exacta por el canal del equipo, a quienes se unieron. Enviarla m\xC3\xA1s seguido ocupa m\xC3\xA1s la red."));
}

void SettingsScreen::sec_messages()
{
    Row &f = add(TOGGLE, tr("Chats de mi equipo primero"), "", true);
    f.get = [this] { return ST.team_first; };
    f.set = [this](bool x) {
        EDIT(s.team_first = x);
        return true;
    };
    if (app_->on_play_tone) { // solo un equipo con parlante
        Row &sd = add(CHOICE, tr("Sonido"), "");
        sd.text = [this] {
            static const char *n[] = {"Todos los mensajes", "Solo directos", "Sin sonido"};
            return std::string(tr(n[ST.sound % 3]));
        };
        sd.step = [this](int d, bool w) { EDIT(s.sound = (uint8_t)pick<int>({SOUND_ALL, SOUND_DIRECT, SOUND_NONE}, s.sound, d, w)); };
        Row &tn = add(CHOICE, tr("Tono"), "");
        tn.text = [this] { return std::string(tr(tones()[ST.tone % tones().size()].name)); };
        tn.step = [this](int d, bool w) {
            std::vector<int> all;
            for (size_t k = 0; k < tones().size(); k++)
                all.push_back((int)k);
            int before = ST.tone;
            EDIT(s.tone = (uint8_t)pick<int>(all, s.tone, d, w));
            if (ST.tone != before && app_->on_play_tone) // se escucha al elegirlo
                app_->on_play_tone(tones()[ST.tone].rtttl);
        };
        tn.enabled = [this] { return ST.sound != SOUND_NONE; };
    }
    Row &q = add(ACTION, tr("Respuestas r\xC3\xA1pidas"), "");
    q.text = [] { return std::string(tr("Editar")); };
    q.act = [this] { app_->show(ScreenId::QuickReplies); };
    Row &k = add(CHOICE, tr("Borrar mensajes de m\xC3\xA1s de"), "");
    k.text = [this] {
        switch (ST.msg_keep_days) {
        case 1: return std::string(tr("1 d\xC3\xAD" "a"));
        case 7: return std::string(tr("7 d\xC3\xAD" "as"));
        case 30: return std::string(tr("30 d\xC3\xAD" "as"));
        default: return std::string(tr("Nunca"));
        }
    };
    k.step = [this](int d, bool w) { EDIT(s.msg_keep_days = pick<uint8_t>({0, 1, 7, 30}, s.msg_keep_days, d, w)); };
    Row &x = add(ACTION, tr("Borrar todos los chats"), "");
    x.text = [] { return std::string(tr("Borrar")); };
    x.confirm = true;
    x.act = [this] { app_->clear_all_chats(); };
    add(NOTE, tr("Los chats fuera de tu equipo marcan sus mensajes nuevos con un n\xC3\xBAmero gris en vez de azul."));
}

// Un modo: sus valores. Si es el modo en uso, cada cambio se aplica también a los ajustes
// (así sigue "en uso"); si no, solo cambia lo que hará el modo al tocarlo.
void SettingsScreen::sec_mode(int i)
{
    auto edit = [this, i](const std::function<void(ModeValues &)> &fn) {
        Settings s = app_->settings();
        bool used = mode_matches(s.modes[i], s);
        fn(s.modes[i]);
        if (used)
            mode_apply(s.modes[i], s);
        apply(s);
    };
#define MV app_->settings().modes[i]
    Row &b = add(CHOICE, tr("Brillo"), "");
    b.text = [this, i] { return pct(MV.brightness); };
    b.step = [edit](int d, bool w) { edit([&](ModeValues &m) { m.brightness = pick<uint8_t>({20, 40, 60, 80, 100}, m.brightness, d, w); }); };
    Row &o = add(CHOICE, tr("Apagar pantalla tras"), "");
    o.text = [this, i] { return secs_text(MV.screen_off_s); };
    o.step = [edit](int d, bool w) {
        edit([&](ModeValues &m) {
            static const std::vector<uint32_t> v = {15, 30, 60, 120, 300, 600, 100000};
            uint32_t n = pick<uint32_t>(v, m.screen_off_s ? m.screen_off_s : 100000, d, w);
            m.screen_off_s = (uint16_t)(n == 100000 ? 0 : n);
        });
    };
    Row &k = add(TOGGLE, tr("Luz del teclado"), "");
    k.get = [this, i] { return MV.kbd_light; };
    k.set = [edit](bool v) {
        edit([&](ModeValues &m) { m.kbd_light = v; });
        return true;
    };
    Row &th = add(CHOICE, tr("Tema"), "");
    th.text = [this, i] {
        static const char *n[] = {"No cambia", "Claro", "Oscuro", "Autom\xC3\xA1tico"};
        return std::string(tr(n[(MV.theme + 1) % 4]));
    };
    th.detail = [this, i] { return std::string(MV.theme < 0 ? tr("Queda el tema que est\xC3\xA9 puesto") : ""); };
    th.step = [edit](int d, bool w) { edit([&](ModeValues &m) { m.theme = (int8_t)pick<int>({-1, 0, 1, 2}, m.theme, d, w); }); };
    Row &p = add(CHOICE, tr("Enviar mi posici\xC3\xB3n cada"), "");
    p.text = [this, i] { return secs_text(MV.pos_every_s); };
    p.step = [edit](int d, bool w) { edit([&](ModeValues &m) { m.pos_every_s = pick<uint16_t>({60, 120, 300, 600, 900, 1800, 3600}, m.pos_every_s, d, w); }); };
    Row &sm = add(TOGGLE, tr("Enviar antes si me muevo"), "");
    sm.get = [this, i] { return MV.pos_smart; };
    sm.set = [edit](bool v) {
        edit([&](ModeValues &m) { m.pos_smart = v; });
        return true;
    };
    Row &t = add(CHOICE, tr("Grabar la ruta cada"), "");
    t.text = [this, i] { return secs_text(MV.track_every_s); };
    t.step = [edit](int d, bool w) { edit([&](ModeValues &m) { m.track_every_s = pick<uint8_t>({5, 10, 30, 60}, m.track_every_s, d, w); }); };
    Row &bt = add(CHOICE, tr("Enviar mi bater\xC3\xAD" "a cada"), "");
    bt.text = [this, i] { return secs_text(MV.bat_every_s); };
    bt.step = [edit](int d, bool w) { edit([&](ModeValues &m) { m.bat_every_s = pick<uint16_t>({1800, 3600, 7200}, m.bat_every_s, d, w); }); };
    Row &u = add(ACTION, tr("Usar este modo"), "");
    u.detail = [this, i] {
        return std::string(mode_matches(MV, app_->settings()) ? tr("En uso: cada cambio se aplica de inmediato")
                                                              : tr("Aplica estos valores ahora"));
    };
    u.text = [] { return std::string(tr("Usar")); };
    u.enabled = [this, i] { return !mode_matches(MV, app_->settings()); };
    u.act = [this, i] {
        Settings s = app_->settings();
        mode_apply(s.modes[i], s);
        apply(s);
    };
    Row &r = add(ACTION, tr("Valores de f\xC3\xA1" "brica"), tr("Los de este modo al instalar"));
    r.text = [] { return std::string(tr("Restaurar")); };
    r.enabled = [this, i] { return MV != DEFAULT_MODES[i]; };
    r.act = [edit, i] { edit([&](ModeValues &m) { m = DEFAULT_MODES[i]; }); };
#undef MV
}

void SettingsScreen::sec_map()
{
    Row &n = add(TOGGLE, tr("Mostrar solo mi equipo en el mapa"), "", true);
    n.get = [this] { return ST.map_team_only; };
    n.set = [this](bool x) {
        EDIT(s.map_team_only = x);
        return true;
    };
    Row &t = add(TOGGLE, tr("Autoguardar puntos de mi equipo"), "", true);
    t.get = [this] { return ST.pts_team == PointPolicy::Auto; };
    t.set = [this](bool x) {
        EDIT(s.pts_team = x ? PointPolicy::Auto : PointPolicy::Ask);
        return true;
    };
    Row &o = add(CHOICE, tr("Puntos de otros nodos"), "", true);
    o.text = [this] { return std::string(policy_name(ST.pts_others)); };
    o.detail = [this] {
        switch (ST.pts_others) {
        case PointPolicy::Auto: return std::string(tr("Se agregan solos a tus puntos"));
        case PointPolicy::Ask: return std::string(tr("Aparecen en Mensajes con \xC2\xAB" "Guardar punto\xC2\xBB"));
        default: return std::string(tr("Solo un aviso en el chat, sin guardarlos"));
        }
    };
    o.step = [this](int d, bool w) {
        static const std::vector<int> v = {(int)PointPolicy::Ask, (int)PointPolicy::Auto, (int)PointPolicy::Ignore};
        int cur = (int)ST.pts_others, i = 0;
        for (int k = 0; k < 3; k++)
            if (v[k] == cur)
                i = k;
        int j = w ? (i + d + 3) % 3 : std::clamp(i + d, 0, 2);
        EDIT(s.pts_others = (PointPolicy)v[j]);
    };
    Row &a = add(TOGGLE, tr("Compartir con \xC2\xAB" "Todo mi equipo\xC2\xBB"), tr("Primera opci\xC3\xB3n al compartir: marca a todos"), true);
    a.get = [this] { return ST.share_all_team; };
    a.set = [this](bool x) {
        EDIT(s.share_all_team = x);
        return true;
    };
}

void SettingsScreen::sec_channel()
{
    if (!ST.channel.on) {
        add(NOTE, tr("Un canal con clave propia: solo lo leen los equipos que la tienen. Un mensaje al canal llega a todo tu "
                  "equipo en un solo env\xC3\xADo, y el SOS y los puntos pueden usarlo."));
        Row &c = add(ACTION, tr("Crear canal privado"), tr("Nombre \xC2\xAB" "Equipo\xC2\xBB, se puede cambiar despu\xC3\xA9s"), true);
        c.text = [] { return std::string(tr("Crear")); };
        c.act = [this] { app_->create_channel(); };
        return;
    }
    Row &n = add(TEXT, tr("Nombre"), tr("Al cambiarlo, invitar de nuevo"));
    lv_obj_set_width(n.value, 110);
    limit_bytes(n.value, CHANNEL_NAME_MAX_BYTES);
    n.current = [this] { return ST.channel.name; };
    n.commit = [this](const std::string &v) { app_->rename_channel(v); };
    Row &k = add(STATIC, tr("Clave propia \xC2\xB7 AES-256"), "");
    k.detail = [this] { return tr("Huella ") + key_fingerprint(ST.channel.key) + tr(" \xC2\xB7 debe ser igual en cada equipo"); };
    add(CAPTION, tr("Tu equipo"));
    for (auto &node : app_->nodes()) {
        if (!node.in_team)
            continue;
        Row &m = add(MEMBER, node.name.c_str());
        set_bg(m.knob, node.color);
        uint32_t num = node.num;
        auto find = [this, num]() -> const TeamNode * {
            for (auto &x : app_->nodes())
                if (x.num == num)
                    return &x;
            return nullptr;
        };
        m.text = [this, num, find] {
            const TeamNode *x = find();
            if (!x)
                return std::string();
            if (x->relay)
                return std::string(tr("repetidor \xC2\xB7 no necesita la clave"));
            if (!x->has_pki)
                return std::string(tr("sin clave p\xC3\xBA" "blica \xC2\xB7 no se puede invitar"));
            const ChannelMember *cm = ST.member(num);
            if (cm && cm->state == ChannelMember::Joined)
                return tr("unido \xC2\xB7 ") + app_->local_hhmm(cm->epoch);
            if (cm && cm->state == ChannelMember::Invited)
                return tr("invitado ") + app_->local_hhmm(cm->epoch) + tr(" \xC2\xB7 sin respuesta");
            return std::string(tr("por invitar"));
        };
        m.color = [this, num, find] {
            const TeamNode *x = find();
            if (!x || x->relay || !x->has_pki)
                return col::MUTED;
            const ChannelMember *cm = ST.member(num);
            if (cm && cm->state == ChannelMember::Joined)
                return col::GREEN;
            if (cm && cm->state == ChannelMember::Invited)
                return col::AMBER;
            return col::INK2;
        };
    }
    Row &i = add(ACTION, tr("Invitar a mi equipo"), "", true);
    i.detail = [this] {
        int n = app_->pending_invites();
        return n ? tr("Env\xC3\xAD" "a la clave cifrada a los que faltan (") + std::to_string(n) + ")"
                 : std::string(tr("Todos los que pueden unirse ya est\xC3\xA1n"));
    };
    i.text = [] { return std::string(tr("Invitar")); };
    i.enabled = [this] { return app_->pending_invites() > 0; };
    i.act = [this] { app_->invite_team(); };
    Row &r = add(ACTION, tr("Cambiar clave"), tr("Todos tendr\xC3\xA1n que unirse de nuevo"));
    r.text = [] { return std::string(tr("Cambiar")); };
    r.confirm = true;
    r.act = [this] { app_->rekey_channel(); };
    Row &q = add(ACTION, tr("Quitar canal"), tr("Se borra el canal y su historial en este equipo"));
    q.text = [] { return std::string(tr("Quitar")); };
    q.confirm = true;
    q.act = [this] { app_->remove_channel(); };
    add(NOTE, tr("La invitaci\xC3\xB3n va por mensaje directo cifrado con la clave p\xC3\xBA" "blica de cada nodo y solo la entiende un "
              "equipo con esta interfaz. Los repetidores retransmiten el canal sin necesitar la clave."));
}

void SettingsScreen::sec_sos()
{
    // nunca dejar el SOS sin destino
    auto targets = [this](const Settings &s) {
        int n = 0;
        n += s.sos_direct && !app_->team_people().empty();
        n += s.sos_public;
        n += s.sos_team_ch && s.channel.on;
        return n;
    };
    auto guarded = [this, targets](bool Settings::*field, int row) {
        return [this, targets, field, row](bool v) {
            Settings s = app_->settings();
            s.*field = v;
            if (!v && targets(s) == 0) {
                rows_[row].flash = tr("Debe quedar al menos un destino para el SOS");
                return false;
            }
            apply(s);
            return true;
        };
    };
    Row &d = add(TOGGLE, tr("Directo a cada miembro"), "", true);
    d.get = [this] { return ST.sos_direct; };
    d.set = guarded(&Settings::sos_direct, (int)rows_.size() - 1);
    Row &p = add(TOGGLE, "", "");
    p.heading = [this] {
        for (auto &ch : app_->chats())
            if (ch.is_channel && ch.channel == 0)
                return tr("Canal p\xC3\xBA" "blico (") + ch.name + ")";
        return std::string(tr("Canal p\xC3\xBA" "blico"));
    };
    p.get = [this] { return ST.sos_public; };
    p.set = guarded(&Settings::sos_public, (int)rows_.size() - 1);
    Row &t = add(TOGGLE, "", "", true);
    t.heading = [this] { return ST.channel.on ? tr("Canal privado (") + ST.channel.name + ")" : std::string(tr("Canal privado")); };
    t.get = [this] { return ST.sos_team_ch && ST.channel.on; };
    t.set = guarded(&Settings::sos_team_ch, (int)rows_.size() - 1);
    t.enabled = [this] { return ST.channel.on; };
    Row &e = add(CHOICE, tr("Repetir cada"), "");
    e.text = [this] { return std::to_string(ST.sos_every_min) + tr(" min"); };
    e.step = [this](int dir, bool w) { EDIT(s.sos_every_min = pick<uint8_t>({1, 2, 5}, s.sos_every_min, dir, w)); };
    add(NOTE, tr("El SOS se activa manteniendo presionado el bot\xC3\xB3n SOS del inicio, y se cancela de la misma forma."));
}

void SettingsScreen::sec_node()
{
    Row &s = add(TEXT, tr("Nombre corto"), "");
    lv_obj_set_width(s.value, 64);
    limit_bytes(s.value, SHORT_NAME_MAX_BYTES);
    s.current = [this] { return ST.short_name; };
    s.commit = [this](const std::string &v) {
        std::string n = utf8_truncate_bytes(v, 4);
        if (n.empty())
            return; // vacío no: se queda el anterior
        EDIT(s.short_name = n);
    };
    Row &l = add(TEXT, tr("Nombre largo"), "");
    lv_obj_set_width(l.value, 150);
    limit_bytes(l.value, LONG_NAME_MAX_BYTES);
    l.current = [this] { return ST.long_name; };
    l.commit = [this](const std::string &v) {
        if (v.empty())
            return;
        EDIT(s.long_name = utf8_truncate_bytes(v, 39));
    };
    Row &z = add(CHOICE, tr("Zona horaria"), "");
    z.text = [this] { return std::string(tr(time_zones()[ST.tz % time_zones().size()].name)); };
    z.detail = [this] { return std::string(tr(time_zones()[ST.tz % time_zones().size()].detail)); };
    z.step = [this](int d, bool w) {
        int n = (int)time_zones().size(), j = ST.tz + d;
        j = w ? (j % n + n) % n : std::clamp(j, 0, n - 1);
        EDIT(s.tz = (uint8_t)j);
    };
    Row &i = add(STATIC, tr("Este equipo"), "");
    i.detail = [this] {
        const Status &st = app_->status();
        std::string t = st.node_id.empty() ? tr("nodo") : st.node_id;
        if (!st.hw.empty())
            t += " \xC2\xB7 " + st.hw;
        if (!st.firmware.empty())
            t += tr(" \xC2\xB7 firmware ") + st.firmware;
        return t;
    };
    Row &v = add(STATIC, "T-Field UI", "");
    v.text = [] { return std::string("v" TFIELD_VERSION); };
    if (!app_->status().restart_why.empty()) { // para saber qué pasó si se reinició sola
        Row &r = add(STATIC, tr("\xC3\x9Altimo reinicio inesperado"), " ");
        // el motivo puede ser largo (qué hacía cuando se trabó): en varias líneas
        r.grow = true;
        lv_obj_set_height(r.obj, LV_SIZE_CONTENT);
        lv_obj_set_style_pad_bottom(r.obj, 4, 0);
        lv_obj_set_height(r.desc, LV_SIZE_CONTENT);
        lv_label_set_long_mode(r.desc, LV_LABEL_LONG_MODE_WRAP);
        r.detail = [this] {
            const Status &st = app_->status();
            std::string t = tr(st.restart_why.c_str());
            if (st.restart_epoch && st.epoch) {
                int64_t local = (int64_t)st.restart_epoch + app_->utc_offset();
                char hm[8];
                std::snprintf(hm, sizeof(hm), "%02d:%02d", (int)(local / 3600 % 24), (int)(local / 60 % 60));
                t += " \xC2\xB7 " + chat_day(st.restart_epoch, st.epoch, app_->utc_offset()) + " " + hm;
            }
            if (st.restart_count > 1) {
                char n[32];
                std::snprintf(n, sizeof(n), tr(" \xC2\xB7 %u en total"), (unsigned)st.restart_count);
                t += n;
            }
            return t;
        };
    }
}

void SettingsScreen::sec_radio()
{
    Row &w = add(NOTE, tr("Todos los equipos deben tener la misma regi\xC3\xB3n y preset, o dejar\xC3\xA1n de verse. Aplicar reinicia "
                       "la radio: unos segundos sin red."));
    set_bg(w.obj, col::AMBER_BG);
    set_color(w.title, col::AMBER);
    Row &r = add(CHOICE, tr("Regi\xC3\xB3n LoRa"), "");
    r.text = [this] { return std::string(lora_regions()[p_region_ % lora_regions().size()].name); };
    r.detail = [this] { return std::string(tr(lora_regions()[p_region_ % lora_regions().size()].detail)); };
    r.step = [this](int d, bool wrap) {
        int n = (int)lora_regions().size(), j = p_region_ + d;
        p_region_ = (uint8_t)(wrap ? (j % n + n) % n : std::clamp(j, 0, n - 1));
        refresh_rows();
    };
    Row &p = add(CHOICE, tr("Preset"), "");
    p.text = [this] { return std::string(lora_presets()[p_preset_ % lora_presets().size()].name); };
    p.detail = [this] { return std::string(tr(lora_presets()[p_preset_ % lora_presets().size()].detail)); };
    p.step = [this](int d, bool wrap) {
        int n = (int)lora_presets().size(), j = p_preset_ + d;
        p_preset_ = (uint8_t)(wrap ? (j % n + n) % n : std::clamp(j, 0, n - 1));
        refresh_rows();
    };
    Row &h = add(CHOICE, tr("Saltos m\xC3\xA1ximos"), tr("Veces que se retransmite un mensaje"));
    h.text = [this] { return std::to_string(p_hops_); };
    h.step = [this](int d, bool wrap) {
        int j = p_hops_ + d;
        p_hops_ = (uint8_t)(wrap ? ((j - 1) % 7 + 7) % 7 + 1 : std::clamp(j, 1, 7));
        refresh_rows();
    };
    auto pending = [this] { return p_region_ != ST.region || p_preset_ != ST.preset || p_hops_ != ST.hops; };
    Row &a = add(ACTION, tr("Aplicar cambios"), "");
    a.detail = [pending] { return std::string(pending() ? tr("Cambios sin aplicar \xC2\xB7 se reinicia la radio") : tr("Sin cambios")); };
    a.text = [] { return std::string(tr("Aplicar")); };
    a.confirm = true;
    a.enabled = pending;
    a.act = [this] {
        uint8_t r = p_region_, p = p_preset_, h = p_hops_;
        EDIT(s.region = r; s.preset = p; s.hops = h);
    };
}

#undef EDIT
#undef ST

int SettingsScreen::focused_row() const
{
    lv_obj_t *f = group ? lv_group_get_focused(group) : nullptr;
    for (uint32_t i = 0; f && i < lv_group_get_obj_count(group); i++)
        if (lv_group_get_obj_by_index(group, i) == f)
            return (int)i;
    return -1;
}

void SettingsScreen::focus_row(int index)
{
    if (group && index >= 0 && index < (int)lv_group_get_obj_count(group))
        lv_group_focus_obj(lv_group_get_obj_by_index(group, (uint32_t)index));
}

} // namespace tfield
