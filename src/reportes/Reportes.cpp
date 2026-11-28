/**
 * @file Reportes.cpp
 * @brief Implementación de los reportes de críticos y MST.
 */
#include "reportes/Reportes.h"

#include <algorithm>
#include <iomanip>
#include <sstream>

#include "algoritmos/Conectividad.h"

namespace {

/// "N001 (Nodo 1)"
std::string nombreVertice(const Grafo& grafo, int v) {
    const Vertice& vx = grafo.vertices()[v];
    return vx.id + " (" + vx.nombre + ")";
}

/// "N001 - N003"
std::string nombreArista(const Grafo& grafo, int e) {
    const Arista& a = grafo.aristas()[e];
    return grafo.vertices()[a.u].id + " - " + grafo.vertices()[a.v].id;
}

}  // namespace

std::vector<VerticeCritico> Reportes::topVertices(const Grafo& grafo, int k) {
    std::vector<bool> esArt(grafo.cantidadVertices(), false);
    for (int v : Conectividad::tarjan(grafo).articulaciones) esArt[v] = true;

    std::vector<VerticeCritico> lista;
    for (int v = 0; v < grafo.cantidadVertices(); ++v) {
        int grado = 0;
        for (const Adyacente& ady : grafo.adyacentes(v))
            if (grafo.aristas()[ady.arista].habilitada) ++grado;
        lista.push_back({v, grado, esArt[v]});
    }

    std::sort(lista.begin(), lista.end(), [&](const VerticeCritico& a, const VerticeCritico& b) {
        if (a.grado != b.grado) return a.grado > b.grado;
        if (a.esArticulacion != b.esArticulacion) return a.esArticulacion;
        return grafo.vertices()[a.vertice].id < grafo.vertices()[b.vertice].id;
    });
    if (static_cast<int>(lista.size()) > k) lista.resize(std::max(k, 0));
    return lista;
}

std::vector<PuenteCritico> Reportes::topPuentes(const Grafo& grafo, int k) {
    std::vector<PuenteCritico> lista;
    Grafo copia = grafo;  // se cierran puentes sobre una copia para no tocar el original

    for (int e : Conectividad::tarjan(grafo).puentes) {
        copia.setHabilitada(e, false);

        // Tamaño de la componente de cada extremo una vez cerrado el puente.
        std::vector<int> tamanoDe(grafo.cantidadVertices(), 0);
        for (const std::vector<int>& comp : Conectividad::componentesBFS(copia))
            for (int v : comp) tamanoDe[v] = static_cast<int>(comp.size());

        int a = tamanoDe[grafo.aristas()[e].u];
        int b = tamanoDe[grafo.aristas()[e].v];
        lista.push_back({e, std::min(a, b), std::max(a, b)});

        copia.setHabilitada(e, true);
    }

    std::sort(lista.begin(), lista.end(), [](const PuenteCritico& a, const PuenteCritico& b) {
        if (a.ladoMenor != b.ladoMenor) return a.ladoMenor > b.ladoMenor;
        return a.arista < b.arista;
    });
    if (static_cast<int>(lista.size()) > k) lista.resize(std::max(k, 0));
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
