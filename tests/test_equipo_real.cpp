// Lo que apareció al usar la primera T-Deck con T-Field UI
#include "demo.h"
#include "harness.h"
#include "tfield/i18n.h"

#include <cstring>
#include <functional>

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
    app->open_chat("eq2");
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

// Ajustes › Nodo y hora abre con el foco en "Nombre corto", pero sin escribir: Borrar vuelve
// atrás sin tocar el nombre (antes lo borraba letra por letra y no había cómo salir)
APP_TEST(ajustes_borrar_sin_escribir_vuelve)
{
    std::string name = app->settings().short_name;
    app->show(ScreenId::Settings);
    app->show_settings_section(SettingsScreen::S_NODE);
    th::tick(20);
    CHECK(app->settings_screen.section() == SettingsScreen::S_NODE);
    lv_obj_t *f = th::focused();
    CHECK(f && lv_obj_check_type(f, &lv_textarea_class) && !ui::editing(f));
    th::kb(LV_KEY_BACKSPACE);
    CHECK_EQ(app->settings_screen.section(), -1);
    CHECK_EQ(app->settings().short_name, name);
}

// Con la bola sobre el cuadro (Enter) se escribe: Borrar borra aunque el cuadro esté lleno y,
// con el cuadro vacío, vuelve sin dejar el nombre vacío
APP_TEST(ajustes_borrar_escribiendo)
{
    std::string name = app->settings().short_name;
    app->show(ScreenId::Settings);
    app->show_settings_section(SettingsScreen::S_NODE);
    th::tick(20);
    th::kb(LV_KEY_ENTER);
    lv_obj_t *f = th::focused();
    CHECK(f && ui::editing(f));
    // el nombre llena el cuadro (4 bytes): antes Borrar no borraba nada en un cuadro lleno
    th::kb(LV_KEY_BACKSPACE);
    f = th::focused();
    CHECK(f && lv_obj_check_type(f, &lv_textarea_class) && std::strlen(lv_textarea_get_text(f)) == name.size() - 1);
    for (int i = 1; i < 6; i++) // borra el resto y sale
        th::kb(LV_KEY_BACKSPACE);
    CHECK_EQ(app->settings_screen.section(), -1);
    CHECK_EQ(app->settings().short_name, name); // vacío no se guarda
}

// Escribir una letra sobre el cuadro empieza a escribir; salir del cuadro (↓) lo deja quieto
APP_TEST(ajustes_escribir_y_salir_del_cuadro)
{
    app->show(ScreenId::Settings);
    app->show_settings_section(SettingsScreen::S_NODE);
    th::tick(20);
    lv_obj_t *f = th::focused();
    std::string before = lv_textarea_get_text(f);
    th::kb('X');
    CHECK(ui::editing(f));
    th::kb(LV_KEY_BACKSPACE); // borra la X
    CHECK_EQ(std::string(lv_textarea_get_text(f)), before);
    th::kb(LV_KEY_DOWN);
    CHECK(!ui::editing(f));
    th::kb(LV_KEY_BACKSPACE); // ya no escribe: vuelve
    CHECK_EQ(app->settings_screen.section(), -1);
}

// Respuestas rápidas: al entrar ninguna se está escribiendo; Borrar vuelve sin borrar nada
APP_TEST(respuestas_borrar_sin_escribir_vuelve)
{
    QuickReplies q = app->quick();
    app->show(ScreenId::Messages);
    th::tick(20);
    app->edit_quick(2);
    th::tick(20);
    CHECK(app->current() == ScreenId::QuickReplies);
    lv_obj_t *f = th::focused();
    CHECK(f && lv_obj_check_type(f, &lv_textarea_class) && !ui::editing(f));
    th::kb(LV_KEY_BACKSPACE);
    CHECK(app->current() == ScreenId::Messages);
    CHECK_EQ(app->quick().text[2], q.text[2]);
}

// Tocar el cuadro con el dedo también empieza a escribir
APP_TEST(tocar_el_cuadro_escribe)
{
    app->show(ScreenId::Settings);
    app->show_settings_section(SettingsScreen::S_NODE);
    th::tick(20);
    lv_obj_t *f = th::focused();
    CHECK(!ui::editing(f));
    lv_area_t a;
    lv_obj_get_coords(f, &a);
    th::tap((a.x1 + a.x2) / 2, (a.y1 + a.y2) / 2);
    CHECK(ui::editing(f));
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

LV_IMAGE_DECLARE(tfield_picto_charging);
LV_IMAGE_DECLARE(tfield_picto_charging_big);

// pilas con el rayo que se ven en la pantalla (sin contar las ocultas)
static int count_bolts(lv_obj_t *o)
{
    if (lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN))
        return 0;
    int n = 0;
    if (lv_obj_check_type(o, &lv_image_class)) {
        const void *src = lv_image_get_src(o);
        n += src == &tfield_picto_charging || src == &tfield_picto_charging_big;
    }
    for (uint32_t i = 0; i < lv_obj_get_child_count(o); i++)
        n += count_bolts(lv_obj_get_child(o, (int32_t)i));
    return n;
}

