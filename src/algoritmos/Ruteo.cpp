/**
 * @file Ruteo.cpp
 * @brief Implementacion de Dijkstra, A* y ruta alternativa.
 */
#include "algoritmos/Ruteo.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <iomanip>
#include <limits>
#include <queue>
#include <sstream>
#include <utility>

#include "algoritmos/Conectividad.h"

namespace {

using Infinito = std::numeric_limits<double>;

ResultadoRuta reconstruir(const Grafo& grafo, int origen, int destino,
                          const std::vector<int>& padreNodo,
                          const std::vector<int>& padreArista) {
    ResultadoRuta resultado;
    if (destino < 0 || destino >= grafo.cantidadVertices() ||
        padreNodo[destino] == -1 && destino != origen) {
        return resultado;
    }

    std::vector<int> nodos;
    std::vector<int> aristas;
    for (int actual = destino; actual != -1; actual = padreNodo[actual]) {
        nodos.push_back(actual);
        if (actual == origen) break;
    }
    std::reverse(nodos.begin(), nodos.end());
    if (nodos.empty() || nodos.front() != origen) return resultado;

    for (size_t i = 1; i < nodos.size(); ++i) {
        int arista = padreArista[nodos[i]];
        if (arista < 0) return ResultadoRuta{};
        aristas.push_back(arista);
        resultado.longitud += grafo.aristas()[arista].longitud;
        resultado.tiempo += grafo.aristas()[arista].tiempo();
    }
    resultado.nodos = std::move(nodos);
    resultado.aristas = std::move(aristas);
    resultado.encontrada = true;
    return resultado;
}

bool adyacenciaValida(const Grafo& grafo, const Adyacente& adyacente,
                      int aristaEvitada) {
    if (!adyacente.permitido || adyacente.arista == aristaEvitada) return false;
    return grafo.aristas()[adyacente.arista].habilitada;
}

double escalaEuclidianaAdmisible(const Grafo& grafo, Criterio criterio) {
    double escala = Infinito::infinity();
    for (const Arista& arista : grafo.aristas()) {
        if (!arista.habilitada) continue;
        const Vertice& u = grafo.vertices()[arista.u];
        const Vertice& v = grafo.vertices()[arista.v];
        double distancia = std::hypot(u.x - v.x, u.y - v.y);
        if (distancia > 0.0) {
            escala = std::min(escala, arista.peso(criterio) / distancia);
        }
    }
    return std::isfinite(escala) ? escala : 0.0;
}

double heuristicaEuclidiana(const Grafo& grafo, int origen, int destino,
                            double escala) {
    const Vertice& a = grafo.vertices()[origen];
    const Vertice& b = grafo.vertices()[destino];
    return std::hypot(a.x - b.x, a.y - b.y) * escala;
}

} // namespace

ResultadoRuta Ruteo::dijkstra(const Grafo& grafo, int origen, int destino,
                              Criterio criterio) {
    int n = grafo.cantidadVertices();
    if (origen < 0 || destino < 0 || origen >= n || destino >= n) return {};

    std::vector<double> distancia(n, Infinito::infinity());
    std::vector<int> padreNodo(n, -1);
    std::vector<int> padreArista(n, -1);
    distancia[origen] = 0.0;

    using Estado = std::pair<double, int>;
    std::priority_queue<Estado, std::vector<Estado>, std::greater<Estado>> cola;
    cola.push({0.0, origen});

    while (!cola.empty()) {
        auto [actualCosto, u] = cola.top();
        cola.pop();
        if (actualCosto != distancia[u]) continue;
        if (u == destino) break;

        for (const Adyacente& adyacente : grafo.adyacentes(u)) {
            if (!adyacenciaValida(grafo, adyacente, -1)) continue;
            int v = adyacente.vecino;
            double costo = actualCosto + grafo.aristas()[adyacente.arista].peso(criterio);
            if (costo < distancia[v]) {
                distancia[v] = costo;
                padreNodo[v] = u;
                padreArista[v] = adyacente.arista;
                cola.push({costo, v});
            }
        }
    }

    ResultadoRuta resultado = reconstruir(grafo, origen, destino, padreNodo, padreArista);
    if (resultado.encontrada) resultado.costo = distancia[destino];
    return resultado;
}

