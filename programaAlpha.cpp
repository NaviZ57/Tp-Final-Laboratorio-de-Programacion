#include <iostream>
#include <vector>
#include <windows.h>
#include <cstdlib>
#include <ctime>

using namespace std;

// Dimensiones compactas para que el campo de tiro sea claro y manejable
const int ANCHO = 24;
const int ALTO = 22;

struct Entidad {
    int x;
    int y;
    int prevX;
    int prevY;
    bool activa;
};

// Estado de la nave y partida
int naveX = ANCHO / 2;
int naveY = ALTO - 2;
int prevNaveX = ANCHO / 2;
int prevNaveY = ALTO - 2;
int puntaje = 0;
int vidas = 3;
bool gameOver = false;

// Cadencias de disparo en milisegundos
DWORD cadenciaAutoMs = 500;     // 0.5 segundos (ajustable)
DWORD cadenciaManualMs = 130;   // Disparo rapido con Espacio o Enter
DWORD ultimoDisparoAuto = 0;
DWORD ultimoDisparoManual = 0;

// Tiempos de actualizacion (ms) - ajustados para fluidez y jugabilidad
DWORD intervaloMovimientoNave = 65;
DWORD intervaloBalas = 55;
DWORD intervaloEnemigos = 420;      // Caida mas lenta para poder apuntar
DWORD intervaloSpawnEnemigos = 1450;

DWORD ultimoMovNave = 0;
DWORD ultimoMovBalas = 0;
DWORD ultimoMovEnemigos = 0;
DWORD ultimoSpawnEnemigo = 0;

vector<Entidad> balas;
vector<Entidad> enemigos;

HANDLE hConsola;

void iniciarConsola() {
    hConsola = GetStdHandle(STD_OUTPUT_HANDLE);

    CONSOLE_CURSOR_INFO infoCursor;
    infoCursor.dwSize = 1;
    infoCursor.bVisible = FALSE;
    SetConsoleCursorInfo(hConsola, &infoCursor);

    COORD tamBuffer = { 120, 40 };
    SetConsoleScreenBufferSize(hConsola, tamBuffer);
}

void dispararBala() {
    if (naveY > 1) {
        balas.push_back({ naveX, naveY - 1, naveX, naveY - 1, true });
    }
}

void procesarEntrada(DWORD ahora) {
    // Movimiento en 8 direcciones con W, A, S, D
    if (ahora - ultimoMovNave >= intervaloMovimientoNave) {
        int dx = 0;
        int dy = 0;

        if (GetAsyncKeyState('W') & 0x8000) dy -= 1;
        if (GetAsyncKeyState('S') & 0x8000) dy += 1;
        if (GetAsyncKeyState('A') & 0x8000) dx -= 1;
        if (GetAsyncKeyState('D') & 0x8000) dx += 1;

        if (dx != 0 || dy != 0) {
            int nuevoX = naveX + dx;
            int nuevoY = naveY + dy;

            prevNaveX = naveX;
            prevNaveY = naveY;

            // Permite recorrer todo el interior del cuadrado (de fila 1 a ALTO - 2)
            if (nuevoX >= 1 && nuevoX <= ANCHO - 2) {
                naveX = nuevoX;
            }
            if (nuevoY >= 1 && nuevoY <= ALTO - 2) {
                naveY = nuevoY;
            }
            ultimoMovNave = ahora;
        }
    }

    // Disparo automatico cada cadenciaAutoMs (0.5s por defecto)
    if (ahora - ultimoDisparoAuto >= cadenciaAutoMs) {
        dispararBala();
        ultimoDisparoAuto = ahora;
    }

    // Disparo rapido manual con Espacio o Enter
    bool teclaRapida = (GetAsyncKeyState(VK_SPACE) & 0x8000) ||
                       (GetAsyncKeyState(VK_RETURN) & 0x8000);

    if (teclaRapida && (ahora - ultimoDisparoManual >= cadenciaManualMs)) {
        dispararBala();
        ultimoDisparoManual = ahora;
    }
}

