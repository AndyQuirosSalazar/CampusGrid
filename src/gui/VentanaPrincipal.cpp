// VentanaPrincipal.cpp
// Construcción de la ventana (mapa, panel de botones, área de texto) y
// respuesta a los clics en el mapa. Lo que hace cada botón está en VentanaAcciones.cpp.
#include "gui/VentanaPrincipal.h"

#include <algorithm>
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
#include "reportes/Formato.h"

namespace {

const int kMargen = 8;
const int kAnchoPanel = 260;
const int kAltoTexto = 150;
const int kAltoFila = 28;

// Título de una sección del panel.
void titulo(int x, int y, int ancho, const char* texto) {
    Fl_Box* caja = new Fl_Box(x, y, ancho, 20, texto);
    caja->labelfont(FL_HELVETICA_BOLD);
    caja->labelsize(13);
    caja->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
}

// Crea un botón que, al presionarlo, llama al método indicado de la ventana.
template <void (VentanaPrincipal::*Metodo)()>
void boton(int x, int y, int ancho, const char* texto, VentanaPrincipal* ventana) {
    Fl_Button* b = new Fl_Button(x, y, ancho, kAltoFila - 2, texto);
    b->callback([](Fl_Widget*, void* datos) { (static_cast<VentanaPrincipal*>(datos)->*Metodo)(); },
                ventana);
}

}  // namespace

VentanaPrincipal::VentanaPrincipal(Grafo& grafo, const std::vector<std::string>& erroresCarga)
    // Fl::w() y Fl::h() son el área útil de la pantalla; se deja espacio para bordes y título.
    : Fl_Double_Window(Fl::w() - 40, Fl::h() - 50,
                       "CampusGrid - Rutas de inspección y puntos críticos"),
      grafo_(grafo) {
    const int W = w(), H = h();
    const int altoArriba = H - kAltoTexto - 3 * kMargen;  // alto del mapa y del panel
    const int xPanel = W - kAnchoPanel - kMargen;

    // Mapa a la izquierda.
    mapa_ = new MapaGrafo(kMargen, kMargen, xPanel - 2 * kMargen, altoArriba);
    mapa_->setGrafo(&grafo_);
    mapa_->alClicNodo = [this](int v) { seleccionarNodo(v); };
    mapa_->alClicArista = [this](int e) { alternarCierre(e); };

    // Botones a la derecha.
    crearPanel(xPanel, kMargen, kAnchoPanel, altoArriba);

    // Área de reportes abajo. El buffer nunca se libera porque debe existir
    // mientras exista el Fl_Text_Display que lo muestra (toda la ejecución).
    buffer_ = new Fl_Text_Buffer();
    texto_ = new Fl_Text_Display(kMargen, H - kAltoTexto - kMargen, W - 2 * kMargen, kAltoTexto);
    texto_->buffer(buffer_);
    texto_->textfont(FL_COURIER);
    texto_->textsize(13);

    end();
    resizable(mapa_);  // al agrandar la ventana crece el mapa
    size_range(900, 600);

    // Centrar la ventana en el área útil (sin la barra de tareas); 31 px dejan ver la barra de título.
    int ax, ay, aw, ah;
    Fl::screen_work_area(ax, ay, aw, ah);
    position(ax + (aw - W) / 2, ay + std::max(31, (ah - H + 31) / 2));

    actualizarSeleccion();
    mostrarResumenInicial(erroresCarga);
}

