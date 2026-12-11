// Pruebas de situaciones: la App completa con LVGL y los datos de ejemplo del simulador.
#include "tfield/format.h"
#include "tfield/gpx.h"
#include "demo.h"
#include "harness.h"

#include <algorithm>
#include <functional>

using namespace tfield;
using th::app;
using th::rec;

static bool valid_utf8(const std::string &s)
{
    for (size_t i = 0; i < s.size();) {
        unsigned char c = (unsigned char)s[i];
        size_t n = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 0;
        if (!n || i + n > s.size())
            return false;
        for (size_t k = 1; k < n; k++)
            if (((unsigned char)s[i + k] & 0xC0) != 0x80)
                return false;
        i += n;
    }
    return true;
}

static const TeamNode *node(uint32_t num)
{
    for (auto &n : app->nodes())
        if (n.num == num)
            return &n;
    return nullptr;
}

static lv_obj_t *last_in_group(lv_group_t *g) { return lv_group_get_obj_by_index(g, lv_group_get_obj_count(g) - 1); }

// ------------------------------------------------------------ navegación
APP_TEST(mapa_regla_varios_tramos)
{
    app->show(ScreenId::Map);
    MapScreen &m = app->map_screen;
    lv_obj_t *btn = m.ruler_button_obj();
    lv_obj_send_event(btn, LV_EVENT_CLICKED, nullptr); // activa: sin puntos
    th::tick(30);
    CHECK(m.ruler_on());
    CHECK_EQ((int)m.ruler_points(), 0);
    CHECK(th::visible_text("Regla: pon la cruz en el inicio"));
    lv_obj_send_event(btn, LV_EVENT_CLICKED, nullptr); // marca en la cruz
    th::tick(30);
    CHECK_EQ((int)m.ruler_points(), 1);
    lv_obj_send_event(btn, LV_EVENT_CLICKED, nullptr); // en el mismo lugar: no repite
    th::tick(30);
    CHECK_EQ((int)m.ruler_points(), 1);
    CHECK(th::visible_text("Mueve el mapa para marcar"));
    th::key(LV_KEY_RIGHT); // con la regla, las flechas mueven el mapa
    double live = m.ruler_distance_m();
    CHECK(live > 1);
    CHECK(th::visible_text("tramo"));
    lv_obj_send_event(btn, LV_EVENT_CLICKED, nullptr);
    th::tick(30);
    CHECK_EQ((int)m.ruler_points(), 2);
    CHECK_NEAR(m.ruler_distance_m(), live, 0.5);
    th::key(LV_KEY_DOWN);
    th::key(LV_KEY_ENTER); // Enter marca igual que el botón
    CHECK_EQ((int)m.ruler_points(), 3);
    CHECK(m.ruler_distance_m() > live + 1);
    // Esc quita el último punto; sin puntos, sale; después sube al inicio
    for (int k = 3; k > 0; k--) {
        th::key(LV_KEY_ESC);
        CHECK_EQ((int)m.ruler_points(), k - 1);
    }
    CHECK(m.ruler_on());
    th::key(LV_KEY_ESC);
    CHECK(!m.ruler_on());
    CHECK(app->current() == ScreenId::Map);
    th::key(LV_KEY_ESC);
    CHECK(app->current() == ScreenId::Home);
}

APP_TEST(navegacion_esc)
{
    // Esc sube un nivel, venga uno de donde venga: el chat abierto desde una ficha sube al inicio
    app->show(ScreenId::Team);
    app->show_node(2);
    app->open_direct_chat(2);
    CHECK(app->current() == ScreenId::Messages);
    CHECK_EQ(app->messages_screen.current, std::string("eq2"));
    th::key(LV_KEY_ESC);
    CHECK(app->current() == ScreenId::Home);
    th::key(LV_KEY_ESC); // en el inicio no pasa nada
    CHECK(app->current() == ScreenId::Home);

    // ficha, luego otra ficha: Esc va a la lista de Equipo, no a la ficha anterior
    app->show(ScreenId::Team);
    app->show_node(2);
    app->show_node(3);
    th::key(LV_KEY_ESC);
    CHECK(app->current() == ScreenId::Team);
    CHECK_EQ(app->team_screen.detail_num(), (uint32_t)0);
    th::key(LV_KEY_ESC);
    CHECK(app->current() == ScreenId::Home);

    // Ver en mapa desde una ficha: Esc quita lo elegido y después sube al inicio
    app->show(ScreenId::Team);
    app->show_node(2);
    app->show_node_on_map(2);
    CHECK(app->current() == ScreenId::Map);
    for (int i = 0; i < 4 && app->current() == ScreenId::Map; i++)
        th::key(LV_KEY_ESC);
    CHECK(app->current() == ScreenId::Home);

    // Ajustes: sección y modo suben a Ajustes; Respuestas rápidas, a donde se abrió
    app->show_settings_section(SettingsScreen::S_GPS);
    app->show_settings_section(SettingsScreen::S_MODE0 + 2);
    th::key(LV_KEY_ESC);
    CHECK(app->current() == ScreenId::Settings);
    CHECK_EQ(app->settings_screen.section(), -1);
    app->show(ScreenId::Messages);
    app->show(ScreenId::QuickReplies);
    th::key(LV_KEY_ESC);
    CHECK(app->current() == ScreenId::Messages);
    th::key(LV_KEY_ESC);
    CHECK(app->current() == ScreenId::Home);

    // muchas vistas seguidas: Esc siempre llega al inicio
    for (int i = 0; i < 30; i++) {
        app->show_node(i % 2 ? 2 : 3);
        app->show(ScreenId::Map);
        app->open_direct_chat(4);
        app->show_settings_section(i % SettingsScreen::S_COUNT);
    }
    for (int i = 0; i < 40; i++)
        th::key(LV_KEY_ESC);
    CHECK(app->current() == ScreenId::Home);

    // Ajustes › Mensajes › Respuestas rápidas › Esc › Esc › Esc
    app->show(ScreenId::Settings);
    app->show_settings_section(SettingsScreen::S_MESSAGES);
    app->show(ScreenId::QuickReplies);
    th::key(LV_KEY_ESC);
    CHECK(app->current() == ScreenId::Settings);
    CHECK_EQ(app->settings_screen.section(), (int)SettingsScreen::S_MESSAGES);
    th::key(LV_KEY_ESC);
    CHECK_EQ(app->settings_screen.section(), -1);
    th::key(LV_KEY_ESC);
    CHECK(app->current() == ScreenId::Home);
    // el teclado siempre maneja el grupo de la pantalla visible
    CHECK(lv_group_get_focused(app->active_group()) != nullptr);
}

