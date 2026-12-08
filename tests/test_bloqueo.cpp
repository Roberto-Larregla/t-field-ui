// Bloqueo de pantalla (candado del inicio, mantener la bola 1 s, al apagarse la pantalla) y
// la pantalla de conexión con la app Meshtastic por Bluetooth.
#include "harness.h"
#include "tfield/i18n.h"

#include <functional>
#include <string>
#include <vector>

using namespace tfield;
using th::app;
using th::rec;

namespace
{
std::vector<bool> lock_calls;

void hook_lock()
{
    lock_calls.clear();
    app->on_lock = [](bool l) { lock_calls.push_back(l); };
}

const char *HINT = "Mant\xC3\xA9n la bola para desbloquear";

lv_obj_t *by_label(lv_group_t *g, const std::string &txt)
{
    std::function<bool(lv_obj_t *)> has = [&](lv_obj_t *x) {
        if (lv_obj_check_type(x, &lv_label_class) && txt == lv_label_get_text(x))
            return true;
        for (uint32_t k = 0; k < lv_obj_get_child_count(x); k++)
            if (has(lv_obj_get_child(x, (int32_t)k)))
                return true;
        return false;
    };
    for (uint32_t i = 0; g && i < lv_group_get_obj_count(g); i++)
        if (has(lv_group_get_obj_by_index(g, i)))
            return lv_group_get_obj_by_index(g, i);
    return nullptr;
}
} // namespace

// El candado de la cabecera del inicio bloquea; mantener la bola 1 s desbloquea
APP_TEST(candado_del_inicio_bloquea)
{
    hook_lock();
    app->show(ScreenId::Home);
    th::tick(30);
    CHECK(!app->locked());
    th::tap(277, 11); // a la izquierda del nombre propio
    CHECK(app->locked());
    CHECK(th::visible_text(tr(HINT)));
    CHECK_EQ(lock_calls.size(), (size_t)1);
    CHECK(!lock_calls.empty() && lock_calls[0]);
    // un clic corto no desbloquea
    th::ball_press(500);
    CHECK(app->locked());
    th::ball_press(1200);
    CHECK(!app->locked());
    CHECK(!th::visible_text(tr(HINT)));
    CHECK_EQ(lock_calls.size(), (size_t)2);
    CHECK(lock_calls.size() == 2 && !lock_calls[1]);
    CHECK(app->current() == ScreenId::Home);
}

// Mantener la bola 1 s bloquea desde cualquier pantalla, y al desbloquear se vuelve donde estaba
// (el foco y el "soltar" no hacen clic en nada)
APP_TEST(mantener_la_bola_bloquea_y_vuelve_donde_estaba)
{
    app->show(ScreenId::Team);
    th::tick(30);
    lv_obj_t *f = lv_group_get_focused(app->team_screen.group);
    th::ball_press(1200);
    CHECK(app->locked());
    CHECK(app->current() == ScreenId::Team); // la pantalla de atrás sigue ahí
    th::ball_press(1200);
    CHECK(!app->locked());
    CHECK(app->current() == ScreenId::Team);
    CHECK(lv_group_get_focused(app->team_screen.group) == f);
    CHECK(!th::visible_text(tr("Volver"))); // no abrió la ficha del nodo enfocado
}

// Sobre lo que hace algo al mantenerlo (SOS, respuestas rápidas, modos), la bola no bloquea
APP_TEST(mantener_sobre_el_sos_no_bloquea)
{
    app->show(ScreenId::Home);
    lv_group_t *g = app->home.group;
    lv_group_focus_obj(lv_group_get_obj_by_index(g, lv_group_get_obj_count(g) - 1)); // SOS: el último
    th::ball_press(1200); // menos que los 2 s del SOS
    CHECK(!app->locked());
    CHECK(!app->sos_active());
    th::ball_press(2300);
    CHECK(app->sos_active());
    CHECK(!app->locked());
}

// Bloqueada, ninguna tecla ni toque hace nada (los accesos 1-4, Borrar, el teclado)
APP_TEST(bloqueada_no_responde)
{
    app->show(ScreenId::Home);
    app->lock();
    th::tick(30);
    th::kb('1');
    th::kb('4');
    th::kb(LV_KEY_BACKSPACE);
    th::ball(LV_KEY_DOWN);
    CHECK(app->current() == ScreenId::Home);
    CHECK(app->locked());
    th::tap(260, 160); // donde está "Ajustes"
    th::tap(260, 220); // y el SOS
    CHECK(app->current() == ScreenId::Home);
    CHECK(!app->sos_active());
    CHECK(app->locked());
}

