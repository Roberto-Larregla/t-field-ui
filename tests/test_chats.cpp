// Borrar chats: uno desde la conversación, todos desde Ajustes, y los antiguos solos
#include "demo.h"
#include "tfield/gpx.h"
#include "harness.h"

#include <algorithm>
#include <cstring>

LV_IMAGE_DECLARE(tfield_picto_check);
LV_IMAGE_DECLARE(tfield_picto_checks);

using namespace tfield;
using th::app;
using th::rec;

// ¿Hay a la vista una imagen con este dibujo? (las marcas de entrega)
static int count_images(lv_obj_t *o, const void *src)
{
    if (lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN))
        return 0;
    int n = lv_obj_check_type(o, &lv_image_class) && lv_image_get_src(o) == src;
    for (uint32_t i = 0; i < lv_obj_get_child_count(o); i++)
        n += count_images(lv_obj_get_child(o, (int32_t)i), src);
    return n;
}

// Etiquetas a la vista con este texto (sin contar las escondidas ni las de un padre escondido)
static int count_labels(lv_obj_t *o, const char *txt)
{
    if (lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN))
        return 0;
    int n = lv_obj_check_type(o, &lv_label_class) && std::strcmp(lv_label_get_text(o), txt) == 0;
    for (uint32_t i = 0; i < lv_obj_get_child_count(o); i++)
        n += count_labels(lv_obj_get_child(o, (int32_t)i), txt);
    return n;
}

static bool has_chat(const std::string &id)
{
    for (auto &c : app->chats())
        if (c.id == id)
            return true;
    return false;
}

static lv_obj_t *find_text(lv_group_t *g, const char *txt)
{
    for (uint32_t i = 0; i < lv_group_get_obj_count(g); i++) {
        lv_obj_t *o = lv_group_get_obj_by_index(g, i);
        for (uint32_t k = 0; k < lv_obj_get_child_count(o); k++) {
            lv_obj_t *c = lv_obj_get_child(o, (int32_t)k);
            if (lv_obj_check_type(c, &lv_label_class) && std::string(lv_label_get_text(c)) == txt)
                return o;
        }
    }
    return nullptr;
}

APP_TEST(borrar_un_chat)
{
    // directo: se borran los mensajes y la pestaña queda, con doble confirmación
    app->open_direct_chat(2); // EQ2
    std::string id = app->messages_screen.current;
    CHECK(!app->messages(id).empty());
    lv_obj_t *del = find_text(app->messages_screen.group, "Borrar");
    CHECK(del != nullptr);
    if (!del)
        return;
    lv_obj_send_event(del, LV_EVENT_CLICKED, nullptr);
    th::tick(30);
    CHECK(has_chat(id)); // la primera pulsación solo pregunta
    CHECK(th::visible_text("\xC2\xBF" "Borrar?"));
    lv_obj_send_event(del, LV_EVENT_CLICKED, nullptr);
    th::tick(30);
    CHECK(has_chat(id));
    CHECK(app->messages(id).empty());
    CHECK_EQ(app->messages_screen.current, id); // sigue abierto, listo para escribir
    CHECK(!rec.cleared.empty() && rec.cleared.back() == id + "|0");
    // al reiniciar (ajustes guardados y chats nuevos desde la radio: solo canales), vuelve
    CHECK(std::find(app->settings().kept_chats.begin(), app->settings().kept_chats.end(), 2u) !=
          app->settings().kept_chats.end());
    {
        Settings saved = settings_from_text(settings_to_text(app->settings()));
        std::vector<Chat> radio;
        for (auto &c : app->chats())
            if (c.is_channel)
                radio.push_back(c);
        app->set_settings(saved);
        app->set_chats(radio);
        bool back = false;
        for (auto &c : app->chats())
            back |= !c.is_channel && app->chat_num(c) == 2 && c.name == "EQ2";
        CHECK(back);
    }
    CHECK(app->current() == ScreenId::Messages);
    // volver a escribirle: Equipo › ficha › Mensaje
    app->show_node(2);
    app->open_direct_chat(2);
    CHECK(app->current() == ScreenId::Messages);
    CHECK(has_chat(app->messages_screen.current));
    app->send(app->messages_screen.current, "Sigo en la quebrada");
    CHECK(!rec.sent.empty());
    // cuando el otro escribe, llega a la misma pestaña (vacía tras borrar)
    std::string again = app->messages_screen.current;
    app->delete_chat(again);
    CHECK(has_chat(again));
    Message m;
    m.from = "EQ2";
    m.time = "15:00";
    m.text = "Ya voy";
    app->add_message("node:2", m);
    CHECK(has_chat(again));
    CHECK(!app->messages(again).empty() && app->messages(again).back().text == "Ya voy");

    // canal: queda en la lista, vacío
    std::string ch;
    for (auto &c : app->chats())
        if (c.is_channel)
            ch = c.id;
    CHECK(!ch.empty());
    app->delete_chat(ch);
    CHECK(has_chat(ch));
    CHECK(app->messages(ch).empty());
    CHECK(rec.cleared.back() == ch + "|0");
}

