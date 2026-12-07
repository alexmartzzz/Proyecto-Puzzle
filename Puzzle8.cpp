// ============================================================================
// Juego 8-PUZZLE con A* (Distancia Manhattan) - Allegro 5
// Estructuras de Datos II - Proyecto Final
//
// POO: Encapsulacion (Tablero, GestorPuntuaciones), Abstraccion (ResolutorPuzzle),
//      Herencia (ResolutorAEstrella hereda de ResolutorPuzzle),
//      Polimorfismo (resolver() virtual, usado mediante puntero a la clase base).
// Estructuras de datos: arreglo (array), cola de prioridad (priority_queue),
//      tabla hash (unordered_map), vector (traza de la solucion).
// Archivos: binario "puntuaciones_8puzzle.dat" (alias, puntuacion, fecha).
// ============================================================================
#include <iostream>
#include <array>
#include <vector>
#include <queue>
#include <unordered_map>
#include <algorithm>
#include <string>
#include <cstring>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iomanip>

#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_ttf.h>

using namespace std;

// Un estado del puzzle: 9 casillas (0 = espacio vacio)
using EstadoPuzzle = array<int, 9>;

// Registro que se guarda en el archivo binario (unica estructura/archivo global)
struct RegistroPuntuacion {
    char alias[32];
    int puntuacion;
    char fecha[16];
};

const char* ARCHIVO_PUNTUACIONES = "puntuaciones_8puzzle.dat";

// ============================================================================
// Clase GestorPuntuaciones: guarda, acumula y ordena puntuaciones en archivo
// ============================================================================
class GestorPuntuaciones {
private:
    string rutaArchivo;

    // Lee todos los registros del archivo binario
    vector<RegistroPuntuacion> leerRegistros() const {
        vector<RegistroPuntuacion> lista;
        ifstream archivo(rutaArchivo, ios::binary);
        RegistroPuntuacion reg;
        while (archivo.read(reinterpret_cast<char*>(&reg), sizeof(reg))) {
            lista.push_back(reg);
        }
        return lista;
    }

    // Sobrescribe el archivo con la lista de registros
    void escribirRegistros(const vector<RegistroPuntuacion>& lista) const {
        ofstream archivo(rutaArchivo, ios::binary | ios::trunc);
        for (const auto& reg : lista) {
            archivo.write(reinterpret_cast<const char*>(&reg), sizeof(reg));
        }
    }

    // Regresa la fecha actual como texto AAAA-MM-DD
    string obtenerFechaActual() const {
        time_t ahora = time(nullptr);
        tm local{};
#ifdef _WIN32
        localtime_s(&local, &ahora);
#else
        localtime_r(&ahora, &local);
#endif
        char buffer[16];
        strftime(buffer, sizeof(buffer), "%Y-%m-%d", &local);
        return string(buffer);
    }

public:
    explicit GestorPuntuaciones(const string& ruta) : rutaArchivo(ruta) {}

    // Suma puntos al jugador (si existe) o crea un registro nuevo
    void registrarPuntos(string alias, int puntos) {
        if (alias.empty()) alias = "Jugador";
        if (alias.size() > 31) alias = alias.substr(0, 31);

        vector<RegistroPuntuacion> registros = leerRegistros();
        string fecha = obtenerFechaActual();
        bool encontrado = false;

        for (auto& reg : registros) {
            if (alias == reg.alias) {
                reg.puntuacion += puntos;
                strncpy_s(reg.fecha, fecha.c_str(), 15);
                reg.fecha[15] = '\0';
                encontrado = true;
                break;
            }
        }
        if (!encontrado) {
            RegistroPuntuacion nuevo{};
            strncpy_s(nuevo.alias, alias.c_str(), 31);
            nuevo.puntuacion = puntos;
            strncpy_s(nuevo.fecha, fecha.c_str(), 15);
            registros.push_back(nuevo);
        }
        escribirRegistros(registros);
    }

