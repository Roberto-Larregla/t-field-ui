// "Agregar a equipo" comparte la posición exacta: el canal privado del equipo se crea si falta y se
// invita al nodo; si él ya nos invitó, nos unimos al suyo. Y el sonido de los mensajes en Ajustes.
#include "harness.h"
#include "tfield/settings.h"

#include <algorithm>
#include <functional>
#include <string>

using namespace tfield;
using th::app;
using th::rec;

static bool invited(uint32_t num) { return std::find(rec.invites.begin(), rec.invites.end(), num) != rec.invites.end(); }

static lv_obj_t *row_with(lv_group_t *g, const char *txt)
{
    for (uint32_t i = 0; g && i < lv_group_get_obj_count(g); i++) {
        lv_obj_t *o = lv_group_get_obj_by_index(g, i);
        std::function<bool(lv_obj_t *)> has = [&](lv_obj_t *x) {
            if (lv_obj_check_type(x, &lv_label_class) && std::string(lv_label_get_text(x)) == txt)
                return true;
            for (uint32_t k = 0; k < lv_obj_get_child_count(x); k++)
                if (has(lv_obj_get_child(x, (int32_t)k)))
                    return true;
            return false;
        };
        if (has(o))
            return o;
    }
    return nullptr;
}

static void set_pki(uint32_t num, bool pki)
{
    std::vector<TeamNode> t = app->nodes();
    for (auto &n : t)
        if (n.num == num)
            n.has_pki = pki;
    app->set_team(t);
}

APP_TEST(agregar_a_equipo_crea_el_canal_e_invita)
{
    app->remove_channel();
    rec.invites.clear();
    app->set_in_team(9, true); // MNT4: tiene clave
    CHECK(app->settings().channel.on);
    CHECK(invited(9));
    CHECK(invited(2) && invited(3) && invited(4)); // los demás del equipo, también
    CHECK(!invited(5));                           // el repetidor no
    const ChannelMember *m = app->settings().member(9);
    CHECK(m && m->state == ChannelMember::Invited);
    // una sola invitación: volver a agregar o actualizar el equipo no la repite
    size_t n = rec.invites.size();
    app->set_team(app->nodes());
    CHECK_EQ(rec.invites.size(), n);
    app->show_node(9);
    th::tick(30);
    CHECK(th::visible_text("Invitado al canal del equipo"));
    app->channel_joined(9);
    app->show_node(9);
    th::tick(30);
    CHECK(th::visible_text("En el canal del equipo"));
}

APP_TEST(se_invita_cuando_llega_su_clave)
{
    if (!app->settings().channel.on)
        app->create_channel();
    rec.invites.clear();
    app->set_in_team(11, true); // Q7XA: sin clave pública todavía
    CHECK(!invited(11));
    app->show_node(11);
    th::tick(30);
    CHECK(th::visible_text("Sin su clave"));
    set_pki(11, true); // se anunció
    CHECK(invited(11));
}

APP_TEST(agregar_a_quien_ya_nos_invito_nos_une_a_su_canal)
{
    app->remove_channel();
    ChannelKey k{};
    k[0] = 7;
    app->receive_channel_invite(9, "Cumbre", k); // MNT4 aún no es del equipo: se pregunta
    CHECK(!app->settings().channel.on);
    rec.channel_sets.clear();
    app->set_in_team(9, true);
    CHECK(app->settings().channel.on);
    CHECK_EQ(app->settings().channel.name, std::string("Cumbre"));
    CHECK(app->settings().channel.key == k);
    CHECK(app->settings().member(9) && app->settings().member(9)->state == ChannelMember::Joined);
}

APP_TEST(invitaciones_cruzadas_terminan_en_un_canal)
{
    // los dos se agregaron a la vez y cada uno creó su canal: queda el del número menor
    app->remove_channel();
    app->set_in_team(9, true); // crea "Equipo" e invita a MNT4
    ChannelKey k{};
    k[0] = 3;
    app->receive_channel_invite(9, "Suyo", k); // 9 < nuestro número: nos unimos al suyo
    CHECK_EQ(app->settings().channel.name, std::string("Suyo"));
    // con un canal hecho a mano, una invitación del equipo no lo reemplaza sola
    app->remove_channel();
    app->create_channel();
    ChannelKey k2{};
    k2[0] = 4;
    app->receive_channel_invite(2, "Otro", k2);
    CHECK_EQ(app->settings().channel.name, std::string("Equipo"));
    // y una invitación de alguien que ya está en el nuestro no pide unirse
    app->channel_joined(3);
    app->receive_channel_invite(3, "Viejo", k2);
    CHECK_EQ(app->settings().channel.name, std::string("Equipo"));
}

APP_TEST(sonido_de_los_mensajes)
{
    app->on_play_tone = nullptr;
    app->show_settings_section(SettingsScreen::S_MESSAGES);
    th::tick(30);
    CHECK(row_with(app->active_group(), "Sonido") == nullptr); // sin parlante, no aparece
    app->back();
    std::vector<std::string> played;
    app->on_play_tone = [&played](const char *r) { played.push_back(r); };
    Settings s = app->settings();
    s.sound = SOUND_ALL;
    s.tone = 0;
    app->set_settings(s);
    app->show_settings_section(SettingsScreen::S_MESSAGES);
    th::tick(30);
    lv_obj_t *snd = row_with(app->active_group(), "Sonido");
    lv_obj_t *tone = row_with(app->active_group(), "Tono");
    CHECK(snd && tone);
    if (!tone || !snd)
        return;
    lv_group_focus_obj(tone);
    th::key(LV_KEY_RIGHT); // el siguiente tono, y se escucha
    CHECK_EQ(app->settings().tone, 1);
    CHECK_EQ(played.size(), 1u);
    if (!played.empty())
        CHECK_EQ(played.back(), std::string(tones()[1].rtttl));
    lv_group_focus_obj(snd);
    th::key(LV_KEY_RIGHT);
    CHECK_EQ(app->settings().sound, SOUND_DIRECT);
    th::key(LV_KEY_RIGHT);
    CHECK_EQ(app->settings().sound, SOUND_NONE);
    app->on_play_tone = nullptr;
}

// Un miembro de nuestro canal le cambia la clave (o el nombre, o lo quita y crea otro) y nos
// invita: no es un cruce de invitaciones; hay que poder unirse al nuevo
APP_TEST(invitacion_al_canal_nuevo_de_un_miembro)
{
    app->remove_channel();
    app->create_channel();
    app->channel_joined(3);
    th::tick(130000); // se unió hace rato
    ChannelKey k{};
    k[0] = 5;
    app->receive_channel_invite(3, "Equipo", k);
    uint32_t inv = 0;
    for (auto &c : app->chats())
        for (auto &m : app->messages(c.id))
            if (m.invite_id)
                inv = m.invite_id;
    CHECK(inv != 0); // con «Unirse al canal»
    CHECK(!(app->settings().member(3) && app->settings().member(3)->state == ChannelMember::Joined));
    CHECK(app->accept_invite(inv));
    CHECK(app->settings().channel.key == k);
}
