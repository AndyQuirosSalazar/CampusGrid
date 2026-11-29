// Conectividad.cpp
// Implementación de BFS, DFS y Tarjan.
#include "algoritmos/Conectividad.h"

#include <algorithm>
#include <functional>
#include <queue>
#include <stack>

std::vector<std::vector<int>> Conectividad::componentesBFS(const Grafo& grafo) {
    int n = grafo.cantidadVertices();
    std::vector<bool> visitado(n, false);
    std::vector<std::vector<int>> componentes;

    for (int inicio = 0; inicio < n; ++inicio) {
        if (visitado[inicio]) continue;

        // Cada vértice todavía no visitado empieza una componente nueva.
        componentes.emplace_back();
        std::queue<int> cola;
        cola.push(inicio);
        visitado[inicio] = true;

        while (!cola.empty()) {
            int u = cola.front();
            cola.pop();
            componentes.back().push_back(u);

            for (const Adyacente& ady : grafo.adyacentes(u)) {
                if (!grafo.aristas()[ady.arista].habilitada || visitado[ady.vecino]) continue;
                visitado[ady.vecino] = true;
                cola.push(ady.vecino);
            }
        }
    }
    return componentes;
}

std::vector<std::vector<int>> Conectividad::componentesDFS(const Grafo& grafo) {
    int n = grafo.cantidadVertices();
    std::vector<bool> visitado(n, false);
    std::vector<std::vector<int>> componentes;

    for (int inicio = 0; inicio < n; ++inicio) {
        if (visitado[inicio]) continue;

        componentes.emplace_back();
        // Pila explícita en lugar de recursión: así un grafo grande no desborda la pila del programa.
        std::stack<int> pila;
        pila.push(inicio);

        while (!pila.empty()) {
            int u = pila.top();
            pila.pop();
            if (visitado[u]) continue;  // un vértice puede entrar varias veces a la pila
            visitado[u] = true;
            componentes.back().push_back(u);

            for (const Adyacente& ady : grafo.adyacentes(u)) {
                if (grafo.aristas()[ady.arista].habilitada && !visitado[ady.vecino])
                    pila.push(ady.vecino);
            }
        }
    }
    return componentes;
}

bool Conectividad::esConexo(const Grafo& grafo) {
    return componentesBFS(grafo).size() <= 1;
}

ResultadoTarjan Conectividad::tarjan(const Grafo& grafo) {
    int n = grafo.cantidadVertices();
    std::vector<int> disc(n, -1);  // -1 = todavía no descubierto
    std::vector<int> low(n, 0);
    std::vector<bool> esArticulacion(n, false);
    ResultadoTarjan resultado;
    int reloj = 0;

    // DFS recursivo: la profundidad máxima es la cantidad de vértices, suficiente
    // para redes de cientos o miles de nodos como las del proyecto.
    std::function<void(int, int)> dfs = [&](int u, int aristaPadre) {
        disc[u] = low[u] = reloj++;
        int hijos = 0;

        for (const Adyacente& ady : grafo.adyacentes(u)) {
            // Se salta la arista por la que se llegó comparando su índice (no el vértice
            // padre): así dos aristas paralelas entre u y v no se confunden.
            if (ady.arista == aristaPadre || !grafo.aristas()[ady.arista].habilitada) continue;
            int v = ady.vecino;

            if (disc[v] == -1) {
                ++hijos;
                dfs(v, ady.arista);
                low[u] = std::min(low[u], low[v]);

                if (low[v] > disc[u]) resultado.puentes.push_back(ady.arista);
                if (aristaPadre != -1 && low[v] >= disc[u]) esArticulacion[u] = true;
            } else {
                // Arista de retroceso: v es un antecesor que ya estaba descubierto.
                low[u] = std::min(low[u], disc[v]);
            }
        }
        // La raíz solo es articulación si el DFS tuvo que salir de ella 2 o más veces.
        if (aristaPadre == -1 && hijos >= 2) esArticulacion[u] = true;
    };

    for (int u = 0; u < n; ++u)
        if (disc[u] == -1) dfs(u, -1);

    for (int u = 0; u < n; ++u)
        if (esArticulacion[u]) resultado.articulaciones.push_back(u);
    std::sort(resultado.puentes.begin(), resultado.puentes.end());
    return resultado;
}
