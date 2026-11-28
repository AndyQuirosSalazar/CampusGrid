/**
 * @file Kruskal.cpp
 * @brief Implementación del algoritmo de Kruskal.
 */
#include "algoritmos/Kruskal.h"

#include <algorithm>

#include "algoritmos/UnionFind.h"

ResultadoMST Kruskal::calcular(const Grafo& grafo, Criterio criterio) {
    const std::vector<Arista>& aristas = grafo.aristas();
    ResultadoMST resultado;

    // Solo participan las aristas abiertas.
    std::vector<int> orden;
    for (int i = 0; i < grafo.cantidadAristas(); ++i) {
        if (!aristas[i].habilitada) continue;
        orden.push_back(i);
        resultado.costoRed += aristas[i].peso(criterio);
    }

    // stable_sort: con pesos iguales se respeta el orden del archivo, así el resultado es reproducible.
    std::stable_sort(orden.begin(), orden.end(), [&](int a, int b) {
        return aristas[a].peso(criterio) < aristas[b].peso(criterio);
    });

    UnionFind conjuntos(grafo.cantidadVertices());
    for (int i : orden) {
        if (conjuntos.unir(aristas[i].u, aristas[i].v)) {
            resultado.aristas.push_back(i);
            resultado.costoTotal += aristas[i].peso(criterio);
        }
    }

    // Un bosque con V vértices y k aristas tiene V - k árboles.
    resultado.componentes = grafo.cantidadVertices() - static_cast<int>(resultado.aristas.size());
    return resultado;
}
