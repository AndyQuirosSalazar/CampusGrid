// UtilidadesCSV.cpp
// Implementación de las funciones genéricas de lectura de CSV.
#include "io/UtilidadesCSV.h"

#include <algorithm>
#include <cctype>
#include <sstream>

namespace csv {

std::string recortar(const std::string& texto) {
    size_t inicio = texto.find_first_not_of(" \t\r\n");
    if (inicio == std::string::npos) return "";
    size_t fin = texto.find_last_not_of(" \t\r\n");
    return texto.substr(inicio, fin - inicio + 1);
}

std::vector<std::string> dividir(const std::string& linea) {
    std::vector<std::string> campos;
    std::stringstream lector(linea);
    std::string campo;
    while (std::getline(lector, campo, ',')) campos.push_back(recortar(campo));
    // getline no devuelve el último campo si está vacío ("a,b,"), así que se agrega a mano.
    if (!linea.empty() && linea.back() == ',') campos.push_back("");
    return campos;
}

bool aNumero(const std::string& texto, double& resultado) {
    if (texto.empty()) return false;
    try {
        size_t usados = 0;
        resultado = std::stod(texto, &usados);
        return usados == texto.size();  // si sobraron caracteres, no era un número válido
    } catch (...) {
        return false;
    }
}

bool aBooleano(std::string texto, bool& resultado) {
    std::transform(texto.begin(), texto.end(), texto.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (texto == "true" || texto == "1") { resultado = true; return true; }
    if (texto == "false" || texto == "0") { resultado = false; return true; }
    return false;
}

bool abrirConEncabezado(std::ifstream& archivo, const std::string& ruta,
                        const std::vector<std::string>& obligatorias,
                        std::map<std::string, size_t>& columnas,
                        std::vector<std::string>& errores) {
    archivo.open(ruta);
    if (!archivo) {
        errores.push_back("No se pudo abrir " + ruta);
        return false;
    }

    std::string linea;
    if (!std::getline(archivo, linea)) {
        errores.push_back(ruta + ": archivo vacío");
        return false;
    }
    // Excel agrega al inicio 3 bytes invisibles (BOM UTF-8) que ensuciarían el primer nombre.
    if (linea.rfind("\xEF\xBB\xBF", 0) == 0) linea.erase(0, 3);

    std::vector<std::string> nombres = dividir(linea);
    for (size_t i = 0; i < nombres.size(); ++i) columnas[nombres[i]] = i;

    bool completo = true;
    for (const std::string& nombre : obligatorias) {
        if (!columnas.count(nombre)) {
            errores.push_back(ruta + ": falta la columna '" + nombre + "'");
            completo = false;
        }
    }
    return completo;
}

}  // namespace csv
