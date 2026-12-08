// Bloqueo de pantalla y conexión con la app Meshtastic por Bluetooth: dos pantallas que tapan
// todo (en la capa de arriba de LVGL) y no dejan pasar las teclas a lo de atrás.
#include "tfield/app.h"
#include "tfield/i18n.h"
#include "tfield/ui.h"

#include <cstdio>

LV_IMAGE_DECLARE(tfield_topo_antuco);      // el volcán Antuco, como el arranque
LV_IMAGE_DECLARE(tfield_picto_lock_big);   // candado de la pantalla de bloqueo
LV_IMAGE_DECLARE(tfield_picto_bluetooth);  // pantalla de conexión con la app

namespace tfield {

using namespace ui;

namespace {
constexpr uint32_t SOS_RED = 0xB3261E; // el del SOS (app.cpp)
constexpr int32_t CARD_X = 10, CARD_W = SCREEN_W - 20, CARD_H = 58, CARD_Y0 = 78, CARD_GAP = 4;

lv_obj_t *tinted(lv_obj_t *parent, const lv_image_dsc_t *img, uint32_t color)
{
    lv_obj_t *i = lv_image_create(parent);
    lv_image_set_src(i, img);
    lv_obj_set_style_image_recolor(i, c(color), 0);
    lv_obj_set_style_image_recolor_opa(i, LV_OPA_COVER, 0);
    lv_obj_remove_flag(i, LV_OBJ_FLAG_CLICKABLE);
    return i;
}

void wait_keys_release()
{
    // el soltar de la bola no debe "hacer clic" en lo que quedó enfocado
    for (lv_indev_t *in = lv_indev_get_next(nullptr); in; in = lv_indev_get_next(in))
        if (lv_indev_get_type(in) == LV_INDEV_TYPE_KEYPAD || lv_indev_get_type(in) == LV_INDEV_TYPE_ENCODER)
            lv_indev_wait_release(in);
}
} // namespace

// ------------------------------------------------------------------- bloqueo
void App::lock()
{
    if (lock_ || connect_)
        return;
    build_lock();
    refresh_lock();
    refresh_input_group();
    if (on_lock)
        on_lock(true);
}

void App::unlock()
{
    if (!lock_)
        return;
    lv_obj_delete(lock_);
    lock_ = nullptr;
    if (lock_group_)
        lv_group_delete(lock_group_);
    lock_group_ = nullptr;
    refresh_input_group();
    if (on_lock)
        on_lock(false);
}

void App::trackball_hold(bool pressed)
{
    if (hold_timer_) {
        lv_timer_delete(hold_timer_);
        hold_timer_ = nullptr;
    }
    if (!pressed || connect_)
        return; // la pantalla de conexión tiene su propio botón que se mantiene
    if (!lock_) {
        // sobre algo que hace otra cosa al mantenerlo (SOS, respuestas rápidas, modos), no
        lv_group_t *g = active_group();
        lv_obj_t *f = g ? lv_group_get_focused(g) : nullptr;
        if (f && lv_obj_has_flag(f, HOLD_ACTS))
            return;
    }
    hold_timer_ = lv_timer_create(
        [](lv_timer_t *t) {
            auto *a = static_cast<App *>(lv_timer_get_user_data(t));
            lv_timer_delete(t);
            a->hold_timer_ = nullptr;
            wait_keys_release();
            if (a->locked())
                a->unlock();
            else
                a->lock();
        },
        LOCK_HOLD_MS, this);
}

void App::build_lock()
{
    lock_group_ = lv_group_create(); // vacío: ninguna tecla llega a la pantalla de atrás
    lock_ = box(lv_layer_top(), 0, 0, SCREEN_W, SCREEN_H, col::BG);
    lv_obj_add_flag(lock_, LV_OBJ_FLAG_CLICKABLE); // un toque (con la pantalla encendida) no pasa
    lock_topo_ = topo(lock_, &tfield_topo_antuco);

    // arriba: la ruta o el SOS a la izquierda; batería y GPS a la derecha, como en el inicio
    lock_state_ = label(lock_, &tfield_font_12b, col::INK, "");
    lv_obj_set_pos(lock_state_, 10, 4);
    lock_gps_ = label(lock_, &tfield_font_12b, col::INK, "");
    lock_pct_ = label(lock_, &tfield_font_12b, col::INK, "");
    lock_bat_ = battery(lock_, 0, 0);

    lock_clock_ = label(lock_, &tfield_font_48b, col::INK, "--:--");
    align(lock_clock_, LV_ALIGN_TOP_MID, 0, 20);
    lock_date_ = label(lock_, &tfield_font_14, col::INK2, "");
    align(lock_date_, LV_ALIGN_TOP_MID, 0, 56);

    // los mensajes nuevos: quién y qué dijo (los dos chats más recientes)
    for (int i = 0; i < 2; i++) {
        LockCard &k = lock_cards_[i];
        k.card = box(lock_, CARD_X, CARD_Y0 + i * (CARD_H + CARD_GAP), CARD_W, CARD_H, col::SURF);
        lv_obj_set_style_radius(k.card, 8, 0);
        border(k.card, col::LINE, 1);
        k.dot = box(k.card, 9, 8, 8, 8, col::BLUE);
        lv_obj_set_style_radius(k.dot, LV_RADIUS_CIRCLE, 0);
        k.who = label(k.card, &tfield_font_12b, col::INK, "");
        lv_obj_set_pos(k.who, 23, 4);
        lv_obj_set_width(k.who, CARD_W - 90);
        lv_label_set_long_mode(k.who, LV_LABEL_LONG_MODE_DOTS);
        k.time = label(k.card, &tfield_font_12, col::INK2, "");
        align(k.time, LV_ALIGN_TOP_RIGHT, -9, 4);
        k.text = label(k.card, &tfield_font_14, col::INK, "");
        lv_obj_set_pos(k.text, 9, 21);
        lv_obj_set_size(k.text, CARD_W - 18, 34); // dos renglones
        lv_label_set_long_mode(k.text, LV_LABEL_LONG_MODE_DOTS);
        ui::show(k.card, false);
    }
    lock_none_ = label(lock_, &tfield_font_14, col::INK2, tr("Sin mensajes nuevos"));
    align(lock_none_, LV_ALIGN_TOP_MID, 0, 128);
    lock_more_ = label(lock_, &tfield_font_12, col::INK2, "");
    align(lock_more_, LV_ALIGN_TOP_RIGHT, -12, 197);

    // cómo desbloquear
    lv_obj_t *row = box(lock_, 0, 0, SCREEN_W, 24, col::BG);
    lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, 0);
    align(row, LV_ALIGN_BOTTOM_MID, 0, -5);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row, 6, 0);
    tinted(row, &tfield_picto_lock_big, col::INK2);
    lock_hint_ = label(row, &tfield_font_12b, col::INK2, tr("Mant\xC3\xA9n la bola para desbloquear"));
}