// ------------------------------------------------------------------- SOS
APP_TEST(sos_destinos_y_confirmaciones)
{
    app->trigger_sos();
    CHECK(app->sos_active());
    CHECK_EQ(rec.sos.size(), (size_t)1);
    CHECK(rec.sos[0].rfind("1|SOS EQ1 19H", 0) == 0);
    CHECK(rec.sos[0].find("|longfast,terreno|2,3,4") != std::string::npos); // RPT1 (repetidor) no va
    CHECK(th::visible_text("SOS ACTIVO"));
    CHECK(th::visible_text("esperando confirmaci"));
    app->sos_ack(2);
    app->sos_ack(4);
    app->sos_ack(99); // un nodo que no estaba: se ignora
    CHECK(th::visible_text("Lo recibieron: EQ2 y BASE"));
    CHECK(th::visible_text("Esperando: VEH1"));
    th::tick(2 * 60 * 1000 + 100);
    CHECK_EQ(rec.sos.size(), (size_t)2);
    CHECK(rec.sos[1].find("|longfast,terreno|3") != std::string::npos); // reenvío directo solo a quien falta
    // Esc cierra la pantalla roja, pero el SOS sigue activo
    th::key(LV_KEY_ESC);
    CHECK(app->sos_active());
    CHECK(!th::visible_text("SOS ACTIVO"));
    CHECK(th::visible_text("2 de 3 lo recibieron"));
    th::tap(100, 8); // franja roja: vuelve a la pantalla del SOS
    CHECK(th::visible_text("SOS ACTIVO"));
    th::hold(206, 212, 2400); // mantener para cancelar
    CHECK(!app->sos_active());
    CHECK(rec.sos.back().rfind("0|SOS cancelado EQ1", 0) == 0);
    CHECK(rec.sos.back().find("|2,3,4") != std::string::npos);
    CHECK(!th::visible_text("SOS activo"));
}

// Sin dato de precisión del GPS no se dice "±0 m" (ni en el mapa ni en el SOS); con HDOP, se estima
APP_TEST(sin_precision_no_dice_0_m)
{
    Position p = app->position();
    p.valid = true;
    p.acc_m = 0;
    p.hdop = 0;
    app->set_position(p);
    CHECK(app->sos_text().find("\xC2\xB1") == std::string::npos);
    app->show(ScreenId::Map);
    th::tick(50);
    CHECK(!th::visible_text("\xC2\xB1" "0 m"));
    p.hdop = 120;
    app->set_position(p);
    th::tick(50);
    CHECK(app->sos_text().find("\xC2\xB1" "4m ") != std::string::npos);
}

// Un SOS de otro equipo: franja roja arriba, en todas las pantallas, hasta verlo
APP_TEST(sos_recibido_franja_hasta_verlo)
{
    const std::string sos = "SOS EQ2 19H 340621 6217250 \xC2\xB1" "5m 600m 09:54\a";
    Message m;
    m.from = "EQ2";
    m.text = sos;
    app->add_message("terreno", m);
    CHECK(app->incoming_text(2, "terreno", sos));
    CHECK_EQ(app->sos_alerts(), (size_t)1);
    th::tick(20);
    CHECK(th::visible_text("SOS de EQ2 \xC2\xB7 19H 340621 6217250"));
    // la campana no se dibuja
    CHECK(!th::visible_text("\a"));
    // el mismo SOS por otro camino (directo): sigue siendo uno
    app->incoming_text(2, "node:2", sos);
    CHECK_EQ(app->sos_alerts(), (size_t)1);
    // un mensaje normal no
    CHECK(!app->incoming_text(3, "terreno", "Voy en camino"));
    // en otra pantalla, sigue ahí
    app->show(ScreenId::Settings);
    th::tick(20);
    CHECK(th::visible_text("SOS de EQ2"));
    // bloqueada también se ve
    app->lock();
    th::tick(20);
    CHECK(th::visible_text("SOS de EQ2"));
    app->unlock();
    th::tick(20);
    // tocarla abre el chat y la quita
    th::tap(150, 8);
    th::tick(20);
    CHECK(app->current() == ScreenId::Messages);
    CHECK_EQ(app->sos_alerts(), (size_t)0);
    CHECK(!th::visible_text("SOS de EQ2"));
    // con ese chat a la vista, uno nuevo no pone franja
    app->incoming_text(2, "node:2", sos);
    CHECK_EQ(app->sos_alerts(), (size_t)0);
    // la cancelación: franja ámbar hasta verla
    app->show(ScreenId::Home);
    app->incoming_text(2, "terreno", "SOS cancelado EQ2 10:02");
    th::tick(20);
    CHECK(th::visible_text("EQ2 cancel\xC3\xB3 su SOS"));
    app->open_chat("terreno");
    CHECK_EQ(app->sos_alerts(), (size_t)0);
    // con el SOS propio activo, la franja va bajo la propia
    app->incoming_text(4, "terreno", "SOS BASE 19H 1 2 3m 10:05");
    app->trigger_sos();
    th::key(LV_KEY_ESC); // cierra la pantalla roja propia
    th::tick(20);
    CHECK(th::visible_text("SOS de BASE"));
    CHECK(th::visible_text("SOS activo"));
    app->cancel_sos();
}

APP_TEST(sos_sin_destinos)
{
    Settings s = app->settings();
    s.sos_direct = false;
    s.sos_public = false;
    s.sos_team_ch = false;
    app->update_settings(s);
    app->trigger_sos();
    CHECK(rec.sos.back().find("|longfast|") != std::string::npos); // nunca sin destino
    app->cancel_sos();
    // sin canales ni equipo conocidos (recién encendido): canal principal
    app->set_chats({});
    app->set_team({});
    app->trigger_sos();
    CHECK(rec.sos.back().find("|@primary|") != std::string::npos);
    CHECK(th::visible_text("canal principal"));
    app->cancel_sos();
}

APP_TEST(sos_con_teclado)
{
    // en la T-Deck el teclado no informa "tecla mantenida": Enter 3 veces equivale a mantener
    lv_obj_t *sos = last_in_group(app->home.group);
    lv_group_focus_obj(sos);
    th::key(LV_KEY_ENTER);
    th::key(LV_KEY_ENTER);
    CHECK(!app->sos_active());
    th::key(LV_KEY_ENTER);
    CHECK(app->sos_active());
    // un toque corto en la pantalla no activa nada (solo mantener)
    app->cancel_sos();
    th::tap(300, 226);
    th::tap(300, 226);
    th::tap(300, 226);
    CHECK(!app->sos_active());
    // Enter lentos (más de 2 s entre ellos) no cuentan
    lv_group_focus_obj(last_in_group(app->home.group));
    th::key(LV_KEY_ENTER);
    th::tick(2500);
    th::key(LV_KEY_ENTER);
    th::tick(2500);
    th::key(LV_KEY_ENTER);
    CHECK(!app->sos_active());
}

