// CargadorCSV.cpp
// Convierte las filas de los CSV en vértices y aristas, validando cada campo.
#include "io/CargadorCSV.h"

#include <fstream>
#include <map>

#include "io/UtilidadesCSV.h"

bool CargadorCSV::cargar(const std::string& rutaVertices,
                         const std::string& rutaAristas,
                         Grafo& grafo,
                         std::vector<std::string>& errores) {
    grafo = Grafo();
    // Las aristas nombran a los vértices por su id, así que los vértices van primero.
    return cargarVertices(rutaVertices, grafo, errores) &&
           cargarAristas(rutaAristas, grafo, errores);
}

bool CargadorCSV::cargarVertices(const std::string& ruta, Grafo& grafo,
                                 std::vector<std::string>& errores) {
    std::ifstream archivo;
    std::map<std::string, size_t> col;
    if (!csv::abrirConEncabezado(archivo, ruta, {"id", "name", "x", "y", "type", "priority"},
                                 col, errores))
        return false;

    std::string linea;
    for (int numLinea = 2; std::getline(archivo, linea); ++numLinea) {
        if (csv::recortar(linea).empty()) continue;  // líneas en blanco (ej. al final del archivo)
        std::vector<std::string> campos = csv::dividir(linea);
        std::string donde = ruta + " línea " + std::to_string(numLinea) + ": ";

        if (campos.size() < col.size()) {
            errores.push_back(donde + "faltan campos");
            continue;
        }

        Vertice v;
        v.id = campos[col["id"]];
        v.nombre = campos[col["name"]];
        v.tipo = campos[col["type"]];
        v.prioridad = campos[col["priority"]];

        if (v.id.empty()) {
            errores.push_back(donde + "id vacío");
            continue;
        }
        if (!csv::aNumero(campos[col["x"]], v.x) || !csv::aNumero(campos[col["y"]], v.y)) {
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
    std::ifstream archivo;
    std::map<std::string, size_t> col;
    if (!csv::abrirConEncabezado(archivo, ruta,
                                 {"u", "v", "length", "speed_limit", "oneway", "can_close"},
                                 col, errores))
        return false;

    std::string linea;
    for (int numLinea = 2; std::getline(archivo, linea); ++numLinea) {
        if (csv::recortar(linea).empty()) continue;
        std::vector<std::string> campos = csv::dividir(linea);
        std::string donde = ruta + " línea " + std::to_string(numLinea) + ": ";

        if (campos.size() < col.size()) {
            errores.push_back(donde + "faltan campos");
            continue;
        }

        Arista a;
        a.u = grafo.indiceDe(campos[col["u"]]);
        a.v = grafo.indiceDe(campos[col["v"]]);

        if (a.u < 0 || a.v < 0) {
            errores.push_back(donde + "vértice inexistente");
            continue;
        }
        if (a.u == a.v) {
            errores.push_back(donde + "la arista une un vértice consigo mismo");
            continue;
        }
        if (!csv::aNumero(campos[col["length"]], a.longitud) || a.longitud <= 0) {
            errores.push_back(donde + "length debe ser un número > 0");
            continue;
        }
        // La velocidad debe ser > 0 porque el tiempo se calcula como longitud / velocidad.
        if (!csv::aNumero(campos[col["speed_limit"]], a.velocidad) || a.velocidad <= 0) {
            errores.push_back(donde + "speed_limit debe ser un número > 0");
            continue;
        }
        if (!csv::aBooleano(campos[col["oneway"]], a.unaVia) ||
            !csv::aBooleano(campos[col["can_close"]], a.sePuedeCerrar)) {
            errores.push_back(donde + "oneway/can_close deben ser true o false");
            continue;
        }
        grafo.agregarArista(a);
    }
    return true;
}
