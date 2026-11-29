// Ruteo.h
// Rutas óptimas (Dijkstra y A*), ruta alternativa y simulación de cierres.
// Los textos de estos resultados están en reportes/ReportesRuta.
#pragma once

#include <vector>

#include "modelo/Grafo.h"

// Resultado de buscar una ruta entre dos vértices.
struct ResultadoRuta {
    bool encontrada = false;   // false si no existe camino entre origen y destino
    std::vector<int> nodos;    // vértices en orden, de origen a destino
    std::vector<int> aristas;  // aristas recorridas (una menos que los nodos)
    double costo = 0.0;        // suma de pesos según el criterio usado (tiempo o distancia)
    double longitud = 0.0;     // suma de las longitudes
    double tiempo = 0.0;       // suma de los tiempos (longitud / velocidad)
};

// Ruta óptima y una alternativa que evita su arista más crítica.
struct ResultadoAlternativa {
    ResultadoRuta principal;    // ruta óptima sin restricciones
    ResultadoRuta alternativa;  // mejor ruta que no pasa por aristaEvitada
    int aristaEvitada = -1;     // arista más crítica de la principal (-1 si no hubo ruta)
};

// Comparación de la ruta antes y después de cerrar una o varias aristas.
struct ResultadoCierre {
    ResultadoRuta rutaAntes;       // ruta óptima con la red como estaba
    ResultadoRuta rutaDespues;     // ruta óptima recalculada con los cierres aplicados
    std::vector<int> cerradas;     // aristas que sí se cerraron
    std::vector<int> noCerrables;  // aristas pedidas con can_close = false (no se cierran)
    std::vector<int> invalidas;    // índices pedidos que no existen en el grafo
    double deltaCosto = 0.0;       // costo después - costo antes
    double deltaLongitud = 0.0;    // longitud después - longitud antes
    double deltaTiempo = 0.0;      // tiempo después - tiempo antes

    // true cuando existen las dos rutas y por lo tanto el desvío se puede medir.
    bool desvioCuantificado() const {
        return rutaAntes.encontrada && rutaDespues.encontrada;
    }
};

// Búsqueda de rutas. Todas respetan el sentido de las vías de una dirección
// e ignoran las aristas cerradas.
class Ruteo {
public:
    // Ruta de menor costo con Dijkstra. Usa una cola de prioridad: siempre
    // continúa desde el vértice pendiente con menor costo acumulado.
    // Costo O((V + E) log V).
    static ResultadoRuta dijkstra(const Grafo& grafo, int origen, int destino,
                                  Criterio criterio);

    // Ruta de menor costo con A*. Igual que Dijkstra, pero ordena la cola por
    // costo acumulado + h(v), donde h(v) es la distancia en línea recta de v al
    // destino convertida a unidades de costo. h nunca sobreestima el costo real,
    // así que A* encuentra el mismo costo óptimo revisando menos vértices.
    static ResultadoRuta aEstrella(const Grafo& grafo, int origen, int destino,
                                   Criterio criterio);

    // Ruta óptima y una alternativa que no usa la arista más crítica de la óptima.
    // La arista más crítica es el puente (Tarjan) más pesado de la ruta; si la
    // ruta no pasa por ningún puente, es simplemente su arista más pesada.
    static ResultadoAlternativa rutaAlternativa(const Grafo& grafo, int origen,
                                                int destino, Criterio criterio);

    // Cierra las aristas indicadas (solo las válidas con can_close = true),
    // recalcula la ruta y mide el desvío. El grafo queda con los cierres
    // aplicados; grafo.abrirTodas() lo restaura.
    static ResultadoCierre simularCierres(Grafo& grafo, int origen, int destino,
                                          Criterio criterio,
                                          const std::vector<int>& aristas);
};