APP_TEST(borrar_todos_los_chats)
{
    app->open_direct_chat(2);
    app->delete_chat(app->messages_screen.current); // vaciado con Borrar: anotado para reiniciar
    CHECK(!app->settings().kept_chats.empty());
    app->show_settings_section(SettingsScreen::S_MESSAGES);
    lv_obj_t *row = nullptr;
    lv_group_t *g = app->settings_screen.group;
    for (uint32_t i = 0; i < lv_group_get_obj_count(g) && !row; i++) {
        std::vector<std::string> t;
        lv_obj_t *o = lv_group_get_obj_by_index(g, i);
        for (uint32_t k = 0; k < lv_obj_get_child_count(o); k++) {
            lv_obj_t *c = lv_obj_get_child(o, (int32_t)k);
            if (lv_obj_check_type(c, &lv_label_class) && std::string(lv_label_get_text(c)) == "Borrar todos los chats")
                row = o;
        }
    }
    CHECK(row != nullptr);
    if (!row)
        return;
    lv_obj_send_event(row, LV_EVENT_CLICKED, nullptr); // pregunta
    th::tick(30);
    size_t before = app->chats().size();
    CHECK(before > 0);
    lv_obj_send_event(row, LV_EVENT_CLICKED, nullptr); // confirma
    th::tick(30);
    size_t msgs = 0;
    for (auto &c : app->chats()) {
        CHECK(c.is_channel); // solo quedan los canales
        msgs += app->messages(c.id).size();
    }
    CHECK_EQ(msgs, (size_t)0);
    CHECK(app->settings().kept_chats.empty()); // "todos" quita también los directos guardados
}

// Al reiniciar, el firmware vuelve a leer su registro de mensajes: primero los mensajes viejos
// (que crean de nuevo la pestaña del directo) y después el borrado anotado. Lo que se borró con
// "Borrar todos los chats" no vuelve, ni siquiera como pestaña vacía; lo vaciado con Borrar en
// su pestaña vuelve vacío, como estaba al apagar.
APP_TEST(borrar_todos_no_vuelve_al_reiniciar)
{
    auto reiniciar = [](const std::function<void()> &registro) {
        Settings saved = settings_from_text(settings_to_text(app->settings()));
        std::vector<Chat> radio;
        for (auto &c : app->chats())
            if (c.is_channel)
                radio.push_back(c);
        app->set_settings(saved);
        app->set_chats(radio);
        registro(); // lo que el firmware lee de su registro al arrancar
    };
    auto viejo = [](const char *texto) {
        Message m;
        m.from = "EQ2";
        m.time = "09:00";
        m.text = texto;
        app->add_message("node:2", m);
    };
    auto directo = [] {
        for (auto &c : app->chats())
            if (!c.is_channel && app->chat_num(c) == 2)
                return c.id;
        return std::string();
    };

    // Borrar todos los chats: el directo desaparece y no vuelve al encender
    app->open_direct_chat(2);
    CHECK(!directo().empty());
    app->clear_all_chats();
    CHECK(directo().empty());
    reiniciar([&] {
        viejo("Hola");
        viejo("Vamos al cerro");
        app->drop_messages("node:2"); // el borrado anotado
    });
    CHECK(directo().empty());

    // si después del borrado llegó otro mensaje, el chat vuelve solo con ese
    reiniciar([&] {
        viejo("Hola");
        app->drop_messages("node:2");
        viejo("Ya llegamos");
    });
    CHECK(!directo().empty());
    CHECK(app->messages(directo()).size() == 1 && app->messages(directo()).back().text == "Ya llegamos");

    // Borrar en su pestaña: vuelve vacío, con la pestaña
    app->delete_chat(directo());
    reiniciar([&] {
        viejo("Hola");
        viejo("Ya llegamos");
        app->drop_messages("node:2");
    });
    CHECK(!directo().empty());
    CHECK(app->messages(directo()).empty());
}

