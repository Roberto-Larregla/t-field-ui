// Mapa base fuera de sus zooms: hasta 2 niveles más allá del último se amplía la tesela de ese
// nivel, y hasta 2 antes del primero se juntan las de ese nivel. Nunca queda en blanco.
#include "harness.h"
#include "tfield/format.h"
#include "tfield/map.h"
#include "tfield/theme.h"

#include <map>
#include <memory>

using namespace tfield;
using th::app;

namespace {

uint16_t color_of(uint32_t x, uint32_t y) // un color por tesela del primer zoom
{
    return (uint16_t)(((x * 7) % 32) << 11 | ((y * 13) % 64) << 5 | ((x + y) * 5) % 32);
}

// Teselas RGB565 de prueba. En el último zoom cada píxel dice dónde está (bloques de 8 px) y la
// paridad de su tesela; en el primero, cada tesela es de un solo color.
class TestTiles : public TileSource {
  public:
    TestTiles(uint8_t lo, uint8_t hi) : lo_(lo), hi_(hi) {}
    const char *name() const override { return "prueba"; }
    uint8_t min_zoom() const override { return lo_; }
    uint8_t max_zoom() const override { return hi_; }
    int asked = 0;

    static uint16_t at_max(uint32_t x, uint32_t y, uint32_t i, uint32_t j)
    {
        return (uint16_t)((i >> 3) | (j >> 3) << 5 | (x & 1) << 10 | (y & 1) << 11);
    }

    const lv_image_dsc_t *tile(uint8_t z, uint32_t x, uint32_t y) override
    {
        asked++;
        if (z < lo_ || z > hi_) // como en la tarjeta: fuera de sus zooms no hay teselas
            return nullptr;
        auto &t = tiles_[key(z, x, y)];
        if (!t) {
            t = std::make_unique<T>();
            t->px.resize(256 * 256);
            for (uint32_t j = 0; j < 256; j++)
                for (uint32_t i = 0; i < 256; i++)
                    t->px[j * 256 + i] = z == hi_ ? at_max(x, y, i, j) : color_of(x, y);
            t->dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
            t->dsc.header.cf = LV_COLOR_FORMAT_RGB565;
            t->dsc.header.w = t->dsc.header.h = 256;
            t->dsc.header.stride = 512;
            t->dsc.data = (const uint8_t *)t->px.data();
            t->dsc.data_size = 256 * 256 * 2;
        }
        return &t->dsc;
    }

  private:
    struct T {
        std::vector<uint16_t> px;
        lv_image_dsc_t dsc{};
    };
    uint8_t lo_, hi_;
    std::map<uint64_t, std::unique_ptr<T>> tiles_;
};

struct Shown {
    const lv_image_dsc_t *img;
    uint32_t x, y; // tesela en el zoom de la pantalla
};

// Las teselas que muestra el mapa, con su z/x/y (por su posición en la vista)
std::vector<Shown> shown_tiles()
{
    std::vector<Shown> out;
    MapScreen &m = app->map_screen;
    double lat, lon, cx, cy;
    m.center(lat, lon);
    mercator_px(lat, lon, m.zoom(), cx, cy);
    double left = cx - SCREEN_W / 2.0, top = cy - 182 / 2.0; // MAP_H
    for (uint32_t i = 0; i < lv_obj_get_child_count(m.view); i++) {
        lv_obj_t *o = lv_obj_get_child(m.view, (int32_t)i);
        if (!lv_obj_check_type(o, &lv_image_class) || lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN))
            continue;
        const void *src = lv_image_get_src(o);
        if (!src || lv_image_src_get_type(src) != LV_IMAGE_SRC_VARIABLE)
            continue;
        auto *d = (const lv_image_dsc_t *)src;
        if (d->header.w != 256 || d->header.h != 256)
            continue;
        double tx = (lv_obj_get_x(o) + left) / 256.0, ty = (lv_obj_get_y(o) + top) / 256.0;
        out.push_back({d, (uint32_t)std::lround(tx), (uint32_t)std::lround(ty)});
    }
    return out;
}

uint16_t px(const lv_image_dsc_t *d, uint32_t i, uint32_t j) { return ((const uint16_t *)d->data)[j * 256 + i]; }

TestTiles *use_tiles(uint8_t lo, uint8_t hi)
{
    auto *t = new TestTiles(lo, hi); // vive lo que dura la prueba (cada prueba es un proceso)
    app->set_map_layers({t});
    app->show(ScreenId::Map);
    th::tick(30);
    return t;
}

} // namespace

