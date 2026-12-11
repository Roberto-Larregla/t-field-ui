// Bloqueo de pantalla y el aviso de que se apaga el Bluetooth: dos pantallas que tapan todo (en
// la capa de arriba de LVGL) y no dejan pasar las teclas a lo de atrás.
#include "tfield/app.h"
#include "tfield/i18n.h"
#include "tfield/ui.h"

#include <cstdio>

LV_IMAGE_DECLARE(tfield_topo_antuco);      // el volcán Antuco, como el arranque
LV_IMAGE_DECLARE(tfield_picto_lock_big);   // candado de la pantalla de bloqueo
LV_IMAGE_DECLARE(tfield_picto_bluetooth);  // aviso: apagando el Bluetooth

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
    if (lock_ || bt_off_)
        return;
    trace(14); // bloqueando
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
    trace(10); // desbloqueando (BlackBox del adaptador)
    lv_obj_delete(lock_);
    lock_ = nullptr;
    if (lock_group_)
        lv_group_delete(lock_group_);
    lock_group_ = nullptr;
    trace(11);
    refresh_input_group();
    trace(12);
    if (on_lock)
        on_lock(false);
    trace(13);
}

void App::trackball_hold(bool pressed)
{
    if (hold_timer_) {
        lv_timer_delete(hold_timer_);
        hold_timer_ = nullptr;
    }
    if (!pressed || bt_off_)
        return; // apagando el Bluetooth: no hay nada que bloquear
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
    if (sos_in_band_) // un SOS recibido sin ver se ve también bloqueada
        lv_obj_move_foreground(sos_in_band_);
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

// ------------------------------------------------ apagando el Bluetooth
void App::show_bluetooth_off()
{
    unlock(); // va por encima de todo
    if (bt_off_) {
        lv_obj_delete(bt_off_);
        bt_off_ = nullptr;
    }
    build_bluetooth_off();
    refresh_input_group();
}

void App::build_bluetooth_off()
{
    if (bt_off_group_)
        lv_group_delete(bt_off_group_);
    bt_off_group_ = lv_group_create(); // vacío: las teclas no hacen nada mientras se reinicia
    bt_off_ = box(lv_layer_top(), 0, 0, SCREEN_W, SCREEN_H, col::BG);
    lv_obj_add_flag(bt_off_, LV_OBJ_FLAG_CLICKABLE);
    topo(bt_off_, &tfield_topo_antuco);
    lv_obj_t *icon = tinted(bt_off_, &tfield_picto_bluetooth, col::INK2);
    align(icon, LV_ALIGN_TOP_MID, 0, 56);
    lv_obj_t *r = label(bt_off_, &tfield_font_14b, col::INK, tr("Apagando el Bluetooth\xE2\x80\xA6"));
    align(r, LV_ALIGN_TOP_MID, 0, 110);
    lv_obj_t *r2 = label(bt_off_, &tfield_font_12, col::INK2, tr("La T-Deck se reinicia y vuelve T-Field."));
    align(r2, LV_ALIGN_TOP_MID, 0, 134);
}

} // namespace tfield
