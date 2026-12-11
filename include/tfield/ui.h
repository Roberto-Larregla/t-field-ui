// T-Field UI — piezas básicas. Posicionamiento absoluto: barato de calcular.
#pragma once

#include "tfield/theme.h"
#include <initializer_list>
#include <string>
#include <vector>

namespace tfield::ui {

// Rectángulo plano sin estilos del tema, sin scroll, sin padding.
lv_obj_t *box(lv_obj_t *parent, int32_t x, int32_t y, int32_t w, int32_t h, uint32_t bg);
// Una lista que se desliza con el dedo también desde lo que no es botón (el texto de una burbuja,
// el espacio entre fichas): LVGL solo desliza desde un objeto que se puede tocar. Tocarla no le
// quita el foco al cuadro de texto.
void scroll_area(lv_obj_t *o);
void border(lv_obj_t *o, uint32_t color, int32_t width, lv_border_side_t side = LV_BORDER_SIDE_FULL);

lv_obj_t *label(lv_obj_t *parent, const lv_font_t *font, uint32_t color, const char *txt);
// Cambia el texto solo si es distinto: evita redibujos innecesarios.
void set_text(lv_obj_t *label, const char *txt);
inline void set_text(lv_obj_t *label, const std::string &s) { set_text(label, s.c_str()); }
// Los setters de estilo de LVGL redibujan aunque el valor sea el mismo; estos no hacen nada
// si no cambia (en la T-Deck, cada redibujo es SPI y CPU: batería).
void set_color(lv_obj_t *o, uint32_t color); // color del texto
void set_bg(lv_obj_t *o, uint32_t color);
void set_border_color(lv_obj_t *o, uint32_t color);
void set_font(lv_obj_t *o, const lv_font_t *font);
void show(lv_obj_t *o, bool visible);
void align(lv_obj_t *o, lv_align_t a, int32_t x, int32_t y); // lv_obj_align sin redibujo si no cambia
// lv_obj_align_to para un hermano (mismo padre); solo OUT_RIGHT_MID, OUT_RIGHT_BOTTOM y OUT_LEFT_MID
void align_to(lv_obj_t *o, lv_obj_t *base, lv_align_t a, int32_t x, int32_t y);
// Lleva "objs" (del mismo contenedor) al frente, en ese orden, solo si hace falta: LVGL
// redibuja todo el contenedor cada vez que cambia el orden, aunque quede igual que antes
void keep_on_top(std::initializer_list<lv_obj_t *> objs);

// Botón plano (rectángulo clicable y enfocable).
lv_obj_t *button(lv_obj_t *parent, int32_t x, int32_t y, int32_t w, int32_t h, uint32_t bg, uint32_t border_color,
                 lv_group_t *group);
// Estilo de foco por teclado/trackball: contorno de 2 px.
void focus_style(lv_obj_t *o);

// Botón que hay que mantener presionado `ms` milisegundos (SOS, cancelar SOS).
// Se rellena de izquierda a derecha mientras se mantiene; al completarse llama a `cb`.
// Con teclado (que no informa "tecla mantenida"): Enter 3 veces en menos de 2 s.
lv_obj_t *hold_button(lv_obj_t *parent, int32_t x, int32_t y, int32_t w, int32_t h, uint32_t bg, uint32_t fill,
                      uint32_t fg, const char *text, uint32_t ms, void (*cb)(void *), void *user, lv_group_t *g);
// Marca de lo que hace algo al mantenerlo apretado (botón SOS, respuestas rápidas, modos):
// mantener la bola sobre eso no bloquea la pantalla.
constexpr lv_obj_flag_t HOLD_ACTS = LV_OBJ_FLAG_USER_1;

// Limita un cuadro de texto a max_bytes en UTF-8 (lo que se escribe de más no entra).
void limit_bytes(lv_obj_t *textarea, uint32_t max_bytes);

// Cuadro de texto que se "edita" solo a propósito: con el foco encima (borde azul) no hay cursor
// y Borrar vuelve atrás; tocarlo, apretar la bola sobre él o empezar a escribir lo pone a
// escribir (aparece el cursor y Borrar borra). Salir del cuadro o Enter lo dejan de nuevo quieto.
// El estado es LV_STATE_EDITED del propio cuadro.
void edit_field(lv_obj_t *textarea);
void begin_edit(lv_obj_t *textarea, bool to_end = true);
void end_edit(lv_obj_t *textarea);
bool editing(lv_obj_t *obj); // un cuadro de texto escribiéndose
// Enter (o la bola) en un cuadro: a la opción siguiente, sin que el «soltar» la active
void focus_next_after_enter(lv_group_t *group, lv_obj_t *target = nullptr);

// Reconstruye un grupo con estos objetos y deja el foco donde estaba (si sigue en la lista).
void regroup(lv_group_t *g, const std::vector<lv_obj_t *> &objs);

// Batería pequeña (12x7) con relleno proporcional. Enchufada (charging), es la pila con el rayo
// (19x10) y sin porcentaje: quien la muestra deja vacío su texto.
lv_obj_t *battery(lv_obj_t *parent, int32_t x, int32_t y);
// el cursor de un cuadro de texto está en su primera línea (top) o en la última
bool cursor_on_edge_line(lv_obj_t *ta, bool top);
void battery_set(lv_obj_t *bat, int8_t pct, uint32_t ink, bool old = false); // old: todo en gris (dato viejo)
// color de la batería según la carga: rojo bajo 20 %, ámbar bajo 40 %, si no "ink"
uint32_t battery_ink(int pct, uint32_t ink);
// Meshtastic informa 101 cuando la T-Deck está enchufada: su medidor lee entonces el voltaje del
// USB y no el de la batería, así que no se sabe cuánta carga tiene. Se muestra solo el rayo.
inline bool charging(int pct) { return pct > 100; }
// Pila con el rayo: chica (19x10) o grande (30x15), del color dado (verde, o el de la franja)
lv_obj_t *charging_icon(lv_obj_t *parent, bool big, uint32_t color);

// 4 barras de señal (11x9).
lv_obj_t *signal_bars(lv_obj_t *parent, int32_t x, int32_t y);
// level 0..4: las barras encendidas toman el color de la calidad (signal_ink); las demás, "off"
void signal_set(lv_obj_t *bars, uint8_t level, uint32_t off);
uint32_t signal_ink(uint8_t level); // verde 3–4, ámbar 2, rojo 1

// Curvas de nivel de un lugar de Chile (fonts/topo.py, imágenes A8) teñidas con el tema:
// centradas en parent y fuera de su flex.
lv_obj_t *topo(lv_obj_t *parent, const lv_image_dsc_t *img);

// Pantalla vacía con identidad: las curvas de nivel, un ícono grande, un título y una línea.
// Se crea una vez (oculta o no) y empty_set cambia lo que dice sin redibujar si no cambió.
struct Empty {
    lv_obj_t *obj = nullptr, *topo = nullptr, *icon = nullptr, *title = nullptr, *text = nullptr;
};
Empty empty_state(lv_obj_t *parent, int32_t x, int32_t y, int32_t w, int32_t h);
void empty_set(Empty &e, const lv_image_dsc_t *topo, const lv_image_dsc_t *icon, const char *title, const char *text);

} // namespace tfield::ui