    // Imprime en consola el reporte ordenado de mayor a menor puntuacion
    void mostrarRanking() const {
        vector<RegistroPuntuacion> registros = leerRegistros();
        sort(registros.begin(), registros.end(),
            [](const RegistroPuntuacion& a, const RegistroPuntuacion& b) {
                return a.puntuacion > b.puntuacion;
            });

        cout << "\n======== RANKING DE PUNTUACIONES ========\n";
        if (registros.empty()) {
            cout << "No hay puntuaciones registradas.\n";
        }
        for (size_t i = 0; i < registros.size(); i++) {
            cout << left << setw(5) << (i + 1) << setw(25) << registros[i].alias
                << setw(10) << registros[i].puntuacion << registros[i].fecha << "\n";
        }
        cout << "=========================================\n\n";
    }
};

// ============================================================================
// Clase Tablero: estado del juego, reglas, heuristica y dibujo
// ============================================================================
class Tablero {
private:
    EstadoPuzzle fichas;
    EstadoPuzzle meta;
    int casillaResaltada; // Casilla sugerida por A* (-1 = ninguna)

    // Medidas del tablero en pantalla
    static const int INICIO_X = 85;
    static const int INICIO_Y = 125;
    static const int TAM = 155;

public:
    // Constructor: tablero casi resuelto y meta clasica
    Tablero() {
        meta = { 1, 2, 3, 4, 5, 6, 7, 8, 0 };
        fichas = { 1, 2, 3, 4, 5, 6, 7, 0, 8 };
        casillaResaltada = -1;
    }

    // Busca la posicion del espacio vacio en un estado
    static int buscarVacio(const EstadoPuzzle& estado) {
        for (int i = 0; i < 9; i++) {
            if (estado[i] == 0) return i;
        }
        return -1;
    }

    // Verifica que el estado tenga los numeros 0..8 sin repetir
    static bool esEstadoValido(const EstadoPuzzle& estado) {
        array<bool, 9> vistos{};
        for (int v : estado) {
            if (v < 0 || v > 8 || vistos[v]) return false;
            vistos[v] = true;
        }
        return true;
    }

    // Cuenta inversiones (ignorando el vacio) para saber si hay solucion
    static int contarInversiones(const EstadoPuzzle& e) {
        int inv = 0;
        for (int i = 0; i < 9; i++) {
            for (int j = i + 1; j < 9; j++) {
                if (e[i] != 0 && e[j] != 0 && e[i] > e[j]) inv++;
            }
        }
        return inv;
    }

    // Dos estados se pueden resolver entre si si tienen la misma paridad
    static bool esResoluble(const EstadoPuzzle& inicio, const EstadoPuzzle& objetivo) {
        return contarInversiones(inicio) % 2 == contarInversiones(objetivo) % 2;
    }

    // Heuristica h(n): suma de distancias Manhattan de cada ficha a su meta
    static int distanciaManhattan(const EstadoPuzzle& estado, const EstadoPuzzle& objetivo) {
        int total = 0;
        for (int i = 0; i < 9; i++) {
            if (estado[i] == 0) continue;
            for (int m = 0; m < 9; m++) {
                if (objetivo[m] == estado[i]) {
                    total += abs(i / 3 - m / 3) + abs(i % 3 - m % 3);
                }
            }
        }
        return total;
    }

    // Getters y setters
    EstadoPuzzle obtenerFichas() const { return fichas; }
    EstadoPuzzle obtenerMeta() const { return meta; }
    void establecerFichas(const EstadoPuzzle& e) { fichas = e; casillaResaltada = -1; }
    void establecerMeta(const EstadoPuzzle& m) { meta = m; }
    void establecerResaltada(int indice) { casillaResaltada = indice; }
    bool estaResuelto() const { return fichas == meta; }

    // Mezcla el tablero con movimientos legales desde la meta (siempre resoluble)
    void mezclar(int pasos) {
        do {
            fichas = meta;
            for (int p = 0; p < pasos; p++) {
                int vacio = buscarVacio(fichas);
                vector<int> vecinos;
                if (vacio / 3 > 0) vecinos.push_back(vacio - 3);
                if (vacio / 3 < 2) vecinos.push_back(vacio + 3);
                if (vacio % 3 > 0) vecinos.push_back(vacio - 1);
                if (vacio % 3 < 2) vecinos.push_back(vacio + 1);
                swap(fichas[vacio], fichas[vecinos[rand() % vecinos.size()]]);
            }
        } while (fichas == meta);
        casillaResaltada = -1;
    }

