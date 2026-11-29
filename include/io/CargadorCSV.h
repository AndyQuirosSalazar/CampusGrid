// CargadorCSV.h
// Construye el Grafo a partir de vertices.csv y aristas.csv, validando cada fila.
#pragma once

#include <string>
#include <vector>

#include "modelo/Grafo.h"

// Formato esperado (el orden de las columnas puede variar, los nombres no):
//   vertices.csv: id,name,x,y,type,priority
//   aristas.csv:  u,v,length,speed_limit,oneway,can_close
//
// Manejo de errores:
//  - Si un archivo no abre o le falta una columna obligatoria, la carga falla.
//  - Si una fila está mala, se descarta y se anota el motivo con su número de línea;
//    las demás filas se cargan igual.
class CargadorCSV {
public:
    // Carga ambos archivos en "grafo" (que se reemplaza por completo).
    // "errores" recibe un mensaje por cada problema encontrado.
    // Devuelve true si los dos archivos se pudieron leer (aunque se hayan
    // descartado filas) y false si la carga no fue posible.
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
