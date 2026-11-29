// UnionFind.cpp
// Union-Find con compresión de caminos y unión por rango.
#include "algoritmos/UnionFind.h"

#include <utility>

UnionFind::UnionFind(int n) : padre_(n), rango_(n, 0) {
    for (int i = 0; i < n; ++i) padre_[i] = i;
}

int UnionFind::encontrar(int x) {
    // Compresión de caminos: todos los nodos del recorrido quedan apuntando directo a la raíz,
    // así la próxima búsqueda es inmediata.
    if (padre_[x] != x) padre_[x] = encontrar(padre_[x]);
    return padre_[x];
}

bool UnionFind::unir(int a, int b) {
    int raizA = encontrar(a);
    int raizB = encontrar(b);
    if (raizA == raizB) return false;

    // Unión por rango: el árbol más bajo se cuelga del más alto para no crecer en altura.
    if (rango_[raizA] < rango_[raizB]) std::swap(raizA, raizB);
    padre_[raizB] = raizA;
    if (rango_[raizA] == rango_[raizB]) ++rango_[raizA];
    return true;
}