    // Mueve la ficha de 'posicion' solo si esta junto al espacio vacio
    bool moverFicha(int posicion) {
        if (posicion < 0 || posicion >= 9) return false;
        int vacio = buscarVacio(fichas);
        int distancia = abs(posicion / 3 - vacio / 3) + abs(posicion % 3 - vacio % 3);
        if (distancia != 1) return false;
        swap(fichas[posicion], fichas[vacio]);
        casillaResaltada = -1;
        return true;
    }

    // Convierte un clic (x, y) en la posicion 0..8 del tablero (-1 si fuera)
    int obtenerIndiceDesdeCoordenadas(int mx, int my) const {
        if (mx < INICIO_X || mx >= INICIO_X + 3 * TAM ||
            my < INICIO_Y || my >= INICIO_Y + 3 * TAM) return -1;
        return ((my - INICIO_Y) / TAM) * 3 + (mx - INICIO_X) / TAM;
    }

    // Dibuja el tablero y la vista previa de la meta
    void dibujar(ALLEGRO_FONT* fuenteGrande, ALLEGRO_FONT* fuentePequena) const {
        for (int i = 0; i < 9; i++) {
            int x = INICIO_X + (i % 3) * TAM;
            int y = INICIO_Y + (i / 3) * TAM;
            bool resaltada = (i == casillaResaltada);

            if (fichas[i] == 0) {
                al_draw_filled_rectangle(x, y, x + TAM, y + TAM, al_map_rgb(15, 20, 26));
            }
            else {
                al_draw_filled_rectangle(x, y, x + TAM, y + TAM,
                    resaltada ? al_map_rgb(235, 175, 50) : al_map_rgb(104, 155, 173));
                al_draw_text(fuenteGrande, al_map_rgb(214, 244, 255),
                    x + TAM / 2.0f, y + TAM / 2.0f - al_get_font_line_height(fuenteGrande) / 2.0f,
                    ALLEGRO_ALIGN_CENTRE, to_string(fichas[i]).c_str());
            }
            al_draw_rectangle(x, y, x + TAM, y + TAM,
                resaltada ? al_map_rgb(255, 220, 110) : al_map_rgb(182, 191, 194),
                resaltada ? 5.0f : 3.0f);
        }

        // Vista previa de la meta
        const int mx0 = 595, my0 = 140, mt = 46;
        al_draw_text(fuentePequena, al_map_rgb(200, 225, 235), mx0 + 1.5f * mt, my0 - 26,
            ALLEGRO_ALIGN_CENTRE, "META OBJETIVO");
        for (int i = 0; i < 9; i++) {
            int x = mx0 + (i % 3) * mt;
            int y = my0 + (i / 3) * mt;
            al_draw_filled_rectangle(x, y, x + mt, y + mt,
                meta[i] == 0 ? al_map_rgb(15, 20, 26) : al_map_rgb(68, 108, 124));
            al_draw_rectangle(x, y, x + mt, y + mt, al_map_rgb(150, 165, 175), 1.5f);
            if (meta[i] != 0) {
                al_draw_text(fuentePequena, al_map_rgb(240, 250, 255), x + mt / 2.0f,
                    y + mt / 2.0f - al_get_font_line_height(fuentePequena) / 2.0f,
                    ALLEGRO_ALIGN_CENTRE, to_string(meta[i]).c_str());
            }
        }
    }
};

// ============================================================================
// Clase base abstracta ResolutorPuzzle (Abstraccion)
// ============================================================================
class ResolutorPuzzle {
protected:
    int limiteNodos; // Limite de nodos expandidos (controla el crecimiento exponencial)