void spawnearEnemigo(DWORD ahora) {
    if (ahora - ultimoSpawnEnemigo >= intervaloSpawnEnemigos) {
        int xAleatoria = 2 + rand() % (ANCHO - 4);

        // Evita spawnear encima de otro enemigo muy cercano arriba
        bool superpuesto = false;
        for (const auto& e : enemigos) {
            if (e.activa && e.y <= 3 && abs(e.x - xAleatoria) <= 1) {
                superpuesto = true;
                break;
            }
        }

        if (!superpuesto) {
            enemigos.push_back({ xAleatoria, 1, xAleatoria, 1, true });
            ultimoSpawnEnemigo = ahora;
        }
    }
}

bool hayColisionBalaEnemigo(const Entidad& b, const Entidad& e) {
    int minB = min(b.y, b.prevY);
    int maxB = max(b.y, b.prevY);
    int minE = min(e.y, e.prevY);
    int maxE = max(e.y, e.prevY);

    bool cruceVertical = (maxB >= minE - 1) && (minB <= maxE + 1);
    bool alineacionHorizontal = abs(b.x - e.x) <= 1;

    return cruceVertical && alineacionHorizontal;
}

bool hayColisionEnemigoJugador(const Entidad& e) {
    int minE = min(e.y, e.prevY);
    int maxE = max(e.y, e.prevY);
    int minJ = min(naveY, prevNaveY);
    int maxJ = max(naveY, prevNaveY);

    bool cruceVertical = (maxE >= minJ) && (minE <= maxJ);
    bool mismoCarrilX = (e.x == naveX) || (e.prevX == prevNaveX) || (e.x == prevNaveX);

    return cruceVertical && mismoCarrilX;
}

void actualizarJuego(DWORD ahora) {
    spawnearEnemigo(ahora);

    // Mover balas hacia arriba
    if (ahora - ultimoMovBalas >= intervaloBalas) {
        for (auto& b : balas) {
            if (!b.activa) continue;
            b.prevY = b.y;
            b.y -= 1;
            if (b.y < 1) {
                b.activa = false;
            }
        }
        ultimoMovBalas = ahora;
    }

    // Mover enemigos hacia abajo (no restan vida al llegar al final)
    if (ahora - ultimoMovEnemigos >= intervaloEnemigos) {
        for (auto& e : enemigos) {
            if (!e.activa) continue;
            e.prevX = e.x;
            e.prevY = e.y;
            e.y += 1;
            if (e.y >= ALTO - 1) {
                e.activa = false;
            }
        }
        ultimoMovEnemigos = ahora;
    }

    // Colisiones bala vs enemigo con rango continuo
    for (auto& b : balas) {
        if (!b.activa) continue;
        for (auto& e : enemigos) {
            if (!e.activa) continue;
            if (hayColisionBalaEnemigo(b, e)) {
                b.activa = false;
                e.activa = false;
                puntaje += 100;
                break;
            }
        }
    }

    // Colision enemigo vs nave (unica fuente de dano)
    for (auto& e : enemigos) {
        if (!e.activa) continue;
        if (hayColisionEnemigoJugador(e)) {
            e.activa = false;
            prevNaveX = naveX;
            prevNaveY = naveY;
            vidas--;
            if (vidas <= 0) {
                gameOver = true;
            }
        }
    }

    // Actualizar posiciones previas de la nave tras resolver colisiones
    prevNaveX = naveX;
    prevNaveY = naveY;

    // Limpiar entidades inactivas
    vector<Entidad> balasActivas;
    for (const auto& b : balas) {
        if (b.activa) balasActivas.push_back(b);
    }
    balas.swap(balasActivas);

    vector<Entidad> enemigosActivos;
    for (const auto& e : enemigos) {
        if (e.activa) enemigosActivos.push_back(e);
    }
    enemigos.swap(enemigosActivos);
}

void ponerTexto(CHAR_INFO* salida, int anchoTotal, int altoTotal, int x, int y, const char* texto, WORD atributo) {
    if (y < 0 || y >= altoTotal) return;
    for (int i = 0; texto[i] != '\0'; i++) {
        int px = x + i;
        if (px >= 0 && px < anchoTotal) {
            salida[y * anchoTotal + px].Char.AsciiChar = texto[i];
            salida[y * anchoTotal + px].Attributes = atributo;
        }
    }
}

