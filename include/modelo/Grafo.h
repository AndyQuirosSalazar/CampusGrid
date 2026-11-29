// Grafo.h
// Grafo valorado de la infraestructura del campus, guardado como lista de adyacencia.
#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include "Arista.h"
#include "Vertice.h"

// Una entrada de la lista de adyacencia de un vértice.
// Cada arista aparece en la lista de sus DOS extremos. Si la arista es de una vía,
// la entrada en sentido contrario queda con permitido = false:
//  - el ruteo (Dijkstra, A*) solo usa las entradas permitidas;
//  - conectividad, Tarjan y Kruskal tratan la red como no dirigida y usan todas.
struct Adyacente {
    int vecino;      // índice del vértice al otro lado de la arista
    int arista;      // índice de la arista en Grafo::aristas()
    bool permitido;  // false si la arista es de una vía y este es el sentido contrario
};

// Guarda los vértices, las aristas y la lista de adyacencia.
// Vértices y aristas se identifican por su posición en el vector; el id de texto
// del CSV (ej. "N001") se traduce a esa posición con indiceDe().
class Grafo {
public:
    // Agrega un vértice. Devuelve su índice, o -1 si ya existía uno con el mismo id.
    int agregarVertice(const Vertice& vertice);

    // Agrega una arista (sus campos u y v deben ser índices de vértices existentes).
    // Devuelve su índice, o -1 si algún extremo no existe.
    int agregarArista(const Arista& arista);

    // Índice del vértice con ese id, o -1 si no existe.
    int indiceDe(const std::string& id) const;

    // Cierra (false) o reabre (true) una arista para simular cierres.
    // Un índice fuera de rango no modifica nada.
    void setHabilitada(int indiceArista, bool habilitada);

    // Reabre todas las aristas cerradas.
    void abrirTodas();

    const std::vector<Vertice>& vertices() const { return vertices_; }
    const std::vector<Arista>& aristas() const { return aristas_; }
    const std::vector<Adyacente>& adyacentes(int vertice) const { return adyacencia_[vertice]; }

    int cantidadVertices() const { return static_cast<int>(vertices_.size()); }
    int cantidadAristas() const { return static_cast<int>(aristas_.size()); }

private:
    std::vector<Vertice> vertices_;
    std::vector<Arista> aristas_;
    std::vector<std::vector<Adyacente>> adyacencia_;   // adyacencia_[i] = vecinos del vértice i
    std::unordered_map<std::string, int> indicePorId_;  // id del CSV -> índice en vertices_
};
