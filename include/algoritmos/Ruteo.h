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
 * @struct ResultadoCierre
 * @brief Comparacion entre la ruta antes y despues de uno o varios cierres.
 */
struct ResultadoCierre {
    ResultadoRuta rutaAntes;
    ResultadoRuta rutaDespues;
    std::vector<int> cerradas;
    std::vector<int> noCerrables;
    std::vector<int> invalidas;
    double deltaCosto = 0.0;
    double deltaLongitud = 0.0;
    double deltaTiempo = 0.0;

    /// true cuando ambas rutas existen y el desvio puede compararse.
    bool desvioCuantificado() const {
        return rutaAntes.encontrada && rutaDespues.encontrada;
    }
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

    static std::string textoAlternativa(const Grafo& grafo,
                                        const ResultadoAlternativa& rutas,
                                        Criterio criterio);

    /**
     * @brief Simula cerrar varias aristas y compara la ruta recalculada.
     *
     * Solo se cierran aristas validas con sePuedeCerrar=true. El grafo queda
     * con los cierres aplicados; abrirTodas() permite restaurarlo.
     */
    static ResultadoCierre simularCierres(Grafo& grafo, int origen, int destino,
                                          Criterio criterio,
                                          const std::vector<int>& aristas);

    static std::string textoCierre(const Grafo& grafo,
                                   const ResultadoCierre& cierre,
                                   Criterio criterio);
};
