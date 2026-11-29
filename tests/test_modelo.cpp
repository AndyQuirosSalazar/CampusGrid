// test_modelo.cpp
// Pruebas del grafo: ids repetidos, aristas de una vía, extremos inexistentes y cierres.
// Se ejecuta con: ctest --test-dir build
#include <cassert>
#include <cstdio>
#include "modelo/Grafo.h"

int main() {
    Grafo g;
    int a = g.agregarVertice({"A", "Edificio A", 0, 0, "edificio", "alta"});
    int b = g.agregarVertice({"B", "Subestacion", 3, 4, "critico", "alta"});
    assert(a == 0 && b == 1);
    assert(g.agregarVertice({"A", "Otro", 1, 1, "edificio", "baja"}) == -1);              // id repetido
    assert(g.indiceDe("B") == 1 && g.indiceDe("Z") == -1);

    Arista e; e.u = a; e.v = b; e.longitud = 100; e.velocidad = 25; e.unaVia = true;
    int ie = g.agregarArista(e);
    assert(ie == 0 && g.aristas()[ie].tiempo() == 4.0);
    assert(g.adyacentes(a)[0].permitido);                // A -> B sí
    assert(!g.adyacentes(b)[0].permitido);               // B -> A no (una vía)

    Arista mala; mala.u = 0; mala.v = 9;
    assert(g.agregarArista(mala) == -1);                 // extremo inexistente

    g.setHabilitada(ie, false); assert(!g.aristas()[ie].habilitada);
    g.abrirTodas();             assert(g.aristas()[ie].habilitada);
    std::puts("test_modelo OK");
}
