// Lo que apareció al usar la primera T-Deck con T-Field UI
#include "demo.h"
#include "harness.h"
#include "tfield/i18n.h"

#include <cstring>

using namespace tfield;
using th::app;

// rótulo que dice exactamente eso, dentro de o (sin contar los ocultos)
static lv_obj_t *find_label(lv_obj_t *o, const char *txt)
{
    if (lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN))
        return nullptr;
    if (lv_obj_check_type(o, &lv_label_class) && std::strcmp(lv_label_get_text(o), txt) == 0)
        return o;
    for (uint32_t i = 0; i < lv_obj_get_child_count(o); i++)
        if (lv_obj_t *f = find_label(lv_obj_get_child(o, (int32_t)i), txt))
            return f;
    return nullptr;
}

static int count_labels(lv_obj_t *o, const char *txt)
{
    int n = lv_obj_check_type(o, &lv_label_class) && std::strcmp(lv_label_get_text(o), txt) == 0;
    for (uint32_t i = 0; i < lv_obj_get_child_count(o); i++)
        n += count_labels(lv_obj_get_child(o, (int32_t)i), txt);
    return n;
}

// La hora del inicio va siempre en un renglón: con cifras anchas ("22:30", "00:08") se partía
APP_TEST(inicio_hora_en_un_renglon)
{
    for (int h = 0; h < 24; h++)
        for (int m = 0; m < 60; m++) {
            Status s = demo::status(h, m);
            app->set_status(s);
            char buf[8];
            snprintf(buf, sizeof(buf), "%02d:%02d", h, m);
            th::tick(1);
            lv_obj_t *l = find_label(lv_screen_active(), buf);
            if (!l) {
                CHECK(l != nullptr);
                return;
            }
            lv_obj_update_layout(l);
            if (lv_obj_get_height(l) > 24 || lv_obj_get_x(l) + lv_obj_get_width(l) > 78) {
                CHECK_EQ(std::string(buf), std::string("en un renglón y antes de la barra de luz"));
                return;
            }
        }
    CHECK(true);
}

// Ficha de un nodo: tras abrir uno sin posición, la distancia del siguiente iba encima del rumbo
APP_TEST(ficha_distancia_tras_nodo_sin_posicion)
{
    std::vector<TeamNode> team = demo::team(0);
    team[0].dist_m = 1300; // "1,3 km"
    TeamNode none = team[1];
    none.num = 0xabcdef01;
    none.name = "c34c";
    none.dist_m = -1;
    none.has_pos = false;
    team.push_back(none);
    app->set_team(team);
    app->show(ScreenId::Team);
    app->show_node(team[0].num);
    th::tick(20);
    lv_obj_t *first = find_label(lv_screen_active(), "1,3");
    CHECK(first != nullptr);
    int32_t y0 = first ? lv_obj_get_y(first) : -1;
    app->show_node(none.num);
    th::tick(20);
    CHECK(th::visible_text("sin posici\xC3\xB3n"));
    app->show_node(team[0].num);
    th::tick(20);
    lv_obj_t *again = find_label(lv_screen_active(), "1,3");
    CHECK(again != nullptr);
    if (again) {
        lv_obj_update_layout(again);
        CHECK_EQ((int)lv_obj_get_y(again), (int)y0);
        CHECK(lv_obj_get_y(again) + lv_obj_get_height(again) <= 52); // sobre "NE 45°"
    }
}

// Sin botón Esc en ninguna pantalla: se vuelve con Borrar
APP_TEST(sin_boton_esc)
{
    const ScreenId ids[] = {ScreenId::Messages, ScreenId::Team, ScreenId::Map, ScreenId::Settings,
                            ScreenId::QuickReplies};
    for (ScreenId id : ids) {
        app->show(id);
        th::tick(20);
        CHECK_EQ(count_labels(lv_screen_active(), "Esc"), 0);
    }
    app->show(ScreenId::Team);
    app->show_node(demo::team(0)[0].num);
    th::tick(20);
    CHECK_EQ(count_labels(lv_screen_active(), "Esc"), 0);
}

