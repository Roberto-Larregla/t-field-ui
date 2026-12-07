// Equipo: deslizar hacia abajo estando arriba actualiza la lista; "Toda la red" con los
// disponibles arriba y los demás (ajenos sin noticias en la última hora) abajo, en gris.
#include "demo.h"
#include "harness.h"
#include "tfield/i18n.h"

#include <cstring>
#include <string>
#include <vector>

using namespace tfield;
using th::app;
using th::rec;

namespace
{
constexpr int32_t LIST_TOP = 46 + 30; // un poco bajo las pestañas, sobre la primera fila de fichas

int refreshes = 0;

void team_tab(bool all)
{
    app->show(ScreenId::Team);
    app->team_screen.show_all(all);
    th::tick(30);
}

void hook()
{
    refreshes = 0;
    app->on_refresh_nodes = [] { refreshes++; };
}

// nombres de las fichas, en el orden en que se ven (las fichas miden 156 px de ancho)
std::vector<std::string> tile_names()
{
    std::vector<std::string> out;
    lv_group_t *g = app->team_screen.group;
    for (uint32_t i = 0; i < lv_group_get_obj_count(g); i++) {
        lv_obj_t *o = lv_group_get_obj_by_index(g, i);
        if (lv_obj_get_width(o) != 156)
            continue;
        lv_obj_t *band = lv_obj_get_child(o, 0); // franja: nombre, nombre largo, hace cuánto
        out.push_back(lv_label_get_text(lv_obj_get_child(band, 0)));
    }
    return out;
}

lv_obj_t *tile_of(const std::string &name)
{
    lv_group_t *g = app->team_screen.group;
    for (uint32_t i = 0; i < lv_group_get_obj_count(g); i++) {
        lv_obj_t *o = lv_group_get_obj_by_index(g, i);
        if (lv_obj_get_width(o) == 156 && name == lv_label_get_text(lv_obj_get_child(lv_obj_get_child(o, 0), 0)))
            return o;
    }
    return nullptr;
}
} // namespace

// En "Toda la red", con más fichas de las que caben: tirar la lista hacia abajo y soltar
APP_TEST(deslizar_actualiza_toda_la_red)
{
    hook();
    team_tab(true);
    rec.pos_requests.clear();
    th::drag(160, LIST_TOP, 0, 110);
    CHECK_EQ(refreshes, 1);
    CHECK(th::visible_text(tr("Lista al d\xC3\xAD" "a")));
    CHECK(rec.pos_requests.empty()); // en toda la red no se pregunta por radio
    CHECK(!th::visible_text(tr("Suelta para actualizar")));
    // un tirón corto no alcanza
    th::drag(160, LIST_TOP + 20, 0, 24);
    CHECK_EQ(refreshes, 1);
}

// Más abajo en la lista, deslizar hacia abajo solo sube: no actualiza
APP_TEST(deslizar_en_medio_de_la_lista_no_actualiza)
{
    hook();
    team_tab(true);
    th::drag(160, 200, 0, -140); // bajar en la lista
    th::tick(200);
    CHECK(lv_obj_get_scroll_y(lv_obj_get_parent(tile_of(tile_names().front()))) > 0);
    th::drag(160, 120, 0, 40); // subir un poco, sin llegar arriba
    CHECK_EQ(refreshes, 0);
}

// Con pocas fichas (caben todas, la lista no se desliza) también funciona: es un gesto
APP_TEST(deslizar_con_pocas_fichas)
{
    hook();
    auto nodes = app->nodes();
    std::vector<TeamNode> two(nodes.begin(), nodes.begin() + 2);
    app->set_team(two);
    team_tab(true);
    th::drag(160, LIST_TOP, 0, 110);
    CHECK_EQ(refreshes, 1);
    // y con la pantalla vacía ("Aún no se oye a nadie")
    app->set_team({});
    th::tick(30);
    th::drag(160, 120, 0, 110);
    CHECK_EQ(refreshes, 2);
}

// En "Mi equipo", además se le pide la posición a cada compañero, una vez por minuto como máximo
APP_TEST(deslizar_en_mi_equipo_pide_posiciones)
{
    hook();
    team_tab(false);
    rec.pos_requests.clear();
    size_t team = 0; // a quien se le pide: los compañeros (no los repetidores)
    for (auto &n : app->nodes())
        team += n.in_team && !n.relay;
    CHECK(team > 0);
    th::drag(160, LIST_TOP, 0, 110);
    CHECK_EQ(refreshes, 1);
    CHECK_EQ(rec.pos_requests.size(), team);
    CHECK(th::visible_text(tr("Pidiendo su posici\xC3\xB3n a ")));
    // otra vez enseguida: la lista sí, las posiciones no (ya se pidieron)
    th::drag(160, LIST_TOP, 0, 110);
    CHECK_EQ(refreshes, 2);
    CHECK_EQ(rec.pos_requests.size(), team);
    CHECK(th::visible_text(tr("Lista al d\xC3\xAD" "a \xC2\xB7 las posiciones ya se pidieron")));
    // pasado el minuto, se puede de nuevo
    th::tick(61000);
    th::drag(160, LIST_TOP, 0, 110);
    CHECK_EQ(refreshes, 3);
    CHECK_EQ(rec.pos_requests.size(), 2 * team);
}

// Disponibles arriba: el equipo primero y, dentro de cada grupo, los oídos en la última hora antes
// que los demás; un ajeno sin noticias va al final, en gris
APP_TEST(toda_la_red_disponibles_arriba)
{
    auto nodes = app->nodes();
    // el ajeno más cercano, sin noticias hace 3 h; el equipo, como venga
    TeamNode *near_other = nullptr;
    for (auto &n : nodes)
        if (!n.in_team && (!near_other || (n.dist_m >= 0 && n.dist_m < near_other->dist_m)))
            near_other = &n;
    CHECK(near_other != nullptr);
    if (!near_other)
        return;
    near_other->stale = true;
    near_other->heard_ago_s = 3 * 3600;
    std::string gone = near_other->name;
    app->set_team(nodes);
    team_tab(true);
    std::vector<std::string> names = tile_names();
    CHECK(!names.empty() && names.back() == gone);
    // el equipo va antes que cualquier ajeno
    bool seen_other = false, team_after_other = false;
    for (auto &name : names)
        for (auto &n : nodes)
            if (n.name == name) {
                seen_other |= !n.in_team;
                team_after_other |= seen_other && n.in_team;
            }
    CHECK(!team_after_other);
    // en gris: el fondo de la lista, no el ámbar de un compañero sin noticias
    lv_obj_t *t = tile_of(gone);
    CHECK(t != nullptr);
    if (t)
        CHECK(lv_color_to_u32(lv_obj_get_style_bg_color(t, LV_PART_MAIN)) != lv_color_to_u32(c(col::AMBER_BG)));
}
