/**
 * @file VentanaPrincipal.cpp
 * @brief Construcción de la interfaz y respuesta a cada acción.
 */
#include "gui/VentanaPrincipal.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Group.H>
#include <FL/Fl_Round_Button.H>
#include <FL/Fl_Spinner.H>
#include <FL/Fl_Text_Display.H>

#include "algoritmos/Conectividad.h"
#include "algoritmos/Kruskal.h"
#include "algoritmos/Ruteo.h"
#include "reportes/Reportes.h"

namespace {

const int kMargen = 8;
const int kAnchoPanel = 290;
const int kAltoTexto = 190;
const int kAltoFila = 28;

/// Etiqueta de sección en el panel.
void titulo(int x, int y, int w, const char* texto) {
    Fl_Box* b = new Fl_Box(x, y, w, 20, texto);
    b->labelfont(FL_HELVETICA_BOLD);
    b->labelsize(13);
    b->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
}

/// Botón que llama a un método de la ventana al presionarlo.
template <void (VentanaPrincipal::*Metodo)()>
Fl_Button* boton(int x, int y, int w, const char* texto, VentanaPrincipal* ventana) {
    Fl_Button* b = new Fl_Button(x, y, w, kAltoFila - 2, texto);
    b->callback([](Fl_Widget*, void* datos) { (static_cast<VentanaPrincipal*>(datos)->*Metodo)(); },
                ventana);
    return b;
}

}  // namespace

VentanaPrincipal::VentanaPrincipal(Grafo& grafo, const std::vector<std::string>& erroresCarga)
    // Fl::w()/Fl::h() = área útil de la pantalla; se resta espacio para bordes y barra de título.
    : Fl_Double_Window(std::min(1280, Fl::w() - 40), std::min(800, Fl::h() - 50),
                       "CampusGrid - Rutas de inspección y puntos críticos"),
      grafo_(grafo) {
    const int W = w(), H = h();
    const int altoArriba = H - kAltoTexto - 3 * kMargen;
    const int px = W - kAnchoPanel - kMargen;  // x del panel
    const int pw = kAnchoPanel;

    // --- Mapa ---
    mapa_ = new MapaGrafo(kMargen, kMargen, px - 2 * kMargen, altoArriba);
    mapa_->setGrafo(&grafo_);
    mapa_->alClicNodo = [this](int v) { seleccionarNodo(v); };
    mapa_->alClicArista = [this](int e) { alternarCierre(e); };

    // --- Panel de acciones ---
    Fl_Group* panel = new Fl_Group(px, kMargen, pw, altoArriba);
    int y = kMargen;
    const int mitad = (pw - 6) / 2;

    titulo(px, y, pw, "Criterio de peso");
    y += 22;
    criterio_ = new Fl_Choice(px, y, pw, kAltoFila - 4);
    criterio_->add("Tiempo");
    criterio_->add("Distancia");
    criterio_->value(0);
    y += kAltoFila + 4;

    titulo(px, y, pw, "Modo de clic en el mapa");
    y += 22;
    modoRuta_ = new Fl_Round_Button(px, y, pw, 22, "Seleccionar ruta (origen, destino)");
    modoRuta_->type(FL_RADIO_BUTTON);
    modoRuta_->value(1);
    modoRuta_->callback([](Fl_Widget*, void* d) { static_cast<VentanaPrincipal*>(d)->setModoCierre(false); }, this);
    y += 22;
    modoCierre_ = new Fl_Round_Button(px, y, pw, 22, "Cerrar aristas (marcar / desmarcar)");
    modoCierre_->type(FL_RADIO_BUTTON);
    modoCierre_->callback([](Fl_Widget*, void* d) { static_cast<VentanaPrincipal*>(d)->setModoCierre(true); }, this);
    y += 26;

    seleccion_ = new Fl_Box(px, y, pw, 40);
    seleccion_->box(FL_BORDER_BOX);
    seleccion_->color(fl_rgb_color(250, 250, 250));
    seleccion_->labelsize(12);
    seleccion_->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);
    y += 46;

    titulo(px, y, pw, "Rutas");
    y += 22;
    boton<&VentanaPrincipal::accionDijkstra>(px, y, mitad, "Dijkstra", this);
    boton<&VentanaPrincipal::accionAEstrella>(px + mitad + 6, y, mitad, "A*", this);
    y += kAltoFila;
    boton<&VentanaPrincipal::accionAlternativa>(px, y, pw, "Ruta alternativa", this);
    y += kAltoFila + 4;

    titulo(px, y, pw, "Cierres");
    y += 22;
    boton<&VentanaPrincipal::accionSimularCierres>(px, y, mitad, "Simular cierres", this);
    boton<&VentanaPrincipal::accionReabrir>(px + mitad + 6, y, mitad, "Reabrir todo", this);
    y += kAltoFila + 4;

    titulo(px, y, pw, "Análisis de la red");
    y += 22;
    boton<&VentanaPrincipal::accionConectividad>(px, y, mitad, "Conectividad", this);
    boton<&VentanaPrincipal::accionMST>(px + mitad + 6, y, mitad, "MST (Kruskal)", this);
    y += kAltoFila;
    k_ = new Fl_Spinner(px + 22, y, 60, kAltoFila - 2, "k");
    k_->minimum(1);
    k_->maximum(grafo_.cantidadVertices() > 0 ? grafo_.cantidadVertices() : 1);
    k_->value(5);
    boton<&VentanaPrincipal::accionCriticos>(px + 90, y, pw - 90, "Críticos (top-k)", this);
    y += kAltoFila + 8;

    boton<&VentanaPrincipal::accionLimpiar>(px, y, pw, "Limpiar mapa", this);
    y += kAltoFila;

    // Caja invisible que absorbe el estiramiento vertical: los botones no cambian de tamaño.
    Fl_Box* relleno = new Fl_Box(px, y, pw, std::max(1, kMargen + altoArriba - y));
    panel->resizable(relleno);
    panel->end();

    // --- Área de reportes ---
    // El buffer no se libera: debe vivir tanto como el Fl_Text_Display que lo usa.
    buffer_ = new Fl_Text_Buffer();
    texto_ = new Fl_Text_Display(kMargen, H - kAltoTexto - kMargen, W - 2 * kMargen, kAltoTexto);
    texto_->buffer(buffer_);
    texto_->textfont(FL_COURIER);
    texto_->textsize(13);

    end();
    resizable(mapa_);
    size_range(900, 600);

    // Centrar dentro del área útil (sin barra de tareas); +31 deja ver la barra de título.
    int ax, ay, aw, ah;
    Fl::screen_work_area(ax, ay, aw, ah);
    position(ax + (aw - W) / 2, ay + std::max(31, (ah - H + 31) / 2));

    actualizarSeleccion();

    // Resumen inicial de la carga.
    std::ostringstream out;
    out << "CampusGrid: " << grafo_.cantidadVertices() << " vertices y "
        << grafo_.cantidadAristas() << " aristas cargados.\n";
    size_t comps = Conectividad::componentesBFS(grafo_).size();
    if (comps > 1)
        out << "Aviso: la red NO es conexa (" << comps << " componentes). Use 'Conectividad' para ver el detalle.\n";
    if (!erroresCarga.empty()) {
        out << erroresCarga.size() << " fila(s) descartada(s) al cargar:\n";
        for (const std::string& e : erroresCarga) out << "  " << e << "\n";
    }
    out << "\nHaga clic en dos nodos para elegir origen y destino.\n";
    mostrar(out.str());
}

