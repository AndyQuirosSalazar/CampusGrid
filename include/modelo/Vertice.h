/**
 * @file Vertice.h
 * @brief Un punto de la red de infraestructura del campus (una fila de vertices.csv).
 */
#pragma once

#include <string>

/**
 * @struct Vertice
 * @brief Nodo del grafo: edificio, intersección, subestación, etc.
 *
 * Las coordenadas (x, y) se usan para dibujar el grafo y para la
 * heurística euclidiana de A*.
 */
struct Vertice {
    std::string id;         ///< Identificador único (ej. "N001"); así lo referencian las aristas.
    std::string nombre;     ///< Nombre legible (ej. "Edificio A").
    double x = 0.0;         ///< Coordenada horizontal.
    double y = 0.0;         ///< Coordenada vertical.
    std::string tipo;       ///< Categoría: edificio, interseccion, subestacion, ...
    std::string prioridad;  ///< alta / media / baja.
};
