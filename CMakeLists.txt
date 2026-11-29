# CampusGrid - Proyecto III de Estructuras de Datos
#
# Compilar (desde la carpeta del proyecto):
#   cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DFLTK_DIR=<ruta>/fltk/CMake
#   cmake --build build
# Resultado: CampusGrid.exe en la raíz (estático, no necesita DLLs de FLTK ni de MinGW).
# Pruebas:   ctest --test-dir build

cmake_minimum_required(VERSION 3.15)
project(CampusGrid CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Avisar de código sospechoso al compilar.
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra)
endif()

# Ruta de la instalación de FLTK 1.4 (carpeta que contiene FLTKConfig.cmake).
set(FLTK_DIR "C:/Users/ACER/libs/fltk/CMake" CACHE PATH "Carpeta con FLTKConfig.cmake")
find_package(FLTK 1.4 CONFIG REQUIRED)

# Lógica del proyecto, sin FLTK: la usan el programa y las pruebas.
add_library(campusgrid_core STATIC
    src/modelo/Grafo.cpp
    src/io/UtilidadesCSV.cpp
    src/io/CargadorCSV.cpp
    src/algoritmos/Conectividad.cpp
    src/algoritmos/UnionFind.cpp
    src/algoritmos/Kruskal.cpp
    src/algoritmos/Ruteo.cpp
    src/reportes/Reportes.cpp
    src/reportes/ReportesRuta.cpp
)
target_include_directories(campusgrid_core PUBLIC include)

# Programa con interfaz gráfica. WIN32 = sin ventana de consola.
add_executable(CampusGrid WIN32
    src/main.cpp
    src/gui/MapaGrafo.cpp
    src/gui/MapaGrafoEventos.cpp
    src/gui/VentanaPrincipal.cpp
    src/gui/VentanaAcciones.cpp
)
target_link_libraries(CampusGrid PRIVATE campusgrid_core fltk::fltk)

# Enlace estático: la máquina de revisión no tiene MinGW ni FLTK instalados.
if(MINGW)
    target_link_options(CampusGrid PRIVATE -static)
endif()

# Copia el .exe a la raíz del repo, junto a los CSV: el repo es el entregable.
add_custom_command(TARGET CampusGrid POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:CampusGrid> ${CMAKE_SOURCE_DIR}/CampusGrid.exe)

# Pruebas. Cada una recibe los CSV reales: las que los usan verifican además los
# algoritmos con los datos del proyecto (las demás ignoran los argumentos).
enable_testing()
foreach(nombre modelo io conectividad kruskal ruteo reportes)
    add_executable(test_${nombre} tests/test_${nombre}.cpp)
    target_link_libraries(test_${nombre} PRIVATE campusgrid_core)
    # En modo Release se define NDEBUG, que apaga los assert; las pruebas siempre los necesitan.
    target_compile_options(test_${nombre} PRIVATE -UNDEBUG)
    if(MINGW)
        target_link_options(test_${nombre} PRIVATE -static)
    endif()
    add_test(NAME ${nombre}
             COMMAND test_${nombre} ${CMAKE_SOURCE_DIR}/vertices.csv ${CMAKE_SOURCE_DIR}/aristas.csv)
endforeach()
