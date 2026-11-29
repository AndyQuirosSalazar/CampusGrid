// Prueba de Dijkstra, A* y ruta alternativa:
// g++ -std=c++17 -Iinclude tests/test_ruteo.cpp src/algoritmos/Ruteo.cpp src/algoritmos/Conectividad.cpp src/modelo/Grafo.cpp -o test_ruteo
#include <cassert>
#include <cmath>
#include <cstdio>
#include "algoritmos/Ruteo.h"

static int arista(Grafo& grafo, int u, int v, double longitud,
                  double velocidad = 1.0, bool unaVia = false) {
    Arista a;
    a.u = u;
    a.v = v;
    a.longitud = longitud;
    a.velocidad = velocidad;
    a.unaVia = unaVia;
    return grafo.agregarArista(a);
}

int main() {
    Grafo g;
    for (int i = 0; i < 5; ++i)
        g.agregarVertice({std::to_string(i), "", static_cast<double>(i), 0, "", ""});

    arista(g, 0, 1, 1, 1);
    arista(g, 1, 3, 1, 1);
    arista(g, 0, 2, 2, 1);
    arista(g, 2, 3, 1, 1);
    arista(g, 3, 4, 1, 1);

    ResultadoRuta d = Ruteo::dijkstra(g, 0, 3, Criterio::Distancia);
    assert(d.encontrada);
    assert(d.nodos == std::vector<int>({0, 1, 3}) || d.nodos == std::vector<int>({0, 2, 3}));
    assert(d.costo == 2.0 && d.longitud == 2.0 && d.tiempo == 2.0);

    ResultadoRuta a = Ruteo::aEstrella(g, 0, 3, Criterio::Distancia);
    assert(a.encontrada && a.costo == d.costo);
    assert(a.nodos == d.nodos);

    ResultadoAlternativa r = Ruteo::rutaAlternativa(g, 0, 3, Criterio::Distancia);
    assert(r.principal.encontrada);
    assert(r.alternativa.encontrada);
    assert(r.aristaEvitada >= 0);
    for (int e : r.alternativa.aristas)
        assert(e != r.aristaEvitada);

    g.setHabilitada(0, false);
    g.setHabilitada(2, false);
    assert(!Ruteo::dijkstra(g, 0, 3, Criterio::Distancia).encontrada);

    Grafo dirigido;
    dirigido.agregarVertice({"A", "", 0, 0, "", ""});
    dirigido.agregarVertice({"B", "", 1, 0, "", ""});
    arista(dirigido, 0, 1, 10, 10, true);
    assert(Ruteo::dijkstra(dirigido, 0, 1, Criterio::Tiempo).encontrada);
    assert(!Ruteo::dijkstra(dirigido, 1, 0, Criterio::Tiempo).encontrada);

    std::puts("test_ruteo OK");
}
