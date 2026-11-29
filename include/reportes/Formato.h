// Formato.h
// Funciones pequeñas para escribir vértices y aristas en los reportes,
// para que todos los textos los muestren de la misma forma.
#pragma once

#include <string>

#include "modelo/Grafo.h"

// "N001 (Nodo 1)"
inline std::string nombreVertice(const Grafo& grafo, int v) {
    const Vertice& vertice = grafo.vertices()[v];
    return vertice.id + " (" + vertice.nombre + ")";
}

// "N001 - N003" (o "N001-N003" si se pasa separador "-")
inline std::string nombreArista(const Grafo& grafo, int e, const std::string& separador = " - ") {
    const Arista& a = grafo.aristas()[e];
    return grafo.vertices()[a.u].id + separador + grafo.vertices()[a.v].id;
}
