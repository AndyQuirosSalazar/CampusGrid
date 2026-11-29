/**
 * @file MapaGrafo.cpp
 * @brief Dibujo del grafo con las primitivas de FLTK (fl_line, fl_pie...).
 */
#include "gui/MapaGrafo.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>

#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/fl_draw.H>

namespace {

const int kMargen = 25;        ///< Píxeles libres alrededor del grafo.
const int kRadioNodo = 4;
const int kToleranciaNodo = 12;   ///< Distancia máxima (px) para aceptar un clic en un nodo.
const int kToleranciaArista = 6;  ///< Ídem para aristas.

/// Color de relleno según el tipo del vértice.
Fl_Color colorTipo(const std::string& tipo) {
    if (tipo == "edificio") return fl_rgb_color(52, 101, 164);
    if (tipo == "subestacion") return fl_rgb_color(204, 0, 0);
    if (tipo == "pasarela") return fl_rgb_color(78, 154, 6);
    return fl_rgb_color(110, 110, 110);  // interseccion u otros
}

/// Distancia de un punto (px, py) al segmento (ax, ay)-(bx, by).
double distanciaSegmento(double px, double py, double ax, double ay, double bx, double by) {
    double dx = bx - ax, dy = by - ay;
    double largo2 = dx * dx + dy * dy;
    double t = largo2 > 0 ? ((px - ax) * dx + (py - ay) * dy) / largo2 : 0;
    t = std::max(0.0, std::min(1.0, t));
    return std::hypot(px - (ax + t * dx), py - (ay + t * dy));
}

}  // namespace

MapaGrafo::MapaGrafo(int x, int y, int w, int h) : Fl_Widget(x, y, w, h) {}

void MapaGrafo::setGrafo(const Grafo* grafo) {
    grafo_ = grafo;
    anchoCalculado_ = -1;  // fuerza recalcular la escala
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

    // Misma escala en ambos ejes para no deformar el mapa; se centra el sobrante.
    escala_ = std::min((w() - 2.0 * kMargen) / ancho, (h() - 2.0 * kMargen) / alto);
    desX_ = (w() - ancho * escala_) / 2;
    desY_ = (h() - alto * escala_) / 2;
}

double MapaGrafo::pantallaX(double x) const {
    return this->x() + panX_ + (desX_ + (x - minX_) * escala_) * zoom_;
}

// El eje y del CSV crece hacia arriba y el de la pantalla hacia abajo.
double MapaGrafo::pantallaY(double y) const {
    return this->y() + panY_ + (h() - desY_ - (y - minY_) * escala_) * zoom_;
}

