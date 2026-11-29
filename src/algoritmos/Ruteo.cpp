// Ruteo.cpp
// Implementación de Dijkstra, A*, ruta alternativa y simulación de cierres.
// Dijkstra y A* comparten la misma búsqueda: A* solo le suma una heurística.
#include "algoritmos/Ruteo.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <queue>
#include <utility>

#include "algoritmos/Conectividad.h"

namespace {

const double kInfinito = std::numeric_limits<double>::infinity();

// Arma la ruta siguiendo los "padres" desde el destino hasta el origen.
// padreNodo[v] y padreArista[v] dicen desde qué vértice y por cuál arista se llegó a v.
// También suma la longitud y el tiempo; el costo lo pone quien llama.
ResultadoRuta reconstruir(const Grafo& grafo, int origen, int destino,
                          const std::vector<int>& padreNodo,
                          const std::vector<int>& padreArista) {
    ResultadoRuta resultado;
    // Sin padre (y distinto del origen) significa que la búsqueda nunca llegó al destino.
    if (destino < 0 || destino >= grafo.cantidadVertices() ||
        (padreNodo[destino] == -1 && destino != origen)) {
        return resultado;
    }

    std::vector<int> nodos;
    for (int actual = destino; actual != -1; actual = padreNodo[actual]) {
        nodos.push_back(actual);
        if (actual == origen) break;
    }
    std::reverse(nodos.begin(), nodos.end());
    if (nodos.empty() || nodos.front() != origen) return resultado;

    std::vector<int> aristas;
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

// true si se puede avanzar por esta entrada de adyacencia: respeta el sentido de
// las vías de una dirección, no es la arista prohibida y no está cerrada.
bool sePuedeAvanzar(const Grafo& grafo, const Adyacente& adyacente, int aristaEvitada) {
    if (!adyacente.permitido || adyacente.arista == aristaEvitada) return false;
    return grafo.aristas()[adyacente.arista].habilitada;
}

// Factor que convierte distancia en línea recta (unidades del mapa) en un costo
// que nunca supera el real: el menor valor de peso / distancia_recta entre todas
// las aristas. Con este factor la heurística de A* nunca sobreestima, y por eso
// A* devuelve el mismo costo óptimo que Dijkstra, sea por tiempo o por distancia.
double escalaHeuristica(const Grafo& grafo, Criterio criterio) {
    double escala = kInfinito;
    for (const Arista& arista : grafo.aristas()) {
        if (!arista.habilitada) continue;
        const Vertice& u = grafo.vertices()[arista.u];
        const Vertice& v = grafo.vertices()[arista.v];
        double distancia = std::hypot(u.x - v.x, u.y - v.y);
        if (distancia > 0.0) escala = std::min(escala, arista.peso(criterio) / distancia);
    }
    return std::isfinite(escala) ? escala : 0.0;
}

// Búsqueda común de Dijkstra y A*.
//  - escala = 0 -> la heurística vale 0 siempre y es Dijkstra puro.
//  - escala > 0 -> A*: la cola se ordena por costo acumulado + distancia recta al destino * escala.
// aristaEvitada (-1 = ninguna) se trata como si estuviera cerrada; la usa la ruta alternativa.
ResultadoRuta buscar(const Grafo& grafo, int origen, int destino, Criterio criterio,
                     int aristaEvitada, double escala) {
    int n = grafo.cantidadVertices();
    if (origen < 0 || destino < 0 || origen >= n || destino >= n) return {};

    // h(v): costo estimado que falta desde v hasta el destino.
    const Vertice& meta = grafo.vertices()[destino];
    auto h = [&](int v) {
        const Vertice& p = grafo.vertices()[v];
        return std::hypot(p.x - meta.x, p.y - meta.y) * escala;
    };

    std::vector<double> distancia(n, kInfinito);  // mejor costo conocido desde el origen
    std::vector<int> padreNodo(n, -1);
    std::vector<int> padreArista(n, -1);
    distancia[origen] = 0.0;

    // Cola de prioridad de (prioridad, vértice); sale primero la prioridad menor.
    using Estado = std::pair<double, int>;
    std::priority_queue<Estado, std::vector<Estado>, std::greater<Estado>> cola;
    cola.push({h(origen), origen});

    while (!cola.empty()) {
        auto [prioridad, u] = cola.top();
        cola.pop();
        // Entrada vieja: u se mejoró después de meterla en la cola, ya se procesó con un costo menor.
        if (prioridad != distancia[u] + h(u)) continue;
        // El primer momento en que el destino sale de la cola, su costo ya es el óptimo.
        if (u == destino) break;

        // Relajación: si pasar por u mejora el costo conocido de v, se actualiza v.
        for (const Adyacente& adyacente : grafo.adyacentes(u)) {
            if (!sePuedeAvanzar(grafo, adyacente, aristaEvitada)) continue;
            int v = adyacente.vecino;
            double costo = distancia[u] + grafo.aristas()[adyacente.arista].peso(criterio);
            if (costo < distancia[v]) {
                distancia[v] = costo;
                padreNodo[v] = u;
                padreArista[v] = adyacente.arista;
                cola.push({costo + h(v), v});
            }
        }
    }

    ResultadoRuta resultado = reconstruir(grafo, origen, destino, padreNodo, padreArista);
    if (resultado.encontrada) resultado.costo = distancia[destino];
    return resultado;
}

}  // namespace

ResultadoRuta Ruteo::dijkstra(const Grafo& grafo, int origen, int destino, Criterio criterio) {
    return buscar(grafo, origen, destino, criterio, -1, 0.0);
}

ResultadoRuta Ruteo::aEstrella(const Grafo& grafo, int origen, int destino, Criterio criterio) {
    return buscar(grafo, origen, destino, criterio, -1, escalaHeuristica(grafo, criterio));
}

ResultadoAlternativa Ruteo::rutaAlternativa(const Grafo& grafo, int origen, int destino,
                                            Criterio criterio) {
    ResultadoAlternativa resultado;
    resultado.principal = dijkstra(grafo, origen, destino, criterio);
    if (!resultado.principal.encontrada) return resultado;

    // 1. Elegir la arista más crítica de la ruta: el puente más pesado o,
    //    si la ruta no usa puentes, la arista más pesada.
    std::vector<int> puentes = Conectividad::tarjan(grafo).puentes;  // vienen ordenados
    auto peso = [&](int e) { return grafo.aristas()[e].peso(criterio); };
    int masPesada = -1, puenteMasPesado = -1;
    for (int e : resultado.principal.aristas) {
        if (masPesada == -1 || peso(e) > peso(masPesada)) masPesada = e;
        bool esPuente = std::binary_search(puentes.begin(), puentes.end(), e);
        if (esPuente && (puenteMasPesado == -1 || peso(e) > peso(puenteMasPesado)))
            puenteMasPesado = e;
    }
    resultado.aristaEvitada = puenteMasPesado != -1 ? puenteMasPesado : masPesada;

    // 2. Repetir Dijkstra prohibiendo esa arista.
    resultado.alternativa = buscar(grafo, origen, destino, criterio, resultado.aristaEvitada, 0.0);
    return resultado;
}

ResultadoCierre Ruteo::simularCierres(Grafo& grafo, int origen, int destino, Criterio criterio,
                                      const std::vector<int>& aristas) {
    ResultadoCierre resultado;
    resultado.rutaAntes = dijkstra(grafo, origen, destino, criterio);

    // Se cierran solo las aristas que existen y se pueden cerrar; las demás se reportan.
    for (int indice : aristas) {
        if (indice < 0 || indice >= grafo.cantidadAristas()) {
            resultado.invalidas.push_back(indice);
        } else if (!grafo.aristas()[indice].sePuedeCerrar) {
            resultado.noCerrables.push_back(indice);
        } else {
            grafo.setHabilitada(indice, false);
            resultado.cerradas.push_back(indice);
        }
    }

    resultado.rutaDespues = dijkstra(grafo, origen, destino, criterio);
    if (resultado.desvioCuantificado()) {
        resultado.deltaCosto = resultado.rutaDespues.costo - resultado.rutaAntes.costo;
        resultado.deltaLongitud = resultado.rutaDespues.longitud - resultado.rutaAntes.longitud;
        resultado.deltaTiempo = resultado.rutaDespues.tiempo - resultado.rutaAntes.tiempo;
    }
    return resultado;
}
