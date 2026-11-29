// test_io.cpp
// Pruebas de la lectura de CSV: filas malas, columnas en otro orden, saltos de línea
// de Windows, columnas faltantes y archivos inexistentes. Se ejecuta con: ctest --test-dir build
// Si recibe vertices.csv y aristas.csv, además los carga y muestra el resumen.
#include <cassert>
#include <cstdio>
#include <fstream>
#include "io/CargadorCSV.h"
#include "io/UtilidadesCSV.h"

static void escribir(const char* ruta, const char* contenido) { std::ofstream(ruta) << contenido; }

int main(int argc, char** argv) {
    // Utilidades sueltas.
    assert((csv::dividir(" a , b ,") == std::vector<std::string>{"a", "b", ""}));
    double numero;
    assert(csv::aNumero("12.5", numero) && numero == 12.5);
    assert(!csv::aNumero("12abc", numero) && !csv::aNumero("", numero));
    bool valor;
    assert(csv::aBooleano("TRUE", valor) && valor && csv::aBooleano("0", valor) && !valor);
    assert(!csv::aBooleano("quizas", valor));

    // Columnas en otro orden, CRLF, una fila mala de cada tipo.
    escribir("t_vert.csv",
        "id,name,x,y,type,priority\r\n"
        "A,Edificio A,10.2,5.1,edificio,alta\r\n"
        "B,Subestacion,12.7,8.0,critico,alta\r\n"
        "C,Nodo C,abc,1,edificio,baja\r\n"        // x inválida
        "A,Duplicado,1,1,edificio,baja\r\n"       // id repetido
        "\r\n");
    escribir("t_ari.csv",
        "v,u,length,speed_limit,oneway,can_close\n"
        "B,A,220,25,TRUE,false\n"                 // A->B, una vía
        "A,Z,10,10,false,false\n"                 // Z no existe
        "A,B,10,0,false,false\n"                  // velocidad 0
        "A,A,10,10,false,false\n"                 // lazo
        "A,B,10,10,quizas,false\n");              // booleano inválido

    Grafo g;
    std::vector<std::string> err;
    assert(CargadorCSV::cargar("t_vert.csv", "t_ari.csv", g, err));
    assert(g.cantidadVertices() == 2 && g.cantidadAristas() == 1);
    assert(err.size() == 6);
    const Arista& a = g.aristas()[0];
    assert(a.u == g.indiceDe("A") && a.v == g.indiceDe("B") && a.unaVia && a.tiempo() == 8.8);

    // Falta columna -> la carga falla.
    escribir("t_mala.csv", "id,name,x,type,priority\nA,a,1,e,alta\n");
    err.clear();
    assert(!CargadorCSV::cargar("t_mala.csv", "t_ari.csv", g, err));
    err.clear();
    assert(!CargadorCSV::cargar("no_existe.csv", "t_ari.csv", g, err));
    std::remove("t_vert.csv"); std::remove("t_ari.csv"); std::remove("t_mala.csv");
    std::puts("test_io OK");

    if (argc == 3) {
        err.clear();
        bool ok = CargadorCSV::cargar(argv[1], argv[2], g, err);
        std::printf("carga real: %s, %d vertices, %d aristas, %zu errores\n",
                    ok ? "ok" : "FALLO", g.cantidadVertices(), g.cantidadAristas(), err.size());
        for (auto& e : err) std::printf("  %s\n", e.c_str());
    }
}
