/**
 * @file UnionFind.cpp
 * @brief Implementación de Union-Find con compresión de caminos y unión por rango.
 */
#include "algoritmos/UnionFind.h"

#include <utility>

UnionFind::UnionFind(int n) : padre_(n), rango_(n, 0) {
    for (int i = 0; i < n; ++i) padre_[i] = i;
}

int UnionFind::encontrar(int x) {
    // Compresión de caminos: cada nodo del recorrido queda apuntando directo a la raíz.
    if (padre_[x] != x) padre_[x] = encontrar(padre_[x]);
    return padre_[x];
}

bool UnionFind::unir(int a, int b) {
    int ra = encontrar(a);
    int rb = encontrar(b);
    if (ra == rb) return false;

    // Unión por rango: el árbol más bajo cuelga del más alto para no crecer en altura.
    if (rango_[ra] < rango_[rb]) std::swap(ra, rb);
    padre_[rb] = ra;
    if (rango_[ra] == rango_[rb]) ++rango_[ra];
    return true;
}
