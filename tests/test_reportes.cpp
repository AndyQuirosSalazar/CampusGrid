// Prueba de reportes: g++ -std=c++17 -Iinclude tests/test_reportes.cpp src/reportes/Reportes.cpp src/algoritmos/Conectividad.cpp src/algoritmos/Kruskal.cpp src/algoritmos/UnionFind.cpp src/io/CargadorCSV.cpp src/modelo/Grafo.cpp -o test_reportes
// Uso opcional: test_reportes vertices.csv aristas.csv  -> imprime los reportes con los datos reales.
#include <cassert>
#include <cstdio>
#include <string>
#include "io/CargadorCSV.h"
#include "reportes/Reportes.h"

static void arista(Grafo& g, int u, int v) {
    Arista a; a.u = u; a.v = v; a.longitud = 1;
    g.agregarArista(a);
}

int main(int argc, char** argv) {
    //  triángulo 0-1-2, de 2 sale el camino 2-3-4-5
    //  puentes: 2-3 (aísla 3 vértices), 3-4 (aísla 2), 4-5 (aísla 1)
    Grafo g;
    for (int i = 0; i < 6; ++i) g.agregarVertice({"V" + std::to_string(i), "", 0, 0, "", ""});
    arista(g, 0, 1); arista(g, 1, 2); arista(g, 2, 0);
    arista(g, 2, 3); arista(g, 3, 4); arista(g, 4, 5);

    auto vs = Reportes::topVertices(g, 2);
    assert(vs.size() == 2 && vs[0].vertice == 2 && vs[0].grado == 3 && vs[0].esArticulacion);
    assert(vs[1].grado == 2 && vs[1].esArticulacion);         // empate de grado 2: gana la articulación (V3)

    auto ps = Reportes::topPuentes(g, 5);
    assert(ps.size() == 3);
    assert(ps[0].arista == 3 && ps[0].ladoMenor == 3 && ps[0].ladoMayor == 3);
    assert(ps[1].arista == 4 && ps[1].ladoMenor == 2 && ps[1].ladoMayor == 4);
    assert(ps[2].arista == 5 && ps[2].ladoMenor == 1);
    assert(Reportes::topVertices(g, 0).empty());
    assert(g.aristas()[3].habilitada);                         // topPuentes no modifica el grafo original
    std::puts("test_reportes OK\n");

    if (argc == 3) {
        Grafo real; std::vector<std::string> err;
        assert(CargadorCSV::cargar(argv[1], argv[2], real, err));
        std::fputs(Reportes::textoCriticos(real, 5).c_str(), stdout);
        std::string mst = Reportes::textoMST(real, Kruskal::calcular(real, Criterio::Distancia), Criterio::Distancia);
        std::fputs(mst.substr(0, mst.find("    N") + 120).c_str(), stdout);   // encabezado + primeras aristas
        std::puts("    ...");
    }
}
