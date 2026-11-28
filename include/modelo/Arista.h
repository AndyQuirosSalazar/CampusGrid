/**
 * @file Arista.h
 * @brief Una conexión entre dos vértices (una fila de aristas.csv).
 */
#pragma once

/// Qué se minimiza en ruteo y MST: el enunciado pide rutas "por tiempo/distancia".
enum class Criterio { Tiempo, Distancia };

/**
 * @struct Arista
 * @brief Tramo de calle, pasarela, tubería o cable entre dos vértices.
 *
 * Los extremos se guardan como índices dentro del vector de vértices del
 * Grafo (no como el id de texto) para que los algoritmos accedan en O(1).
 */
struct Arista {
    int u = -1;               ///< Índice del vértice origen.
    int v = -1;               ///< Índice del vértice destino.
    double longitud = 0.0;    ///< Largo del tramo (columna length).
    double velocidad = 1.0;   ///< Límite de velocidad (columna speed_limit), siempre > 0.
    bool unaVia = false;      ///< true: solo se puede recorrer de u a v (columna oneway).
    bool sePuedeCerrar = false; ///< true: se permite cerrar por mantenimiento (columna can_close).
    bool habilitada = true;   ///< false mientras la arista está cerrada en una simulación.

    /// Peso recomendado por el enunciado: tiempo = longitud / velocidad.
    double tiempo() const { return longitud / velocidad; }

    /// Peso de la arista según el criterio elegido.
    double peso(Criterio criterio) const {
        return criterio == Criterio::Tiempo ? tiempo() : longitud;
    }
};