APP_TEST(borrado_automatico_por_dias)
{
    Settings s = app->settings();
    uint32_t now = app->status().epoch;
    Message m;
    m.from = "VEH1";
    m.time = "10:00";
    m.text = "Mensaje de hace dos d\xC3\xAD" "as";
    m.epoch = now - 2 * 86400;
    app->add_message("node:3", m); // VEH1: un chat directo con solo eso
    m.text = "Mensaje de hoy";
    m.epoch = now - 3600;
    app->add_message("node:7", m);
    std::string old_id = "node:3";
    for (auto &c : app->chats())
        if (c.name == "VEH1")
            old_id = c.id;
    size_t veh_before = app->messages(old_id).size();
    CHECK(veh_before >= 1);
    s.msg_keep_days = 1;
    app->update_settings(s);
    th::tick(30);
    bool found_old = false;
    for (auto &c : app->chats())
        for (auto &x : app->messages(c.id))
            found_old |= x.text == "Mensaje de hace dos d\xC3\xAD" "as";
    CHECK(!found_old);
    bool found_new = false;
    for (auto &c : app->chats())
        for (auto &x : app->messages(c.id))
            found_new |= x.text == "Mensaje de hoy";
    CHECK(found_new);
    // los de hora desconocida (epoch 0, como los de ejemplo) no se tocan
    size_t unknown = 0;
    for (auto &c : app->chats())
        for (auto &x : app->messages(c.id))
            unknown += x.epoch == 0;
    CHECK(unknown > 0);
}

APP_TEST(pestana_con_nombre_largo)
{
    std::vector<Chat> chats = app->chats();
    Chat c;
    c.id = "node:99";
    c.name = "Brigada de muestreo quebrada norte";
    chats.push_back(c);
    app->set_chats(chats);
    app->open_chat("node:99");
    app->show(ScreenId::Messages);
    th::tick(30);
    // la pestaña no crece sin límite (el nombre se corta con "...")
    lv_obj_t *tab = nullptr;
    lv_group_t *g = app->messages_screen.group;
    for (uint32_t i = 0; i < lv_group_get_obj_count(g); i++) {
        lv_obj_t *o = lv_group_get_obj_by_index(g, i);
        for (uint32_t k = 0; k < lv_obj_get_child_count(o); k++) {
            lv_obj_t *l = lv_obj_get_child(o, (int32_t)k);
            if (lv_obj_check_type(l, &lv_label_class) && std::string(lv_label_get_text(l)).find("Brigada") == 0)
                tab = o;
        }
    }
    CHECK(tab != nullptr);
    if (tab)
        CHECK(lv_obj_get_width(tab) <= 150);
    // los datos del chat no llegan al botón Borrar
    lv_obj_t *del = find_text(app->messages_screen.group, "Borrar");
    CHECK(del != nullptr);
    if (!del)
        return;
    lv_area_t b;
    lv_obj_get_coords(del, &b);
    bool meta_ok = false;
    lv_obj_t *hdr = lv_obj_get_parent(del);
    for (uint32_t k = 0; k < lv_obj_get_child_count(hdr); k++) {
        lv_obj_t *l = lv_obj_get_child(hdr, (int32_t)k);
        if (lv_obj_check_type(l, &lv_label_class) && std::string(lv_label_get_text(l)) == "mensaje directo") {
            lv_area_t a;
            lv_obj_get_coords(l, &a);
            meta_ok = a.x2 < b.x1;
        }
    }
    CHECK(meta_ok); // nodo desconocido: sin distancia
    // un compañero con posición: a cuánto y hace cuánto se le escuchó
    app->show_node(2);
    app->open_direct_chat(2);
    th::tick(30);
    CHECK(th::visible_text("directo \xC2\xB7 a "));
}

