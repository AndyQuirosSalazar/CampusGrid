/**
 * @file VentanaPrincipal.h
 * @brief Ventana de CampusGrid: mapa, panel de acciones y área de reportes.
 */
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

/**
 * @class VentanaPrincipal
 * @brief Conecta la interfaz con los algoritmos.
 *
 * Distribución: mapa a la izquierda, botones a la derecha y abajo un área
 * de texto donde aparecen los reportes. Cada botón llama a un método
 * accion*() público (así también se pueden invocar desde pruebas).
 *
 * Flujo de uso:
 * - Modo "Seleccionar ruta": clic en un nodo = origen, otro = destino.
 * - Modo "Cerrar aristas": clic en una arista la marca/desmarca para cerrar.
 */
class VentanaPrincipal : public Fl_Double_Window {
public:
    /**
     * @param grafo         Grafo ya cargado (la ventana lo modifica al simular cierres).
     * @param erroresCarga  Filas descartadas al leer los CSV, para mostrarlas al inicio.
     */
    VentanaPrincipal(Grafo& grafo, const std::vector<std::string>& erroresCarga);

    // --- Acciones de los botones ---
    void accionDijkstra();
    void accionAEstrella();
    void accionAlternativa();
    void accionSimularCierres();
    void accionReabrir();
    void accionConectividad();
    void accionMST();
    void accionCriticos();
    void accionLimpiar();

    // --- Acciones del mapa ---
    void seleccionarNodo(int vertice);
    void alternarCierre(int arista);

    /// Cambia el modo de clic del mapa.
    void setModoCierre(bool cierre);

private:
    Criterio criterio() const;
    bool hayOrigenDestino();
    void mostrar(const std::string& texto);
    void actualizarSeleccion();
    std::string nombreArista(int arista) const;
    /// Explicación extra cuando no hay ruta ("" si la hay).
    std::string motivoSinRuta(const ResultadoRuta& ruta) const;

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
    std::vector<int> marcadas_;  ///< Aristas elegidas para cerrar.
};
