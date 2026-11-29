// Reportes.cpp
// Reportes de elementos críticos, conectividad y MST.
#include "reportes/Reportes.h"

#include <algorithm>
#include <iomanip>
#include <sstream>

#include "algoritmos/Conectividad.h"
#include "reportes/Formato.h"

namespace {

// Deja solo los primeros k elementos de la lista (k negativo cuenta como 0).
template <typename T>
void dejarPrimeros(std::vector<T>& lista, int k) {
    if (k < 0) k = 0;
    if (static_cast<int>(lista.size()) > k) lista.resize(k);
}

}  // namespace

std::vector<VerticeCritico> Reportes::topVertices(const Grafo& grafo, int k) {
    std::vector<bool> esArticulacion(grafo.cantidadVertices(), false);
    for (int v : Conectividad::tarjan(grafo).articulaciones) esArticulacion[v] = true;

    std::vector<VerticeCritico> lista;
    for (int v = 0; v < grafo.cantidadVertices(); ++v) {
        int grado = 0;
        for (const Adyacente& ady : grafo.adyacentes(v))
            if (grafo.aristas()[ady.arista].habilitada) ++grado;
        lista.push_back({v, grado, esArticulacion[v]});
    }

    std::sort(lista.begin(), lista.end(), [&](const VerticeCritico& a, const VerticeCritico& b) {
        if (a.grado != b.grado) return a.grado > b.grado;
        if (a.esArticulacion != b.esArticulacion) return a.esArticulacion;
        return grafo.vertices()[a.vertice].id < grafo.vertices()[b.vertice].id;
    });
    dejarPrimeros(lista, k);
    return lista;
}

std::vector<PuenteCritico> Reportes::topPuentes(const Grafo& grafo, int k) {
    std::vector<PuenteCritico> lista;
    Grafo copia = grafo;  // los puentes se cierran en una copia para no tocar el grafo original

    for (int e : Conectividad::tarjan(grafo).puentes) {
        copia.setHabilitada(e, false);

        // Tamaño de la componente donde queda cada extremo con el puente cerrado.
        std::vector<int> tamanoDe(grafo.cantidadVertices(), 0);
        for (const std::vector<int>& componente : Conectividad::componentesBFS(copia))
            for (int v : componente) tamanoDe[v] = static_cast<int>(componente.size());

        int a = tamanoDe[grafo.aristas()[e].u];
        int b = tamanoDe[grafo.aristas()[e].v];
        lista.push_back({e, std::min(a, b), std::max(a, b)});

        copia.setHabilitada(e, true);
    }

    std::sort(lista.begin(), lista.end(), [](const PuenteCritico& a, const PuenteCritico& b) {
        if (a.ladoMenor != b.ladoMenor) return a.ladoMenor > b.ladoMenor;
        return a.arista < b.arista;
    });
    dejarPrimeros(lista, k);
    return lista;
}

std::string Reportes::textoCriticos(const Grafo& grafo, int k) {
    std::ostringstream out;

    out << "TOP " << k << " VERTICES CRITICOS (por grado)\n";
    int pos = 1;
    for (const VerticeCritico& vc : topVertices(grafo, k)) {
        out << "  " << pos++ << ". " << nombreVertice(grafo, vc.vertice)
            << "  grado " << vc.grado
            << (vc.esArticulacion ? "  [punto de articulacion]" : "") << "\n";
    }

    out << "\nTOP " << k << " PUENTES CRITICOS (por tamano de la parte que aislan)\n";
    std::vector<PuenteCritico> puentes = topPuentes(grafo, k);
    if (puentes.empty()) out << "  No hay puentes: ninguna arista sola desconecta la red.\n";
    pos = 1;
    for (const PuenteCritico& pc : puentes) {
        out << "  " << pos++ << ". " << nombreArista(grafo, pc.arista)
            << "  separa " << pc.ladoMenor << " vertices de " << pc.ladoMayor << "\n";
    }
    return out.str();
}

std::string Reportes::textoConectividad(const Grafo& grafo) {
    std::vector<std::vector<int>> bfs = Conectividad::componentesBFS(grafo);
    std::vector<std::vector<int>> dfs = Conectividad::componentesDFS(grafo);
    ResultadoTarjan tarjan = Conectividad::tarjan(grafo);

    std::ostringstream out;
    out << "CONECTIVIDAD\n"
        << "  Red conexa: " << (bfs.size() == 1 ? "si" : "no") << "\n"
        << "  Componentes por BFS (anchura):     " << bfs.size() << "\n"
        << "  Componentes por DFS (profundidad): " << dfs.size() << "\n";
    for (size_t i = 0; i < bfs.size(); ++i) {
        std::vector<int> componente = bfs[i];
        std::sort(componente.begin(), componente.end());
        // Basta con el primer y el último id para ubicar la componente.
        out << "    Componente " << i + 1 << ": " << componente.size() << " vertices ("
            << grafo.vertices()[componente.front()].id << " ... "
            << grafo.vertices()[componente.back()].id << ")\n";
    }

    out << "\nTARJAN\n  Puentes (" << tarjan.puentes.size() << "):";
    for (int e : tarjan.puentes) out << " " << nombreArista(grafo, e, "-");
    out << "\n  Puntos de articulacion (" << tarjan.articulaciones.size() << "):";
    for (int v : tarjan.articulaciones) out << " " << grafo.vertices()[v].id;
    out << "\n";
    return out.str();
}

std::string Reportes::textoMST(const Grafo& grafo, const ResultadoMST& mst, Criterio criterio) {
    bool porTiempo = criterio == Criterio::Tiempo;
    std::ostringstream out;
    out << std::fixed << std::setprecision(2);

    out << "ARBOL DE EXPANSION MINIMA (Kruskal, por " << (porTiempo ? "tiempo" : "distancia") << ")\n"
        << "  Aristas elegidas: " << mst.aristas.size() << " de " << grafo.cantidadAristas() << "\n"
        << "  Costo del MST:    " << mst.costoTotal << "\n"
        << "  Costo red total:  " << mst.costoRed << "\n"
        << "  Ahorro:           " << mst.ahorroPorcentual() << " %\n";
    if (mst.componentes > 1) {
        out << "  Aviso: la red tiene " << mst.componentes
            << " componentes separadas; el resultado es un bosque (un arbol por componente).\n";
    }

    out << "\n  Aristas del MST:\n";
    for (int e : mst.aristas) {
        out << "    " << nombreArista(grafo, e) << "  (" << grafo.aristas()[e].peso(criterio) << ")\n";
    }
    return out.str();
}
