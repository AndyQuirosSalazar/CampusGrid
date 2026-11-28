/**
 * @file Kruskal.h
 * @brief Árbol de expansión mínima (MST) con el algoritmo de Kruskal.
 */
#pragma once

#include <vector>

#include "modelo/Grafo.h"

/**
 * @struct ResultadoMST
 * @brief Tendido mínimo que mantiene conectado todo lo que estaba conectado.
 *
 * Si la red tiene varias componentes, el resultado es un BOSQUE de
 * expansión mínima (un árbol por componente).
 */
struct ResultadoMST {
    std::vector<int> aristas;   ///< Índices de las aristas elegidas.
    double costoTotal = 0.0;    ///< Suma de pesos de las aristas elegidas.
    double costoRed = 0.0;      ///< Suma de pesos de todas las aristas habilitadas.
    int componentes = 0;        ///< Cantidad de árboles del bosque (1 si la red es conexa).

    /// Porcentaje que se ahorra frente a mantener la red completa.
    double ahorroPorcentual() const {
        return costoRed > 0 ? (1.0 - costoTotal / costoRed) * 100.0 : 0.0;
    }
};

/**
 * @class Kruskal
 * @brief Calcula el MST ordenando aristas por peso y usando Union-Find.
 */
class Kruskal {
public:
    /**
     * @brief Ejecuta Kruskal sobre las aristas habilitadas (red no dirigida).
     *
     * 1. Ordena las aristas de menor a mayor peso.
     * 2. Recorre en ese orden y toma cada arista que une dos conjuntos
     *    distintos (si estuvieran en el mismo, formaría un ciclo).
     * O(E log E).
     *
     * @param criterio Peso a minimizar: tiempo o distancia.
     */
    static ResultadoMST calcular(const Grafo& grafo, Criterio criterio);
};
