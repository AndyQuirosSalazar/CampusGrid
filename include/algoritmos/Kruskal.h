// Kruskal.h
// Árbol de expansión mínima (MST) con el algoritmo de Kruskal.
#pragma once

#include <vector>

#include "modelo/Grafo.h"

// Tendido mínimo que mantiene conectado todo lo que ya estaba conectado.
// Si la red tiene varias componentes el resultado es un BOSQUE
// (un árbol por componente).
struct ResultadoMST {
    std::vector<int> aristas;   // aristas elegidas
    double costoTotal = 0.0;    // suma de los pesos de las aristas elegidas
    double costoRed = 0.0;      // suma de los pesos de todas las aristas abiertas
    int componentes = 0;        // cantidad de árboles del bosque (1 si la red es conexa)

    // Porcentaje que se ahorra frente a mantener la red completa.
    double ahorroPorcentual() const {
        return costoRed > 0 ? (1.0 - costoTotal / costoRed) * 100.0 : 0.0;
    }
};

class Kruskal {
public:
    // Calcula el MST con las aristas abiertas, tratando la red como no dirigida:
    //  1. ordena las aristas de menor a mayor peso;
    //  2. las recorre en ese orden y toma cada una que une dos grupos distintos
    //     (si une dos vértices del mismo grupo formaría un ciclo y se descarta).
    // Costo O(E log E). "criterio" indica si el peso es el tiempo o la distancia.
    static ResultadoMST calcular(const Grafo& grafo, Criterio criterio);
};