// ------------------------------------------------------------ canal privado
APP_TEST(canal_privado)
{
    std::string fp0 = key_fingerprint(app->settings().channel.key);
    app->remove_channel();
    CHECK(!app->settings().channel.on);
    bool has = false;
    for (auto &c : app->chats())
        has |= c.id == "terreno";
    CHECK(!has);
    app->create_channel();
    CHECK(app->settings().channel.on);
    CHECK_EQ(app->settings().channel.name, std::string("Equipo"));
    CHECK(!rec.channel_sets.empty() && rec.channel_sets.back() == "Equipo");
    app->rename_channel("Muy largo con \xC3\xB1" "and\xC3\xBA");
    CHECK(app->settings().channel.name.size() <= 11);
    CHECK(valid_utf8(app->settings().channel.name));
    std::string before = app->settings().channel.name;
    app->rename_channel("   ");
    CHECK_EQ(app->settings().channel.name, before);
    // Q7XA al equipo: sin clave pública, no se le invita
    app->set_in_team(11, true);
    rec.invites.clear();
    int n = app->invite_team();
    CHECK_EQ(n, 3);
    CHECK(std::find(rec.invites.begin(), rec.invites.end(), 11u) == rec.invites.end());
    CHECK(std::find(rec.invites.begin(), rec.invites.end(), 5u) == rec.invites.end()); // repetidor
    app->channel_joined(2);
    CHECK(app->settings().member(2) && app->settings().member(2)->state == ChannelMember::Joined);
    CHECK_EQ(app->pending_invites(), 2);
    app->show_settings_section(SettingsScreen::S_CHANNEL);
    CHECK(th::visible_text("sin clave p"));
    CHECK(th::visible_text("unido"));
    std::string fp1 = key_fingerprint(app->settings().channel.key);
    app->rekey_channel();
    CHECK(key_fingerprint(app->settings().channel.key) != fp1);
    CHECK_EQ(app->pending_invites(), 3);
    // invitación recibida: reemplaza el canal
    ChannelKey k{};
    k[0] = 9;
    app->receive_channel_invite(3, "Cumbre", k);
    uint32_t inv = 0;
    for (auto &m : app->messages("eq2"))
        (void)m;
    std::string vchat;
    for (auto &c : app->chats())
        if (c.name == "VEH1")
            vchat = c.id;
    CHECK(!vchat.empty());
    for (auto &m : app->messages(vchat))
        if (m.invite_id)
            inv = m.invite_id;
    CHECK(inv != 0);
    CHECK(app->accept_invite(inv));
    CHECK(!app->accept_invite(inv)); // dos veces no
    CHECK_EQ(app->settings().channel.name, std::string("Cumbre"));
    CHECK(app->settings().channel.key == k);
    CHECK(app->settings().member(3) && app->settings().member(3)->state == ChannelMember::Joined);
    int channels_named = 0;
    for (auto &c : app->chats())
        channels_named += c.name == before ? 1 : 0;
    CHECK_EQ(channels_named, 0); // el canal anterior se fue
    // quitar el canal con un SOS activo no deja destinos rotos
    app->trigger_sos();
    app->remove_channel();
    th::tick(2 * 60 * 1000 + 100);
    CHECK(rec.sos.back().find("canal:Cumbre") == std::string::npos);
    app->cancel_sos();
    (void)fp0;
}

// ---------------------------------------------------------------- puntos
APP_TEST(puntos_recibidos)
{
    size_t n0 = app->waypoints().size();
    Waypoint w;
    w.name = "Mirador";
    w.from = "MNT4";
    w.lat = -33.62;
    w.lon = -70.34;
    app->receive_waypoint(w, "longfast"); // otros: preguntar
    CHECK_EQ(app->waypoints().size(), n0);
    uint32_t pid = app->messages("longfast").back().pending_wp;
    CHECK(pid != 0);
    CHECK(app->accept_waypoint(pid) != 0);
    CHECK_EQ(app->waypoints().size(), n0 + 1);
    CHECK_EQ(app->accept_waypoint(pid), (uint32_t)0);
    CHECK(app->messages("longfast").back().waypoint_id != 0);
    // ignorar
    Settings s = app->settings();
    s.pts_others = PointPolicy::Ignore;
    app->update_settings(s);
    app->receive_waypoint(w, "longfast");
    CHECK_EQ(app->waypoints().size(), n0 + 1);
    // del equipo: se guarda solo
    w.from = "EQ2";
    app->receive_waypoint(w, "eq2");
    CHECK_EQ(app->waypoints().size(), n0 + 2);
    // de un nodo sin chat todavía: el chat se crea y el aviso se ve
    s.pts_others = PointPolicy::Ask;
    app->update_settings(s);
    w.from = "NUEVO";
    app->receive_waypoint(w, "node:77");
    bool found = false;
    for (auto &c : app->chats())
        found |= c.id == "node:77";
    CHECK(found);
    CHECK_EQ(app->messages("node:77").size(), (size_t)1);
}

// ------------------------------------------------------------- mensajes
APP_TEST(mensajes_limites)
{
    Message m;
    m.from = "EQ2";
    m.time = "14:40";
    for (int i = 0; i < 300; i++) {
        m.text = "mensaje " + std::to_string(i);
        app->add_message("eq2", m);
    }
    CHECK(app->messages("eq2").size() <= 100); // memoria acotada
    CHECK_EQ(app->messages("eq2").back().text, std::string("mensaje 299"));
    m.text = std::string(300, 'x');
    app->add_message("eq2", m);
    app->show(ScreenId::Messages);
    app->open_chat("eq2");
    app->messages_screen.show_chat("eq2");
    th::tick(100);
    CHECK(lv_obj_get_child_count(app->messages_screen.conversation()) <= 60); // no dibuja cientos de burbujas
    // mensaje a un chat desconocido: se crea
    app->add_message("node:88", m);
    bool found = false;
    for (auto &c : app->chats())
        found |= c.id == "node:88";
    CHECK(found);
    // límite en bytes (Meshtastic): 150 "ñ" son 300 bytes
    app->messages_screen.focus_input();
    std::string many;
    for (int i = 0; i < 150; i++)
        many += "\xC3\xB1";
    th::type(many);
    lv_obj_t *ta = th::focused();
    CHECK(ta && lv_obj_check_type(ta, &lv_textarea_class));
    if (ta)
        CHECK(std::string(lv_textarea_get_text(ta)).size() <= MSG_MAX_BYTES);
    CHECK(th::visible_text("/200"));
    // enviar con Enter
    th::key(LV_KEY_ENTER);
    CHECK(!rec.sent.empty());
    if (!rec.sent.empty())
        CHECK(rec.sent.back().size() <= std::string("eq2|").size() + MSG_MAX_BYTES);
    // vacío o solo espacios: no se envía
    size_t n = rec.sent.size();
    th::type("   ");
    th::key(LV_KEY_ENTER);
    CHECK_EQ(rec.sent.size(), n);
}