ResultadoCierre Ruteo::simularCierres(Grafo& grafo, int origen, int destino,
                                      Criterio criterio,
                                      const std::vector<int>& aristas) {
    ResultadoCierre resultado;
    resultado.rutaAntes = dijkstra(grafo, origen, destino, criterio);

    for (int indice : aristas) {
        if (indice < 0 || indice >= grafo.cantidadAristas()) {
            resultado.invalidas.push_back(indice);
            continue;
        }
        const Arista& arista = grafo.aristas()[indice];
        if (!arista.sePuedeCerrar) {
            resultado.noCerrables.push_back(indice);
            continue;
        }
        grafo.setHabilitada(indice, false);
        resultado.cerradas.push_back(indice);
    }

    resultado.rutaDespues = dijkstra(grafo, origen, destino, criterio);
    if (resultado.desvioCuantificado()) {
        resultado.deltaCosto =
            resultado.rutaDespues.costo - resultado.rutaAntes.costo;
        resultado.deltaLongitud =
            resultado.rutaDespues.longitud - resultado.rutaAntes.longitud;
        resultado.deltaTiempo =
            resultado.rutaDespues.tiempo - resultado.rutaAntes.tiempo;
    }
    return resultado;
}

std::string Ruteo::textoCierre(const Grafo& grafo,
                               const ResultadoCierre& cierre,
                               Criterio criterio) {
    std::ostringstream salida;
    salida << std::fixed << std::setprecision(2);
    salida << "SIMULACION DE CIERRES\n";

    if (cierre.cerradas.empty()) {
        salida << "  No se aplico ningun cierre valido.\n";
    } else {
        salida << "  Aristas cerradas:";
        for (int e : cierre.cerradas) {
            const Arista& arista = grafo.aristas()[e];
            salida << " " << grafo.vertices()[arista.u].id << "-"
                   << grafo.vertices()[arista.v].id;
        }
        salida << "\n";
    }
    if (!cierre.noCerrables.empty())
        salida << "  Aristas no permitidas para cierre: " << cierre.noCerrables.size() << "\n";
    if (!cierre.invalidas.empty())
        salida << "  Indices invalidos: " << cierre.invalidas.size() << "\n";

    salida << "\nRuta antes del cierre:\n";
    salida << textoRuta(grafo, cierre.rutaAntes, criterio);
    salida << "\nRuta despues del cierre:\n";
    salida << textoRuta(grafo, cierre.rutaDespues, criterio);

    if (cierre.desvioCuantificado()) {
        salida << "\nDeltas (despues - antes):\n"
               << "  Delta costo: " << cierre.deltaCosto << "\n"
               << "  Delta longitud: " << cierre.deltaLongitud << "\n"
               << "  Delta tiempo: " << cierre.deltaTiempo << "\n";
    } else if (cierre.rutaAntes.encontrada && !cierre.rutaDespues.encontrada) {
        salida << "\n  El cierre elimina toda ruta entre los nodos solicitados.\n";
    }
    return salida.str();
}

ResultadoRuta Ruteo::aEstrella(const Grafo& grafo, int origen, int destino,
                               Criterio criterio) {
    int n = grafo.cantidadVertices();
    if (origen < 0 || destino < 0 || origen >= n || destino >= n) return {};

    std::vector<double> distancia(n, Infinito::infinity());
    std::vector<int> padreNodo(n, -1);
    std::vector<int> padreArista(n, -1);
    const double escala = escalaEuclidianaAdmisible(grafo, criterio);
    distancia[origen] = 0.0;

    using Estado = std::pair<double, int>;
    std::priority_queue<Estado, std::vector<Estado>, std::greater<Estado>> cola;
    cola.push({heuristicaEuclidiana(grafo, origen, destino, escala), origen});

    while (!cola.empty()) {
        auto [estimado, u] = cola.top();
        cola.pop();
        double costoReal = distancia[u];
        if (estimado != costoReal + heuristicaEuclidiana(grafo, u, destino, escala)) continue;
        if (u == destino) break;

        for (const Adyacente& adyacente : grafo.adyacentes(u)) {
            if (!adyacenciaValida(grafo, adyacente, -1)) continue;
            int v = adyacente.vecino;
            double costo = costoReal + grafo.aristas()[adyacente.arista].peso(criterio);
            if (costo < distancia[v]) {
                distancia[v] = costo;
                padreNodo[v] = u;
                padreArista[v] = adyacente.arista;
                double prioridad = costo +
                    heuristicaEuclidiana(grafo, v, destino, escala);
                cola.push({prioridad, v});
            }
        }
    }

    ResultadoRuta resultado = reconstruir(grafo, origen, destino, padreNodo, padreArista);
    if (resultado.encontrada) resultado.costo = distancia[destino];
    return resultado;
}

