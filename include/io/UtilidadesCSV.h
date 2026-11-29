// UtilidadesCSV.h
// Funciones genéricas para leer archivos CSV: abrir el archivo, leer el encabezado,
// dividir una línea en campos y convertir texto a número o a booleano.
// No saben nada del grafo; CargadorCSV las usa para armarlo.
#pragma once

#include <fstream>
#include <map>
#include <string>
#include <vector>

namespace csv {

// Quita espacios, tabs y el '\r' que dejan los archivos guardados en Windows.
std::string recortar(const std::string& texto);

// Divide una línea por comas y recorta cada campo.
// Limitación: no soporta campos entre comillas con comas adentro (los CSV del curso no los usan).
std::vector<std::string> dividir(const std::string& linea);

// Convierte texto a número. Falla si está vacío o si sobra texto (ej. "12abc").
bool aNumero(const std::string& texto, double& resultado);

// Acepta true/false (sin importar mayúsculas) y también 1/0.
bool aBooleano(std::string texto, bool& resultado);

// Abre el archivo y lee su primera línea (el encabezado).
// Llena "columnas" con nombre de columna -> posición y verifica que estén todas
// las obligatorias (el orden puede variar). Si algo falla agrega el motivo a
// "errores" y devuelve false.
bool abrirConEncabezado(std::ifstream& archivo, const std::string& ruta,
                        const std::vector<std::string>& obligatorias,
                        std::map<std::string, size_t>& columnas,
                        std::vector<std::string>& errores);

}  // namespace csv
