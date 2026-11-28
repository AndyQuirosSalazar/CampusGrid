// Prueba de conectividad: g++ -std=c++17 -Iinclude tests/test_conectividad.cpp src/algoritmos/Conectividad.cpp src/io/CargadorCSV.cpp src/modelo/Grafo.cpp -o test_conectividad
// Uso opcional: test_conectividad vertices.csv aristas.csv  -> verifica Tarjan contra fuerza bruta con los datos reales.
#include <cassert>
#include <cstdio>
#include <string>
#include "algoritmos/Conectividad.h"
#include "io/CargadorCSV.h"

static void arista(Grafo& g, int u, int v, bool unaVia = false) {
    Arista a; a.u = u; a.v = v; a.longitud = 1; a.unaVia = unaVia;
    g.agregarArista(a);
}

// Fuerza bruta: quitar cada arista/vértice y ver si aumentan las componentes.
static ResultadoTarjan bruto(Grafo g) {
    ResultadoTarjan r;
    size_t base = Conectividad::componentesBFS(g).size();
    for (int e = 0; e < g.cantidadAristas(); ++e) {
        if (!g.aristas()[e].habilitada) continue;
        g.setHabilitada(e, false);
        if (Conectividad::componentesBFS(g).size() > base) r.puentes.push_back(e);
        g.setHabilitada(e, true);
    }
    for (int v = 0; v < g.cantidadVertices(); ++v) {
        Grafo h = g;
        for (const Adyacente& a : h.adyacentes(v)) h.setHabilitada(a.arista, false);
        // v queda aislado y cuenta como 1 componente propia; si sobran más, v desconectaba algo.
        if (Conectividad::componentesBFS(h).size() - 1 > base) r.articulaciones.push_back(v);
    }
    return r;
}

static void verificar(const Grafo& g, const char* nombre) {
    ResultadoTarjan t = Conectividad::tarjan(g), b = bruto(g);
    assert(t.puentes == b.puentes);
    assert(t.articulaciones == b.articulaciones);
    assert(Conectividad::componentesBFS(g).size() == Conectividad::componentesDFS(g).size());
    std::printf("%s: %zu componentes, %zu puentes, %zu articulaciones (coincide con fuerza bruta)\n",
                nombre, Conectividad::componentesBFS(g).size(), t.puentes.size(), t.articulaciones.size());
}

int main(int argc, char** argv) {
    //  0 - 1 - 2      triángulo 2-3-4 colgado de 1, arista paralela 5=6, vértice 7 aislado
    //          | \    puentes esperados: 0-1, 1-2 ; articulaciones: 1, 2
    //          3 - 4  5 = 6 (dos aristas paralelas: NO es puente)   7
    Grafo g;
    for (int i = 0; i < 8; ++i) g.agregarVertice({std::to_string(i), "", 0, 0, "", ""});
    arista(g, 0, 1); arista(g, 1, 2); arista(g, 2, 3); arista(g, 3, 4);
    arista(g, 4, 2, true);              // una vía: igual cuenta para conectividad
    arista(g, 5, 6); arista(g, 6, 5);

    ResultadoTarjan t = Conectividad::tarjan(g);
    assert((t.puentes == std::vector<int>{0, 1}));
    assert((t.articulaciones == std::vector<int>{1, 2}));
    assert(Conectividad::componentesBFS(g).size() == 3 && !Conectividad::esConexo(g));
    verificar(g, "grafo de prueba");

    g.setHabilitada(3, false);          // cerrar 3-4: ahora 2-3 y 2-4 también son puentes
    assert(Conectividad::tarjan(g).puentes.size() == 4);
    verificar(g, "con cierre");
    std::puts("test_conectividad OK");

    if (argc == 3) {
        Grafo real; std::vector<std::string> err;
        assert(CargadorCSV::cargar(argv[1], argv[2], real, err));
        std::printf("datos reales conexos: %s\n", Conectividad::esConexo(real) ? "si" : "no");
        verificar(real, "datos reales");
    }
}