void MapaGrafo::restablecerVista() {
    zoom_ = 1.0;
    panX_ = panY_ = 0.0;
    redraw();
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

void MapaGrafo::draw() {
    fl_push_clip(x(), y(), w(), h());
    fl_rectf(x(), y(), w(), h(), FL_WHITE);
    fl_rect(x(), y(), w(), h(), FL_DARK3);

    if (!grafo_) { fl_pop_clip(); return; }
    if (anchoCalculado_ != w() || altoCalculado_ != h()) calcularEscala();

    // 1. Red completa en gris claro; las aristas cerradas en rojo punteado.
    std::vector<int> abiertas, cerradas;
    for (int e = 0; e < grafo_->cantidadAristas(); ++e)
        (grafo_->aristas()[e].habilitada ? abiertas : cerradas).push_back(e);
    dibujarAristas(abiertas, fl_rgb_color(205, 205, 205), 1, FL_SOLID);

    // 2. Capas de resultados, de la menos a la más importante.
    dibujarAristas(mst_, fl_rgb_color(78, 154, 6), 3, FL_SOLID);
    dibujarAristas(puentes_, fl_rgb_color(117, 80, 123), 5, FL_SOLID);
    dibujarAristas(alternativa_, fl_rgb_color(245, 121, 0), 4, FL_DASH);
    dibujarAristas(ruta_, fl_rgb_color(32, 74, 135), 4, FL_SOLID);
    dibujarAristas(marcadas_, fl_rgb_color(239, 41, 41), 3, FL_SOLID);
    dibujarAristas(cerradas, fl_rgb_color(164, 0, 0), 3, FL_DOT);

    // 3. Vértices coloreados por tipo; crecen un poco al acercar (hasta el doble).
    int radio = static_cast<int>(std::min(2.0 * kRadioNodo, kRadioNodo * std::sqrt(zoom_)));
    for (const Vertice& v : grafo_->vertices()) {
        int px = static_cast<int>(pantallaX(v.x)), py = static_cast<int>(pantallaY(v.y));
        fl_color(colorTipo(v.tipo));
        fl_pie(px - radio, py - radio, 2 * radio, 2 * radio, 0, 360);
    }

    // Una X en el centro de cada arista cerrada o marcada: las aristas cortas quedan tapadas por los nodos.
    fl_color(fl_rgb_color(204, 0, 0));
    fl_line_style(FL_SOLID, 3);
    for (const std::vector<int>* lista : {&marcadas_, &cerradas}) {
        for (int e : *lista) {
            const Arista& a = grafo_->aristas()[e];
            int mx = static_cast<int>((pantallaX(grafo_->vertices()[a.u].x) + pantallaX(grafo_->vertices()[a.v].x)) / 2);
            int my = static_cast<int>((pantallaY(grafo_->vertices()[a.u].y) + pantallaY(grafo_->vertices()[a.v].y)) / 2);
            fl_line(mx - 5, my - 5, mx + 5, my + 5);
            fl_line(mx - 5, my + 5, mx + 5, my - 5);
        }
    }
    fl_line_style(0);

    // 4. Vértices destacados (críticos) con anillo y etiqueta.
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

    // 5. Origen (O) y destino (D).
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

    dibujarLeyenda();
    fl_pop_clip();
}

void MapaGrafo::dibujarLeyenda() {
    struct Item { const char* texto; Fl_Color color; bool linea; };
    const Item items[] = {
        {"edificio", colorTipo("edificio"), false},
        {"subestacion", colorTipo("subestacion"), false},
        {"pasarela", colorTipo("pasarela"), false},
        {"interseccion", colorTipo("interseccion"), false},
        {"ruta", fl_rgb_color(32, 74, 135), true},
        {"alternativa / antes", fl_rgb_color(245, 121, 0), true},
        {"MST", fl_rgb_color(78, 154, 6), true},
        {"puente", fl_rgb_color(117, 80, 123), true},
        {"cierre", fl_rgb_color(239, 41, 41), true},
    };
    const char* ayuda[] = {"Rueda: acercar / alejar", "Arrastrar: mover mapa", "Clic derecho: vista inicial"};  // alejar del todo = red completa
    int ancho = 160, alto = 12 * 15 + 14;
    int bx = x() + w() - ancho - 8, by = y() + 8;  // esquina superior derecha
    fl_color(fl_rgb_color(250, 250, 250));
    fl_rectf(bx, by, ancho, alto);
    fl_color(FL_DARK3);
    fl_rect(bx, by, ancho, alto);

    fl_font(FL_HELVETICA, 11);
    int fy = by + 12;
    for (const Item& it : items) {
        fl_color(it.color);
        if (it.linea) {
            fl_line_style(FL_SOLID, 3);
            fl_line(bx + 6, fy - 4, bx + 22, fy - 4);
            fl_line_style(0);
        } else {
            fl_pie(bx + 10, fy - 8, 8, 8, 0, 360);
        }
        fl_color(FL_BLACK);
        fl_draw(it.texto, bx + 28, fy);
        fy += 15;
    }
    fy += 6;
    fl_color(fl_rgb_color(80, 80, 80));
    for (const char* linea : ayuda) {
        fl_draw(linea, bx + 6, fy);
        fy += 15;
    }
}

int MapaGrafo::handle(int evento) {
    if (!grafo_) return Fl_Widget::handle(evento);

    switch (evento) {
    // Aceptar ENTER/MOVE hace que FLTK nos envíe la rueda del ratón.
    case FL_ENTER:
    case FL_MOVE:
    case FL_LEAVE:
        return 1;

    case FL_MOUSEWHEEL: {
        double factor = Fl::event_dy() < 0 ? 1.25 : 1.0 / 1.25;
        double nuevo = std::max(1.0, std::min(20.0, zoom_ * factor));
        // Mantener fijo el punto que está bajo el cursor. Se pide la posición real del
        // cursor porque en Windows FLTK no actualiza event_x() con la rueda.
        int gx, gy;
        Fl::get_mouse(gx, gy);
        double mx = gx - window()->x_root() - x(), my = gy - window()->y_root() - y();
        panX_ = mx - (mx - panX_) * nuevo / zoom_;
        panY_ = my - (my - panY_) * nuevo / zoom_;
        zoom_ = nuevo;
        if (zoom_ == 1.0) panX_ = panY_ = 0.0;  // al alejar del todo, volver a centrar
        redraw();
        return 1;
    }

    case FL_PUSH:
        if (Fl::event_button() == FL_RIGHT_MOUSE) {
            restablecerVista();
            return 1;
        }
        if (Fl::event_button() != FL_LEFT_MOUSE) return 1;
        clicX_ = Fl::event_x();
        clicY_ = Fl::event_y();
        panInicioX_ = panX_;
        panInicioY_ = panY_;
        arrastrando_ = false;
        return 1;

    case FL_DRAG:
        // Pocos píxeles de tolerancia para que un clic con temblor no se vuelva arrastre.
        if (std::abs(Fl::event_x() - clicX_) + std::abs(Fl::event_y() - clicY_) > 4) arrastrando_ = true;
        if (arrastrando_) {
            panX_ = panInicioX_ + (Fl::event_x() - clicX_);
            panY_ = panInicioY_ + (Fl::event_y() - clicY_);
            redraw();
        }
        return 1;

    case FL_RELEASE:
        if (Fl::event_button() != FL_LEFT_MOUSE || arrastrando_) return 1;
        // Fue un clic (sin arrastre): seleccionar según el modo.
        if (modo_ == Modo::Ruta) {
            int v = nodoCercano(clicX_, clicY_);
            if (v >= 0 && alClicNodo) alClicNodo(v);
        } else {
            int e = aristaCercana(clicX_, clicY_);
            if (e >= 0 && alClicArista) alClicArista(e);
        }
        return 1;
    }
    return Fl_Widget::handle(evento);
}

int MapaGrafo::nodoCercano(int px, int py) const {
    int mejor = -1;
    double mejorDist = kToleranciaNodo;
    for (int i = 0; i < grafo_->cantidadVertices(); ++i) {
        const Vertice& v = grafo_->vertices()[i];
        double d = std::hypot(px - pantallaX(v.x), py - pantallaY(v.y));
        if (d <= mejorDist) { mejorDist = d; mejor = i; }
    }
    return mejor;
}

int MapaGrafo::aristaCercana(int px, int py) const {
    int mejor = -1;
    double mejorDist = kToleranciaArista;
    for (int e = 0; e < grafo_->cantidadAristas(); ++e) {
        const Arista& a = grafo_->aristas()[e];
        const Vertice& u = grafo_->vertices()[a.u];
        const Vertice& v = grafo_->vertices()[a.v];
        double d = distanciaSegmento(px, py, pantallaX(u.x), pantallaY(u.y),
                                     pantallaX(v.x), pantallaY(v.y));
        if (d <= mejorDist) { mejorDist = d; mejor = e; }
    }
    return mejor;
}