APP_TEST(mensajes_no_saltan)
{
    Message m;
    m.from = "EQ2";
    m.time = "14:40";
    for (int i = 0; i < 40; i++) {
        m.text = "linea " + std::to_string(i);
        app->add_message("eq2", m);
    }
    app->show(ScreenId::Messages);
    app->open_chat("eq2");
    app->messages_screen.show_chat("eq2");
    th::tick(50);
    lv_obj_t *conv = app->messages_screen.conversation();
    lv_obj_scroll_to_y(conv, 0, LV_ANIM_OFF); // leyendo lo de arriba
    lv_obj_t *first = lv_obj_get_child(conv, 0);
    // llega telemetría del equipo y un mensaje a otro chat: la conversación no se rehace ni salta
    app->set_team(demo::team(60));
    m.text = "otro chat";
    app->add_message("base", m);
    th::tick(50);
    CHECK(lv_obj_get_child(conv, 0) == first);
    CHECK_EQ((int)lv_obj_get_scroll_y(conv), 0);
}

// ------------------------------------------------- chats fuera del equipo
APP_TEST(chats_fuera_del_equipo_en_gris)
{
    for (auto &c : app->chats()) {
        if (c.id == "longfast")
            CHECK(app->chat_outside_team(c)); // canal público
        if (c.id == "eq2")
            CHECK(!app->chat_outside_team(c)); // compañero
    }
}

// ---------------------------------------------------------------- equipo
APP_TEST(equipo_se_guarda)
{
    // quién está en el equipo se guarda en los ajustes, no se pierde al reiniciar
    int saved = rec.settings_saved;
    app->set_in_team(9, true);
    th::tick(2100); // el guardado se agrupa (flash)
    CHECK(rec.settings_saved > saved);
    auto &t = app->settings().team;
    CHECK(std::find(t.begin(), t.end(), 9u) != t.end());
    // un nodo nuevo que aparece en la red no entra solo al equipo
    auto nodes = demo::team(0);
    TeamNode x;
    x.num = 77;
    x.name = "NUEV";
    x.in_team = true; // lo que traería el adaptador por defecto
    nodes.push_back(x);
    app->set_team(nodes);
    CHECK(node(77) && !node(77)->in_team);
    CHECK(node(9) && node(9)->in_team);
    // otra App con esos ajustes (como al reiniciar)
    App *b = new App();
    b->init();
    b->hide_splash();
    b->set_settings(app->settings());
    b->set_team(demo::team(0));
    bool nine = false, eleven = true;
    for (auto &n : b->nodes()) {
        if (n.num == 9)
            nine = n.in_team;
        if (n.num == 11)
            eleven = n.in_team;
    }
    CHECK(nine);
    CHECK(!eleven);
}

APP_TEST(equipo_nodo_desaparece)
{
    app->show(ScreenId::Team);
    app->show_node(3);
    CHECK_EQ(app->team_screen.detail_num(), (uint32_t)3);
    auto nodes = demo::team(0);
    nodes.erase(std::remove_if(nodes.begin(), nodes.end(), [](const TeamNode &n) { return n.num == 3; }), nodes.end());
    app->set_team(nodes);
    CHECK_EQ(app->team_screen.detail_num(), (uint32_t)0);
    th::key(LV_KEY_ESC);
    th::key(LV_KEY_ESC);
    CHECK(app->current() == ScreenId::Home);
    app->set_team({});
    app->show(ScreenId::Team);
    CHECK(th::visible_text("Tu equipo est\xC3\xA1 vac\xC3\xAD" "o")); // pantalla vacía de "Mi equipo"
    th::tap(150, 22 + 12); // pestaña "Toda la red"
    CHECK(th::visible_text("A\xC3\xBAn no se oye a nadie"));
    app->show(ScreenId::Home);
    CHECK(th::visible_text("Sin equipo"));
    app->request_team_positions(); // sin equipo: no hace nada
    CHECK(rec.pos_requests.empty());
}

APP_TEST(pedir_posiciones)
{
    app->show(ScreenId::Team);
    CHECK_EQ(app->request_team_positions(), 3);
    CHECK(th::visible_text("Pidiendo su posici"));
    app->position_received(2);
    app->position_received(4);
    CHECK(th::visible_text("2 de 3"));
    app->position_received(3);
    CHECK(th::visible_text("Llegaron las 3"));
    th::tick(46000);
    CHECK(th::visible_text("en contacto"));
}

// Un compañero sin GPS contesta "sin posición": no se anuncia como posición recibida
APP_TEST(pedir_posiciones_sin_gps)
{
    app->show(ScreenId::Team);
    CHECK_EQ(app->request_team_positions(), 3);
    app->position_received(2);
    app->position_received(4, false);
    CHECK(th::visible_text("2 de 3"));
    app->position_received(3);
    CHECK(th::visible_text("Sin posici\xC3\xB3n: "));
    CHECK(!th::visible_text("Llegaron las 3"));
    // en la ficha del nodo
    app->show_node(4);
    app->request_position(4);
    app->position_received(4, false);
    CHECK(th::visible_text("Contest\xC3\xB3 sin posici\xC3\xB3n"));
    CHECK(!th::visible_text("Posici\xC3\xB3n recibida"));
    app->position_received(4);
    CHECK(th::visible_text("Posici\xC3\xB3n recibida"));
}

// La batería de un compañero de hace rato (o de antes de encender) va en gris y dice de cuándo
// es; al pedir posiciones también se pide la batería vieja.
APP_TEST(bateria_vieja_de_un_companero)
{
    std::vector<TeamNode> t = app->nodes();
    for (auto &n : t) {
        if (n.num == 4)
            n.battery = 101, n.bat_age_s = 2 * 3600 + 300; // "enchufado" hace 2 h
        if (n.num == 2)
            n.battery = 64, n.bat_age_s = 600;
        if (n.num == 3)
            n.battery = 18, n.bat_age_s = 0xffffffff; // de antes de encender
    }
    app->set_team(t);
    app->show_node(4);
    th::tick(5);
    CHECK(th::visible_text("hace 2 h"));
    app->show_node(2);
    th::tick(5);
    CHECK(th::visible_text("bater\xC3\xAD" "a \xC2\xB7 3,92 V")); // reciente: el voltaje, como siempre
    CHECK(!th::visible_text("dato antiguo"));
    app->show_node(3);
    th::tick(5);
    CHECK(th::visible_text("dato antiguo"));
    CHECK(battery_old(t[0]) == (t[0].bat_age_s > BATTERY_OLD_S && t[0].battery >= 0));
    app->show(ScreenId::Home);
    th::tick(5);
    app->show(ScreenId::Team);
    rec.bat_requests.clear();
    rec.pos_requests.clear();
    app->request_team_positions();
    auto asked = [](uint32_t num) {
        return std::find(rec.bat_requests.begin(), rec.bat_requests.end(), num) != rec.bat_requests.end();
    };
    CHECK(asked(4) && asked(3));
    CHECK(!asked(2)); // de hace 10 min: no se pide
    CHECK(!rec.pos_requests.empty());
    rec.bat_requests.clear();
    app->request_position(2);
    CHECK(!asked(2));
    app->request_position(4);
    CHECK(asked(4));
}

