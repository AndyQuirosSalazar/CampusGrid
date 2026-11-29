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

double heuristicaEuclidiana(const Grafo& grafo, int origen, int destino,
                            Criterio criterio) {
    const Vertice& a = grafo.vertices()[origen];
    const Vertice& b = grafo.vertices()[destino];
    double distancia = std::hypot(a.x - b.x, a.y - b.y);
    if (criterio == Criterio::Distancia) return distancia;

    double velocidadMaxima = 0.0;
    for (const Arista& arista : grafo.aristas()) {
        if (arista.habilitada) velocidadMaxima = std::max(velocidadMaxima, arista.velocidad);
    }
    return velocidadMaxima > 0.0 ? distancia / velocidadMaxima : 0.0;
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

ResultadoRuta Ruteo::aEstrella(const Grafo& grafo, int origen, int destino,
                               Criterio criterio) {
    int n = grafo.cantidadVertices();
    if (origen < 0 || destino < 0 || origen >= n || destino >= n) return {};

    std::vector<double> distancia(n, Infinito::infinity());
    std::vector<int> padreNodo(n, -1);
    std::vector<int> padreArista(n, -1);
    distancia[origen] = 0.0;

    using Estado = std::pair<double, int>;
    std::priority_queue<Estado, std::vector<Estado>, std::greater<Estado>> cola;
    cola.push({heuristicaEuclidiana(grafo, origen, destino, criterio), origen});

    while (!cola.empty()) {
        auto [estimado, u] = cola.top();
        cola.pop();
        double costoReal = distancia[u];
        if (estimado != costoReal + heuristicaEuclidiana(grafo, u, destino, criterio)) continue;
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
                    heuristicaEuclidiana(grafo, v, destino, criterio);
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
    for (int arista : resultado.principal.aristas) {
        if (std::find(tarjan.puentes.begin(), tarjan.puentes.end(), arista) !=
            tarjan.puentes.end()) {
            resultado.aristaEvitada = arista;
            break;
        }
    }

    if (resultado.aristaEvitada == -1) {
        double maximo = -1.0;
        for (int arista : resultado.principal.aristas) {
            double peso = grafo.aristas()[arista].peso(criterio);
            if (peso > maximo ||
                peso == maximo && arista < resultado.aristaEvitada) {
                maximo = peso;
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
    for (int e : ruta.aristas) {
        const Arista& arista = grafo.aristas()[e];
        salida << "  " << grafo.vertices()[arista.u].id << " - "
               << grafo.vertices()[arista.v].id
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
