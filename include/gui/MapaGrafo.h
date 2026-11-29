/**
 * @file MapaGrafo.h
 * @brief Widget FLTK que dibuja el grafo del campus y responde a clics.
 */
#pragma once

#include <functional>
#include <vector>

#include <FL/Fl_Widget.H>

#include "modelo/Grafo.h"

/**
 * @class MapaGrafo
 * @brief Dibuja vértices y aristas usando sus coordenadas (x, y) y
 *        superpone capas de resultados (ruta, alternativa, MST, cierres...).
 *
 * El mapa no ejecuta algoritmos: la ventana le pasa índices de aristas y
 * vértices a resaltar. Los clics se reportan con los callbacks alClicNodo
 * y alClicArista según el modo activo.
 *
 * Navegación: rueda del ratón = acercar/alejar (centrado en el cursor),
 * arrastrar con clic izquierdo = mover el mapa, clic derecho = vista inicial.
 */
class MapaGrafo : public Fl_Widget {
public:
    /// Qué se selecciona con un clic.
    enum class Modo { Ruta, Cierre };

    MapaGrafo(int x, int y, int w, int h);

    /// Grafo a dibujar (no se copia; debe vivir mientras exista el mapa).
    void setGrafo(const Grafo* grafo);
    void setModo(Modo modo) { modo_ = modo; }

    // --- Capas de resaltado (índices de aristas o vértices) ---
    void setRuta(const std::vector<int>& aristas) { ruta_ = aristas; redraw(); }
    void setAlternativa(const std::vector<int>& aristas) { alternativa_ = aristas; redraw(); }
    void setMST(const std::vector<int>& aristas) { mst_ = aristas; redraw(); }
    void setPuentes(const std::vector<int>& aristas) { puentes_ = aristas; redraw(); }
    void setMarcadas(const std::vector<int>& aristas) { marcadas_ = aristas; redraw(); }
    void setDestacados(const std::vector<int>& vertices) { destacados_ = vertices; redraw(); }
    void setOrigenDestino(int origen, int destino);

    /// Quita ruta, alternativa, MST, puentes y destacados (no los cierres).
    void limpiarCapas();

    /// Vuelve a mostrar la red completa (zoom 1, sin desplazamiento).
    void restablecerVista();

    /// Se llama con el índice del vértice clicado (modo Ruta).
    std::function<void(int)> alClicNodo;
    /// Se llama con el índice de la arista clicada (modo Cierre).
    std::function<void(int)> alClicArista;

protected:
    void draw() override;
    int handle(int evento) override;

private:
    // Conversión de coordenadas del CSV a píxeles del widget.
    double pantallaX(double x) const;
    double pantallaY(double y) const;
    void calcularEscala();

    int nodoCercano(int px, int py) const;
    int aristaCercana(int px, int py) const;

    void dibujarAristas(const std::vector<int>& aristas, Fl_Color color, int grosor, int estilo);
    void dibujarLeyenda();

    const Grafo* grafo_ = nullptr;
    Modo modo_ = Modo::Ruta;

    double minX_ = 0, minY_ = 0, escala_ = 1, desX_ = 0, desY_ = 0;
    int anchoCalculado_ = -1, altoCalculado_ = -1;  ///< Tamaño para el que vale la escala.

    // Vista: pantalla = posición base * zoom_ + desplazamiento (pan).
    double zoom_ = 1.0, panX_ = 0.0, panY_ = 0.0;
    int clicX_ = 0, clicY_ = 0;            ///< Dónde se presionó el botón.
    double panInicioX_ = 0, panInicioY_ = 0;
    bool arrastrando_ = false;              ///< true si el clic se convirtió en arrastre.

    std::vector<int> ruta_, alternativa_, mst_, puentes_, marcadas_, destacados_;
    int origen_ = -1, destino_ = -1;
};
