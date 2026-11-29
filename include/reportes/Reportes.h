// Reportes.h
// Reportes sobre la red completa: elementos críticos, conectividad y MST.
// (Los reportes de rutas y cierres están en ReportesRuta.h.)
#pragma once

#include <string>
#include <vector>

#include "algoritmos/Kruskal.h"
#include "modelo/Grafo.h"

// Un vértice con su grado, para el top-k de vértices críticos.
struct VerticeCritico {
    int vertice;          // índice del vértice
    int grado;            // cantidad de aristas abiertas que lo tocan
    bool esArticulacion;  // true si su falla desconecta la red (Tarjan)
};

// Un puente con el tamaño de las dos partes que separa, para el top-k de puentes.
struct PuenteCritico {
    int arista;     // índice de la arista puente
    int ladoMenor;  // vértices que quedan aislados del resto si se cierra
    int ladoMayor;  // vértices del otro lado
};

// Las funciones top* devuelven datos (la interfaz los usa para resaltar el mapa);
// las funciones texto* devuelven el reporte listo para mostrar.
class Reportes {
public:
    // Los k vértices con más conexiones.
    // En caso de empate van primero los que son punto de articulación, luego por id.
    static std::vector<VerticeCritico> topVertices(const Grafo& grafo, int k);

    // Los k puentes que dejan aislada la parte más grande de la red.
    // Cada puente se cierra en una copia del grafo y se miden las dos partes que
    // quedan; se ordena por la parte menor, porque esos son los vértices que pierden el acceso.
    static std::vector<PuenteCritico> topPuentes(const Grafo& grafo, int k);

    // Texto con el top-k de vértices y de puentes.
    static std::string textoCriticos(const Grafo& grafo, int k);

    // Texto con las componentes (por BFS y por DFS), los puentes y los puntos de articulación.
    static std::string textoConectividad(const Grafo& grafo);

    // Texto con el resumen del MST: costo, % de ahorro frente a la red completa y lista de aristas.
    static std::string textoMST(const Grafo& grafo, const ResultadoMST& mst, Criterio criterio);
};