ResultadoAlternativa Ruteo::rutaAlternativa(const Grafo& grafo, int origen,
                                            int destino, Criterio criterio) {
    ResultadoAlternativa resultado;
    resultado.principal = dijkstra(grafo, origen, destino, criterio);
    if (!resultado.principal.encontrada) return resultado;

    ResultadoTarjan tarjan = Conectividad::tarjan(grafo);
    int aristaPuenteMasPesada = -1;
    for (int arista : resultado.principal.aristas) {
        if (std::find(tarjan.puentes.begin(), tarjan.puentes.end(), arista) !=
            tarjan.puentes.end()) {
            if (aristaPuenteMasPesada == -1 ||
                grafo.aristas()[arista].peso(criterio) >
                    grafo.aristas()[aristaPuenteMasPesada].peso(criterio)) {
                aristaPuenteMasPesada = arista;
            }
        }
    }

    resultado.aristaEvitada = aristaPuenteMasPesada;
    if (resultado.aristaEvitada == -1) {
        for (int arista : resultado.principal.aristas) {
            if (resultado.aristaEvitada == -1 ||
                grafo.aristas()[arista].peso(criterio) >
                    grafo.aristas()[resultado.aristaEvitada].peso(criterio)) {
                resultado.aristaEvitada = arista;
            }
        }
    }

    int n = grafo.cantidadVertices();
    std::vector<double> distancia(n, Infinito::infinity());
    std::vector<int> padreNodo(n, -1);
    std::vector<int> padreArista(n, -1);
    distancia[origen] = 0.0;
    using Estado = std::pair<double, int>;
    std::priority_queue<Estado, std::vector<Estado>, std::greater<Estado>> cola;
    cola.push({0.0, origen});

    while (!cola.empty()) {
        auto [actualCosto, u] = cola.top();
        cola.pop();
        if (actualCosto != distancia[u]) continue;
        if (u == destino) break;
        for (const Adyacente& adyacente : grafo.adyacentes(u)) {
            if (!adyacenciaValida(grafo, adyacente, resultado.aristaEvitada)) continue;
            int v = adyacente.vecino;
            double costo = actualCosto +
                grafo.aristas()[adyacente.arista].peso(criterio);
            if (costo < distancia[v]) {
                distancia[v] = costo;
                padreNodo[v] = u;
                padreArista[v] = adyacente.arista;
                cola.push({costo, v});
            }
        }
    }

    resultado.alternativa =
        reconstruir(grafo, origen, destino, padreNodo, padreArista);
    if (resultado.alternativa.encontrada)
        resultado.alternativa.costo = distancia[destino];
    return resultado;
}

std::string Ruteo::textoRuta(const Grafo& grafo, const ResultadoRuta& ruta,
                             Criterio criterio) {
    std::ostringstream salida;
    salida << std::fixed << std::setprecision(2);
    if (!ruta.encontrada) {
        salida << "No existe una ruta simple disponible.\n";
        return salida.str();
    }

    salida << "Secuencia de nodos: ";
    for (size_t i = 0; i < ruta.nodos.size(); ++i) {
        if (i) salida << " -> ";
        const Vertice& vertice = grafo.vertices()[ruta.nodos[i]];
        salida << vertice.id;
    }
    salida << "\nAristas recorridas:\n";
    for (size_t i = 0; i < ruta.aristas.size(); ++i) {
        int e = ruta.aristas[i];
        const Arista& arista = grafo.aristas()[e];
        salida << "  " << grafo.vertices()[ruta.nodos[i]].id << " -> "
               << grafo.vertices()[ruta.nodos[i + 1]].id
               << " [longitud " << arista.longitud
               << ", tiempo " << arista.tiempo()
               << ", costo " << arista.peso(criterio) << "]\n";
    }
    salida << "Costo total (" << (criterio == Criterio::Tiempo ? "tiempo" : "distancia")
           << "): " << ruta.costo << "\n"
           << "Longitud total: " << ruta.longitud << "\n"
           << "Tiempo total: " << ruta.tiempo << "\n";
    return salida.str();
}

std::string Ruteo::textoAlternativa(const Grafo& grafo,
                                    const ResultadoAlternativa& rutas,
                                    Criterio criterio) {
    std::ostringstream salida;
    salida << "RUTA OPTIMA\n" << textoRuta(grafo, rutas.principal, criterio);
    salida << "\nRUTA ALTERNATIVA\n";
    if (rutas.aristaEvitada >= 0 &&
        rutas.aristaEvitada < grafo.cantidadAristas()) {
        const Arista& arista = grafo.aristas()[rutas.aristaEvitada];
        salida << "Arista critica evitada: "
               << grafo.vertices()[arista.u].id << " - "
               << grafo.vertices()[arista.v].id << "\n";
    }
    salida << textoRuta(grafo, rutas.alternativa, criterio);
    if (rutas.principal.encontrada && rutas.alternativa.encontrada) {
        salida << std::fixed << std::setprecision(2)
               << "\nDesvio de la alternativa:\n"
               << "  Delta costo: "
               << rutas.alternativa.costo - rutas.principal.costo << "\n"
               << "  Delta longitud: "
               << rutas.alternativa.longitud - rutas.principal.longitud << "\n"
               << "  Delta tiempo: "
               << rutas.alternativa.tiempo - rutas.principal.tiempo << "\n";
    }
    return salida.str();
}