// La tarjeta sacada con T-Field funcionando: marcar un punto avisa que no se pudo escribir y
// no lo tapa con «guardado»
APP_TEST(punto_sin_tarjeta_avisa)
{
    app->show(ScreenId::Map);
    th::tick(20);
    rec.sd_ok = false; // T-Field la vio al encender, pero ya no está
    th::tap(120, 226); // Marcar
    th::tick(20);
    CHECK(th::visible_text("Nuevo punto"));
    // el botón «Guardar» del diálogo (el padre de su texto)
    std::function<lv_obj_t *(lv_obj_t *)> find = [&](lv_obj_t *o) -> lv_obj_t * {
        if (lv_obj_check_type(o, &lv_label_class) && !lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN) &&
            std::string(lv_label_get_text(o)) == "Guardar" && !lv_obj_has_flag(lv_obj_get_parent(o), LV_OBJ_FLAG_HIDDEN))
            return lv_obj_get_parent(o);
        for (uint32_t i = 0; i < lv_obj_get_child_count(o); i++)
            if (lv_obj_t *r = find(lv_obj_get_child(o, (int32_t)i)))
                return r;
        return nullptr;
    };
    lv_obj_t *save = find(lv_screen_active());
    CHECK(save != nullptr);
    if (save)
        lv_obj_send_event(save, LV_EVENT_CLICKED, nullptr);
    th::tick(20);
    CHECK(th::visible_text("No se pudo escribir en la tarjeta SD"));
    CHECK(!th::visible_text("Punto P")); // no «Punto P4 guardado» encima del aviso
    rec.sd_ok = true;
}

// Tocar el nombre de quien escribió (en su burbuja) abre su ficha; Borrar vuelve al chat
APP_TEST(nombre_en_la_burbuja_abre_la_ficha)
{
    Message m;
    m.from = "EQ2";
    m.from_num = 2;
    m.text = "Llegamos al portezuelo";
    app->add_message("longfast", m);
    app->show(ScreenId::Messages);
    app->open_chat("longfast");
    th::tick(50);
    CHECK_EQ(app->messages_screen.current, std::string("longfast"));
    // la etiqueta del nombre en la burbuja (guarda el número del nodo)
    std::function<lv_obj_t *(lv_obj_t *)> find = [&](lv_obj_t *o) -> lv_obj_t * {
        if (lv_obj_check_type(o, &lv_label_class) && std::string(lv_label_get_text(o)) == "EQ2" &&
            lv_obj_has_flag(lv_obj_get_parent(o), LV_OBJ_FLAG_CLICKABLE) &&
            (uintptr_t)lv_obj_get_user_data(lv_obj_get_parent(o)) == 2)
            return lv_obj_get_parent(o);
        for (uint32_t i = 0; i < lv_obj_get_child_count(o); i++)
            if (lv_obj_t *r = find(lv_obj_get_child(o, (int32_t)i)))
                return r;
        return nullptr;
    };
    lv_obj_t *tag = find(lv_screen_active());
    CHECK(tag != nullptr);
    if (!tag)
        return;
    lv_obj_send_event(tag, LV_EVENT_CLICKED, nullptr);
    th::tick(50);
    CHECK(app->current() == ScreenId::Team);
    CHECK(th::visible_text("Equipo 2")); // su ficha (nombre largo)
    th::key(LV_KEY_ESC);
    th::tick(50);
    CHECK(app->current() == ScreenId::Messages);
    CHECK_EQ(app->messages_screen.current, std::string("longfast"));
    // un nodo que no está en la lista: el nombre no se toca
    Message x;
    x.from = "ZZ9";
    x.from_num = 99999;
    x.text = "hola";
    app->add_message("longfast", x);
    th::tick(50);
    std::function<bool(lv_obj_t *)> clickable_zz = [&](lv_obj_t *o) -> bool {
        if (lv_obj_check_type(o, &lv_label_class) && std::string(lv_label_get_text(o)) == "ZZ9")
            return lv_obj_has_flag(lv_obj_get_parent(o), LV_OBJ_FLAG_CLICKABLE);
        for (uint32_t i = 0; i < lv_obj_get_child_count(o); i++)
            if (clickable_zz(lv_obj_get_child(o, (int32_t)i)))
                return true;
        return false;
    };
    CHECK(!clickable_zz(lv_screen_active()));
}

// ------------------------------------------------------------------ mapa
APP_TEST(mapa_sin_gps_y_rutas)
{
    Position p;
    p.valid = false;
    app->set_position(p);
    app->show(ScreenId::Map);
    th::tap(120, 226); // Marcar punto aquí
    CHECK(th::visible_text("Sin posici"));
    app->start_recording();
    app->stop_recording();
    app->show(ScreenId::Home);
    app->show(ScreenId::Map);
    th::tap(40, 226); // Grabar → "¿Grabar?"; otra vez → graba; otra vez → detiene y pregunta
    CHECK(!app->track().recording);
    CHECK(th::visible_text("toca otra vez"));
    th::tap(40, 226);
    CHECK(app->track().recording);
    th::tap(40, 226);
    CHECK(th::visible_text("Ruta detenida"));
    CHECK(th::visible_text("Desechar"));
    CHECK(!th::visible_text("Guardar")); // sin puntos no hay nada que guardar
    th::key(LV_KEY_ESC);                 // Esc: sigue grabando
    CHECK(app->track().recording);
    // nombres de archivo que no chocan
    Track t;
    t.pts = {{-33.64, -70.35, 1500, 1}, {-33.63, -70.34, 1510, 70}};
    app->set_track(t);
    std::string f1 = app->save_track("R1 Subida mirador", "");
    CHECK(f1 != "/tfield/rutas/R1_Subida_mirador.gpx"); // ya existía (ruta de ejemplo)
    app->set_track(t);
    std::string f2 = app->save_track("Otra", "");
    uint32_t id2 = app->saved_tracks().back().id;
    rec.deleted.clear();
    app->update_track(id2, "R1 Subida mirador", "");
    std::vector<std::string> files;
    for (auto &x : app->saved_tracks())
        files.push_back(x.file);
    std::sort(files.begin(), files.end());
    CHECK(std::adjacent_find(files.begin(), files.end()) == files.end()); // sin archivos repetidos
    for (auto &d : rec.deleted)
        CHECK(d != "/tfield/rutas/R1_Subida_mirador.gpx"); // no borra la ruta de otro
    (void)f2;
}

