/**
 * @file Ruteo.h
 * @brief Rutas optimas y alternativas sobre el grafo campus.
 */
#pragma once

#include <string>
#include <vector>

#include "modelo/Grafo.h"

/**
 * @struct ResultadoRuta
 * @brief Resultado detallado de una consulta de ruteo.
 */
struct ResultadoRuta {
    bool encontrada = false;
    std::vector<int> nodos;
    std::vector<int> aristas;
    double costo = 0.0;
    double longitud = 0.0;
    double tiempo = 0.0;
};

/**
 * @struct ResultadoAlternativa
 * @brief Ruta principal y desvio calculado evitando una arista critica.
 */
struct ResultadoAlternativa {
    ResultadoRuta principal;
    ResultadoRuta alternativa;
    int aristaEvitada = -1;
};

/**
 * @class Ruteo
 * @brief Dijkstra, A* y ruta alternativa simple.
 */
class Ruteo {
public:
    static ResultadoRuta dijkstra(const Grafo& grafo, int origen, int destino,
                                  Criterio criterio);

    static ResultadoRuta aEstrella(const Grafo& grafo, int origen, int destino,
                                   Criterio criterio);

    static ResultadoAlternativa rutaAlternativa(const Grafo& grafo, int origen,
                                                int destino, Criterio criterio);

    static std::string textoRuta(const Grafo& grafo, const ResultadoRuta& ruta,
                                 Criterio criterio);
};