void App::refresh_lock()
{
    if (!lock_)
        return;
    const Status &s = status_;
    char buf[48];
    if (s.epoch)
        snprintf(buf, sizeof(buf), "%02u:%02u", s.hour, s.minute);
    else
        snprintf(buf, sizeof(buf), "--:--");
    set_text(lock_clock_, buf);
    set_text(lock_date_, s.day.empty() ? std::string() : s.day + " " + s.month);

    // batería (enchufada: solo el rayo) y GPS
    snprintf(buf, sizeof(buf), s.gps_fix ? "GPS %u" : "GPS --", s.sats);
    set_text(lock_gps_, buf);
    align(lock_gps_, LV_ALIGN_TOP_RIGHT, -10, 4);
    if (charging(s.battery))
        set_text(lock_pct_, "");
    else if (s.battery >= 0) {
        snprintf(buf, sizeof(buf), "%d%%", s.battery);
        set_text(lock_pct_, buf);
    } else
        set_text(lock_pct_, "--");
    set_color(lock_pct_, battery_ink(s.battery, col::INK));
    battery_set(lock_bat_, s.battery, battery_ink(s.battery, col::INK));
    align_to(lock_pct_, lock_gps_, LV_ALIGN_OUT_LEFT_MID, -8, 0);
    if (charging(s.battery))
        align_to(lock_bat_, lock_gps_, LV_ALIGN_OUT_LEFT_MID, -8, 0);
    else
        align_to(lock_bat_, lock_pct_, LV_ALIGN_OUT_LEFT_MID, -3, 0);

    // arriba a la izquierda: el SOS propio o la ruta en curso
    if (sos_active_) {
        set_text(lock_state_, tr("SOS activo"));
        set_color(lock_state_, SOS_RED);
    } else if (track_.recording) {
        set_text(lock_state_, tr("\xE2\x80\xA2 Grabando ruta"));
        set_color(lock_state_, col::RED);
    } else
        set_text(lock_state_, "");

    // mensajes nuevos: el último que llegó a cada chat (chats_ va por actividad reciente)
    int shown = 0, more = 0;
    for (const Chat &ch : chats_) {
        if (!ch.unread)
            continue;
        auto it = messages_.find(ch.id);
        const Message *last = nullptr;
        if (it != messages_.end())
            for (auto m = it->second.rbegin(); m != it->second.rend() && !last; ++m)
                if (!m->mine)
                    last = &*m;
        if (!last)
            continue;
        if (shown == 2) {
            more++;
            continue;
        }
        LockCard &k = lock_cards_[shown++];
        bool sos = last->text.rfind("SOS ", 0) == 0;
        std::string who = ch.is_channel ? ch.name + " \xC2\xB7 " + last->from : ch.name;
        if (ch.unread > 1) {
            snprintf(buf, sizeof(buf), tr(" \xC2\xB7 %u nuevos"), (unsigned)ch.unread);
            who += buf;
        }
        set_text(k.who, who);
        set_text(k.time, last->time);
        set_text(k.text, last->text);
        uint32_t ink = sos ? col::SURF : col::INK;
        set_bg(k.card, sos ? SOS_RED : col::SURF);
        set_border_color(k.card, sos ? SOS_RED : col::LINE);
        for (lv_obj_t *t : {k.who, k.text})
            set_color(t, ink);
        set_color(k.time, sos ? col::SURF : col::INK2);
        set_bg(k.dot, sos ? col::SURF : (last->from_color ? last->from_color : ch.color ? ch.color : col::BLUE));
        ui::show(k.card, true);
    }
    for (int i = shown; i < 2; i++)
        ui::show(lock_cards_[i].card, false);
    ui::show(lock_none_, shown == 0);
    if (more) {
        snprintf(buf, sizeof(buf), more == 1 ? tr("y 1 chat m\xC3\xA1s") : tr("y %d chats m\xC3\xA1s"), more);
        set_text(lock_more_, buf);
        align(lock_more_, LV_ALIGN_TOP_RIGHT, -12, CARD_Y0 + 2 * (CARD_H + CARD_GAP) - 2);
    }
    ui::show(lock_more_, more > 0);
}