APP_TEST(estado_del_mensaje_enviado)
{
    uint32_t id = 0;
    app->on_send_text = [&](const std::string &, const std::string &) { id = app->last_sent_id(); };
    app->open_chat("eq2");
    app->send("eq2", "Voy bajando");
    CHECK(id != 0);
    CHECK(app->messages("eq2").back().status == "Enviado");
    app->show(ScreenId::Messages);
    th::tick(30);
    int delivered = count_images(lv_screen_active(), &tfield_picto_checks); // otros, ya entregados
    app->set_message_status(id, "Entregado");
    CHECK(app->messages("eq2").back().status == "Entregado");
    app->show(ScreenId::Messages);
    th::tick(30);
    // entregado: dos marcas junto a la hora, sin palabras
    CHECK(!th::visible_text("Entregado"));
    CHECK_EQ(count_images(lv_screen_active(), &tfield_picto_checks), delivered + 1);
    app->set_message_status(id + 99, "No enviado"); // otro id: no toca nada
    CHECK(app->messages("eq2").back().status == "Entregado");
    // sin respuesta en un directo: en palabras
    app->set_message_status(id, "Sin confirmar");
    th::tick(30);
    CHECK(th::visible_text("Sin confirmar"));
    CHECK_EQ(count_images(lv_screen_active(), &tfield_picto_checks), delivered);
    // el otro equipo no pudo descifrarlo (claves): también en palabras, con su motivo
    app->set_message_status(id, "Error de clave");
    th::tick(30);
    CHECK(th::visible_text("Error de clave"));
    CHECK(!th::visible_text("Sin confirmar"));
}

// Separadores de día, mensajes seguidos y marcas: en un canal, solo ✓
APP_TEST(chat_dias_seguidos_y_marcas)
{
    Status s = app->status();
    s.epoch = epoch_from_utc(2026, 11, 20, 17, 32, 0); // vie 20 nov 2026, 14:32 en Chile (UTC−3)
    s.hour = 14;
    s.minute = 32;
    app->set_status(s);
    app->drop_messages("eq2");
    auto msg = [&](bool mine, uint32_t epoch, const char *text, const char *status) {
        Message m;
        m.mine = mine;
        m.from = mine ? "" : "EQ2";
        m.time = "12:00";
        m.text = text;
        m.status = status;
        m.epoch = epoch;
        app->add_message("eq2", m);
    };
    const uint32_t T = s.epoch, D = 86400;
    msg(false, T - 327 * D, "Feliz a\xC3\xB1o", "");
    msg(true, T - 17 * D, "La llave", "Entregado");
    msg(true, T - 3 * D, "El repetidor", "Enviado");
    msg(false, T - D, "Salimos a las 8", "");
    msg(false, T - 120, "Llegamos", "");
    msg(false, T - 60, "Todo bien", ""); // seguido: el nombre una vez
    app->open_chat("eq2");
    app->messages_screen.show_chat("eq2");
    app->show(ScreenId::Messages);
    th::tick(30);
    lv_obj_t *conv = app->messages_screen.conversation();
    std::vector<std::string> seps;
    for (uint32_t i = 0; i < lv_obj_get_child_count(conv); i++) {
        lv_obj_t *o = lv_obj_get_child(conv, (int32_t)i);
        if (lv_obj_has_flag(o, LV_OBJ_FLAG_USER_1)) // separador: línea y la fecha en su píldora
            seps.push_back(lv_label_get_text(lv_obj_get_child(lv_obj_get_child(o, 1), 0)));
    }
    CHECK_EQ(seps.size(), (size_t)5);
    if (seps.size() == 5) {
        CHECK_EQ(seps[0], std::string("28 dic 2025"));
        CHECK_EQ(seps[1], std::string("3 nov"));
        CHECK_EQ(seps[2], std::string("Martes"));
        CHECK_EQ(seps[3], std::string("Ayer"));
        CHECK_EQ(seps[4], std::string("Hoy"));
    }
    CHECK_EQ(count_labels(conv, "EQ2"), 3); // "Feliz año", "Salimos" y "Llegamos"; "Todo bien" sin él
    CHECK_EQ(count_images(lv_screen_active(), &tfield_picto_checks), 1);
    CHECK_EQ(count_images(lv_screen_active(), &tfield_picto_check), 1);
    // canal: un "Sin confirmar" (ningún nodo lo repitió) es una marca; "No enviado", en palabras
    app->drop_messages("terreno");
    Message m;
    m.mine = true;
    m.time = "14:30";
    m.epoch = T - 60;
    m.text = "Almuerzo";
    m.status = "Sin confirmar";
    app->add_message("terreno", m);
    m.text = "Cruce";
    m.status = "No enviado";
    app->add_message("terreno", m);
    app->open_chat("terreno");
    app->messages_screen.show_chat("terreno");
    th::tick(30);
    CHECK(!th::visible_text("Sin confirmar"));
    CHECK(th::visible_text("No enviado"));
    CHECK_EQ(count_images(lv_screen_active(), &tfield_picto_check), 1);
    CHECK_EQ(count_images(lv_screen_active(), &tfield_picto_checks), 0);
    // pasa la medianoche: "Hoy" se vuelve "Ayer"
    s.epoch = T + 10 * 3600;
    s.hour = 0;
    s.minute = 32;
    app->set_status(s);
    th::tick(30);
    CHECK(th::visible_text("Ayer"));
    CHECK(!th::visible_text("Hoy"));
}