// Meshtastic dice 101 cuando la T-Deck está enchufada (su medidor lee el USB): solo el rayo, sin
// porcentaje (no se sabe cuánta carga tiene). Al desenchufarla vuelve el porcentaje.
APP_TEST(bateria_enchufada_muestra_el_rayo)
{
    auto team = app->nodes(); // en la demo, BASE está enchufada: aquí, nadie
    for (auto &n : team)
        n.battery = 60;
    app->set_team(team);
    Status s = demo::status(14, 32);
    s.battery = 101;
    app->set_status(s);
    app->show(ScreenId::Home);
    th::tick(20);
    CHECK(!th::visible_text("USB"));
    CHECK(!th::visible_text("100%") && !th::visible_text("101"));
    CHECK(count_bolts(lv_screen_active()) == 1);
    app->open_chat("eq2");
    app->show(ScreenId::Messages);
    th::tick(20);
    CHECK(!th::visible_text("100%") && !th::visible_text("101"));
    CHECK(count_bolts(lv_screen_active()) == 1);

    // desenchufada: el porcentaje de siempre y ningún rayo
    s.battery = 73;
    app->set_status(s);
    th::tick(20);
    CHECK(find_label(lv_screen_active(), "73%") != nullptr);
    CHECK(count_bolts(lv_screen_active()) == 0);
    app->show(ScreenId::Home);
    th::tick(20);
    CHECK(find_label(lv_screen_active(), "73%") != nullptr);
    CHECK(count_bolts(lv_screen_active()) == 0);

    // un compañero enchufado: el rayo en su renglón del inicio, en su ficha de Equipo y en su
    // detalle (sin el voltaje, que sería el del USB)
    uint32_t num = 0;
    for (auto &n : team)
        if (n.in_team && !num) {
            n.battery = 101;
            n.voltage = 4.95f;
            num = n.num;
        }
    CHECK(num != 0);
    if (!num)
        return;
    app->set_team(team);
    th::tick(20);
    CHECK(count_bolts(lv_screen_active()) == 1);
    app->show(ScreenId::Team);
    app->team_screen.show_all(false);
    th::tick(20);
    CHECK(count_bolts(lv_screen_active()) == 1);
    app->show_node(num);
    th::tick(20);
    CHECK(count_bolts(lv_screen_active()) >= 1);
    CHECK(!th::visible_text("4,95 V") && !th::visible_text("4.95 V"));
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
    app->open_chat("eq2");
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

// Sin tarjeta SD: Grabar, Marcar y Rutas en gris con "sin tarjeta SD" en el mismo botón, y
// tocarlos no hace nada; Puntos sigue con los que llegan de la red. Nada escribe en la tarjeta.
APP_TEST(sin_tarjeta_botones_en_gris)
{
    app->stop_recording();
    app->discard_track();
    app->set_sd(false);
    th::rec.files.clear();
    th::rec.appends.clear();
    app->show(ScreenId::Map);
    th::tick(50);
    lv_obj_t *root = lv_screen_active();
    int grey = 0;
    std::function<void(lv_obj_t *)> walk = [&](lv_obj_t *o) {
        if (lv_obj_check_type(o, &lv_label_class) && std::strcmp(lv_label_get_text(o), "sin tarjeta SD") == 0 &&
            lv_obj_has_state(lv_obj_get_parent(o), LV_STATE_DISABLED))
            grey++;
        for (uint32_t i = 0; i < lv_obj_get_child_count(o); i++)
            walk(lv_obj_get_child(o, (int32_t)i));
    };
    walk(root);
    CHECK_EQ(grey, 3); // Grabar, Marcar, Rutas
    size_t wps = app->waypoints().size();
    CHECK(th::visible_text(std::to_string(wps) + " recibidos"));
    th::tap(40, 226);  // Grabar
    th::tap(40, 226);
    th::tap(120, 226); // Marcar
    th::tap(280, 226); // Rutas
    th::tick(50);
    CHECK(!app->track().recording);
    CHECK(!th::visible_text("toca otra vez"));
    CHECK(!th::visible_text("Nuevo punto"));
    CHECK(!th::visible_text("Ruta detenida"));
    CHECK_EQ(app->waypoints().size(), wps);
    CHECK(th::rec.files.empty());
    CHECK(th::rec.appends.empty());
    // con la bola: los botones en gris se saltan
    for (int i = 0; i < 12; i++) {
        lv_obj_t *f = th::focused();
        CHECK(!(f && lv_obj_has_state(f, LV_STATE_DISABLED)));
        th::key(LV_KEY_DOWN);
    }
    // con tarjeta vuelven a la normalidad
    app->set_sd(true);
    th::tick(20);
    CHECK(th::visible_text("punto aqu\xC3\xAD"));
    CHECK(!th::visible_text("sin tarjeta SD"));
}

// Los textos nuevos tienen su traducción al inglés
TEST(textos_sin_tarjeta_traducidos)
{
    const char *es[] = {"sin tarjeta SD", "\xC2\xBFGrabar?", "toca otra vez", "Listo", "Punto actualizado",
                        "1 recibido", "%u recibidos"};
    Lang prev = g_lang;
    g_lang = Lang::En;
    for (const char *s : es)
        CHECK(std::strcmp(tr(s), s) != 0);
    g_lang = prev;
}

// Enter en un cuadro termina de escribir y pasa a la opción siguiente, sin activarla
// (antes, el «soltar» del Enter caía sobre ella: Zona horaria cambiaba sola)
APP_TEST(enter_pasa_a_la_siguiente_sin_activarla)
{
    app->show(ScreenId::Settings);
    app->show_settings_section(SettingsScreen::S_NODE);
    th::tick(20);
    th::kb(LV_KEY_DOWN); // «Nombre largo»
    lv_obj_t *f = th::focused();
    CHECK(f && lv_obj_check_type(f, &lv_textarea_class));
    auto tz = app->settings().tz;
    th::kb('X');
    CHECK(ui::editing(f));
    th::kb(0x0D); // Enter
    th::tick(2500);
    CHECK(!ui::editing(f));
    CHECK(th::focused() != f); // bajó a «Zona horaria»
    CHECK_EQ(app->settings().tz, tz); // sin cambiarla
}

// Y la bola presionada hace lo mismo que Enter
APP_TEST(bola_presionada_pasa_a_la_siguiente_sin_activarla)
{
    app->show(ScreenId::Settings);
    app->show_settings_section(SettingsScreen::S_NODE);
    th::tick(20);
    th::kb(LV_KEY_DOWN);
    lv_obj_t *f = th::focused();
    auto tz = app->settings().tz;
    th::kb('Y');
    th::ball_press(150);
    th::tick(2500);
    CHECK(!ui::editing(f));
    CHECK(th::focused() != f);
    CHECK_EQ(app->settings().tz, tz);
}

// La Nota del mapa (varias líneas): ↑/↓ mueven el cursor entre líneas y, desde la primera hacia
// arriba o desde la última hacia abajo, salen del cuadro
APP_TEST(nota_flechas_salen_desde_el_borde)
{
    app->show(ScreenId::Map);
    th::tick(20);
    th::tap(120, 226); // Marcar: «Nuevo punto»
    th::tick(20);
    CHECK(th::visible_text("Nuevo punto"));
    lv_obj_t *nota = nullptr;
    for (int i = 0; i < 6 && !nota; i++) { // bajar hasta la Nota
        lv_obj_t *f = th::focused();
        if (f && lv_obj_check_type(f, &lv_textarea_class) && !lv_textarea_get_one_line(f))
            nota = f;
        else
            th::kb(LV_KEY_DOWN);
    }
    CHECK(nota != nullptr);
    if (!nota)
        return;
    th::kb('u');
    CHECK(ui::editing(nota));
    lv_textarea_add_text(nota, "no\ndos"); // dos líneas, el cursor al final
    th::tick(20);
    th::kb(LV_KEY_UP); // de la segunda a la primera línea: sigue en la Nota
    CHECK(th::focused() == nota);
    CHECK(ui::editing(nota));
    th::kb(LV_KEY_UP); // desde la primera hacia arriba: sale
    CHECK(th::focused() != nota);
    CHECK(!ui::editing(nota));
    // y desde la última hacia abajo también
    lv_group_focus_obj(nota);
    th::kb('!');
    lv_textarea_set_cursor_pos(nota, LV_TEXTAREA_CURSOR_LAST);
    th::kb(LV_KEY_DOWN);
    CHECK(th::focused() != nota);
}

// Respuestas rápidas: Enter pasa a la siguiente, sin escribirla
APP_TEST(respuestas_enter_pasa_a_la_siguiente)
{
    app->show(ScreenId::Messages);
    th::tick(20);
    app->edit_quick(0);
    th::tick(20);
    lv_obj_t *f = th::focused();
    th::kb('Z');
    CHECK(ui::editing(f));
    th::kb(0x0D);
    CHECK(!ui::editing(f));
    lv_obj_t *n = th::focused();
    CHECK(n != f && n && lv_obj_check_type(n, &lv_textarea_class) && !ui::editing(n));
}

// Tocar fuera del cuadro deja de escribir
APP_TEST(tocar_fuera_del_cuadro_deja_de_escribir)
{
    app->show(ScreenId::Settings);
    app->show_settings_section(SettingsScreen::S_NODE);
    th::tick(20);
    lv_obj_t *f = th::focused();
    lv_area_t a;
    lv_obj_get_coords(f, &a);
    th::tap((a.x1 + a.x2) / 2, (a.y1 + a.y2) / 2);
    CHECK(ui::editing(f));
    th::tap(160, 10); // el título de la página
    CHECK(!ui::editing(f));
    th::tap((a.x1 + a.x2) / 2, (a.y1 + a.y2) / 2);
    CHECK(ui::editing(f));
    th::tap(160, 232); // abajo, en las notas
    CHECK(!ui::editing(f));
}
