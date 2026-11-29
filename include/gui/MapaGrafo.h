// MapaGrafo.h
// Widget de FLTK que dibuja el grafo del campus y responde a los clics del ratón.
#pragma once

#include <functional>
#include <vector>

#include <FL/Fl_Widget.H>

#include "modelo/Grafo.h"

// Dibuja vértices y aristas en sus coordenadas (x, y) reales, con la misma escala
// en ambos ejes, y encima superpone "capas" con resultados: ruta, alternativa,
// MST, puentes, aristas cerradas, vértices destacados, origen y destino.
//
// El mapa no ejecuta algoritmos: la ventana le pasa qué aristas y vértices
// resaltar. Cuando el usuario hace clic, avisa con alClicNodo o alClicArista
// según el modo activo.
//
// Navegación: rueda = acercar/alejar (centrado en el cursor), arrastrar con
// clic izquierdo = mover el mapa, clic derecho = volver a ver la red completa.
//
// El código está repartido en dos archivos:
//   MapaGrafo.cpp        -> escala y dibujo
//   MapaGrafoEventos.cpp -> clics, zoom, arrastre y búsqueda del elemento clicado
class MapaGrafo : public Fl_Widget {
public:
    // Qué se selecciona al hacer clic.
    enum class Modo { Ruta, Cierre };

    MapaGrafo(int x, int y, int w, int h);

    // Grafo a dibujar. No se copia, así que debe existir mientras exista el mapa.
    void setGrafo(const Grafo* grafo);
    void setModo(Modo modo) { modo_ = modo; }

    // Capas de resultados (índices de aristas o de vértices).
    void setRuta(const std::vector<int>& aristas) { ruta_ = aristas; redraw(); }
    void setAlternativa(const std::vector<int>& aristas) { alternativa_ = aristas; redraw(); }
    void setMST(const std::vector<int>& aristas) { mst_ = aristas; redraw(); }
    void setPuentes(const std::vector<int>& aristas) { puentes_ = aristas; redraw(); }
    void setMarcadas(const std::vector<int>& aristas) { marcadas_ = aristas; redraw(); }
    void setDestacados(const std::vector<int>& vertices) { destacados_ = vertices; redraw(); }
    void setOrigenDestino(int origen, int destino);

    // Quita ruta, alternativa, MST, puentes y destacados (no las aristas marcadas para cierre).
    void limpiarCapas();

    // Vuelve a mostrar la red completa (sin zoom ni desplazamiento).
    void restablecerVista();

    // Se llama con el índice del vértice clicado (modo Ruta).
    std::function<void(int)> alClicNodo;
    // Se llama con el índice de la arista clicada (modo Cierre).
    std::function<void(int)> alClicArista;

protected:
    void draw() override;
    int handle(int evento) override;

private:
    // Conversión de coordenadas del CSV a píxeles de la pantalla.
    double pantallaX(double x) const;
    double pantallaY(double y) const;
    void calcularEscala();

    // Elemento más cercano a un punto de la pantalla, o -1 si no hay ninguno cerca.
    int nodoCercano(int px, int py) const;
    int aristaCercana(int px, int py) const;

    // Partes del dibujo.
    void dibujarAristas(const std::vector<int>& aristas, Fl_Color color, int grosor, int estilo);
    void dibujarMarcasDeCierre(const std::vector<int>& cerradas);
    void dibujarDestacados();
    void dibujarOrigenDestino();
    void dibujarLeyenda();

    const Grafo* grafo_ = nullptr;
    Modo modo_ = Modo::Ruta;

    // Escala base: con zoom 1 el grafo completo cabe centrado en el widget.
    double minX_ = 0, minY_ = 0, escala_ = 1, desX_ = 0, desY_ = 0;
    int anchoCalculado_ = -1, altoCalculado_ = -1;  // tamaño del widget para el que vale la escala

    // Vista: pantalla = posición base * zoom_ + desplazamiento (pan).
    double zoom_ = 1.0, panX_ = 0.0, panY_ = 0.0;
    int clicX_ = 0, clicY_ = 0;               // dónde se presionó el botón izquierdo
    double panInicioX_ = 0, panInicioY_ = 0;  // desplazamiento al empezar a arrastrar
    bool arrastrando_ = false;                // true si el clic se convirtió en arrastre

    std::vector<int> ruta_, alternativa_, mst_, puentes_, marcadas_, destacados_;
    int origen_ = -1, destino_ = -1;
};
