// Conectividad.h
// Componentes conexas (BFS y DFS) y elementos críticos de la red (Tarjan).
#pragma once

#include <vector>

#include "modelo/Grafo.h"

// Vulnerabilidades estructurales de la red.
struct ResultadoTarjan {
    std::vector<int> puentes;         // aristas cuya falla desconecta la red (ordenadas)
    std::vector<int> articulaciones;  // vértices cuya falla desconecta la red (ordenados)
};

// Consultas de conectividad sobre el grafo.
// Todas tratan la red como NO dirigida (importa que el tramo exista, no hacia
// dónde se circula) e ignoran las aristas cerradas. Así sirven también para
// analizar la red durante una simulación de cierres.
class Conectividad {
public:
    // Componentes conexas recorriendo en anchura (BFS, con una cola).
    // Devuelve la lista de vértices de cada componente. Costo O(V + E).
    static std::vector<std::vector<int>> componentesBFS(const Grafo& grafo);

    // Componentes conexas recorriendo en profundidad (DFS, con una pila).
    // Devuelve la lista de vértices de cada componente. Costo O(V + E).
    static std::vector<std::vector<int>> componentesDFS(const Grafo& grafo);

    // true si todos los vértices quedan en una sola componente.
    static bool esConexo(const Grafo& grafo);

    // Puentes y puntos de articulación con el algoritmo de Tarjan. Costo O(V + E).
    // Durante un DFS se guarda para cada vértice:
    //   disc = en qué momento se descubrió;
    //   low  = el descubrimiento más antiguo al que puede volver por una arista de retroceso.
    // Con eso:
    //   - la arista (u, v) es puente si low[v] > disc[u] (v no puede volver por otro lado);
    //   - u es articulación si es la raíz con 2 o más hijos, o si no es raíz y
    //     tiene un hijo v con low[v] >= disc[u].
    static ResultadoTarjan tarjan(const Grafo& grafo);
};