// Mensajes abre con el cursor en el cuadro: Borrar borra lo escrito y, con el cuadro vacío,
// vuelve al inicio (antes no había cómo salir sin el botón Esc)
APP_TEST(mensajes_borrar_con_cuadro_vacio_vuelve)
{
    app->open_chat("geo2");
    app->show(ScreenId::Messages);
    th::tick(20);
    th::kb_text("ok");
    th::kb(LV_KEY_BACKSPACE);
    CHECK(app->current() == ScreenId::Messages);
    CHECK_EQ(app->messages_screen.draft(), std::string("o"));
    th::kb(LV_KEY_BACKSPACE);
    CHECK(app->current() == ScreenId::Messages);
    CHECK_EQ(app->messages_screen.draft(), std::string(""));
    th::kb(LV_KEY_BACKSPACE); // vacío: vuelve
    CHECK(app->current() == ScreenId::Home);
}

// Ajustes › Nodo y hora abre con el cursor en "Nombre corto": Borrar borra aunque el cuadro esté
// lleno y, con el cuadro vacío, vuelve sin dejar el nombre vacío
APP_TEST(ajustes_borrar_con_cuadro_vacio_vuelve)
{
    std::string name = app->settings().short_name;
    app->show(ScreenId::Settings);
    app->show_settings_section(SettingsScreen::S_NODE);
    th::tick(20);
    CHECK(app->settings_screen.section() == SettingsScreen::S_NODE);
    // el nombre llena el cuadro (4 bytes): antes Borrar no borraba nada en un cuadro lleno
    th::kb(LV_KEY_BACKSPACE);
    lv_obj_t *f = th::focused();
    CHECK(f && lv_obj_check_type(f, &lv_textarea_class) && std::strlen(lv_textarea_get_text(f)) == name.size() - 1);
    for (int i = 1; i < 6; i++) // borra el resto y sale
        th::kb(LV_KEY_BACKSPACE);
    CHECK_EQ(app->settings_screen.section(), -1);
    CHECK_EQ(app->settings().short_name, name); // vacío no se guarda
}

// En los diálogos del mapa, Borrar con un cuadro vacío no descarta el punto
APP_TEST(mapa_dialogo_borrar_no_descarta)
{
    app->show(ScreenId::Map);
    th::tick(20);
    lv_obj_t *f = th::focused();
    if (f && lv_obj_check_type(f, &lv_textarea_class)) {
        lv_textarea_set_text(f, "");
        th::kb(LV_KEY_BACKSPACE);
    }
    CHECK(app->current() == ScreenId::Map);
}

// Meshtastic dice 101 cuando la batería está llena o cargando (la T-Deck no sabe si está enchufada)
APP_TEST(bateria_llena_dice_100)
{
    Status s = demo::status(14, 32);
    s.battery = 101;
    app->set_status(s);
    th::tick(20);
    CHECK(!th::visible_text("USB"));
    CHECK(find_label(lv_screen_active(), "100%") != nullptr);
    app->open_chat("geo2");
    app->show(ScreenId::Messages);
    th::tick(20);
    CHECK(!th::visible_text("USB"));
    CHECK(find_label(lv_screen_active(), "100%") != nullptr);
}

// Sin hora todavía (epoch 0): "--:--" en el inicio y en Mensajes, no "00:00"
APP_TEST(sin_hora_muestra_guiones)
{
    Status s = demo::status(14, 32);
    s.epoch = 0;
    s.hour = s.minute = 0;
    app->set_status(s);
    th::tick(20);
    CHECK(find_label(lv_screen_active(), "--:--") != nullptr);
    CHECK(find_label(lv_screen_active(), "00:00") == nullptr);
    app->open_chat("geo2");
    app->show(ScreenId::Messages);
    th::tick(20);
    CHECK(find_label(lv_screen_active(), "--:--") != nullptr);
}

// Grabar pide un segundo toque: un toque suelto no empieza una ruta (en la T-Deck apareció
// "Grabando" sin querer). La pregunta se va sola a los 4 s, o con Borrar.
APP_TEST(grabar_pide_dos_toques)
{
    app->stop_recording();
    app->discard_track();
    app->show(ScreenId::Map);
    th::tick(50);
    th::tap(40, 226);
    CHECK(!app->track().recording);
    CHECK(th::visible_text("toca otra vez"));
    th::tick(4200);
    CHECK(!th::visible_text("toca otra vez"));
    th::tap(40, 226);
    CHECK(!app->track().recording);
    th::kb(LV_KEY_BACKSPACE); // cancela la pregunta, sigue en el mapa
    CHECK(app->current() == ScreenId::Map);
    CHECK(!th::visible_text("toca otra vez"));
    th::tap(40, 226);
    th::tap(40, 226);
    CHECK(app->track().recording);
}

