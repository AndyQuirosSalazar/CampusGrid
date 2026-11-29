// VentanaAcciones.cpp
// Lo que hace cada botón de la ventana: llama al algoritmo, limpia el mapa,
// resalta el nuevo resultado y muestra el reporte en el área de texto.
#include <cmath>

#include <FL/Fl_Spinner.H>

#include "algoritmos/Conectividad.h"
#include "algoritmos/Kruskal.h"
#include "gui/VentanaPrincipal.h"
#include "reportes/Reportes.h"
#include "reportes/ReportesRuta.h"

std::string VentanaPrincipal::motivoSinRuta(const ResultadoRuta& ruta) const {
    if (ruta.encontrada) return "";
    return "Origen y destino no estan conectados por aristas abiertas en el sentido permitido\n"
           "(pueden estar en componentes distintas, o separados por cierres o vias de un sentido).\n";
}

void VentanaPrincipal::accionDijkstra() {
    if (!hayOrigenDestino()) return;
    ResultadoRuta ruta = Ruteo::dijkstra(grafo_, origen_, destino_, criterio());
    mapa_->limpiarCapas();
    mapa_->setRuta(ruta.aristas);
    mostrar("DIJKSTRA\n" + ReportesRuta::textoRuta(grafo_, ruta, criterio()) + motivoSinRuta(ruta));
}

void VentanaPrincipal::accionAEstrella() {
    if (!hayOrigenDestino()) return;
    ResultadoRuta ruta = Ruteo::aEstrella(grafo_, origen_, destino_, criterio());
    mapa_->limpiarCapas();
    mapa_->setRuta(ruta.aristas);

    std::string texto = "A* (heuristica euclidiana)\n" +
                        ReportesRuta::textoRuta(grafo_, ruta, criterio()) + motivoSinRuta(ruta);
    // Se compara con Dijkstra para mostrar que A* encontró el mismo costo óptimo.
    ResultadoRuta referencia = Ruteo::dijkstra(grafo_, origen_, destino_, criterio());
    if (ruta.encontrada && referencia.encontrada)
        texto += std::string("Mismo costo que Dijkstra: ") +
                 (std::fabs(ruta.costo - referencia.costo) < 1e-6 ? "si" : "NO") + "\n";
    mostrar(texto);
}

void VentanaPrincipal::accionAlternativa() {
    if (!hayOrigenDestino()) return;
    ResultadoAlternativa rutas = Ruteo::rutaAlternativa(grafo_, origen_, destino_, criterio());
    mapa_->limpiarCapas();
    mapa_->setRuta(rutas.principal.aristas);
    mapa_->setAlternativa(rutas.alternativa.aristas);
    mostrar(ReportesRuta::textoAlternativa(grafo_, rutas, criterio()));
}

void VentanaPrincipal::accionSimularCierres() {
    if (marcadas_.empty()) {
        mostrar("No hay aristas marcadas. Active el modo 'Cerrar aristas' y haga clic en las que quiera cerrar.\n");
        return;
    }
    if (!hayOrigenDestino()) return;

    // Se parte de la red abierta para que "antes" sea la ruta sin ningún cierre.
    grafo_.abrirTodas();
    ResultadoCierre cierre = Ruteo::simularCierres(grafo_, origen_, destino_, criterio(), marcadas_);
    mapa_->limpiarCapas();
    mapa_->setAlternativa(cierre.rutaAntes.aristas);
    mapa_->setRuta(cierre.rutaDespues.aristas);
    mostrar(ReportesRuta::textoCierre(grafo_, cierre, criterio()) +
            "\n(Naranja = ruta antes del cierre, azul = ruta despues. Los cierres quedan aplicados\n"
            " para MST, conectividad y criticos hasta presionar 'Reabrir todo'.)\n");
}

void VentanaPrincipal::accionReabrir() {
    grafo_.abrirTodas();
    marcadas_.clear();
    mapa_->setMarcadas({});
    mapa_->limpiarCapas();
    mostrar("Todas las aristas fueron reabiertas.\n");
}

void VentanaPrincipal::accionConectividad() {
    ResultadoTarjan tarjan = Conectividad::tarjan(grafo_);
    mapa_->limpiarCapas();
    mapa_->setPuentes(tarjan.puentes);
    mapa_->setDestacados(tarjan.articulaciones);
    mostrar(Reportes::textoConectividad(grafo_));
}

void VentanaPrincipal::accionMST() {
    ResultadoMST mst = Kruskal::calcular(grafo_, criterio());
    mapa_->limpiarCapas();
    mapa_->setMST(mst.aristas);
    mostrar(Reportes::textoMST(grafo_, mst, criterio()));
}

void VentanaPrincipal::accionCriticos() {
    int k = static_cast<int>(k_->value());
    std::vector<int> vertices, puentes;
    for (const VerticeCritico& vc : Reportes::topVertices(grafo_, k)) vertices.push_back(vc.vertice);
    for (const PuenteCritico& pc : Reportes::topPuentes(grafo_, k)) puentes.push_back(pc.arista);

    mapa_->limpiarCapas();
    mapa_->setDestacados(vertices);
    mapa_->setPuentes(puentes);
    mostrar(Reportes::textoCriticos(grafo_, k));
}

void VentanaPrincipal::accionLimpiar() {
    mapa_->limpiarCapas();
    mostrar("Mapa limpio. Los cierres aplicados se mantienen (use 'Reabrir todo' para quitarlos).\n");
}
