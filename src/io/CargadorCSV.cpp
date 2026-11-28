/**
 * @file CargadorCSV.cpp
 * @brief Implementación de la lectura y validación de los CSV.
 */
#include "io/CargadorCSV.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <map>
#include <sstream>

namespace {

/// Quita espacios, tabs y el '\r' que dejan los archivos guardados en Windows.
std::string recortar(const std::string& s) {
    size_t ini = s.find_first_not_of(" \t\r\n");
    if (ini == std::string::npos) return "";
    size_t fin = s.find_last_not_of(" \t\r\n");
    return s.substr(ini, fin - ini + 1);
}

/// Divide una línea por comas.
// shortcut: no soporta campos entre comillas con comas adentro; los CSV del curso no los usan.
std::vector<std::string> dividir(const std::string& linea) {
    std::vector<std::string> campos;
    std::stringstream ss(linea);
    std::string campo;
    while (std::getline(ss, campo, ',')) campos.push_back(recortar(campo));
    if (!linea.empty() && linea.back() == ',') campos.push_back("");  // getline ignora el último campo vacío
    return campos;
}

/// Convierte texto a double; falla si sobra texto ("12abc") o está vacío.
bool aNumero(const std::string& s, double& out) {
    if (s.empty()) return false;
    try {
        size_t usados = 0;
        out = std::stod(s, &usados);
        return usados == s.size();
    } catch (...) {
        return false;
    }
}

/// Acepta true/false (sin importar mayúsculas) y 1/0.
bool aBooleano(std::string s, bool& out) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (s == "true" || s == "1") { out = true; return true; }
    if (s == "false" || s == "0") { out = false; return true; }
    return false;
}

/**
 * Lee el encabezado y devuelve nombre de columna -> posición.
 * Reporta las columnas obligatorias que falten.
 */
bool leerEncabezado(std::ifstream& in, const std::string& archivo,
                    const std::vector<std::string>& obligatorias,
                    std::map<std::string, size_t>& columnas,
                    std::vector<std::string>& errores) {
    std::string linea;
    if (!std::getline(in, linea)) {
        errores.push_back(archivo + ": archivo vacío");
        return false;
    }
    if (linea.rfind("\xEF\xBB\xBF", 0) == 0) linea.erase(0, 3);  // BOM UTF-8 que agrega Excel

    std::vector<std::string> nombres = dividir(linea);
    for (size_t i = 0; i < nombres.size(); ++i) columnas[nombres[i]] = i;

    bool completo = true;
    for (const std::string& col : obligatorias) {
        if (!columnas.count(col)) {
            errores.push_back(archivo + ": falta la columna '" + col + "'");
            completo = false;
        }
    }
    return completo;
}

}  // namespace

bool CargadorCSV::cargar(const std::string& rutaVertices,
                         const std::string& rutaAristas,
                         Grafo& grafo,
                         std::vector<std::string>& errores) {
    grafo = Grafo();
    // Las aristas se resuelven contra los ids de los vértices, por eso van después.
    return cargarVertices(rutaVertices, grafo, errores) &&
           cargarAristas(rutaAristas, grafo, errores);
}

bool CargadorCSV::cargarVertices(const std::string& ruta, Grafo& grafo,
                                 std::vector<std::string>& errores) {
    std::ifstream in(ruta);
    if (!in) {
        errores.push_back("No se pudo abrir " + ruta);
        return false;
    }

    std::map<std::string, size_t> col;
    if (!leerEncabezado(in, ruta, {"id", "name", "x", "y", "type", "priority"}, col, errores))
        return false;

    std::string linea;
    for (int numLinea = 2; std::getline(in, linea); ++numLinea) {
        if (recortar(linea).empty()) continue;  // líneas en blanco al final del archivo
        std::vector<std::string> c = dividir(linea);
        std::string donde = ruta + " línea " + std::to_string(numLinea) + ": ";

        if (c.size() < col.size()) {
            errores.push_back(donde + "faltan campos");
            continue;
        }

        Vertice v;
        v.id = c[col["id"]];
        v.nombre = c[col["name"]];
        v.tipo = c[col["type"]];
        v.prioridad = c[col["priority"]];

        if (v.id.empty()) {
            errores.push_back(donde + "id vacío");
            continue;
        }
        if (!aNumero(c[col["x"]], v.x) || !aNumero(c[col["y"]], v.y)) {
            errores.push_back(donde + "coordenadas inválidas");
            continue;
        }
        if (grafo.agregarVertice(v) < 0) {
            errores.push_back(donde + "id repetido '" + v.id + "'");
        }
    }
    return true;
}

bool CargadorCSV::cargarAristas(const std::string& ruta, Grafo& grafo,
                                std::vector<std::string>& errores) {
    std::ifstream in(ruta);
    if (!in) {
        errores.push_back("No se pudo abrir " + ruta);
        return false;
    }

    std::map<std::string, size_t> col;
    if (!leerEncabezado(in, ruta, {"u", "v", "length", "speed_limit", "oneway", "can_close"},
                        col, errores))
        return false;

    std::string linea;
    for (int numLinea = 2; std::getline(in, linea); ++numLinea) {
        if (recortar(linea).empty()) continue;
        std::vector<std::string> c = dividir(linea);
        std::string donde = ruta + " línea " + std::to_string(numLinea) + ": ";

        if (c.size() < col.size()) {
            errores.push_back(donde + "faltan campos");
            continue;
        }

        Arista a;
        a.u = grafo.indiceDe(c[col["u"]]);
        a.v = grafo.indiceDe(c[col["v"]]);

        if (a.u < 0 || a.v < 0) {
            errores.push_back(donde + "vértice inexistente");
            continue;
        }
        if (a.u == a.v) {
            errores.push_back(donde + "la arista une un vértice consigo mismo");
            continue;
        }
        if (!aNumero(c[col["length"]], a.longitud) || a.longitud <= 0) {
            errores.push_back(donde + "length debe ser un número > 0");
            continue;
        }
        // velocidad > 0 evita dividir entre cero en Arista::tiempo().
        if (!aNumero(c[col["speed_limit"]], a.velocidad) || a.velocidad <= 0) {
            errores.push_back(donde + "speed_limit debe ser un número > 0");
            continue;
        }
        if (!aBooleano(c[col["oneway"]], a.unaVia) ||
            !aBooleano(c[col["can_close"]], a.sePuedeCerrar)) {
            errores.push_back(donde + "oneway/can_close deben ser true o false");
            continue;
        }
        grafo.agregarArista(a);
    }
    return true;
}