APP_TEST(mapa_mostrar_ruta_la_encuadra)
{
    app->show(ScreenId::Map);
    // ruta lejos (Valle Nevado) y "Mostrar": el mapa la encuadra
    Track t;
    for (int i = 0; i < 20; i++)
        t.pts.push_back({-33.35 + i * 0.001, -70.25 + i * 0.001, 3000, (uint32_t)(1000 + i * 60)});
    app->set_track(t);
    app->save_track("Lejos", "");
    uint32_t id = app->saved_tracks().back().id;
    app->map_screen.show_route(id);
    double la, lo;
    app->map_screen.center(la, lo);
    CHECK_NEAR(la, -33.3405, 0.01);
    CHECK_NEAR(lo, -70.2405, 0.01);
}

// ------------------------------------------------------ respuestas rápidas
APP_TEST(respuestas_esc_sin_guardar)
{
    app->show(ScreenId::QuickReplies);
    lv_group_focus_obj(lv_group_get_obj_by_index(app->quick_screen.group, 1));
    th::type(" ya");
    th::key(LV_KEY_ESC);
    CHECK(app->current() == ScreenId::QuickReplies); // avisa antes de perder lo escrito
    CHECK(th::visible_text("Borrar descarta"));
    th::key(LV_KEY_ESC);
    CHECK(app->current() == ScreenId::Home);
    CHECK_EQ(app->quick().text[0], std::string("OK, recibido"));
    // al guardar, el texto queda limitado a QUICK_MAX_CHARS caracteres (no bytes)
    app->show(ScreenId::QuickReplies);
    lv_group_focus_obj(lv_group_get_obj_by_index(app->quick_screen.group, 2));
    th::type(" \xC3\xB1\xC3\xB1\xC3\xB1\xC3\xB1\xC3\xB1\xC3\xB1\xC3\xB1\xC3\xB1\xC3\xB1\xC3\xB1\xC3\xB1\xC3\xB1\xC3\xB1");
    CHECK(utf8_length(lv_textarea_get_text(th::focused())) <= QUICK_MAX_CHARS);
}

// --------------------------------------------------------------- hora local
APP_TEST(hora_local)
{
    Status s = app->status();
    s.epoch = epoch_from_utc(2026, 11, 20, 12, 0, 40); // India: UTC+5:30, con segundos
    s.hour = 17;
    s.minute = 30;
    app->set_status(s);
    CHECK_EQ(app->local_hhmm(s.epoch), std::string("17:30"));
    s.epoch = epoch_from_utc(2026, 11, 20, 17, 32, 59); // Chile UTC−3
    s.hour = 14;
    s.minute = 32;
    app->set_status(s);
    CHECK_EQ(app->local_hhmm(s.epoch), std::string("14:32"));
    CHECK_EQ(app->local_date_time(epoch_from_utc(2026, 11, 21, 2, 10, 0)), std::string("20 nov 23:10"));
    // sin hora todavía: el reloj no inventa "00:00"
    s.epoch = 0;
    s.hour = 0;
    s.minute = 0;
    app->set_status(s);
    app->show(ScreenId::Home);
    CHECK(th::visible_text("--:--"));
}

// GPS buscando: en el inicio (la cúpula sin luz y "buscando") y su estado en Ajustes
APP_TEST(gps_buscando_y_su_estado)
{
    Status s = app->status();
    s.gps_fix = false;
    s.daylight_min = -1;
    app->set_status(s);
    app->show(ScreenId::Home);
    th::tick(30);
    CHECK(th::visible_text("buscando"));
    CHECK(!th::visible_text("Sin posici"));
    CHECK(!th::visible_text("GPS --"));
    // Ajustes › GPS y posición: lo último que se supo, en ámbar
    app->show_settings_section(SettingsScreen::S_GPS);
    th::tick(30);
    CHECK(th::visible_text("buscando\xE2\x80\xA6"));
    CHECK(th::visible_text("sin fijar"));
    CHECK(th::visible_text("\xC3\xBAltima posici\xC3\xB3n UTM"));
    // con posición: satélites, 3D, precisión y HDOP/PDOP
    s.gps_fix = true;
    app->set_status(s);
    Position p = app->position();
    p.sats = 11;
    p.fix_type = 3;
    p.hdop = 110;
    p.pdop = 180;
    app->set_position(p);
    th::tick(1100); // se pone al día cada segundo
    CHECK(th::visible_text("11"));
    CHECK(th::visible_text("sat\xC3\xA9lites en uso"));
    CHECK(th::visible_text("3D"));
    CHECK(th::visible_text("\xC2\xB1" "3 m \xC2\xB7 buena"));
    CHECK(th::visible_text("HDOP 1,1 \xC2\xB7 PDOP 1,8"));
    p.hdop = 640; // a la sombra de un cerro
    app->set_position(p);
    th::tick(1100);
    CHECK(th::visible_text("\xC2\xB1" "19 m \xC2\xB7 mala"));
    // GPS apagado en Ajustes: ni busca en el inicio ni hay estado
    Settings st = app->settings();
    st.gps = false;
    app->update_settings(st);
    th::tick(1100);
    CHECK(th::visible_text("GPS apagado"));
    app->show(ScreenId::Home);
    th::tick(30);
    s.gps_fix = false;
    app->set_status(s);
    th::tick(30);
    CHECK(th::visible_text("GPS --"));
    CHECK(!th::visible_text("buscando"));
}

// ------------------------------------------------------------------ ajustes
APP_TEST(ajustes_todas_las_filas)
{
    for (int sec = 0; sec < SettingsScreen::S_MODE0 + MODE_COUNT; sec++) {
        app->show(ScreenId::Home);
        app->show(ScreenId::Settings);
        app->show_settings_section(sec);
        // el grupo se vuelve a pedir cada vez: Tema e Idioma rehacen la interfaz (grupos nuevos)
        auto g = [] { return app->settings_screen.group; };
        for (uint32_t i = 1; i < lv_group_get_obj_count(g()); i++) {
            lv_obj_t *o = lv_group_get_obj_by_index(g(), i);
            if (!o || lv_obj_check_type(o, &lv_textarea_class))
                continue;
            for (int k = 0; k < 3; k++) {
                if (i >= lv_group_get_obj_count(g()))
                    break;
                o = lv_group_get_obj_by_index(g(), i);
                lv_group_focus_obj(o);
                lv_obj_send_event(o, LV_EVENT_CLICKED, nullptr);
                th::tick(30);
                th::key(LV_KEY_RIGHT);
                th::key(LV_KEY_LEFT);
            }
        }
        for (int k = 0; k < 6 && app->current() != ScreenId::Home; k++)
            th::key(LV_KEY_ESC);
        CHECK(app->current() == ScreenId::Home);
    }
    // el SOS nunca queda sin destinos
    const Settings &s = app->settings();
    int targets = (s.sos_direct ? 1 : 0) + (s.sos_public ? 1 : 0) + (s.sos_team_ch && s.channel.on ? 1 : 0);
    CHECK(targets >= 1);
}

