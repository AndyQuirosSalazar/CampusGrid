// MapaGrafo.cpp
// Escala del mapa y dibujo del grafo con las funciones de dibujo de FLTK (fl_line, fl_pie...).
// Los eventos del ratón están en MapaGrafoEventos.cpp.
#include "gui/MapaGrafo.h"

#include <algorithm>
#include <cmath>
#include <limits>

#include <FL/fl_draw.H>

namespace {

const int kMargen = 25;    // píxeles libres alrededor del grafo
const int kRadioNodo = 4;  // radio de un vértice con zoom 1

// Colores de las capas (también se usan en la leyenda).
const Fl_Color kColorRedBase = fl_rgb_color(205, 205, 205);
const Fl_Color kColorRuta = fl_rgb_color(32, 74, 135);
const Fl_Color kColorAlternativa = fl_rgb_color(245, 121, 0);
const Fl_Color kColorMST = fl_rgb_color(78, 154, 6);
const Fl_Color kColorPuente = fl_rgb_color(117, 80, 123);
const Fl_Color kColorMarcada = fl_rgb_color(239, 41, 41);
const Fl_Color kColorCerrada = fl_rgb_color(164, 0, 0);

// Color de cada vértice según su tipo.
Fl_Color colorTipo(const std::string& tipo) {
    if (tipo == "edificio") return fl_rgb_color(52, 101, 164);
    if (tipo == "subestacion") return fl_rgb_color(204, 0, 0);
    if (tipo == "pasarela") return fl_rgb_color(78, 154, 6);
    return fl_rgb_color(110, 110, 110);  // interseccion u otros
}

}  // namespace

MapaGrafo::MapaGrafo(int x, int y, int w, int h) : Fl_Widget(x, y, w, h) {}

void MapaGrafo::setGrafo(const Grafo* grafo) {
    grafo_ = grafo;
    anchoCalculado_ = -1;  // obliga a recalcular la escala en el próximo dibujo
    restablecerVista();
}

void MapaGrafo::setOrigenDestino(int origen, int destino) {
    origen_ = origen;
    destino_ = destino;
    redraw();
}

void MapaGrafo::limpiarCapas() {
    ruta_.clear();
    alternativa_.clear();
    mst_.clear();
    puentes_.clear();
    destacados_.clear();
    redraw();
}

void MapaGrafo::restablecerVista() {
    zoom_ = 1.0;
    panX_ = panY_ = 0.0;
    redraw();
}

void MapaGrafo::calcularEscala() {
    anchoCalculado_ = w();
    altoCalculado_ = h();
    if (!grafo_ || grafo_->cantidadVertices() == 0) return;

    double maxX = -std::numeric_limits<double>::infinity(), maxY = maxX;
    minX_ = minY_ = std::numeric_limits<double>::infinity();
    for (const Vertice& v : grafo_->vertices()) {
        minX_ = std::min(minX_, v.x); maxX = std::max(maxX, v.x);
        minY_ = std::min(minY_, v.y); maxY = std::max(maxY, v.y);
    }
    double ancho = std::max(maxX - minX_, 1e-9), alto = std::max(maxY - minY_, 1e-9);

    // La misma escala en ambos ejes para no deformar el mapa; lo que sobra queda centrado.
    escala_ = std::min((w() - 2.0 * kMargen) / ancho, (h() - 2.0 * kMargen) / alto);
    desX_ = (w() - ancho * escala_) / 2;
    desY_ = (h() - alto * escala_) / 2;
}

double MapaGrafo::pantallaX(double x) const {
    return this->x() + panX_ + (desX_ + (x - minX_) * escala_) * zoom_;
}

// En el CSV el eje y crece hacia arriba; en la pantalla crece hacia abajo.
double MapaGrafo::pantallaY(double y) const {
    return this->y() + panY_ + (h() - desY_ - (y - minY_) * escala_) * zoom_;
}

void MapaGrafo::draw() {
    fl_push_clip(x(), y(), w(), h());  // nada se dibuja fuera del área del mapa
    fl_rectf(x(), y(), w(), h(), FL_WHITE);
    fl_rect(x(), y(), w(), h(), FL_DARK3);

    if (!grafo_) { fl_pop_clip(); return; }
    if (anchoCalculado_ != w() || altoCalculado_ != h()) calcularEscala();

    // 1. Red completa en gris claro.
    std::vector<int> abiertas, cerradas;
    for (int e = 0; e < grafo_->cantidadAristas(); ++e)
        (grafo_->aristas()[e].habilitada ? abiertas : cerradas).push_back(e);
    dibujarAristas(abiertas, kColorRedBase, 1, FL_SOLID);

    // 2. Capas de resultados, de la menos a la más importante (la última queda encima).
    dibujarAristas(mst_, kColorMST, 3, FL_SOLID);
    dibujarAristas(puentes_, kColorPuente, 5, FL_SOLID);
    dibujarAristas(alternativa_, kColorAlternativa, 4, FL_DASH);
    dibujarAristas(ruta_, kColorRuta, 4, FL_SOLID);
    dibujarAristas(marcadas_, kColorMarcada, 3, FL_SOLID);
    dibujarAristas(cerradas, kColorCerrada, 3, FL_DOT);

    // 3. Vértices coloreados por tipo; crecen un poco al acercar (hasta el doble).
    int radio = static_cast<int>(std::min(2.0 * kRadioNodo, kRadioNodo * std::sqrt(zoom_)));
    for (const Vertice& v : grafo_->vertices()) {
        int px = static_cast<int>(pantallaX(v.x)), py = static_cast<int>(pantallaY(v.y));
        fl_color(colorTipo(v.tipo));
        fl_pie(px - radio, py - radio, 2 * radio, 2 * radio, 0, 360);
    }

    // 4. Marcas y etiquetas encima de los vértices.
    dibujarMarcasDeCierre(cerradas);
    dibujarDestacados();
    dibujarOrigenDestino();
    dibujarLeyenda();
    fl_pop_clip();
}