// Sin tarjeta SD no se ofrece guardar: la ruta se cierra y queda en el mapa, los puntos quedan
// en memoria, y nada intenta escribir en la tarjeta (cada intento detenía la pantalla)
APP_TEST(sin_tarjeta_no_se_ofrece_guardar)
{
    app->set_sd(false);
    th::rec.files.clear();
    th::rec.appends.clear();
    app->stop_recording();
    app->discard_track();
    app->show(ScreenId::Map);
    th::tick(50);
    CHECK(th::visible_text("en memoria"));
    CHECK(th::visible_text("sin tarjeta SD"));
    // ruta: grabar, unos puntos, detener
    th::tap(40, 226);
    th::tap(40, 226);
    CHECK(app->track().recording);
    for (int i = 0; i < 20; i++) {
        TrackPoint p{-33.64 + i * 0.0003, -70.35, 1500.0f + i, 1796000000u + (uint32_t)i * 10};
        app->add_track_point(p);
    }
    th::tap(40, 226);
    CHECK(!app->track().recording);
    CHECK(th::visible_text("Ruta detenida"));
    CHECK(th::visible_text("Sin tarjeta SD no se puede guardar"));
    CHECK(!th::visible_text("Guardar"));
    CHECK(!th::visible_text("Nombre"));
    CHECK(th::visible_text("Cerrar"));
    lv_obj_t *close = nullptr;
    for (uint32_t i = 0; i < lv_group_get_obj_count(app->active_group()); i++) {
        lv_obj_t *o = lv_group_get_obj_by_index(app->active_group(), i);
        if (!lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN) && lv_obj_get_child_count(o) &&
            lv_obj_check_type(lv_obj_get_child(o, 0), &lv_label_class) &&
            std::strcmp(lv_label_get_text(lv_obj_get_child(o, 0)), "Cerrar") == 0)
            close = o;
    }
    CHECK(close != nullptr);
    if (close)
        lv_obj_send_event(close, LV_EVENT_CLICKED, nullptr);
    th::tick(30);
    CHECK(!app->track().recording);
    CHECK(app->track().pts.size() >= 20); // sigue en el mapa
    CHECK(th::visible_text("sin guardar"));
    // punto: "Listo" en vez de "Guardar", y el aviso
    th::tap(120, 226);
    CHECK(th::visible_text("Listo"));
    CHECK(th::visible_text("los puntos se borran al apagar"));
    size_t before = app->waypoints().size();
    lv_obj_t *done = nullptr;
    for (uint32_t i = 0; i < lv_group_get_obj_count(app->active_group()); i++) {
        lv_obj_t *o = lv_group_get_obj_by_index(app->active_group(), i);
        if (!lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN) && lv_obj_get_child_count(o) &&
            lv_obj_check_type(lv_obj_get_child(o, 0), &lv_label_class) &&
            std::strcmp(lv_label_get_text(lv_obj_get_child(o, 0)), "Listo") == 0)
            done = o;
    }
    CHECK(done != nullptr);
    if (done)
        lv_obj_send_event(done, LV_EVENT_CLICKED, nullptr);
    th::tick(30);
    CHECK_EQ(app->waypoints().size(), before + 1);
    CHECK(th::rec.files.empty());   // nada escrito en la tarjeta
    CHECK(th::rec.appends.empty()); // ni respaldos de la ruta
}

// Los textos nuevos tienen su traducción al inglés
TEST(textos_sin_tarjeta_traducidos)
{
    const char *es[] = {"%u en memoria", "sin tarjeta SD", "\xC2\xBFGrabar?", "toca otra vez", "Listo",
                        "Sin tarjeta SD: los puntos se borran al apagar", " en memoria", "Punto actualizado",
                        "Sin tarjeta SD no se puede guardar. La ruta queda en el mapa hasta que la "
                        "deseches o apagues la T-Deck."};
    Lang prev = g_lang;
    g_lang = Lang::En;
    for (const char *s : es)
        CHECK(std::strcmp(tr(s), s) != 0);
    g_lang = prev;
}