Criterio VentanaPrincipal::criterio() const {
    return criterio_->value() == 0 ? Criterio::Tiempo : Criterio::Distancia;
}

void VentanaPrincipal::mostrar(const std::string& texto) {
    buffer_->text(texto.c_str());
    texto_->scroll(0, 0);
}

std::string VentanaPrincipal::nombreArista(int arista) const {
    const Arista& a = grafo_.aristas()[arista];
    return grafo_.vertices()[a.u].id + "-" + grafo_.vertices()[a.v].id;
}

bool VentanaPrincipal::hayOrigenDestino() {
    if (origen_ >= 0 && destino_ >= 0) return true;
    mostrar("Primero elija origen y destino: modo 'Seleccionar ruta' y clic en dos nodos del mapa.\n");
    return false;
}

void VentanaPrincipal::actualizarSeleccion() {
    auto nombre = [&](int v) {
        return v < 0 ? std::string("(sin elegir)")
                     : grafo_.vertices()[v].id + " (" + grafo_.vertices()[v].nombre + ")";
    };
    std::string texto = " Origen:  " + nombre(origen_) + "\n Destino: " + nombre(destino_);
    seleccion_->copy_label(texto.c_str());
    mapa_->setOrigenDestino(origen_, destino_);
}

void VentanaPrincipal::setModoCierre(bool cierre) {
    mapa_->setModo(cierre ? MapaGrafo::Modo::Cierre : MapaGrafo::Modo::Ruta);
    modoRuta_->value(!cierre);
    modoCierre_->value(cierre);
    mostrar(cierre ? "Modo cierre: haga clic en aristas para marcarlas (solo las que tienen can_close=true).\n"
                     "Luego presione 'Simular cierres'.\n"
                   : "Modo ruta: haga clic en dos nodos para elegir origen y destino.\n");
}

void VentanaPrincipal::seleccionarNodo(int vertice) {
    // Primer clic (o después de tener ambos) = nuevo origen; segundo clic = destino.
    if (origen_ < 0 || destino_ >= 0) {
        origen_ = vertice;
        destino_ = -1;
        mapa_->setRuta({});
        mapa_->setAlternativa({});
    } else if (vertice != origen_) {
        destino_ = vertice;
    }
    actualizarSeleccion();
}