    // Genera los estados que resultan de mover el vacio arriba/abajo/izq/der
    vector<EstadoPuzzle> generarSucesores(const EstadoPuzzle& actual) const {
        vector<EstadoPuzzle> sucesores;
        int vacio = Tablero::buscarVacio(actual);
        int fila = vacio / 3, col = vacio % 3;
        const int df[4] = { -1, 1, 0, 0 };
        const int dc[4] = { 0, 0, -1, 1 };

        for (int d = 0; d < 4; d++) {
            int nf = fila + df[d], nc = col + dc[d];
            if (nf >= 0 && nf < 3 && nc >= 0 && nc < 3) {
                EstadoPuzzle siguiente = actual;
                swap(siguiente[vacio], siguiente[nf * 3 + nc]);
                sucesores.push_back(siguiente);
            }
        }
        return sucesores;
    }

public:
    explicit ResolutorPuzzle(int limite = 60000) : limiteNodos(limite) {}
    virtual ~ResolutorPuzzle() = default;

    // Metodo polimorfico: llena 'traza' con los estados de inicio a meta
    virtual bool resolver(const EstadoPuzzle& inicio, const EstadoPuzzle& meta,
        vector<EstadoPuzzle>& traza) = 0;

    // Sugiere la ficha a mover: el primer paso de la traza (usa resolver polimorfico)
    bool sugerirMovimiento(const EstadoPuzzle& actual, const EstadoPuzzle& meta, int& casilla) {
        vector<EstadoPuzzle> traza;
        if (!resolver(actual, meta, traza) || traza.size() < 2) return false;

        int vacioActual = Tablero::buscarVacio(actual);
        for (int i = 0; i < 9; i++) {
            if (actual[i] != traza[1][i] && i != vacioActual) {
                casilla = i;
                return true;
            }
        }
        return false;
    }
};

// ============================================================================
// Clase ResolutorAEstrella (Herencia): A* con distancia Manhattan
// ============================================================================
class ResolutorAEstrella : public ResolutorPuzzle {
private:
    // Nodo de la cola de prioridad: f(n) = g(n) + h(n)
    struct Nodo {
        EstadoPuzzle estado;
        int g, f;
        bool operator>(const Nodo& otro) const { return f > otro.f; }
    };

    // Convierte un estado en un numero unico (llave para las tablas hash)
    static int clave(const EstadoPuzzle& e) {
        int k = 0;
        for (int v : e) k = k * 10 + v;
        return k;
    }

public:
    explicit ResolutorAEstrella(int limite = 60000) : ResolutorPuzzle(limite) {}

    // Implementacion de A*: siempre expande el nodo con menor f(n)
    bool resolver(const EstadoPuzzle& inicio, const EstadoPuzzle& meta,
        vector<EstadoPuzzle>& traza) override {
        traza.clear();
        if (!Tablero::esResoluble(inicio, meta)) return false;

        priority_queue<Nodo, vector<Nodo>, greater<Nodo>> abierta;
        unordered_map<int, int> mejorG;              // costo g por estado
        unordered_map<int, int> padre;               // estado padre (para la traza)
        unordered_map<int, EstadoPuzzle> estados;    // llave -> estado

        int claveInicio = clave(inicio), claveMeta = clave(meta);
        abierta.push({ inicio, 0, Tablero::distanciaManhattan(inicio, meta) });
        mejorG[claveInicio] = 0;
        estados[claveInicio] = inicio;

        int expandidos = 0;
        while (!abierta.empty() && expandidos < limiteNodos) {
            Nodo actual = abierta.top();
            abierta.pop();
            int claveActual = clave(actual.estado);

            if (actual.g > mejorG[claveActual]) continue; // entrada obsoleta

            if (claveActual == claveMeta) {
                // Reconstruir la traza desde la meta hasta el inicio
                for (int c = claveActual; c != claveInicio; c = padre[c]) {
                    traza.push_back(estados[c]);
                }
                traza.push_back(inicio);
                reverse(traza.begin(), traza.end());
                return true;
            }

            expandidos++;
            for (const auto& suc : generarSucesores(actual.estado)) {
                int claveSuc = clave(suc);
                int nuevoG = actual.g + 1;
                if (!mejorG.count(claveSuc) || nuevoG < mejorG[claveSuc]) {
                    mejorG[claveSuc] = nuevoG;
                    padre[claveSuc] = claveActual;
                    estados[claveSuc] = suc;
                    abierta.push({ suc, nuevoG, nuevoG + Tablero::distanciaManhattan(suc, meta) });
                }
            }
        }
        return false;
    }
};