void MapaGrafo::dibujarAristas(const std::vector<int>& aristas, Fl_Color color, int grosor, int estilo) {
    fl_color(color);
    fl_line_style(estilo, grosor);
    for (int e : aristas) {
        const Arista& a = grafo_->aristas()[e];
        const Vertice& u = grafo_->vertices()[a.u];
        const Vertice& v = grafo_->vertices()[a.v];
        fl_line(static_cast<int>(pantallaX(u.x)), static_cast<int>(pantallaY(u.y)),
                static_cast<int>(pantallaX(v.x)), static_cast<int>(pantallaY(v.y)));
    }
    fl_line_style(0);
}

// Una X roja en el centro de cada arista marcada o cerrada: las aristas cortas
// quedan tapadas por los vértices y sin la X no se notaría el cierre.
void MapaGrafo::dibujarMarcasDeCierre(const std::vector<int>& cerradas) {
    auto marcar = [&](int e) {
        const Arista& a = grafo_->aristas()[e];
        const Vertice& u = grafo_->vertices()[a.u];
        const Vertice& v = grafo_->vertices()[a.v];
        int mx = static_cast<int>((pantallaX(u.x) + pantallaX(v.x)) / 2);
        int my = static_cast<int>((pantallaY(u.y) + pantallaY(v.y)) / 2);
        fl_line(mx - 5, my - 5, mx + 5, my + 5);
        fl_line(mx - 5, my + 5, mx + 5, my - 5);
    };
    fl_color(fl_rgb_color(204, 0, 0));
    fl_line_style(FL_SOLID, 3);
    for (int e : marcadas_) marcar(e);
    for (int e : cerradas) marcar(e);
    fl_line_style(0);
}

// Vértices críticos o puntos de articulación: anillo morado con su id.
void MapaGrafo::dibujarDestacados() {
    fl_font(FL_HELVETICA_BOLD, 11);
    for (int i : destacados_) {
        const Vertice& v = grafo_->vertices()[i];
        int px = static_cast<int>(pantallaX(v.x)), py = static_cast<int>(pantallaY(v.y));
        fl_color(fl_rgb_color(173, 127, 168));
        fl_line_style(FL_SOLID, 2);
        fl_arc(px - 9, py - 9, 18, 18, 0, 360);
        fl_line_style(0);
        fl_color(FL_BLACK);
        fl_draw(v.id.c_str(), px + 10, py - 6);
    }
}

// Origen (círculo verde con "O") y destino (círculo rojo con "D"), con su id al lado.
void MapaGrafo::dibujarOrigenDestino() {
    fl_font(FL_HELVETICA_BOLD, 11);
    for (int k = 0; k < 2; ++k) {
        int i = k == 0 ? origen_ : destino_;
        if (i < 0) continue;
        const Vertice& v = grafo_->vertices()[i];
        int px = static_cast<int>(pantallaX(v.x)), py = static_cast<int>(pantallaY(v.y));
        fl_color(k == 0 ? fl_rgb_color(78, 154, 6) : fl_rgb_color(204, 0, 0));
        fl_pie(px - 8, py - 8, 16, 16, 0, 360);
        fl_color(FL_WHITE);
        fl_draw(k == 0 ? "O" : "D", px - 4, py + 4);
        fl_color(FL_BLACK);
        fl_draw(v.id.c_str(), px + 10, py + 4);
    }
}

// Cuadro en la esquina superior derecha con los colores y los controles del ratón.
void MapaGrafo::dibujarLeyenda() {
    struct Item { const char* texto; Fl_Color color; bool esLinea; };
    const Item items[] = {
        {"edificio", colorTipo("edificio"), false},
        {"subestacion", colorTipo("subestacion"), false},
        {"pasarela", colorTipo("pasarela"), false},
        {"interseccion", colorTipo("interseccion"), false},
        {"ruta", kColorRuta, true},
        {"alternativa / antes", kColorAlternativa, true},
        {"MST", kColorMST, true},
        {"puente", kColorPuente, true},
        {"cierre", kColorMarcada, true},
    };
    const char* ayuda[] = {"Rueda: acercar / alejar", "Arrastrar: mover mapa", "Clic derecho: vista inicial"};

    int ancho = 160, alto = 12 * 15 + 14;
    int bx = x() + w() - ancho - 8, by = y() + 8;
    fl_color(fl_rgb_color(250, 250, 250));
    fl_rectf(bx, by, ancho, alto);
    fl_color(FL_DARK3);
    fl_rect(bx, by, ancho, alto);

    fl_font(FL_HELVETICA, 11);
    int fy = by + 12;
    for (const Item& item : items) {
        fl_color(item.color);
        if (item.esLinea) {
            fl_line_style(FL_SOLID, 3);
            fl_line(bx + 6, fy - 4, bx + 22, fy - 4);
            fl_line_style(0);
        } else {
            fl_pie(bx + 10, fy - 8, 8, 8, 0, 360);
        }
        fl_color(FL_BLACK);
        fl_draw(item.texto, bx + 28, fy);
        fy += 15;
    }
    fy += 6;
    fl_color(fl_rgb_color(80, 80, 80));
    for (const char* linea : ayuda) {
        fl_draw(linea, bx + 6, fy);
        fy += 15;
    }
}
