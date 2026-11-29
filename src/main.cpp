/**
 * @file main.cpp
 * @brief Punto de entrada de CampusGrid: carga los CSV y abre la ventana.
 *
 * Busca vertices.csv y aristas.csv junto al .exe y, si no están, en la
 * carpeta actual. Si tampoco están ahí, pide escogerlos con un diálogo.
 */
#include <fstream>
#include <string>
#include <vector>

#include <FL/Fl.H>
#include <FL/Fl_Native_File_Chooser.H>
#include <FL/fl_ask.H>

#ifdef _WIN32
#include <windows.h>
#endif

#include "gui/VentanaPrincipal.h"
#include "io/CargadorCSV.h"

namespace {

/// Carpeta donde está el ejecutable (con separador final), o "" si no se puede saber.
std::string carpetaEjecutable(const char* argv0) {
    std::string ruta;
#ifdef _WIN32
    char buffer[MAX_PATH];
    DWORD n = GetModuleFileNameA(nullptr, buffer, MAX_PATH);
    if (n > 0 && n < MAX_PATH) ruta.assign(buffer, n);
#endif
    if (ruta.empty() && argv0) ruta = argv0;
    size_t corte = ruta.find_last_of("\\/");
    return corte == std::string::npos ? "" : ruta.substr(0, corte + 1);
}

bool existe(const std::string& ruta) { return std::ifstream(ruta).good(); }

/// Pide un archivo CSV con el diálogo nativo; devuelve "" si se cancela.
// shortcut: rutas con tildes/ñ elegidas en el diálogo pueden fallar al abrirse (ifstream no usa UTF-8 en Windows); los CSV junto al .exe no tienen ese problema.
std::string pedirArchivo(const char* titulo) {
    Fl_Native_File_Chooser dialogo;
    dialogo.title(titulo);
    dialogo.type(Fl_Native_File_Chooser::BROWSE_FILE);
    dialogo.filter("CSV\t*.csv");
    return dialogo.show() == 0 ? dialogo.filename() : "";
}

}  // namespace

int main(int argc, char** argv) {
    Fl::scheme("gtk+");

    std::string carpeta = carpetaEjecutable(argc > 0 ? argv[0] : nullptr);
    std::string vertices = carpeta + "vertices.csv";
    std::string aristas = carpeta + "aristas.csv";
    if (!existe(vertices) || !existe(aristas)) {
        vertices = "vertices.csv";
        aristas = "aristas.csv";
    }
    if (!existe(vertices) || !existe(aristas)) {
        vertices = pedirArchivo("Seleccione vertices.csv");
        if (!vertices.empty()) aristas = pedirArchivo("Seleccione aristas.csv");
        if (vertices.empty() || aristas.empty()) {
            fl_alert("No se seleccionaron los archivos CSV. El programa se cerrara.");
            return 1;
        }
    }

    Grafo grafo;
    std::vector<std::string> errores;
    if (!CargadorCSV::cargar(vertices, aristas, grafo, errores)) {
        std::string mensaje = "No se pudieron cargar los datos:\n";
        for (const std::string& e : errores) mensaje += e + "\n";
        fl_alert("%s", mensaje.c_str());
        return 1;
    }

    VentanaPrincipal ventana(grafo, errores);
    ventana.show(argc, argv);
    return Fl::run();
}