APP_TEST(puntos_se_recuperan_de_la_sd)
{
    Waypoint w = app->draft_point();
    w.name = "Toma <A&B>";
    w.note = "Nota 3";
    app->add_waypoint(w);
    size_t n = app->waypoints().size();
    CHECK(n >= 1);
    CHECK(rec.fs.count(App::WAYPOINTS_FILE) == 1);
    app->set_waypoints({});
    CHECK(app->waypoints().empty());
    CHECK(app->load_waypoints());
    CHECK_EQ(app->waypoints().size(), n);
    bool found = false;
    for (auto &x : app->waypoints())
        found |= x.name == "Toma <A&B>" && x.note == "Nota 3";
    CHECK(found);
}

APP_TEST(mensajes_pestanas_y_respuestas)
{
    app->open_chat("eq2");
    app->show(ScreenId::Messages);
    th::tick(30);
    lv_group_t *g = app->messages_screen.group;
    // tocar una respuesta rápida la envía al chat abierto
    lv_obj_t *chip = find_text(g, "OK, recibido");
    CHECK(chip != nullptr);
    if (!chip)
        return;
    size_t n = app->messages("eq2").size();
    lv_obj_send_event(chip, LV_EVENT_CLICKED, nullptr);
    th::tick(30);
    CHECK_EQ(app->messages("eq2").size(), n + 1);
    CHECK_EQ(app->messages("eq2").back().text, std::string("OK, recibido"));
    // mantenerla abre el editor en esa respuesta, y el clic al soltar no envía
    lv_obj_send_event(chip, LV_EVENT_LONG_PRESSED, nullptr);
    lv_obj_send_event(chip, LV_EVENT_CLICKED, nullptr);
    th::tick(30);
    CHECK(app->current() == ScreenId::QuickReplies);
    CHECK_EQ(app->messages("eq2").size(), n + 1);
    lv_obj_t *ta = th::focused();
    CHECK(ta && lv_obj_check_type(ta, &lv_textarea_class) &&
          std::string(lv_textarea_get_text(ta)) == "OK, recibido");
    th::key(LV_KEY_ESC);
    CHECK(app->current() == ScreenId::Messages);
    // el lápiz abre el editor
    lv_obj_t *pencil = nullptr;
    for (uint32_t i = 0; i < lv_group_get_obj_count(g); i++) {
        lv_obj_t *o = lv_group_get_obj_by_index(g, i);
        if (o == chip && i > 0)
            pencil = lv_group_get_obj_by_index(g, i - 1); // va justo antes de las respuestas
    }
    CHECK(pencil != nullptr);
    if (pencil)
        lv_obj_send_event(pencil, LV_EVENT_CLICKED, nullptr);
    th::tick(30);
    CHECK(app->current() == ScreenId::QuickReplies);
    th::key(LV_KEY_ESC);
    // ← → sobre las pestañas cambian de chat
    lv_obj_t *tab = find_text(g, "EQ2");
    CHECK(tab != nullptr);
    if (!tab)
        return;
    lv_group_focus_obj(tab);
    std::string first = app->messages_screen.current;
    th::key(LV_KEY_RIGHT);
    CHECK(app->messages_screen.current != first);
    th::key(LV_KEY_LEFT);
    CHECK_EQ(app->messages_screen.current, first);
}

// Un "Borrar" guardado en el firmware se vuelve a leer al arrancar: el chat queda vacío,
// sin pedirle al firmware que borre otra vez
APP_TEST(borrar_al_restaurar_vacia_sin_avisar)
{
    int avisos = 0;
    app->on_clear_chat = [&](const std::string &, bool) { avisos++; };
    Message m;
    m.mine = true;
    m.text = "hola canal";
    m.status = "Enviado";
    app->add_message("longfast", m);
    CHECK(!app->messages("longfast").empty());
    app->drop_messages("longfast");
    CHECK(app->messages("longfast").empty());
    CHECK_EQ(avisos, 0);
    bool sigue = false;
    for (auto &c : app->chats())
        sigue |= c.id == "longfast";
    CHECK(sigue); // el canal queda, vacío
}