APP_TEST(mapa_zoom_abre_en_un_zoom_del_mapa)
{
    // el mapa abre en 15; con un mapa del 8 al 12 abre en 12, nítido
    use_tiles(8, 12);
    CHECK_EQ((int)app->map_screen.zoom(), 12);
    int lo, hi;
    app->map_screen.zoom_limits(lo, hi, false);
    CHECK_EQ(lo, 6);
    CHECK_EQ(hi, 14);
    app->map_screen.zoom_limits(lo, hi, true);
    CHECK_EQ(lo, 8);
    CHECK_EQ(hi, 12);
}

APP_TEST(mapa_zoom_amplia_dos_niveles_y_para)
{
    TestTiles *t = use_tiles(8, 12);
    MapScreen &m = app->map_screen;
    CHECK_EQ((int)m.synth_tiles(), 0);
    for (int k = 1; k <= 2; k++) {
        m.zoom_by(1);
        th::tick(30);
        CHECK_EQ((int)m.zoom(), 12 + k);
        auto sh = shown_tiles();
        CHECK(!sh.empty()); // el mapa no desaparece
        CHECK(m.synth_tiles() >= sh.size());
        int bad = 0, checked = 0;
        for (auto &s : sh) {
            uint32_t qx = s.x & ((1u << k) - 1), qy = s.y & ((1u << k) - 1);
            uint32_t sw = 256u >> k;
            for (uint32_t j = 0; j < 256; j += 37)
                for (uint32_t i = 0; i < 256; i += 29) {
                    uint16_t want = TestTiles::at_max(s.x >> k, s.y >> k, qx * sw + (i >> k), qy * sw + (j >> k));
                    bad += px(s.img, i, j) != want;
                    checked++;
                }
        }
        CHECK(checked > 0);
        CHECK_EQ(bad, 0);
    }
    m.zoom_by(1); // 3 niveles más allá: no deja
    CHECK_EQ((int)m.zoom(), 14);
    int asked = t->asked;
    m.zoom_by(-2); // vuelve a 12: nítido y sin teselas hechas en memoria
    th::tick(30);
    CHECK_EQ((int)m.zoom(), 12);
    CHECK_EQ((int)m.synth_tiles(), 0);
    CHECK(t->asked > asked);
}

APP_TEST(mapa_zoom_reduce_dos_niveles_y_para)
{
    use_tiles(8, 12);
    MapScreen &m = app->map_screen;
    m.zoom_by(-4);
    th::tick(30);
    CHECK_EQ((int)m.zoom(), 8);
    for (int k = 1; k <= 2; k++) {
        m.zoom_by(-1);
        th::tick(30);
        CHECK_EQ((int)m.zoom(), 8 - k);
        auto sh = shown_tiles();
        CHECK(!sh.empty());
        uint32_t n = 1u << k, bw = 256 / n;
        int bad = 0, checked = 0;
        for (auto &s : sh)
            for (uint32_t cy = 0; cy < n; cy++)
                for (uint32_t cx = 0; cx < n; cx++) { // cada bloque, del color de su tesela del zoom 8
                    uint16_t want = color_of((s.x << k) + cx, (s.y << k) + cy);
                    for (uint32_t j : {0u, bw / 2, bw - 1})
                        for (uint32_t i : {0u, bw / 2, bw - 1}) {
                            bad += px(s.img, cx * bw + i, cy * bw + j) != want;
                            checked++;
                        }
                }
        CHECK(checked > 0);
        CHECK_EQ(bad, 0);
    }
    m.zoom_by(-1);
    CHECK_EQ((int)m.zoom(), 6);
}

APP_TEST(mapa_zoom_otro_mapa_y_sin_mapa)
{
    use_tiles(8, 12);
    MapScreen &m = app->map_screen;
    m.zoom_by(2);
    th::tick(30);
    CHECK_EQ((int)m.zoom(), 14);
    CHECK(m.synth_tiles() > 0);
    // otro mapa (del 10 al 17): lo hecho se suelta y el zoom queda en uno que ese mapa trae
    auto *t2 = new TestTiles(10, 17);
    auto *t1 = new TestTiles(8, 12);
    app->set_map_layers({t2, t1});
    th::tick(30);
    CHECK_EQ((int)m.synth_tiles(), 0);
    CHECK_EQ((int)m.zoom(), 14);
    m.zoom_by(10);
    CHECK_EQ((int)m.zoom(), 18); // el tope general sigue siendo 18
    m.zoom_by(-20);
    CHECK_EQ((int)m.zoom(), 8);
    // rehacer la interfaz (tema) no deja teselas sueltas
    Settings s = app->settings();
    s.theme = 1;
    app->update_settings(s);
    th::tick(50);
    app->show(ScreenId::Map);
    th::tick(30);
    CHECK(!shown_tiles().empty());
}