// ============================================================================
// Boton de la interfaz
// ============================================================================
struct BotonUI {
    int x1, y1, x2, y2;
    string etiqueta;

    // Indica si el clic (mx, my) cae dentro del boton
    bool contiene(int mx, int my) const {
        return mx >= x1 && mx <= x2 && my >= y1 && my <= y2;
    }

    // Dibuja el boton (resaltado si esta activo)
    void dibujar(ALLEGRO_FONT* fuente, bool activo) const {
        al_draw_filled_rectangle(x1, y1, x2, y2,
            activo ? al_map_rgb(46, 134, 171) : al_map_rgb(38, 50, 62));
        al_draw_rectangle(x1, y1, x2, y2,
            activo ? al_map_rgb(160, 225, 250) : al_map_rgb(130, 150, 165), 2.0f);
        al_draw_text(fuente, al_map_rgb(245, 250, 255), (x1 + x2) / 2.0f,
            (y1 + y2) / 2.0f - al_get_font_line_height(fuente) / 2.0f,
            ALLEGRO_ALIGN_CENTRE, etiqueta.c_str());
    }
};

// Lee de consola 9 numeros (0-8 sin repetir). Regresa false si la captura es invalida
bool leerEstadoConsola(const string& titulo, EstadoPuzzle& salida) {
    cout << "\n--- " << titulo << " ---\n";
    cout << "Ingrese 9 numeros (0 = vacio) separados por espacios. Ej: 1 2 3 4 5 6 7 0 8\n> ";
    EstadoPuzzle lectura{};
    for (int i = 0; i < 9; i++) {
        if (!(cin >> lectura[i])) {
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "Entrada invalida. Se conserva el valor anterior.\n";
            return false;
        }
    }
    cin.ignore(10000, '\n');
    if (!Tablero::esEstadoValido(lectura)) {
        cout << "Deben ser los digitos 0 al 8 sin repetir. Se conserva el valor anterior.\n";
        return false;
    }
    salida = lectura;
    return true;
}

// Inicia un juego nuevo: meta clasica y tablero mezclado segun el nivel
void iniciarJuegoNuevo(Tablero& tablero, int nivel) {
    tablero.establecerMeta({ 1, 2, 3, 4, 5, 6, 7, 8, 0 });
    tablero.mezclar(nivel == 1 ? 15 : 30);
}

