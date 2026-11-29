// ReportesRuta.h
// Textos de los resultados de ruteo: ruta óptima, ruta alternativa y simulación de cierres.
#pragma once

#include <string>

#include "algoritmos/Ruteo.h"

class ReportesRuta {
public:
    // Secuencia de nodos, cada arista recorrida con su longitud, tiempo y costo,
    // y los totales. Si la ruta no existe, lo indica.
    static std::string textoRuta(const Grafo& grafo, const ResultadoRuta& ruta, Criterio criterio);

    // Ruta óptima, arista crítica evitada, ruta alternativa y el desvío entre ambas.
    static std::string textoAlternativa(const Grafo& grafo, const ResultadoAlternativa& rutas,
                                        Criterio criterio);

    // Aristas cerradas, ruta antes y después del cierre, y los deltas de costo, longitud y tiempo.
    static std::string textoCierre(const Grafo& grafo, const ResultadoCierre& cierre,
                                   Criterio criterio);
};
