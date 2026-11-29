# CampusGrid

**Rutas de inspección y puntos críticos en la infraestructura de un campus.**
Proyecto III de Estructuras de Datos, II Semestre 2026.

CampusGrid modela la red de infraestructura del campus (calles internas, pasarelas,
tuberías, cableado) como un **grafo valorado** y, desde una interfaz gráfica hecha con
**FLTK**, permite:

- calcular rutas óptimas con **Dijkstra** y **A\***, y una **ruta alternativa**;
- encontrar **puentes** y **puntos de articulación** con **Tarjan**;
- calcular el **árbol de expansión mínima** con **Kruskal** (Union-Find);
- **simular cierres** de aristas y medir el desvío (Δcosto, Δlongitud, Δtiempo);
- generar **reportes**: top-k de elementos críticos, rutas y resumen del MST.

---

## Ejecutar

No hace falta instalar nada. En la carpeta del proyecto están:

```
CampusGrid.exe
vertices.csv
aristas.csv
```

Doble clic en `CampusGrid.exe`. El programa busca los dos CSV **junto al .exe** (y si no
están ahí, en la carpeta actual). Si no los encuentra, abre un diálogo para escogerlos.

El ejecutable está enlazado de forma estática: solo usa DLLs que ya trae Windows 10/11.

---

## Uso de la interfaz

La ventana tiene tres zonas: el **mapa** a la izquierda, los **botones**
a la derecha y el **área de reportes** abajo.

### Mapa

| Acción | Resultado |
|---|---|
| Rueda del ratón | Acerca o aleja, centrado en el cursor |
| Arrastrar con clic izquierdo | Mueve el mapa |
| Clic derecho | Vuelve a mostrar la red completa |
| Clic izquierdo en un nodo (modo *Seleccionar ruta*) | 1.º clic = origen, 2.º clic = destino |
| Clic izquierdo en una arista (modo *Cerrar aristas*) | La marca o desmarca para cerrarla |

Los vértices se colorean por tipo (edificio, subestación, pasarela, intersección) y la
leyenda de la esquina superior derecha explica los colores de cada resultado.

### Botones

| Botón | Qué hace |
|---|---|
| **Criterio de peso** | Tiempo (`length / speed_limit`) o distancia (`length`). Aplica a rutas y MST. |
| **Dijkstra** | Ruta óptima entre origen y destino. |
| **A\*** | Ruta óptima con heurística euclidiana; indica si coincide con Dijkstra. |
| **Ruta alternativa** | Ruta óptima (azul) y la mejor que evita su arista más crítica (naranja). |
| **Simular cierres** | Cierra las aristas marcadas y compara la ruta antes (naranja) y después (azul). |
| **Reabrir todo** | Quita todos los cierres. |
| **Conectividad** | Componentes por BFS y DFS, puentes y puntos de articulación. |
| **MST (Kruskal)** | Árbol de expansión mínima, su costo y el % de ahorro. |
| **Críticos (top-k)** | Los *k* vértices de mayor grado y los *k* puentes que aíslan más vértices. |
| **Limpiar mapa** | Quita los resaltados (no los cierres). |

Los cierres aplicados se mantienen hasta presionar *Reabrir todo*, así que también afectan
a Conectividad, MST y Críticos: se puede ver qué puentes nuevos aparecen al cerrar algo.

---

## Formato de entrada

`vertices.csv`
```
id,name,x,y,type,priority
N001,Nodo 1,-2.161,-2.594,subestacion,alta
```

`aristas.csv`
```
u,v,length,speed_limit,oneway,can_close
N001,N003,44.68,25,true,false
```

Validación al cargar:

- Si un archivo no abre o le falta una columna, la carga falla y se muestra el motivo.
- Las columnas pueden venir en cualquier orden.
- Una fila con errores se **descarta** y se reporta con su número de línea; las demás se
  cargan. Se detectan: campos faltantes, números inválidos, `length` o `speed_limit` ≤ 0,
  booleanos inválidos, ids repetidos, aristas hacia vértices inexistentes y lazos.
- Se aceptan saltos de línea de Windows, líneas en blanco y el BOM que agrega Excel.

---

## Algoritmos y decisiones de diseño

