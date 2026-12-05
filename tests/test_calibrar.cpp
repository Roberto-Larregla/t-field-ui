// Calibrar la pantalla táctil: la opción aparece en Ajustes › Pantalla solo si el equipo la ofrece
#include "harness.h"

#include <string>

using namespace tfield;
using th::app;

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

APP_TEST(calibrar_tactil_solo_si_se_puede)
{
    app->on_calibrate_touch = nullptr;
    app->show_settings_section(0); // Pantalla
    th::tick(30);
    CHECK(row_with(app->active_group(), "Pantalla t\xC3\xA1" "ctil") == nullptr);
    app->back();
    int calls = 0;
    app->on_calibrate_touch = [&calls] { calls++; };
    app->show_settings_section(0);
    th::tick(30);
    lv_obj_t *r = row_with(app->active_group(), "Pantalla t\xC3\xA1" "ctil");
    CHECK(r != nullptr);
    if (r)
        lv_obj_send_event(r, LV_EVENT_CLICKED, nullptr);
    th::tick(30);
    CHECK_EQ(calls, 1);
    app->on_calibrate_touch = nullptr;
}