// ============================================================================
// Programa principal
// ============================================================================
int main() {
    srand(static_cast<unsigned>(time(nullptr)));

    if (!al_init() || !al_init_primitives_addon() || !al_install_mouse()) {
        cout << "Error al iniciar Allegro." << endl;
        return -1;
    }
    al_init_font_addon();
    al_init_ttf_addon();

    const int ANCHO = 900, ALTO = 720;
    ALLEGRO_DISPLAY* ventana = al_create_display(ANCHO, ALTO);
    if (!ventana) {
        cout << "Error al crear la ventana." << endl;
        return -1;
    }

    // Fuentes (si no se encuentra la TTF se usa la fuente interna de Allegro)
    ALLEGRO_FONT* fuenteTitulo = al_load_ttf_font("C:/Windows/Fonts/comic.ttf", 34, 0);
    ALLEGRO_FONT* fuenteGrande = al_load_ttf_font("C:/Windows/Fonts/comic.ttf", 78, 0);
    ALLEGRO_FONT* fuenteUI = al_load_ttf_font("C:/Windows/Fonts/comic.ttf", 18, 0);
    if (!fuenteTitulo) fuenteTitulo = al_create_builtin_font();
    if (!fuenteGrande) fuenteGrande = al_create_builtin_font();
    if (!fuenteUI) fuenteUI = al_create_builtin_font();

    ALLEGRO_EVENT_QUEUE* eventos = al_create_event_queue();
    al_register_event_source(eventos, al_get_display_event_source(ventana));
    al_register_event_source(eventos, al_get_mouse_event_source());

    Tablero tablero;
    ResolutorAEstrella aEstrella(60000);
    ResolutorPuzzle* resolutor = &aEstrella; // Polimorfismo: puntero a la clase base
    GestorPuntuaciones puntuaciones(ARCHIVO_PUNTUACIONES);

    const int LIMITE_MOVIMIENTOS_NIVEL2 = 40; // Nivel 2: maximo de movimientos
    bool modoManual = true;
    int nivel = 1;
    int movimientos = 0;
    bool puntosGuardados = false;
    string mensaje = "Modo Manual | Nivel 1: haz clic en una ficha junto al hueco.";

    // Traza paso a paso (Modo Inteligente)
    vector<EstadoPuzzle> traza;
    size_t pasoActual = 0;
    bool trazaLista = false;

    iniciarJuegoNuevo(tablero, nivel);

    BotonUI btnManual{ 595, 325, 860, 365, "Modo Manual" };
    BotonUI btnInteligente{ 595, 375, 860, 415, "Modo Inteligente" };
    BotonUI btnNivel{ 595, 425, 860, 465, "Nivel: 1" };
    BotonUI btnAleatorio{ 595, 475, 860, 515, "Nuevo Aleatorio" };
    BotonUI btnSugerir{ 595, 525, 860, 565, "Sugerir (A*)" };
    BotonUI btnPaso{ 595, 575, 860, 615, "Paso Siguiente" };
    BotonUI btnRanking{ 595, 625, 860, 665, "Ver Ranking" };

    bool jugando = true;
    while (jugando) {
        // ---------- Dibujo ----------
        al_clear_to_color(al_map_rgb(12, 16, 22));
        al_draw_text(fuenteTitulo, al_map_rgb(255, 255, 255), ANCHO / 2.0f, 18,
            ALLEGRO_ALIGN_CENTRE, "Juego 8-PUZZLE (A* / Manhattan)");
        tablero.dibujar(fuenteGrande, fuenteUI);

        btnManual.dibujar(fuenteUI, modoManual);
        btnInteligente.dibujar(fuenteUI, !modoManual);
        btnNivel.dibujar(fuenteUI, nivel == 2);
        btnAleatorio.dibujar(fuenteUI, false);
        btnSugerir.dibujar(fuenteUI, false);
        btnPaso.dibujar(fuenteUI, trazaLista);
        btnRanking.dibujar(fuenteUI, false);

        string info = "Movimientos: " + to_string(movimientos) + "   |   h(n): " +
            to_string(Tablero::distanciaManhattan(tablero.obtenerFichas(), tablero.obtenerMeta()));
        if (nivel == 2 && modoManual) info += "   |   Limite: " + to_string(LIMITE_MOVIMIENTOS_NIVEL2);
        al_draw_text(fuenteUI, al_map_rgb(175, 215, 235), 85, 605, ALLEGRO_ALIGN_LEFT, info.c_str());
        al_draw_text(fuenteUI, al_map_rgb(245, 215, 110), 85, 638, ALLEGRO_ALIGN_LEFT, mensaje.c_str());
        if (trazaLista) {
            string t = "Traza A*: paso " + to_string(pasoActual) + " de " + to_string(traza.size() - 1);
            al_draw_text(fuenteUI, al_map_rgb(120, 235, 165), 85, 668, ALLEGRO_ALIGN_LEFT, t.c_str());
        }
        al_flip_display();

        // ---------- Eventos ----------
        ALLEGRO_EVENT ev;
        al_wait_for_event(eventos, &ev);

        if (ev.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
            jugando = false;
            continue;
        }
        if (ev.type != ALLEGRO_EVENT_MOUSE_BUTTON_DOWN) continue;

        int mx = ev.mouse.x, my = ev.mouse.y;

        if (btnManual.contiene(mx, my)) {
            // Modo manual: juego nuevo con meta clasica
            modoManual = true;
            trazaLista = false;
            iniciarJuegoNuevo(tablero, nivel);
            movimientos = 0;
            puntosGuardados = false;
            mensaje = "Modo Manual activado.";

        }
        else if (btnInteligente.contiene(mx, my)) {
            // Modo inteligente: el usuario define inicio y meta por consola
            modoManual = false;
            trazaLista = false;
            traza.clear();
            EstadoPuzzle inicio = tablero.obtenerFichas();
            EstadoPuzzle meta = tablero.obtenerMeta();
            leerEstadoConsola("PUNTO DE INICIO", inicio);
            leerEstadoConsola("META OBJETIVO", meta);
            tablero.establecerMeta(meta);
            tablero.establecerFichas(inicio);
            movimientos = 0;

            if (resolutor->resolver(inicio, meta, traza)) {
                pasoActual = 0;
                trazaLista = true;
                mensaje = "Traza de " + to_string(traza.size() - 1) + " pasos. Usa 'Paso Siguiente'.";
            }
            else {
                mensaje = "No hay solucion para ese inicio y meta.";
            }

        }
        else if (btnNivel.contiene(mx, my)) {
            // Cambia de nivel y crea un juego nuevo
            nivel = (nivel == 1) ? 2 : 1;
            btnNivel.etiqueta = "Nivel: " + to_string(nivel);
            modoManual = true;
            trazaLista = false;
            iniciarJuegoNuevo(tablero, nivel);
            movimientos = 0;
            puntosGuardados = false;
            mensaje = (nivel == 1) ? "Nivel 1: sin limite de movimientos."
                : "Nivel 2: mezcla mayor, limite de 40 movimientos, puntos x2.";

        }
        else if (btnAleatorio.contiene(mx, my)) {
            // Nuevo juego aleatorio
            modoManual = true;
            trazaLista = false;
            iniciarJuegoNuevo(tablero, nivel);
            movimientos = 0;
            puntosGuardados = false;
            mensaje = "Nuevo juego aleatorio creado.";

        }
        else if (btnSugerir.contiene(mx, my)) {
            // Sugerencia de movimiento con A*
            int casilla = -1;
            if (tablero.estaResuelto()) {
                mensaje = "El tablero ya esta resuelto.";
            }
            else if (resolutor->sugerirMovimiento(tablero.obtenerFichas(), tablero.obtenerMeta(), casilla)) {
                tablero.establecerResaltada(casilla);
                mensaje = "A* sugiere mover la ficha resaltada.";
            }
            else {
                mensaje = "No se encontro sugerencia.";
            }

        }
        else if (btnPaso.contiene(mx, my)) {
            // Ejecuta un paso de la traza calculada
            if (!trazaLista) {
                mensaje = "Primero activa 'Modo Inteligente'.";
            }
            else if (pasoActual + 1 < traza.size()) {
                pasoActual++;
                tablero.establecerFichas(traza[pasoActual]);
                movimientos++;
                mensaje = (pasoActual + 1 == traza.size()) ? "Traza completada. Meta alcanzada."
                    : "Ejecutando traza A*.";
            }
            else {
                mensaje = "Traza completada. Meta alcanzada.";
            }

        }
        else if (btnRanking.contiene(mx, my)) {
            // Reporte ordenado de puntuaciones
            puntuaciones.mostrarRanking();
            mensaje = "Ranking impreso en la consola.";

        }
        else if (modoManual) {
            // Clic sobre una ficha del tablero
            int pos = tablero.obtenerIndiceDesdeCoordenadas(mx, my);
            if (pos != -1 && !puntosGuardados && tablero.moverFicha(pos)) {
                movimientos++;
                mensaje = "Movimiento realizado.";

                if (tablero.estaResuelto()) {
                    puntosGuardados = true;
                    int puntos = max(100, 1000 - movimientos * 15) * nivel;
                    cout << "\nPuzzle resuelto en " << movimientos << " movimientos. Puntos: " << puntos << "\n";
                    cout << "Ingrese su alias: ";
                    string alias;
                    getline(cin, alias);
                    puntuaciones.registrarPuntos(alias, puntos);
                    mensaje = "Resuelto! +" + to_string(puntos) + " pts guardados.";
                }
                else if (nivel == 2 && movimientos >= LIMITE_MOVIMIENTOS_NIVEL2) {
                    iniciarJuegoNuevo(tablero, nivel);
                    movimientos = 0;
                    mensaje = "Limite de movimientos alcanzado. Nuevo juego.";
                }
            }
        }
    }

    al_destroy_font(fuenteTitulo);
    al_destroy_font(fuenteGrande);
    al_destroy_font(fuenteUI);
    al_destroy_event_queue(eventos);
    al_destroy_display(ventana);
    return 0;
}