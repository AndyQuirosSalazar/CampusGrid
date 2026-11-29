// MapaGrafoEventos.cpp
// Eventos del ratón sobre el mapa: zoom con la rueda, arrastre para moverlo,
// clic derecho para volver a la vista inicial y clic izquierdo para seleccionar.
#include <algorithm>
#include <cmath>
#include <cstdlib>

#include <FL/Fl.H>
#include <FL/Fl_Window.H>

#include "gui/MapaGrafo.h"

namespace {

const int kToleranciaNodo = 12;   // distancia máxima (px) para aceptar un clic sobre un vértice
const int kToleranciaArista = 6;  // distancia máxima (px) para aceptar un clic sobre una arista
const double kPasoZoom = 1.25;    // cuánto acerca o aleja cada movimiento de la rueda
const double kZoomMaximo = 20.0;

// Distancia de un punto (px, py) al segmento que va de (ax, ay) a (bx, by).
double distanciaSegmento(double px, double py, double ax, double ay, double bx, double by) {
    double dx = bx - ax, dy = by - ay;
    double largo2 = dx * dx + dy * dy;
    // t = posición sobre el segmento del punto más cercano (0 = en a, 1 = en b).
    double t = largo2 > 0 ? ((px - ax) * dx + (py - ay) * dy) / largo2 : 0;
    t = std::max(0.0, std::min(1.0, t));
    return std::hypot(px - (ax + t * dx), py - (ay + t * dy));
}

}  // namespace

int MapaGrafo::handle(int evento) {
    if (!grafo_) return Fl_Widget::handle(evento);

    switch (evento) {
    // Aceptar estos eventos hace que FLTK le mande al mapa los de la rueda.
    case FL_ENTER:
    case FL_MOVE:
    case FL_LEAVE:
        return 1;

    case FL_MOUSEWHEEL: {
        double factor = Fl::event_dy() < 0 ? kPasoZoom : 1.0 / kPasoZoom;
        double nuevo = std::max(1.0, std::min(kZoomMaximo, zoom_ * factor));
        // Se pide la posición real del cursor porque en Windows FLTK no actualiza
        // event_x() con la rueda.
        int gx, gy;
        Fl::get_mouse(gx, gy);
        double mx = gx - window()->x_root() - x(), my = gy - window()->y_root() - y();
        // Se ajusta el desplazamiento para que el punto bajo el cursor no se mueva.
        panX_ = mx - (mx - panX_) * nuevo / zoom_;
        panY_ = my - (my - panY_) * nuevo / zoom_;
        zoom_ = nuevo;
        if (zoom_ == 1.0) panX_ = panY_ = 0.0;  // al alejar del todo se vuelve a centrar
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
        // Unos píxeles de tolerancia para que un clic con un pequeño temblor no se vuelva arrastre.
        if (std::abs(Fl::event_x() - clicX_) + std::abs(Fl::event_y() - clicY_) > 4) arrastrando_ = true;
        if (arrastrando_) {
            panX_ = panInicioX_ + (Fl::event_x() - clicX_);
            panY_ = panInicioY_ + (Fl::event_y() - clicY_);
            redraw();
        }
        return 1;

    case FL_RELEASE:
        // Si hubo arrastre no se selecciona nada.
        if (Fl::event_button() != FL_LEFT_MOUSE || arrastrando_) return 1;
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
    double mejorDistancia = kToleranciaNodo;
    for (int i = 0; i < grafo_->cantidadVertices(); ++i) {
        const Vertice& v = grafo_->vertices()[i];
        double d = std::hypot(px - pantallaX(v.x), py - pantallaY(v.y));
        if (d <= mejorDistancia) { mejorDistancia = d; mejor = i; }
    }
    return mejor;
}

int MapaGrafo::aristaCercana(int px, int py) const {
    int mejor = -1;
    double mejorDistancia = kToleranciaArista;
    for (int e = 0; e < grafo_->cantidadAristas(); ++e) {
        const Arista& a = grafo_->aristas()[e];
        const Vertice& u = grafo_->vertices()[a.u];
        const Vertice& v = grafo_->vertices()[a.v];
        double d = distanciaSegmento(px, py, pantallaX(u.x), pantallaY(u.y),
                                     pantallaX(v.x), pantallaY(v.y));
        if (d <= mejorDistancia) { mejorDistancia = d; mejor = e; }
    }
    return mejor;
}
