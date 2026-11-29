// VentanaPrincipal.h
// Ventana de CampusGrid: mapa, panel de botones y área de reportes.
#pragma once

#include <string>
#include <vector>

#include <FL/Fl_Double_Window.H>

#include "algoritmos/Ruteo.h"
#include "gui/MapaGrafo.h"
#include "modelo/Grafo.h"

class Fl_Box;
class Fl_Choice;
class Fl_Round_Button;
class Fl_Spinner;
class Fl_Text_Buffer;
class Fl_Text_Display;

// Conecta la interfaz con los algoritmos.
// Distribución: mapa a la izquierda, botones a la derecha y abajo un área de
// texto donde aparecen los reportes.
//
// Cómo se usa:
//  - Modo "Seleccionar ruta": primer clic en un nodo = origen, segundo = destino.
//  - Modo "Cerrar aristas": clic en una arista la marca o desmarca para cerrarla;
//    luego "Simular cierres" aplica los cierres y compara la ruta.
//
// El código está repartido en dos archivos:
//   VentanaPrincipal.cpp -> construcción de la ventana y selección en el mapa
//   VentanaAcciones.cpp  -> lo que hace cada botón
class VentanaPrincipal : public Fl_Double_Window {
public:
    // grafo: ya cargado (la ventana lo modifica al simular cierres).
    // erroresCarga: filas descartadas al leer los CSV, para mostrarlas al inicio.
    VentanaPrincipal(Grafo& grafo, const std::vector<std::string>& erroresCarga);

    // Acciones de los botones (públicas para poder llamarlas también desde pruebas).
    void accionDijkstra();
    void accionAEstrella();
    void accionAlternativa();
    void accionSimularCierres();
    void accionReabrir();
    void accionConectividad();
    void accionMST();
    void accionCriticos();
    void accionLimpiar();

    // Respuesta a los clics en el mapa.
    void seleccionarNodo(int vertice);
    void alternarCierre(int arista);

    // Cambia el modo de clic del mapa (true = cerrar aristas, false = elegir ruta).
    void setModoCierre(bool cierre);

private:
    // Partes de la construcción de la ventana.
    void crearPanel(int x, int y, int ancho, int alto);
    void mostrarResumenInicial(const std::vector<std::string>& erroresCarga);

    // Ayudas.
    Criterio criterio() const;                 // criterio elegido en el menú
    bool hayOrigenDestino();                   // avisa si falta elegir origen o destino
    void mostrar(const std::string& texto);    // reemplaza el texto del área de reportes
    void actualizarSeleccion();                // refresca el cuadro de origen/destino y el mapa
    std::string motivoSinRuta(const ResultadoRuta& ruta) const;  // explicación cuando no hay ruta

    Grafo& grafo_;
    MapaGrafo* mapa_;
    Fl_Choice* criterio_;
    Fl_Round_Button* modoRuta_;
    Fl_Round_Button* modoCierre_;
    Fl_Box* seleccion_;
    Fl_Spinner* k_;
    Fl_Text_Buffer* buffer_;
    Fl_Text_Display* texto_;

    int origen_ = -1;
    int destino_ = -1;
    std::vector<int> marcadas_;  // aristas elegidas para cerrar
};
