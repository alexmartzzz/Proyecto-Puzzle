8-PUZZLE CON A* (DISTANCIA MANHATTAN)

Proyecto final de Estructuras de Datos II
Universidad Autonoma de Aguascalientes
Carrera: Ingenieria en Sistemas Computacionales
Semestre: 3    Grupo: C
Profesor: Eduardo Serna-Perez


INTEGRANTES

- Fernando Vicente Munoz
- Alejandro Martinez Esparza


DESCRIPCION

Juego 8-puzzle en C++ con interfaz grafica en Allegro 5.

- Modo manual: mover fichas con el raton, crear un juego aleatorio y pedir
  una sugerencia de movimiento calculada con A*.
- Modo inteligente: el usuario define el inicio y la meta, y el programa
  muestra paso a paso la solucion mas corta calculada con A*.
- Dos niveles de dificultad.
- Puntuaciones guardadas en un archivo binario, con ranking ordenado de
  mayor a menor y puntos acumulados por alias.


REQUISITOS DEL SISTEMA

- Windows 10 u 11 (tambien compila en Linux y macOS).
- Compilador de C++11 o superior (g++/MinGW, Visual Studio o el IDE usado
  en clase).
- Biblioteca Allegro 5 con los complementos primitives, font y ttf.
- Fuente C:/Windows/Fonts/comic.ttf (opcional; si no existe se usa la
  fuente interna de Allegro).


COMPILAR Y EJECUTAR

Con g++ y pkg-config (MSYS2/MinGW, Linux, macOS):

  g++ puzzle8.cpp -o puzzle8 $(pkg-config --cflags --libs allegro-5 allegro_primitives-5 allegro_font-5 allegro_ttf-5)
  ./puzzle8

Con Visual Studio: instalar Allegro 5 con NuGet (paquete Allegro) o
configurar las rutas de include y lib, agregar puzzle8.cpp al proyecto y
compilar.

Con otro IDE: enlazar las bibliotecas allegro, allegro_primitives,
allegro_font y allegro_ttf.

Al ejecutar se abre la ventana del juego y una consola. La consola se usa
para capturar el inicio y la meta del modo inteligente, el alias del
jugador y para mostrar el ranking.


ARCHIVOS

- puzzle8.cpp: codigo fuente completo.
- Documentacion_Proyecto_8Puzzle.pdf: portada, resumen, temas
  investigados, bitacora, conclusiones y referencias.
- Manual_de_Usuario_8Puzzle.pdf: manual de usuario.
- Alcance_y_Reglas_por_Nivel.pdf: reglas y alcance de cada nivel.
- puntuaciones_8puzzle.dat: se crea automaticamente al guardar la primera
  puntuacion.


ORGANIZACION DEL CODIGO

- Tablero: estado, reglas, heuristica Manhattan y dibujo.
- ResolutorPuzzle (clase abstracta) y ResolutorAEstrella: herencia y
  polimorfismo.
- GestorPuntuaciones: archivo binario, acumulacion por alias y ranking.
- Estructuras de datos: array, vector, priority_queue y unordered_map.