APP_TEST(ajustes_modos)
{
    app->show(ScreenId::Settings);
    lv_group_t *g = app->settings_screen.group;
    // 4 modos, 8 secciones; el foco parte en Configuración › Pantalla
    CHECK_EQ((int)lv_group_get_obj_count(g), 12);
    CHECK(th::visible_text("personalizado")); // los ajustes de fábrica no calzan con ningún modo
    // Ahorro: brillo 40 %, pantalla 30 s, teclado apagado, posición cada 15 min (antes si me muevo), ruta 30 s
    lv_obj_send_event(lv_group_get_obj_by_index(g, 1), LV_EVENT_CLICKED, nullptr);
    th::tick(30);
    const Settings &s = app->settings();
    CHECK_EQ((int)s.brightness, 40);
    CHECK_EQ((int)s.screen_off_s, 30);
    CHECK(!s.kbd_light);
    CHECK_EQ((int)s.pos_every_s, 900);
    CHECK(s.pos_smart);
    CHECK_EQ((int)s.track_every_s, 30);
    CHECK_EQ((int)s.theme, 0); // Ahorro no toca el tema
    CHECK(th::visible_text("en uso: Ahorro"));
    CHECK(!th::visible_text("personalizado"));
    // Campamento: sin "antes si me muevo"
    lv_obj_send_event(lv_group_get_obj_by_index(app->settings_screen.group, 3), LV_EVENT_CLICKED, nullptr);
    th::tick(30);
    CHECK_EQ((int)app->settings().pos_every_s, 1800);
    CHECK(!app->settings().pos_smart);
    CHECK_EQ((int)app->settings().screen_off_s, 300);
    // un cambio a mano: el modo pasa a personalizado
    app->show_settings_section(SettingsScreen::S_SCREEN);
    th::key(LV_KEY_RIGHT); // Brillo 60 → 80
    CHECK_EQ((int)app->settings().brightness, 80);
    th::key(LV_KEY_ESC);
    CHECK_EQ(app->settings_screen.section(), -1);
    CHECK(th::visible_text("personalizado"));
    // Noche: tema oscuro (rehace la interfaz)
    lv_obj_send_event(lv_group_get_obj_by_index(app->settings_screen.group, 2), LV_EVENT_CLICKED, nullptr);
    th::tick(60);
    CHECK_EQ((int)app->settings().theme, 1);
    CHECK_EQ((int)app->settings().brightness, 20);
    CHECK(app->current() == ScreenId::Settings);
    CHECK(th::visible_text("en uso: Noche"));
}

static lv_obj_t *by_label(lv_group_t *g, const std::string &txt);

APP_TEST(ajustes_configurar_modo)
{
    app->show(ScreenId::Settings);
    // mantener apretado Ahorro (con la bola) abre su página, sin usarlo
    lv_group_focus_obj(lv_group_get_obj_by_index(app->settings_screen.group, 1));
    th::ball_press(700);
    CHECK_EQ(app->settings_screen.section(), SettingsScreen::S_MODE0 + 1);
    CHECK_EQ((int)app->settings().brightness, 70); // no se aplicó
    CHECK(th::visible_text("Modo Ahorro"));
    // no está en uso: cambiar su brillo no toca los ajustes
    lv_group_t *g = app->settings_screen.group;
    lv_group_focus_obj(lv_group_get_obj_by_index(g, 0)); // Brillo
    th::key(LV_KEY_RIGHT);
    CHECK_EQ((int)app->settings().modes[1].brightness, 60);
    CHECK_EQ((int)app->settings().brightness, 70);
    // Usar este modo
    lv_obj_t *use = by_label(g, "Usar este modo");
    CHECK(use != nullptr);
    lv_obj_send_event(use, LV_EVENT_CLICKED, nullptr);
    th::tick(30);
    CHECK_EQ((int)app->settings().brightness, 60);
    CHECK_EQ((int)app->settings().pos_every_s, 900);
    CHECK(th::visible_text("En uso: cada cambio se aplica de inmediato"));
    // en uso: cada cambio se aplica también a los ajustes
    lv_group_focus_obj(lv_group_get_obj_by_index(app->settings_screen.group, 0));
    th::key(LV_KEY_RIGHT);
    CHECK_EQ((int)app->settings().modes[1].brightness, 80);
    CHECK_EQ((int)app->settings().brightness, 80);
    // se guarda al reiniciar
    Settings back = settings_from_text(settings_to_text(app->settings()));
    CHECK_EQ((int)back.modes[1].brightness, 80);
    // Esc vuelve a Ajustes con la tarjeta al día
    th::key(LV_KEY_ESC);
    CHECK_EQ(app->settings_screen.section(), -1);
    CHECK(th::visible_text("brillo 80 % \xC2\xB7 pantalla 30 s"));
    CHECK(th::visible_text("en uso: Ahorro"));
    // valores de fábrica
    app->show_settings_section(SettingsScreen::S_MODE0 + 1);
    lv_obj_t *reset = by_label(app->settings_screen.group, "Valores de f\xC3\xA1" "brica");
    CHECK(reset != nullptr);
    lv_obj_send_event(reset, LV_EVENT_CLICKED, nullptr);
    th::tick(30);
    CHECK(app->settings().modes[1] == DEFAULT_MODES[1]);
    CHECK_EQ((int)app->settings().brightness, 40); // seguía en uso: vuelve con él
}

APP_TEST(ajustes_radio_confirmar)
{
    app->show(ScreenId::Settings);
    app->show_settings_section(SettingsScreen::S_RADIO);
    lv_group_t *g = app->settings_screen.group;
    lv_obj_t *preset = lv_group_get_obj_by_index(g, 1);
    lv_obj_send_event(preset, LV_EVENT_CLICKED, nullptr);
    th::tick(20);
    CHECK_EQ((int)app->settings().preset, 0); // pendiente, no aplicado
    lv_obj_t *apply = last_in_group(g);
    lv_group_focus_obj(apply);
    lv_obj_send_event(apply, LV_EVENT_CLICKED, nullptr);
    th::tick(20);
    CHECK_EQ((int)app->settings().preset, 0); // primera pulsación: pide confirmar
    CHECK(th::visible_text("Pulsa de nuevo"));
    lv_obj_send_event(apply, LV_EVENT_CLICKED, nullptr);
    th::tick(20);
    CHECK_EQ((int)app->settings().preset, 1);
    // salir con un cambio pendiente lo descarta
    app->show_settings_section(SettingsScreen::S_RADIO);
    lv_obj_send_event(lv_group_get_obj_by_index(app->settings_screen.group, 2), LV_EVENT_CLICKED, nullptr);
    th::key(LV_KEY_ESC);
    CHECK_EQ((int)app->settings().hops, 3);
}