// Lo que muestra: hora, batería, GPS y los chats con mensajes nuevos (quién y qué dijo)
APP_TEST(pantalla_de_bloqueo_muestra_los_mensajes_nuevos)
{
    app->lock();
    th::tick(30);
    CHECK(th::visible_text("GPS"));
    std::vector<const Chat *> unread;
    for (auto &c : app->chats())
        if (c.unread)
            unread.push_back(&c);
    CHECK(!unread.empty());
    for (size_t i = 0; i < unread.size() && i < 2; i++) {
        const auto &ms = app->messages(unread[i]->id);
        CHECK(!ms.empty());
        if (!ms.empty())
            CHECK(th::visible_text(ms.back().text));
        CHECK(th::visible_text(unread[i]->name));
    }
    CHECK(!th::visible_text(tr("Sin mensajes nuevos")));

    // llega uno nuevo estando bloqueada: aparece arriba
    Message m;
    m.from = "VEH1";
    m.time = "14:40";
    m.text = "Paso por el cruce del estero";
    app->add_message("node:3", m);
    th::tick(30);
    CHECK(th::visible_text("Paso por el cruce del estero"));
    CHECK(th::visible_text("VEH1"));
    CHECK(app->locked());
}

// Todo leído: "Sin mensajes nuevos"; un SOS ajeno se ve en rojo con su texto
APP_TEST(pantalla_de_bloqueo_sin_mensajes_y_con_sos)
{
    std::vector<std::string> ids;
    for (auto &c : app->chats())
        ids.push_back(c.id);
    for (auto &id : ids)
        app->open_chat(id);
    app->show(ScreenId::Home);
    app->lock();
    th::tick(30);
    CHECK(th::visible_text(tr("Sin mensajes nuevos")));
    Message m;
    m.from = "EQ2";
    m.time = "14:41";
    m.text = "SOS EQ2 -33.66 -70.37";
    app->add_message("node:2", m);
    th::tick(30);
    CHECK(!th::visible_text(tr("Sin mensajes nuevos")));
    CHECK(th::visible_text("SOS EQ2"));
}

// El tema de noche cambia solo: bloqueada, se rehace con los colores nuevos y sigue bloqueada
APP_TEST(bloqueada_cambia_el_tema)
{
    app->lock();
    Settings s = app->settings();
    s.theme = 1;
    app->set_settings(s);
    th::tick(30);
    CHECK(app->locked());
    CHECK(th::visible_text(tr(HINT)));
    th::ball_press(1200);
    CHECK(!app->locked());
}

// Ajustes › Nodo: "App Meshtastic" solo donde hay Bluetooth (el adaptador pone el gancho), y pide
// confirmación porque reinicia
APP_TEST(ajustes_conectar_a_la_app)
{
    app->show_settings_section(SettingsScreen::S_NODE);
    th::tick(30);
    CHECK(!th::visible_text(tr("App Meshtastic")));
    app->back();

    int asked = 0;
    app->on_connect_app = [&asked] {
        asked++;
        app->show_connect(482915, "EQ1_3f2a", true);
    };
    app->show_settings_section(SettingsScreen::S_NODE);
    th::tick(30);
    lv_obj_t *row = by_label(app->settings_screen.group, tr("App Meshtastic"));
    CHECK(row != nullptr);
    if (!row)
        return;
    lv_group_focus_obj(row);
    th::key(LV_KEY_ENTER);
    CHECK_EQ(asked, 0); // primero confirma
    th::key(LV_KEY_ENTER);
    CHECK_EQ(asked, 1);
    CHECK(app->connecting());
    CHECK(th::visible_text("482 915"));
    CHECK(th::visible_text("EQ1_3f2a"));
    CHECK(th::visible_text(tr("Reiniciando la T-Deck\xE2\x80\xA6")));
}

// La pantalla de conexión: el PIN y el nombre; nada la tapa ni la cierra salvo mantener "volver"
APP_TEST(pantalla_de_conexion)
{
    int left = 0;
    app->on_leave_connect = [&left] { left++; };
    app->lock(); // al arrancar con Bluetooth: va por encima de todo, sin bloqueo
    app->show_connect(7042, "EQ1_3f2a");
    th::tick(30);
    CHECK(app->connecting());
    CHECK(!app->locked());
    CHECK(th::visible_text("007 042")); // seis cifras, siempre
    CHECK(th::visible_text(tr("Mant\xC3\xA9n para volver a T-Field")));
    th::kb('1');
    th::kb(LV_KEY_BACKSPACE);
    th::ball(LV_KEY_DOWN);
    CHECK(app->connecting());
    app->lock(); // la pantalla que se apaga no la bloquea
    CHECK(!app->locked());
    th::ball_press(1200); // ni la bola
    CHECK(!app->locked());
    CHECK_EQ(left, 0);
    th::ball_press(2300); // "Mantén para volver" (2 s)
    th::tick(30);
    CHECK_EQ(left, 1);
    CHECK(th::visible_text(tr("Volviendo a T-Field\xE2\x80\xA6")));
    CHECK(!th::visible_text("007 042"));
}

// Sin el nombre Bluetooth (no se sabe), igual dice qué hacer
APP_TEST(pantalla_de_conexion_sin_nombre)
{
    app->show_connect(123456, "");
    th::tick(30);
    CHECK(th::visible_text("123 456"));
    CHECK(th::visible_text(tr("En la app Meshtastic, conecta esta T-Deck y escribe este PIN.")));
}