void VentanaPrincipal::crearPanel(int x, int y0, int ancho, int alto) {
    Fl_Group* panel = new Fl_Group(x, y0, ancho, alto);
    const int mitad = (ancho - 6) / 2;  // ancho de un botón cuando van dos por fila
    int y = y0;

    titulo(x, y, ancho, "Criterio de peso");
    y += 22;
    criterio_ = new Fl_Choice(x, y, ancho, kAltoFila - 4);
    criterio_->add("Tiempo");
    criterio_->add("Distancia");
    criterio_->value(0);
    y += kAltoFila + 4;

    titulo(x, y, ancho, "Modo de clic en el mapa");
    y += 22;
    modoRuta_ = new Fl_Round_Button(x, y, ancho, 22, "Seleccionar ruta");
    modoRuta_->type(FL_RADIO_BUTTON);
    modoRuta_->value(1);
    modoRuta_->callback([](Fl_Widget*, void* d) { static_cast<VentanaPrincipal*>(d)->setModoCierre(false); }, this);
    y += 22;
    modoCierre_ = new Fl_Round_Button(x, y, ancho, 22, "Cerrar aristas");
    modoCierre_->type(FL_RADIO_BUTTON);
    modoCierre_->callback([](Fl_Widget*, void* d) { static_cast<VentanaPrincipal*>(d)->setModoCierre(true); }, this);
    y += 26;

    // Cuadro que muestra el origen y el destino elegidos.
    seleccion_ = new Fl_Box(x, y, ancho, 40);
    seleccion_->box(FL_BORDER_BOX);
    seleccion_->color(fl_rgb_color(250, 250, 250));
    seleccion_->labelsize(12);
    seleccion_->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);
    y += 46;

    titulo(x, y, ancho, "Rutas");
    y += 22;
    boton<&VentanaPrincipal::accionDijkstra>(x, y, mitad, "Dijkstra", this);
    boton<&VentanaPrincipal::accionAEstrella>(x + mitad + 6, y, mitad, "A*", this);
    y += kAltoFila;
    boton<&VentanaPrincipal::accionAlternativa>(x, y, ancho, "Ruta alternativa", this);
    y += kAltoFila + 4;

    titulo(x, y, ancho, "Cierres");
    y += 22;
    boton<&VentanaPrincipal::accionSimularCierres>(x, y, mitad, "Simular cierres", this);
    boton<&VentanaPrincipal::accionReabrir>(x + mitad + 6, y, mitad, "Reabrir todo", this);
    y += kAltoFila + 4;

    titulo(x, y, ancho, "Análisis de la red");
    y += 22;
    boton<&VentanaPrincipal::accionConectividad>(x, y, mitad, "Conectividad", this);
    boton<&VentanaPrincipal::accionMST>(x + mitad + 6, y, mitad, "MST (Kruskal)", this);
    y += kAltoFila;
    k_ = new Fl_Spinner(x + 22, y, 60, kAltoFila - 2, "k");
    k_->minimum(1);
    k_->maximum(std::max(1, grafo_.cantidadVertices()));
    k_->value(5);
    boton<&VentanaPrincipal::accionCriticos>(x + 90, y, ancho - 90, "Críticos (top-k)", this);
    y += kAltoFila + 8;

    boton<&VentanaPrincipal::accionLimpiar>(x, y, ancho, "Limpiar mapa", this);
    y += kAltoFila;

    // Caja invisible al final que absorbe el estiramiento vertical, así los botones
    // mantienen su tamaño cuando la ventana crece.
    Fl_Box* relleno = new Fl_Box(x, y, ancho, std::max(1, y0 + alto - y));
    panel->resizable(relleno);
    panel->end();
}

void VentanaPrincipal::mostrarResumenInicial(const std::vector<std::string>& erroresCarga) {
    std::ostringstream out;
    out << "CampusGrid: " << grafo_.cantidadVertices() << " vertices y "
        << grafo_.cantidadAristas() << " aristas cargados.\n";
    size_t componentes = Conectividad::componentesBFS(grafo_).size();
    if (componentes > 1)
        out << "Aviso: la red NO es conexa (" << componentes
            << " componentes). Use 'Conectividad' para ver el detalle.\n";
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

bool VentanaPrincipal::hayOrigenDestino() {
    if (origen_ >= 0 && destino_ >= 0) return true;
    mostrar("Primero elija origen y destino: modo 'Seleccionar ruta' y clic en dos nodos del mapa.\n");
    return false;
}

void VentanaPrincipal::actualizarSeleccion() {
    auto nombre = [&](int v) { return v < 0 ? std::string("(sin elegir)") : nombreVertice(grafo_, v); };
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
    // El primer clic (o el siguiente después de tener ambos) elige un origen nuevo;
    // el segundo clic elige el destino.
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
        mostrar("La arista " + nombreArista(grafo_, arista, "-") + " no se puede cerrar (can_close = false).\n");
        return;
    }
    auto it = std::find(marcadas_.begin(), marcadas_.end(), arista);
    if (it == marcadas_.end()) {
        marcadas_.push_back(arista);
    } else {
        marcadas_.erase(it);
        grafo_.setHabilitada(arista, true);  // si ya estaba cerrada, desmarcarla también la reabre
    }
    mapa_->setMarcadas(marcadas_);

    std::string texto = "Aristas marcadas para cerrar (" + std::to_string(marcadas_.size()) + "):";
    for (int e : marcadas_) texto += " " + nombreArista(grafo_, e, "-");
    mostrar(texto + "\n");
}
