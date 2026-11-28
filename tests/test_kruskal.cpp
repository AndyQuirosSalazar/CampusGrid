// Prueba de Kruskal: g++ -std=c++17 -Iinclude tests/test_kruskal.cpp src/algoritmos/Kruskal.cpp src/algoritmos/UnionFind.cpp src/io/CargadorCSV.cpp src/modelo/Grafo.cpp -o test_kruskal
// Uso opcional: test_kruskal vertices.csv aristas.csv  -> compara con Prim usando los datos reales.
#include <cassert>
#include <cmath>
#include <cstdio>
#include <functional>
#include <queue>
#include <string>
#include "algoritmos/Kruskal.h"
#include "algoritmos/UnionFind.h"
#include "io/CargadorCSV.h"

// Prim (algoritmo independiente) para comparar el costo; maneja bosques.
static double prim(const Grafo& g, Criterio c) {
    std::vector<bool> en(g.cantidadVertices(), false);
    double total = 0;
    using P = std::pair<double, int>;
    for (int s = 0; s < g.cantidadVertices(); ++s) {
        if (en[s]) continue;
        std::priority_queue<P, std::vector<P>, std::greater<P>> pq;
        pq.push({0, s});
        while (!pq.empty()) {
            auto [w, u] = pq.top(); pq.pop();
            if (en[u]) continue;
            en[u] = true; total += w;
            for (auto& a : g.adyacentes(u))
                if (g.aristas()[a.arista].habilitada && !en[a.vecino])
                    pq.push({g.aristas()[a.arista].peso(c), a.vecino});
        }
    }
    return total;
}

static void arista(Grafo& g, int u, int v, double len, double vel = 1) {
    Arista a; a.u = u; a.v = v; a.longitud = len; a.velocidad = vel;
    g.agregarArista(a);
}

int main(int argc, char** argv) {
    UnionFind uf(4);
    assert(uf.unir(0, 1) && uf.unir(2, 3) && !uf.unir(1, 0));
    assert(uf.unir(1, 3) && uf.encontrar(0) == uf.encontrar(2));

    // Cuadrado 0-1-2-3 con diagonal; por distancia el MST evita las dos aristas largas.
    Grafo g;
    for (int i = 0; i < 5; ++i) g.agregarVertice({std::to_string(i), "", 0, 0, "", ""});
    arista(g, 0, 1, 1); arista(g, 1, 2, 2); arista(g, 2, 3, 3); arista(g, 3, 0, 4);
    arista(g, 0, 2, 10, 100);   // larga pero muy rápida
    // vértice 4 aislado -> bosque de 2 árboles

    ResultadoMST d = Kruskal::calcular(g, Criterio::Distancia);
    assert((d.aristas == std::vector<int>{0, 1, 2}) && d.costoTotal == 6 && d.costoRed == 20);
    assert(d.componentes == 2 && std::fabs(d.ahorroPorcentual() - 70) < 1e-9);

    ResultadoMST t = Kruskal::calcular(g, Criterio::Tiempo);   // ahora la diagonal (0.1) entra primero
    assert(t.aristas[0] == 4 && std::fabs(t.costoTotal - prim(g, Criterio::Tiempo)) < 1e-9);

    g.setHabilitada(0, false);                                  // cierre: 0-1 ya no se puede usar
    assert(Kruskal::calcular(g, Criterio::Distancia).costoTotal == prim(g, Criterio::Distancia));
    std::puts("test_kruskal OK");

    if (argc == 3) {
        Grafo real; std::vector<std::string> err;
        assert(CargadorCSV::cargar(argv[1], argv[2], real, err));
        for (Criterio c : {Criterio::Distancia, Criterio::Tiempo}) {
            ResultadoMST r = Kruskal::calcular(real, c);
            assert(std::fabs(r.costoTotal - prim(real, c)) < 1e-6);
            std::printf("%s: %zu aristas, costo %.2f de %.2f (ahorro %.1f%%), %d arbol(es) - igual que Prim\n",
                        c == Criterio::Distancia ? "distancia" : "tiempo", r.aristas.size(),
                        r.costoTotal, r.costoRed, r.ahorroPorcentual(), r.componentes);
        }
    }
}