void VentanaPrincipal::alternarCierre(int arista) {
    if (!grafo_.aristas()[arista].sePuedeCerrar) {
        mostrar("La arista " + nombreArista(arista) + " no se puede cerrar (can_close = false).\n");
        return;
    }
    auto it = std::find(marcadas_.begin(), marcadas_.end(), arista);
    if (it == marcadas_.end()) {
        marcadas_.push_back(arista);
    } else {
        marcadas_.erase(it);
        grafo_.setHabilitada(arista, true);  // desmarcar también la reabre si ya estaba cerrada
    }
    mapa_->setMarcadas(marcadas_);

    std::string texto = "Aristas marcadas para cerrar (" + std::to_string(marcadas_.size()) + "):";
    for (int e : marcadas_) texto += " " + nombreArista(e);
    mostrar(texto + "\n");
}

void VentanaPrincipal::accionDijkstra() {
    if (!hayOrigenDestino()) return;
    ResultadoRuta r = Ruteo::dijkstra(grafo_, origen_, destino_, criterio());
    mapa_->setRuta(r.aristas);
    mapa_->setAlternativa({});
    mostrar("DIJKSTRA\n" + Ruteo::textoRuta(grafo_, r, criterio()) + motivoSinRuta(r));
}

std::string VentanaPrincipal::motivoSinRuta(const ResultadoRuta& ruta) const {
    if (ruta.encontrada) return "";
    return "Origen y destino no estan conectados por aristas abiertas en el sentido permitido\n"
           "(pueden estar en componentes distintas, o separados por cierres o vias de un sentido).\n";
}

void VentanaPrincipal::accionAEstrella() {
    if (!hayOrigenDestino()) return;
    ResultadoRuta r = Ruteo::aEstrella(grafo_, origen_, destino_, criterio());
    ResultadoRuta d = Ruteo::dijkstra(grafo_, origen_, destino_, criterio());
    mapa_->setRuta(r.aristas);
    mapa_->setAlternativa({});

    std::string texto = "A* (heuristica euclidiana)\n" + Ruteo::textoRuta(grafo_, r, criterio()) + motivoSinRuta(r);
    if (r.encontrada && d.encontrada)
        texto += std::string("Mismo costo que Dijkstra: ") +
                 (std::fabs(r.costo - d.costo) < 1e-6 ? "si" : "NO") + "\n";
    mostrar(texto);
}

void VentanaPrincipal::accionAlternativa() {
    if (!hayOrigenDestino()) return;
    ResultadoAlternativa r = Ruteo::rutaAlternativa(grafo_, origen_, destino_, criterio());
    mapa_->setRuta(r.principal.aristas);
    mapa_->setAlternativa(r.alternativa.aristas);
    mostrar(Ruteo::textoAlternativa(grafo_, r, criterio()));
}

void VentanaPrincipal::accionSimularCierres() {
    if (marcadas_.empty()) {
        mostrar("No hay aristas marcadas. Active el modo 'Cerrar aristas' y haga clic en las que quiera cerrar.\n");
        return;
    }
    if (!hayOrigenDestino()) return;

    // Se parte de la red abierta para que "antes" sea la ruta sin ningún cierre.
    grafo_.abrirTodas();
    ResultadoCierre r = Ruteo::simularCierres(grafo_, origen_, destino_, criterio(), marcadas_);
    mapa_->setAlternativa(r.rutaAntes.aristas);
    mapa_->setRuta(r.rutaDespues.aristas);
    mostrar(Ruteo::textoCierre(grafo_, r, criterio()) +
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
    auto bfs = Conectividad::componentesBFS(grafo_);
    auto dfs = Conectividad::componentesDFS(grafo_);
    ResultadoTarjan t = Conectividad::tarjan(grafo_);

    std::ostringstream out;
    out << "CONECTIVIDAD\n"
        << "  Red conexa: " << (bfs.size() == 1 ? "si" : "no") << "\n"
        << "  Componentes por BFS (anchura):     " << bfs.size() << "\n"
        << "  Componentes por DFS (profundidad): " << dfs.size() << "\n";
    for (size_t i = 0; i < bfs.size(); ++i) {
        std::vector<int> comp = bfs[i];
        std::sort(comp.begin(), comp.end());
        out << "    Componente " << i + 1 << ": " << comp.size() << " vertices (";
        // Lista corta: los extremos bastan para ubicar la componente.
        out << grafo_.vertices()[comp.front()].id << " ... " << grafo_.vertices()[comp.back()].id << ")\n";
    }

    out << "\nTARJAN\n  Puentes (" << t.puentes.size() << "):";
    for (int e : t.puentes) out << " " << nombreArista(e);
    out << "\n  Puntos de articulacion (" << t.articulaciones.size() << "):";
    for (int v : t.articulaciones) out << " " << grafo_.vertices()[v].id;
    out << "\n";

    mapa_->limpiarCapas();
    mapa_->setPuentes(t.puentes);
    mapa_->setDestacados(t.articulaciones);
    mostrar(out.str());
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
