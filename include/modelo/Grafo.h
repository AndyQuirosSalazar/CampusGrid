/**
 * @file Grafo.h
 * @brief Grafo valorado de la infraestructura del campus (lista de adyacencia).
 */
#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include "Arista.h"
#include "Vertice.h"

/**
 * @struct Adyacente
 * @brief Entrada de la lista de adyacencia de un vértice.
 *
 * Cada arista aparece en la lista de sus DOS extremos. Si la arista es de
 * una vía, la entrada en sentido contrario queda con permitido = false:
 * - el ruteo (Dijkstra, A*) solo usa entradas permitidas;
 * - conectividad, Tarjan y MST tratan la red como no dirigida y las usan todas.
 */
struct Adyacente {
    int vecino;      ///< Índice del vértice al otro lado.
    int arista;      ///< Índice de la arista en Grafo::aristas().
    bool permitido;  ///< false si la arista es de una vía y este es el sentido contrario.
};

/**
 * @class Grafo
 * @brief Guarda vértices, aristas y la lista de adyacencia.
 *
 * Los vértices y aristas se identifican por su índice en el vector
 * correspondiente; el id de texto del CSV se traduce con indiceDe().
 */
class Grafo {
public:
    /**
     * @brief Agrega un vértice.
     * @return Índice asignado, o -1 si ya existía un vértice con ese id.
     */
    int agregarVertice(const Vertice& vertice);

    /**
     * @brief Agrega una arista; sus campos u y v deben ser índices válidos.
     * @return Índice asignado, o -1 si algún extremo no existe.
     */
    int agregarArista(const Arista& arista);

    /// Índice del vértice con ese id, o -1 si no existe.
    int indiceDe(const std::string& id) const;

    /// Cierra (false) o reabre (true) una arista para simular cierres.
    /// El índice debe ser válido; fuera de rango no modifica el grafo.
    void setHabilitada(int indiceArista, bool habilitada);

    /// Reabre todas las aristas cerradas.
    void abrirTodas();

    const std::vector<Vertice>& vertices() const { return vertices_; }
    const std::vector<Arista>& aristas() const { return aristas_; }
    const std::vector<Adyacente>& adyacentes(int vertice) const { return adyacencia_[vertice]; }

    int cantidadVertices() const { return static_cast<int>(vertices_.size()); }
    int cantidadAristas() const { return static_cast<int>(aristas_.size()); }

private:
    std::vector<Vertice> vertices_;
    std::vector<Arista> aristas_;
    std::vector<std::vector<Adyacente>> adyacencia_;  ///< adyacencia_[i] = vecinos del vértice i.
    std::unordered_map<std::string, int> indicePorId_; ///< id del CSV -> índice.
};
