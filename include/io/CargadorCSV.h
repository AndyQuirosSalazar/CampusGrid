/**
 * @file CargadorCSV.h
 * @brief Lectura y validación de vertices.csv y aristas.csv.
 */
#pragma once

#include <string>
#include <vector>

#include "modelo/Grafo.h"

/**
 * @class CargadorCSV
 * @brief Construye un Grafo a partir de los dos archivos CSV del enunciado.
 *
 * Formato esperado (el orden de las columnas puede variar, los nombres no):
 * - vertices.csv: id,name,x,y,type,priority
 * - aristas.csv:  u,v,length,speed_limit,oneway,can_close
 *
 * Política de errores:
 * - Si un archivo no abre o le falta una columna obligatoria, la carga falla.
 * - Una fila inválida se descarta y se reporta con su número de línea;
 *   las demás filas se cargan igual (robustez ante datos sucios).
 */
class CargadorCSV {
public:
    /**
     * @brief Carga ambos archivos en un grafo nuevo.
     * @param rutaVertices Ruta de vertices.csv.
     * @param rutaAristas  Ruta de aristas.csv.
     * @param grafo        Grafo destino; se reemplaza por completo.
     * @param errores      Recibe un mensaje por cada problema encontrado.
     * @return true si ambos archivos se pudieron leer (aunque se hayan
     *         descartado filas); false si la carga no fue posible.
     */
    static bool cargar(const std::string& rutaVertices,
                       const std::string& rutaAristas,
                       Grafo& grafo,
                       std::vector<std::string>& errores);

private:
    static bool cargarVertices(const std::string& ruta, Grafo& grafo,
                               std::vector<std::string>& errores);
    static bool cargarAristas(const std::string& ruta, Grafo& grafo,
                              std::vector<std::string>& errores);
};
