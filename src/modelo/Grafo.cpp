/**
 * @file Grafo.cpp
 * @brief Implementación del grafo de infraestructura.
 */
#include "modelo/Grafo.h"

int Grafo::agregarVertice(const Vertice& vertice) {
    // Ids repetidos romperían la traducción id -> índice que usan las aristas.
    if (indicePorId_.count(vertice.id)) return -1;

    int indice = cantidadVertices();
    vertices_.push_back(vertice);
    adyacencia_.emplace_back();
    indicePorId_[vertice.id] = indice;
    return indice;
}

int Grafo::agregarArista(const Arista& arista) {
    if (arista.u < 0 || arista.u >= cantidadVertices() ||
        arista.v < 0 || arista.v >= cantidadVertices()) {
        return -1;
    }

    int indice = cantidadAristas();
    aristas_.push_back(arista);

    // u -> v siempre se puede recorrer; v -> u solo si no es de una vía.
    adyacencia_[arista.u].push_back({arista.v, indice, true});
    adyacencia_[arista.v].push_back({arista.u, indice, !arista.unaVia});
    return indice;
}

int Grafo::indiceDe(const std::string& id) const {
    auto it = indicePorId_.find(id);
    return it == indicePorId_.end() ? -1 : it->second;
}

void Grafo::setHabilitada(int indiceArista, bool habilitada) {
    if (indiceArista < 0 || indiceArista >= cantidadAristas()) return;
    aristas_[indiceArista].habilitada = habilitada;
}

void Grafo::abrirTodas() {
    for (Arista& a : aristas_) a.habilitada = true;
}