| Tema | Decisión |
|---|---|
| Representación | Lista de adyacencia. Cada arista aparece en la lista de sus dos extremos. |
| Vías de un sentido | Dijkstra y A\* respetan `oneway`. Conectividad, Tarjan y Kruskal tratan la red como no dirigida (importa que el tramo exista, no el sentido). |
| Dijkstra / A\* | Comparten la misma búsqueda; A\* le suma la heurística. O((V+E) log V). |
| Heurística de A\* | Distancia euclidiana × (mínimo de peso/distancia recta entre las aristas). Nunca sobreestima, por eso A\* da el mismo costo que Dijkstra por tiempo y por distancia. |
| Ruta alternativa | Se evita el puente más pesado de la ruta óptima; si la ruta no usa puentes, su arista más pesada. |
| Tarjan | Un solo DFS con tiempos `disc` y `low`. Las aristas paralelas no cuentan como puente. O(V+E). |
| Kruskal | Orden estable por peso + Union-Find con compresión de caminos y unión por rango. O(E log E). Si la red no es conexa, el resultado es un bosque (un árbol por componente). |
| Top-k de puentes | Cada puente se cierra en una copia del grafo y se mide la parte que queda aislada. |
| Aristas cerradas | Ningún algoritmo las usa; así todo se puede recalcular durante una simulación. |

### Observaciones sobre los datos entregados

- La red **no es conexa**: los nodos **N181–N200** forman una isla de 20 nodos sin
  conexión con el resto (180 nodos). Una ruta entre ambas partes no existe y el programa
  lo indica.
- No hay puentes y hay un solo punto de articulación (**N196**).
- MST por distancia: 198 aristas, costo 8244.56 de 82005.57 (**89.95 % de ahorro**).

---

## Estructura del proyecto

```
include/                     encabezados (.h)       src/   implementación (.cpp)
├── modelo/
│   ├── Vertice.h            un punto de la red (fila de vertices.csv)
│   ├── Arista.h             una conexión (fila de aristas.csv) y el criterio de peso
│   └── Grafo.h              lista de adyacencia, cierre y reapertura de aristas
├── io/
│   ├── UtilidadesCSV.h      leer encabezados, dividir líneas, convertir números
│   └── CargadorCSV.h        arma el grafo validando cada fila
├── algoritmos/
│   ├── Conectividad.h       BFS, DFS y Tarjan
│   ├── UnionFind.h          conjuntos disjuntos
│   ├── Kruskal.h            árbol de expansión mínima
│   └── Ruteo.h              Dijkstra, A*, ruta alternativa y simulación de cierres
├── reportes/
│   ├── Formato.h            cómo se escriben vértices y aristas en los textos
│   ├── Reportes.h           críticos (top-k), conectividad y MST
│   └── ReportesRuta.h       rutas, alternativa y cierres
└── gui/
    ├── MapaGrafo.h          dibujo del grafo (MapaGrafo.cpp) y eventos del ratón (MapaGrafoEventos.cpp)
    └── VentanaPrincipal.h   construcción de la ventana (VentanaPrincipal.cpp) y botones (VentanaAcciones.cpp)

src/main.cpp                 busca y carga los CSV y abre la ventana
tests/                       una prueba por módulo
CMakeLists.txt               compilación del programa y de las pruebas
```

La lógica (`modelo`, `io`, `algoritmos`, `reportes`) no depende de FLTK: se compila como una
biblioteca aparte que usan tanto el programa como las pruebas.

---

## Compilar

### Requisitos

- **g++** con soporte de C++17 (probado con MinGW-w64 13.2, UCRT).
- **CMake** 3.15 o superior.
- **FLTK 1.4** compilado como biblioteca estática.

Para compilar FLTK 1.4.1 estático desde su código fuente:

```powershell
cmake -S fltk-1.4.1 -B fltk-1.4.1/build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release `
      -DCMAKE_INSTALL_PREFIX=C:/libs/fltk -DFLTK_BUILD_SHARED_LIBS=OFF `
      -DFLTK_BUILD_TEST=OFF -DFLTK_BUILD_EXAMPLES=OFF -DFLTK_BUILD_FLUID=OFF -DFLTK_BUILD_FLTK_OPTIONS=OFF
cmake --build fltk-1.4.1/build
cmake --install fltk-1.4.1/build
```

### CampusGrid

```powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DFLTK_DIR=C:/libs/fltk/CMake
cmake --build build
```

El `CampusGrid.exe` resultante se copia automáticamente a la raíz del proyecto, junto a los CSV.

### Pruebas

```powershell
ctest --test-dir build
```

Hay una prueba por módulo. Además de casos pequeños hechos a mano, comparan los algoritmos
contra otra forma de calcular lo mismo usando los datos reales:

- Tarjan contra fuerza bruta (quitar cada arista y cada vértice y contar componentes);
- Kruskal contra Prim;
- A\* contra Dijkstra.
