// ReportesRuta.cpp
// Textos de los resultados de ruteo.
#include "reportes/ReportesRuta.h"

#include <iomanip>
#include <sstream>

#include "reportes/Formato.h"

std::string ReportesRuta::textoRuta(const Grafo& grafo, const ResultadoRuta& ruta,
                                    Criterio criterio) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(2);
    if (!ruta.encontrada) {
        out << "No existe una ruta simple disponible.\n";
        return out.str();
    }

    out << "Secuencia de nodos: ";
    for (size_t i = 0; i < ruta.nodos.size(); ++i) {
        if (i) out << " -> ";
        out << grafo.vertices()[ruta.nodos[i]].id;
    }
    out << "\nAristas recorridas:\n";
    for (size_t i = 0; i < ruta.aristas.size(); ++i) {
        const Arista& arista = grafo.aristas()[ruta.aristas[i]];
        // Se escribe en el sentido en que se recorrió (nodos[i] -> nodos[i+1]),
        // que puede ser el contrario al del archivo.
        out << "  " << grafo.vertices()[ruta.nodos[i]].id << " -> "
            << grafo.vertices()[ruta.nodos[i + 1]].id
            << " [longitud " << arista.longitud
            << ", tiempo " << arista.tiempo()
            << ", costo " << arista.peso(criterio) << "]\n";
    }
    out << "Costo total (" << (criterio == Criterio::Tiempo ? "tiempo" : "distancia")
        << "): " << ruta.costo << "\n"
        << "Longitud total: " << ruta.longitud << "\n"
        << "Tiempo total: " << ruta.tiempo << "\n";
    return out.str();
}

std::string ReportesRuta::textoAlternativa(const Grafo& grafo, const ResultadoAlternativa& rutas,
                                           Criterio criterio) {
    std::ostringstream out;
    out << "RUTA OPTIMA\n" << textoRuta(grafo, rutas.principal, criterio);
    out << "\nRUTA ALTERNATIVA\n";
    if (rutas.aristaEvitada >= 0 && rutas.aristaEvitada < grafo.cantidadAristas())
        out << "Arista critica evitada: " << nombreArista(grafo, rutas.aristaEvitada) << "\n";
    out << textoRuta(grafo, rutas.alternativa, criterio);

    if (rutas.principal.encontrada && rutas.alternativa.encontrada) {
        out << std::fixed << std::setprecision(2)
            << "\nDesvio de la alternativa:\n"
            << "  Delta costo: " << rutas.alternativa.costo - rutas.principal.costo << "\n"
            << "  Delta longitud: " << rutas.alternativa.longitud - rutas.principal.longitud << "\n"
            << "  Delta tiempo: " << rutas.alternativa.tiempo - rutas.principal.tiempo << "\n";
    }
    return out.str();
}

std::string ReportesRuta::textoCierre(const Grafo& grafo, const ResultadoCierre& cierre,
                                      Criterio criterio) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(2);
    out << "SIMULACION DE CIERRES\n";

    if (cierre.cerradas.empty()) {
        out << "  No se aplico ningun cierre valido.\n";
    } else {
        out << "  Aristas cerradas:";
        for (int e : cierre.cerradas) out << " " << nombreArista(grafo, e, "-");
        out << "\n";
    }
    if (!cierre.noCerrables.empty())
        out << "  Aristas no permitidas para cierre: " << cierre.noCerrables.size() << "\n";
    if (!cierre.invalidas.empty())
        out << "  Indices invalidos: " << cierre.invalidas.size() << "\n";

    out << "\nRuta antes del cierre:\n" << textoRuta(grafo, cierre.rutaAntes, criterio);
    out << "\nRuta despues del cierre:\n" << textoRuta(grafo, cierre.rutaDespues, criterio);

    if (cierre.desvioCuantificado()) {
        out << "\nDeltas (despues - antes):\n"
            << "  Delta costo: " << cierre.deltaCosto << "\n"
            << "  Delta longitud: " << cierre.deltaLongitud << "\n"
            << "  Delta tiempo: " << cierre.deltaTiempo << "\n";
    } else if (cierre.rutaAntes.encontrada && !cierre.rutaDespues.encontrada) {
        out << "\n  El cierre elimina toda ruta entre los nodos solicitados.\n";
    }
    return out.str();
}