APP_TEST(inicio_foco_estable)
{
    // con el teclado sobre el chat de BASE, la llegada de datos no mueve el foco a otro lado
    lv_group_t *g = app->home.group;
    auto row_name = [](lv_obj_t *o) -> std::string {
        if (!o || lv_obj_get_child_count(o) < 2 || !lv_obj_check_type(lv_obj_get_child(o, 1), &lv_label_class))
            return "";
        return lv_label_get_text(lv_obj_get_child(o, 1));
    };
    lv_obj_t *base = nullptr;
    for (uint32_t i = 0; i < lv_group_get_obj_count(g); i++) {
        lv_obj_t *o = lv_group_get_obj_by_index(g, i);
        if (lv_obj_get_width(o) == 194 && row_name(o) == "BASE")
            base = o;
    }
    CHECK(base != nullptr);
    if (!base)
        return;
    lv_group_focus_obj(base);
    app->set_team(demo::team(120));
    Message m;
    m.from = "BASE";
    m.time = "14:41";
    m.text = "hola";
    app->add_message("base", m); // BASE sube al primer lugar
    m.from = "Q7XA";
    app->add_message("longfast", m);
    th::tick(30);
    CHECK_EQ(row_name(lv_group_get_focused(g)), std::string("BASE"));
}

// ------------------------------------------------------ nombres en el mapa
static lv_obj_t *by_label(lv_group_t *g, const std::string &txt)
{
    for (uint32_t i = 0; i < lv_group_get_obj_count(g); i++) {
        lv_obj_t *o = lv_group_get_obj_by_index(g, i);
        for (uint32_t k = 0; k < lv_obj_get_child_count(o); k++) {
            lv_obj_t *c = lv_obj_get_child(o, (int32_t)k);
            if (lv_obj_check_type(c, &lv_label_class) && txt == lv_label_get_text(c))
                return o;
        }
    }
    return nullptr;
}

APP_TEST(mapa_limpio_y_nombres)
{
    app->show(ScreenId::Map);
    th::tick(30);
    // limpio: sin nombres; elegir un compañero muestra su ficha
    CHECK(!th::visible_text("EQ2"));
    app->show_node_on_map(2);
    th::tick(30);
    CHECK(th::visible_text("EQ2 \xC2\xB7 "));
    CHECK(th::visible_text("Enter: ficha"));
    th::key(LV_KEY_ESC); // la suelta y sigue en el mapa (queda su rastro, con su nombre)
    CHECK(app->current() == ScreenId::Map);
    CHECK(!th::visible_text("Enter: ficha"));
    app->show(ScreenId::Home);
    app->show(ScreenId::Map); // al volver, sin rastro: limpio otra vez
    th::tick(30);
    CHECK(!th::visible_text("EQ2"));
    // Capas: cada una con el ojo (se ve) y la etiqueta (nombres siempre)
    lv_group_t *g = app->map_screen.group;
    lv_obj_t *layers = app->map_screen.layers_button();
    CHECK(layers != nullptr);
    lv_obj_send_event(layers, LV_EVENT_CLICKED, nullptr);
    th::tick(30);
    CHECK(th::visible_text("Capas"));
    auto layer_row = [&](const char *name) -> lv_obj_t * {
        lv_obj_t *r = by_label(g, name);
        return r && lv_obj_get_child_count(r) >= 4 ? r : nullptr;
    };
    lv_obj_t *team = layer_row("Mi equipo");
    CHECK(team != nullptr);
    if (!team)
        return;
    lv_obj_send_event(lv_obj_get_child(team, 3), LV_EVENT_CLICKED, nullptr); // etiqueta
    th::tick(30);
    CHECK(app->settings().map_names & MAP_NAMES_TEAM);
    // dentro de "Mis puntos": un punto con nombre aunque su capa no tenga
    const Waypoint *wp = nullptr;
    for (auto &w : app->waypoints())
        if (w.from.empty())
            wp = &w;
    CHECK(wp != nullptr);
    if (!wp)
        return;
    uint32_t wid = wp->id;
    std::string wname = wp->name;
    lv_obj_t *mine = layer_row("Mis puntos");
    CHECK(mine != nullptr);
    if (!mine)
        return;
    lv_obj_send_event(mine, LV_EVENT_CLICKED, nullptr);
    th::tick(30);
    CHECK(th::visible_text("Capas \xE2\x80\xBA Mis puntos"));
    lv_obj_t *item_tag = nullptr;
    lv_obj_t *list = lv_obj_get_parent(lv_obj_get_parent(th::focused()));
    for (uint32_t k = 0; list && k < lv_obj_get_child_count(list); k++) {
        lv_obj_t *row = lv_obj_get_child(list, (int32_t)k);
        if (lv_obj_get_child_count(row) > 2 && wname == lv_label_get_text(lv_obj_get_child(row, 0)))
            item_tag = lv_obj_get_child(row, 2);
    }
    CHECK(item_tag != nullptr);
    if (item_tag)
        lv_obj_send_event(item_tag, LV_EVENT_CLICKED, nullptr);
    th::tick(30);
    CHECK(std::find(app->settings().map_name_wps.begin(), app->settings().map_name_wps.end(), wid) !=
          app->settings().map_name_wps.end());
    th::key(LV_KEY_ESC); // a la lista de capas
    CHECK(th::visible_text("Mi equipo"));
    th::key(LV_KEY_ESC); // cierra el panel
    app->map_screen.focus_waypoint(wid); // el punto a la vista
    th::key(LV_KEY_ESC);                 // sin elegir: queda su nombre en el mapa
    th::tick(30);
    CHECK(th::visible_text("EQ2"));
    CHECK(th::visible_text(wname));
    // ojo de "Mis puntos": la capa se oculta (y su nombre con ella)
    lv_obj_send_event(layers, LV_EVENT_CLICKED, nullptr);
    th::tick(30);
    mine = layer_row("Mis puntos");
    CHECK(mine != nullptr);
    if (mine)
        lv_obj_send_event(lv_obj_get_child(mine, 2), LV_EVENT_CLICKED, nullptr);
    th::key(LV_KEY_ESC);
    th::tick(30);
    CHECK(app->settings().map_hidden & MAP_NAMES_MINE);
    app->show(ScreenId::Home); // al volver, sin el punto resaltado (ese se ve igual)
    app->show(ScreenId::Map);
    th::tick(30);
    CHECK(!th::visible_text(wname));
    // se guardan (sobreviven a reiniciar)
    Settings back = settings_from_text(settings_to_text(app->settings()));
    CHECK_EQ((int)back.map_names, (int)app->settings().map_names);
    CHECK_EQ((int)back.map_hidden, (int)app->settings().map_hidden);
    CHECK(back.map_name_wps == app->settings().map_name_wps);
}