// Chat sin mensajes: pantalla vacía con qué hacer; con el primer mensaje, se va
APP_TEST(chat_vacio_con_pantalla_vacia)
{
    app->drop_messages("longfast");
    app->open_chat("longfast");
    app->show(ScreenId::Messages);
    th::tick(50);
    CHECK(th::visible_text("Sin mensajes todav\xC3\xAD" "a"));
    Message m;
    m.from = "VEH1";
    m.text = "primer mensaje";
    app->add_message("longfast", m);
    th::tick(50);
    CHECK(!th::visible_text("Sin mensajes todav\xC3\xAD" "a"));
    CHECK(th::visible_text("primer mensaje"));
}

// Un chat largo, con un punto compartido al medio (su botón «Ver en el mapa»)
static lv_obj_t *long_chat(const char *chat, int n, int wp_at)
{
    for (int i = 0; i < n; i++) {
        Message m;
        m.from = "EQ2";
        m.time = "10:00";
        m.text = "mensaje " + std::to_string(i);
        if (i == wp_at)
            m.waypoint_id = 77;
        app->add_message(chat, m);
    }
    app->open_chat(chat);
    app->show(ScreenId::Messages);
    th::tick(50);
    return app->messages_screen.conversation();
}

// Con el dedo: la conversación se desliza aunque se toque el texto de una burbuja (no un botón)
APP_TEST(chat_se_desliza_con_el_dedo)
{
    lv_obj_t *conv = long_chat("eq2", 30, -1);
    int32_t bottom = lv_obj_get_scroll_y(conv);
    CHECK(bottom > 0); // abre en lo último
    CHECK_EQ(lv_obj_get_scroll_bottom(conv), 0);
    lv_obj_t *before = th::focused();
    th::drag(160, 90, 0, 60); // el dedo baja: se ven los anteriores
    CHECK(lv_obj_get_scroll_y(conv) < bottom - 30);
    CHECK(th::focused() == before); // tocar la conversación no le quita el foco al cuadro de texto
    th::drag(160, 150, 0, -100);
    CHECK(lv_obj_get_scroll_y(conv) > bottom - 30);
}

// Con la bola: desde el cuadro de texto, ↑ recorre la conversación de a 2/3 de la vista (no salta
// al principio), se detiene en el botón de un punto compartido, sigue hasta «Mensajes anteriores»
// y ↓ vuelve hasta el cuadro de texto
APP_TEST(chat_se_recorre_con_la_bola)
{
    lv_obj_t *conv = long_chat("eq2", 30, 22);
    lv_group_t *g = app->messages_screen.group;
    app->messages_screen.focus_input();
    lv_obj_t *input = th::focused();
    int32_t h = lv_obj_get_height(conv), y0 = lv_obj_get_scroll_y(conv);
    th::ball(LV_KEY_UP);
    CHECK(th::focused() == conv);
    CHECK(lv_obj_get_scroll_y(conv) < y0);
    CHECK(lv_obj_get_scroll_y(conv) >= y0 - h); // un paso, no un salto
    lv_obj_t *wp = find_text(g, "Ver en el mapa");
    CHECK(wp != nullptr);
    bool met_wp = false, met_more = false;
    for (int i = 0; i < 40 && !met_more; i++) {
        th::ball(LV_KEY_UP);
        met_wp |= th::focused() == wp;
        met_more |= th::focused() && th::focused() == app->messages_screen.more_button();
    }
    CHECK(met_wp);
    CHECK(met_more);
    CHECK_EQ(lv_obj_get_scroll_y(conv), 0);
    // y de vuelta abajo, pasando otra vez por el botón
    met_wp = false;
    bool back = false;
    for (int i = 0; i < 40 && !back; i++) {
        th::ball(LV_KEY_DOWN);
        met_wp |= th::focused() == wp;
        back = th::focused() == input;
    }
    CHECK(met_wp);
    CHECK(back);
    CHECK_EQ(lv_obj_get_scroll_bottom(conv), 0);
}

// Un chat que cabe entero: ↑ desde el cuadro de texto pasa directo a Borrar
APP_TEST(chat_corto_sin_parada_en_la_conversacion)
{
    lv_obj_t *conv = long_chat("nuevo", 1, -1);
    CHECK(lv_obj_get_scroll_top(conv) <= 0 && lv_obj_get_scroll_bottom(conv) <= 0);
    app->messages_screen.focus_input();
    th::ball(LV_KEY_UP);
    CHECK(th::focused() != conv);
    CHECK(find_text(app->messages_screen.group, "Borrar") == th::focused());
}
