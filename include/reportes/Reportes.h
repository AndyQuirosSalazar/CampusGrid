/**
 * @file Reportes.h
 * @brief Reportes de elementos críticos y del MST.
 */
#pragma once

#include <string>
#include <vector>

#include "algoritmos/Kruskal.h"
#include "modelo/Grafo.h"

/// Vértice ordenado por su importancia en la red.
struct VerticeCritico {
    int vertice;          ///< Índice del vértice.
    int grado;            ///< Aristas habilitadas que lo tocan.
    bool esArticulacion;  ///< true si su falla desconecta la red (Tarjan).
};

/// Puente ordenado por cuánto desconecta.
struct PuenteCritico {
    int arista;       ///< Índice de la arista puente.
    int ladoMenor;    ///< Vértices que quedan aislados del resto al cerrarlo.
    int ladoMayor;    ///< Vértices del otro lado.
};

/**
 * @class Reportes
 * @brief Calcula y da formato de texto a los reportes que pide el enunciado.
 *
 * Las funciones top* devuelven datos (para dibujarlos en la interfaz);
 * las funciones texto* devuelven el reporte listo para mostrar.
 */
class Reportes {
public:
    /**
     * @brief Los k vértices de mayor grado.
     * Empates: primero los que son articulación, luego por id.
     */
    static std::vector<VerticeCritico> topVertices(const Grafo& grafo, int k);

    /**
     * @brief Los k puentes que dejan aislada la parte más grande de la red.
     *
     * Para cada puente (Tarjan) se cierra temporalmente y se miden las dos
     * componentes que genera; se ordena por el lado menor, porque esos son
     * los vértices que pierden el acceso.
     */
    static std::vector<PuenteCritico> topPuentes(const Grafo& grafo, int k);

    /// Reporte de texto con el top-k de vértices y de puentes.
    static std::string textoCriticos(const Grafo& grafo, int k);

    /// Resumen del MST: costo, % de ahorro frente a la red completa y lista de aristas.
    static std::string textoMST(const Grafo& grafo, const ResultadoMST& mst, Criterio criterio);
};
