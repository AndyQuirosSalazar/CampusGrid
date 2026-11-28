/**
 * @file Conectividad.h
 * @brief Componentes conexas (BFS/DFS) y elementos críticos (Tarjan).
 */
#pragma once

#include <vector>

#include "modelo/Grafo.h"

/**
 * @struct ResultadoTarjan
 * @brief Vulnerabilidades estructurales de la red.
 */
struct ResultadoTarjan {
    std::vector<int> puentes;         ///< Índices de aristas cuya falla desconecta la red.
    std::vector<int> articulaciones;  ///< Índices de vértices cuya falla desconecta la red.
};

/**
 * @class Conectividad
 * @brief Consultas de conectividad sobre el grafo.
 *
 * Todas tratan la red como NO dirigida (importa que el tramo exista, no el
 * sentido de circulación) e ignoran las aristas cerradas (habilitada = false),
 * así sirven también para analizar la red durante una simulación de cierres.
 */
class Conectividad {
public:
    /**
     * @brief Componentes conexas recorriendo en anchura (BFS, con cola).
     * @return Una lista de índices de vértices por componente. O(V + E).
     */
    static std::vector<std::vector<int>> componentesBFS(const Grafo& grafo);

    /**
     * @brief Componentes conexas recorriendo en profundidad (DFS, con pila).
     * @return Una lista de índices de vértices por componente. O(V + E).
     */
    static std::vector<std::vector<int>> componentesDFS(const Grafo& grafo);

    /// true si todos los vértices están en una sola componente (validación básica).
    static bool esConexo(const Grafo& grafo);

    /**
     * @brief Puentes y puntos de articulación con el algoritmo de Tarjan.
     *
     * Usa los tiempos de descubrimiento (disc) y el menor tiempo alcanzable
     * (low) de cada vértice en el árbol DFS:
     * - la arista (u, v) es puente si low[v] > disc[u];
     * - u es articulación si es raíz con 2+ hijos, o si no es raíz y
     *   tiene un hijo v con low[v] >= disc[u].
     * O(V + E).
     */
    static ResultadoTarjan tarjan(const Grafo& grafo);
};
