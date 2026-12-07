#include <iostream>
#include <array>
#include <string>
#include <cmath>

#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_ttf.h>

using namespace std;

// Clase que controla el tablero del juego
class Tablero {
private:
    // Arreglo que almacena las 9 posiciones
    array<int, 9> fichas;

    // Medidas y posicion del tablero
    const int inicioX = 115;
    const int inicioY = 145;
    const int tamanoCasilla = 190;

public:

    // Constructor: inicializa el tablero
    Tablero() {
        fichas = {
            1, 2, 3,
            4, 5, 6,
            7, 0, 8
        };
    }

    // Dibuja todas las casillas del tablero
    void dibujar(ALLEGRO_FONT* fuente) {

        for (int i = 0; i < 9; i++) {

            int fila = i / 3;
            int columna = i % 3;

            int x = inicioX + columna * tamanoCasilla;
            int y = inicioY + fila * tamanoCasilla;

            // Dibujar el fondo de cada casilla
            if (fichas[i] == 0) {
                al_draw_filled_rectangle(
                    x, y,
                    x + tamanoCasilla, y + tamanoCasilla,
                    al_map_rgb(0, 0, 0)
                );
            }
            else {
                al_draw_filled_rectangle(
                    x, y,
                    x + tamanoCasilla, y + tamanoCasilla,
                    al_map_rgb(104, 155, 173)
                );

                // Convertir el numero a texto
                string numero = to_string(fichas[i]);

                // Centrar el numero horizontal y verticalmente en la casilla
                float centroX = x + tamanoCasilla / 2.0f;
                float centroY = y + tamanoCasilla / 2.0f - al_get_font_line_height(fuente) / 2.0f;

                al_draw_text(
                    fuente,
                    al_map_rgb(214, 244, 255),
                    centroX,
                    centroY,
                    ALLEGRO_ALIGN_CENTRE,
                    numero.c_str()
                );
            }

            // Dibujar el borde de la casilla
            al_draw_rectangle(
                x, y,
                x + tamanoCasilla, y + tamanoCasilla,
                al_map_rgb(182, 191, 194),
                3
            );
        }
    }

    // Intenta mover una ficha seleccionada
    bool moverFicha(int posicion) {

        if (posicion < 0 || posicion >= 9) {
            return false;
        }

        // Buscar la posicion del espacio vacio
        int vacio = -1;

        for (int i = 0; i < 9; i++) {
            if (fichas[i] == 0) {
                vacio = i;
                break;
            }
        }

        // Obtener fila y columna de ambas posiciones
        int filaFicha = posicion / 3;
        int columnaFicha = posicion % 3;

        int filaVacio = vacio / 3;
        int columnaVacio = vacio % 3;

        // Calcular la distancia entre las posiciones
        int distancia =
            abs(filaFicha - filaVacio) +
            abs(columnaFicha - columnaVacio);

        // Solamente se permite mover fichas adyacentes
        if (distancia == 1) {

            swap(fichas[posicion], fichas[vacio]);

            return true;
        }

        return false;
    }

};

// Funcion principal
int main() {

    // Inicializar Allegro
    if (!al_init()) {
        cout << "Error al iniciar Allegro." << endl;
        return -1;
    }

    // Inicializar complementos graficos
    al_init_primitives_addon();
    al_init_font_addon();

    if (!al_init_ttf_addon()) {
        cout << "Error al iniciar TTF." << endl;
        return -1;
    }

    // Instalar el mouse
    if (!al_install_mouse()) {
        cout << "Error al instalar el mouse." << endl;
        return -1;
    }

    // Crear ventana
    ALLEGRO_DISPLAY* ventana = al_create_display(800, 800);

    if (!ventana) {
        cout << "Error al crear la ventana." << endl;
        return -1;
    }

    // Cargar fuente redonda de Windows mas grande para los numeros
    ALLEGRO_FONT* fuente = al_load_ttf_font(
        "C:/Windows/Fonts/comic.ttf",
        95,
        0
    );

    if (!fuente) {
        cout << "No se pudo cargar la fuente." << endl;
        al_destroy_display(ventana);
        return -1;
    }

    // Crear cola de eventos
    ALLEGRO_EVENT_QUEUE* eventos = al_create_event_queue();

    al_register_event_source(
        eventos,
        al_get_display_event_source(ventana)
    );

    al_register_event_source(
        eventos,
        al_get_mouse_event_source()
    );

    // Crear el tablero
    Tablero tablero;

    bool jugando = true;

    while (jugando) {

        // Dibujar fondo
        al_clear_to_color(al_map_rgb(0, 0, 0));

        // Dibujar titulo centrado en la ventana de 800 px
        al_draw_text(
            fuente,
            al_map_rgb(255, 255, 255),
            400, 15,
            ALLEGRO_ALIGN_CENTRE,
            "Juego 8-PUZZLE"
        );

        // Dibujar tablero
        tablero.dibujar(fuente);

        // Mostrar los dibujos en pantalla
        al_flip_display();

        // Esperar un evento
        ALLEGRO_EVENT evento;

        al_wait_for_event(eventos, &evento);

        // Si se cierra la ventana
        if (evento.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
            jugando = false;
        }

        // Si se hace clic con el mouse
        if (evento.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN) {

            int x = evento.mouse.x;
            int y = evento.mouse.y;

            // El tablero mide 3 * 190 = 570 px desde (115, 145) hasta (685, 715)
            if (x >= 115 && x < 685 &&
                y >= 145 && y < 715) {

                int columna = (x - 115) / 190;
                int fila = (y - 145) / 190;

                int posicion = fila * 3 + columna;

                tablero.moverFicha(posicion);
            }
        }
    }

    // Liberar memoria y cerrar Allegro
    al_destroy_event_queue(eventos);
    al_destroy_font(fuente);
    al_destroy_display(ventana);

    return 0;
}