void dibujar() {
    const int LINEAS_HUD = 4;
    const int ANCHO_TOTAL = ANCHO;
    const int ALTO_TOTAL = ALTO + LINEAS_HUD;

    CHAR_INFO salida[ANCHO_TOTAL * ALTO_TOTAL];

    for (int i = 0; i < ANCHO_TOTAL * ALTO_TOTAL; i++) {
        salida[i].Char.AsciiChar = ' ';
        salida[i].Attributes = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE;
    }

    // Marco del tablero
    for (int y = 0; y < ALTO; y++) {
        for (int x = 0; x < ANCHO; x++) {
            if (y == 0 || y == ALTO - 1 || x == 0 || x == ANCHO - 1) {
                salida[y * ANCHO_TOTAL + x].Char.AsciiChar = '#';
                salida[y * ANCHO_TOTAL + x].Attributes = FOREGROUND_BLUE | FOREGROUND_GREEN | FOREGROUND_INTENSITY;
            }
        }
    }

    // Dibujar enemigos
    for (const auto& e : enemigos) {
        if (e.activa && e.y > 0 && e.y < ALTO - 1 && e.x > 0 && e.x < ANCHO - 1) {
            salida[e.y * ANCHO_TOTAL + e.x].Char.AsciiChar = 'V';
            salida[e.y * ANCHO_TOTAL + e.x].Attributes = FOREGROUND_RED | FOREGROUND_INTENSITY;
        }
    }

    // Dibujar balas (amarillo brillante = rojo + verde + intensidad)
    for (const auto& b : balas) {
        if (b.activa && b.y > 0 && b.y < ALTO - 1 && b.x > 0 && b.x < ANCHO - 1) {
            salida[b.y * ANCHO_TOTAL + b.x].Char.AsciiChar = '|';
            salida[b.y * ANCHO_TOTAL + b.x].Attributes = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY;
        }
    }

    // Dibujar nave
    if (!gameOver && naveY > 0 && naveY < ALTO - 1 && naveX > 0 && naveX < ANCHO - 1) {
        salida[naveY * ANCHO_TOTAL + naveX].Char.AsciiChar = '^';
        salida[naveY * ANCHO_TOTAL + naveX].Attributes = FOREGROUND_GREEN | FOREGROUND_INTENSITY;
    }

    // HUD inferior sin caracteres residuales
    char hud1[64];
    snprintf(hud1, sizeof(hud1), "Puntos: %-5d Vidas: %d   ", puntaje, vidas);
    ponerTexto(salida, ANCHO_TOTAL, ALTO_TOTAL, 0, ALTO, hud1, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY);

    ponerTexto(salida, ANCHO_TOTAL, ALTO_TOTAL, 0, ALTO + 1, "WASD: 8 dir | Espacio/Enter: Rapido", FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);

    if (gameOver) {
        char hudOver[64];
        snprintf(hudOver, sizeof(hudOver), "GAME OVER - Final: %d        ", puntaje);
        ponerTexto(salida, ANCHO_TOTAL, ALTO_TOTAL, 0, ALTO + 2, hudOver, FOREGROUND_RED | FOREGROUND_INTENSITY);
    }

    COORD tamBuffer = { (SHORT)ANCHO_TOTAL, (SHORT)ALTO_TOTAL };
    COORD coordOrigen = { 0, 0 };
    SMALL_RECT rectDestino = { 0, 0, (SHORT)(ANCHO_TOTAL - 1), (SHORT)(ALTO_TOTAL - 1) };

    WriteConsoleOutput(hConsola, salida, tamBuffer, coordOrigen, &rectDestino);
}

int main() {
    srand(static_cast<unsigned int>(time(nullptr)));
    iniciarConsola();

    DWORD inicio = GetTickCount();
    ultimoDisparoAuto = inicio;
    ultimoDisparoManual = inicio;
    ultimoMovNave = inicio;
    ultimoMovBalas = inicio;
    ultimoMovEnemigos = inicio;
    ultimoSpawnEnemigo = inicio;

    while (!gameOver) {
        DWORD ahora = GetTickCount();
        procesarEntrada(ahora);
        actualizarJuego(ahora);
        dibujar();
        Sleep(16);
    }

    dibujar();
    Sleep(1500);
    return 0;
}