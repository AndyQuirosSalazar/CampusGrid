// UnionFind.h
// Conjuntos disjuntos (Union-Find). Kruskal lo usa para saber si una arista formaría un ciclo.
#pragma once

#include <vector>

// Mantiene los elementos 0..n-1 repartidos en grupos que no se tocan.
// Al principio cada elemento es su propio grupo; unir() junta dos grupos.
// Con compresión de caminos y unión por rango cada operación es casi O(1).
class UnionFind {
public:
    // Crea n grupos, uno por elemento.
    explicit UnionFind(int n);

    // Devuelve el representante del grupo donde está x.
    int encontrar(int x);

    // Junta los grupos de a y b.
    // Devuelve false si ya estaban en el mismo grupo (en Kruskal: la arista formaría un ciclo).
    bool unir(int a, int b);

private:
    std::vector<int> padre_;  // padre_[x] == x cuando x es el representante de su grupo
    std::vector<int> rango_;  // cota de la altura del árbol de cada representante
};
