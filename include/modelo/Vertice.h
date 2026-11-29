// Vertice.h
// Un punto de la red de infraestructura del campus (una fila de vertices.csv).
#pragma once

#include <string>

// Nodo del grafo: un edificio, una intersección, una subestación, etc.
// Las coordenadas (x, y) se usan para dibujar el mapa y para la heurística de A*.
struct Vertice {
    std::string id;         // identificador único (ej. "N001"); así lo nombran las aristas
    std::string nombre;     // nombre legible (ej. "Edificio A")
    double x = 0.0;         // coordenada horizontal
    double y = 0.0;         // coordenada vertical
    std::string tipo;       // edificio, interseccion, subestacion, pasarela...
    std::string prioridad;  // alta, media o baja
};