// --------------------------------------------------- conexión con la app
void App::connect_app()
{
    if (on_connect_app)
        on_connect_app();
}

void App::show_connect(uint32_t pin, const std::string &ble_name, bool rebooting)
{
    unlock(); // la conexión va por encima de todo
    connect_pin_ = pin;
    connect_name_ = ble_name;
    connect_rebooting_ = rebooting;
    if (connect_) {
        lv_obj_delete(connect_);
        connect_ = nullptr;
    }
    build_connect();
    refresh_input_group();
}

void App::build_connect()
{
    if (connect_group_)
        lv_group_delete(connect_group_);
    connect_group_ = lv_group_create();
    connect_ = box(lv_layer_top(), 0, 0, SCREEN_W, SCREEN_H, col::BG);
    lv_obj_add_flag(connect_, LV_OBJ_FLAG_CLICKABLE);
    topo(connect_, &tfield_topo_antuco);

    lv_obj_set_pos(tinted(connect_, &tfield_picto_bluetooth, col::BLUE), 12, 10);
    lv_obj_set_pos(label(connect_, &tfield_font_14b, col::INK, tr("Conexi\xC3\xB3n con la app")), 60, 12);
    lv_obj_set_pos(label(connect_, &tfield_font_12, col::INK2, tr("Meshtastic \xC2\xB7 Bluetooth")), 60, 31);

    if (!connect_pin_) { // saliendo: la T-Deck se reinicia y vuelve T-Field con el Bluetooth apagado
        lv_obj_t *r = label(connect_, &tfield_font_14b, col::INK, tr("Volviendo a T-Field\xE2\x80\xA6"));
        align(r, LV_ALIGN_TOP_MID, 0, 100);
        lv_obj_t *r2 = label(connect_, &tfield_font_12, col::INK2, tr("La T-Deck se reinicia con el Bluetooth apagado."));
        align(r2, LV_ALIGN_TOP_MID, 0, 124);
        return;
    }

    // el PIN, grande
    lv_obj_t *pin_box = box(connect_, 0, 0, 220, 70, col::SURF);
    lv_obj_set_style_radius(pin_box, 10, 0);
    border(pin_box, col::LINE, 1);
    align(pin_box, LV_ALIGN_TOP_MID, 0, 56);
    lv_obj_t *pl = label(pin_box, &tfield_font_12b, col::INK2, "PIN");
    align(pl, LV_ALIGN_TOP_MID, 0, 4);
    char buf[16];
    snprintf(buf, sizeof(buf), "%03u %03u", (unsigned)(connect_pin_ / 1000 % 1000), (unsigned)(connect_pin_ % 1000));
    lv_obj_t *pin = label(pin_box, &tfield_font_48b, col::BLUE, buf);
    align(pin, LV_ALIGN_TOP_MID, 0, 22);

    // qué buscar en la app: el nombre Bluetooth (nombre corto y el final de la MAC)
    lv_obj_t *col_ = box(connect_, 12, 132, SCREEN_W - 24, 60, col::BG);
    lv_obj_set_style_bg_opa(col_, LV_OPA_TRANSP, 0);
    lv_obj_set_flex_flow(col_, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(col_, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(col_, 3, 0);
    std::string how;
    if (!connect_name_.empty())
        how = std::string(tr("En la app Meshtastic, conecta \xC2\xAB")) + connect_name_ + tr("\xC2\xBB y escribe este PIN.");
    else
        how = tr("En la app Meshtastic, conecta esta T-Deck y escribe este PIN.");
    for (int k = 0; k < 2; k++) {
        lv_obj_t *l = label(col_, k ? &tfield_font_12 : &tfield_font_12b, k ? col::INK2 : col::INK,
                            k ? tr("O la app web en el PC, con Chrome o Edge.") : how.c_str());
        lv_obj_set_width(l, SCREEN_W - 24);
        lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_WRAP);
        lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    }

    if (connect_rebooting_) { // entrando: el PIN se ve antes del reinicio, para tenerlo a mano
        lv_obj_t *r = label(connect_, &tfield_font_12b, col::INK2, tr("Reiniciando la T-Deck\xE2\x80\xA6"));
        align(r, LV_ALIGN_BOTTOM_MID, 0, -16);
        return;
    }
    // volver: mantener el botón (con el dedo o la bola)
    hold_button(
        connect_, 12, SCREEN_H - 42, SCREEN_W - 24, 34, col::SURF, col::BLUE_BG, col::INK,
        tr("Mant\xC3\xA9n para volver a T-Field"), 2000,
        [](void *p) {
            lv_async_call( // fuera del evento del botón, que se borra
                [](void *p) {
                    auto *a = static_cast<App *>(p);
                    a->show_connect(0, "", true);
                    if (a->on_leave_connect)
                        a->on_leave_connect();
                },
                p);
        },
        this, connect_group_);
}

} // namespace tfield
