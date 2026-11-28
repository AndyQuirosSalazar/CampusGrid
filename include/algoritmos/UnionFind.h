/**
 * @file UnionFind.h
 * @brief Conjuntos disjuntos (Union-Find) para detectar ciclos en Kruskal.
 */
#pragma once

#include <vector>

/**
 * @class UnionFind
 * @brief Mantiene una partición de {0..n-1} en conjuntos disjuntos.
 *
 * Con compresión de caminos y unión por rango, cada operación cuesta
 * prácticamente O(1) amortizado.
 */
class UnionFind {
public:
    /// Crea n conjuntos, uno por elemento.
    explicit UnionFind(int n);

    /// Representante del conjunto que contiene a x.
    int encontrar(int x);

    /**
     * @brief Une los conjuntos de a y b.
     * @return false si ya estaban en el mismo conjunto (la arista formaría un ciclo).
     */
    bool unir(int a, int b);

private:
    std::vector<int> padre_;  ///< padre_[x] == x si x es representante.
    std::vector<int> rango_;  ///< Cota de la altura del árbol de cada representante.
};
