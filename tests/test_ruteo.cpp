// Prueba de Dijkstra, A* y ruta alternativa:
// g++ -std=c++17 -Iinclude tests/test_ruteo.cpp src/algoritmos/Ruteo.cpp src/algoritmos/Conectividad.cpp src/modelo/Grafo.cpp -o test_ruteo
#include <cassert>
#include <cmath>
#include <cstdio>
#include "algoritmos/Ruteo.h"

static int arista(Grafo& grafo, int u, int v, double longitud,
                  double velocidad = 1.0, bool unaVia = false,
                  bool sePuedeCerrar = false) {
    Arista a;
    a.u = u;
    a.v = v;
    a.longitud = longitud;
    a.velocidad = velocidad;
    a.unaVia = unaVia;
    a.sePuedeCerrar = sePuedeCerrar;
    return grafo.agregarArista(a);
}

int main() {
    Grafo g;
    for (int i = 0; i < 5; ++i)
        g.agregarVertice({std::to_string(i), "", static_cast<double>(i), 0, "", ""});

    arista(g, 0, 1, 1, 1, false, true);
    arista(g, 1, 3, 1, 1, false, true);
    arista(g, 0, 2, 2, 1, false, true);
    arista(g, 2, 3, 1, 1, false, true);
    arista(g, 3, 4, 1, 1, false, false);

    ResultadoRuta d = Ruteo::dijkstra(g, 0, 3, Criterio::Distancia);
    assert(d.encontrada);
    assert(d.nodos == std::vector<int>({0, 1, 3}) || d.nodos == std::vector<int>({0, 2, 3}));
    assert(d.costo == 2.0 && d.longitud == 2.0 && d.tiempo == 2.0);

    ResultadoRuta a = Ruteo::aEstrella(g, 0, 3, Criterio::Distancia);
    assert(a.encontrada && a.costo == d.costo);

    ResultadoAlternativa r = Ruteo::rutaAlternativa(g, 0, 3, Criterio::Distancia);
    assert(r.principal.encontrada);
    assert(r.alternativa.encontrada);
    assert(r.aristaEvitada >= 0);
    for (int e : r.alternativa.aristas)
        assert(e != r.aristaEvitada);
    std::string textoAlternativa =
        Ruteo::textoAlternativa(g, r, Criterio::Distancia);
    assert(textoAlternativa.find("RUTA OPTIMA") != std::string::npos);
    assert(textoAlternativa.find("RUTA ALTERNATIVA") != std::string::npos);
    assert(textoAlternativa.find("Delta tiempo") != std::string::npos);

    ResultadoCierre cierre =
        Ruteo::simularCierres(g, 0, 3, Criterio::Distancia, {0, 99});
    assert(cierre.rutaAntes.encontrada);
    assert(cierre.rutaDespues.encontrada);
    assert(cierre.cerradas == std::vector<int>({0}));
    assert(cierre.invalidas == std::vector<int>({99}));
    assert(cierre.desvioCuantificado());
    assert(std::fabs(cierre.deltaCosto - 1.0) < 1e-9);
    assert(std::fabs(cierre.deltaLongitud - 1.0) < 1e-9);
    assert(std::fabs(cierre.deltaTiempo - 1.0) < 1e-9);
    std::string textoCierre =
        Ruteo::textoCierre(g, cierre, Criterio::Distancia);
    assert(textoCierre.find("Delta costo") != std::string::npos);
    assert(textoCierre.find("Delta longitud") != std::string::npos);
    assert(textoCierre.find("Delta tiempo") != std::string::npos);

    g.abrirTodas();
    ResultadoCierre noPermitido =
        Ruteo::simularCierres(g, 0, 3, Criterio::Distancia, {4});
    assert(noPermitido.noCerrables == std::vector<int>({4}));
    assert(noPermitido.rutaAntes.encontrada);
    assert(noPermitido.rutaDespues.encontrada);
    assert(noPermitido.desvioCuantificado());
    assert(noPermitido.deltaCosto == 0.0);

    g.abrirTodas();
    ResultadoCierre bloqueo =
        Ruteo::simularCierres(g, 0, 3, Criterio::Distancia, {0, 2});
    assert(bloqueo.rutaAntes.encontrada);
    assert(!bloqueo.rutaDespues.encontrada);
    assert(bloqueo.cerradas == std::vector<int>({0, 2}));
    assert(!bloqueo.desvioCuantificado());

    g.abrirTodas();

    g.setHabilitada(0, false);
    g.setHabilitada(2, false);
    assert(!Ruteo::dijkstra(g, 0, 3, Criterio::Distancia).encontrada);

    Grafo dirigido;
    dirigido.agregarVertice({"A", "", 0, 0, "", ""});
    dirigido.agregarVertice({"B", "", 1, 0, "", ""});
    arista(dirigido, 0, 1, 10, 10, true);
    assert(Ruteo::dijkstra(dirigido, 0, 1, Criterio::Tiempo).encontrada);
    assert(!Ruteo::dijkstra(dirigido, 1, 0, Criterio::Tiempo).encontrada);

    Grafo coordenadasNoEscaladas;
    coordenadasNoEscaladas.agregarVertice({"S", "", 0, 0, "", ""});
    coordenadasNoEscaladas.agregarVertice({"A", "", 100, 0, "", ""});
    coordenadasNoEscaladas.agregarVertice({"T", "", 101, 0, "", ""});
    coordenadasNoEscaladas.agregarVertice({"B", "", 1, 0, "", ""});
    arista(coordenadasNoEscaladas, 0, 1, 1);
    arista(coordenadasNoEscaladas, 1, 2, 100);
    arista(coordenadasNoEscaladas, 0, 3, 1);
    arista(coordenadasNoEscaladas, 3, 2, 1);
    assert(Ruteo::aEstrella(coordenadasNoEscaladas, 0, 2,
                           Criterio::Distancia).costo ==
           Ruteo::dijkstra(coordenadasNoEscaladas, 0, 2,
                           Criterio::Distancia).costo);
    assert(Ruteo::aEstrella(coordenadasNoEscaladas, 0, 2,
                           Criterio::Tiempo).costo ==
           Ruteo::dijkstra(coordenadasNoEscaladas, 0, 2,
                           Criterio::Tiempo).costo);

    std::puts("test_ruteo OK");
}
