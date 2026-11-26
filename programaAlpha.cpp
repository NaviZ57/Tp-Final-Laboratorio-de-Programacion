#include <iostream>
#include <vector>
#include <windows.h>
#include <cstdlib>
#include <ctime>

using namespace std;

// Dimensiones del tablero en consola
const int ANCHO = 44;
const int ALTO = 26;

struct Entidad {
    int x;
    int y;
    bool activa;
};

// Estado de la nave y partida
int naveX = ANCHO / 2;
int naveY = ALTO - 3;
int puntaje = 0;
int vidas = 3;
bool gameOver = false;

// Cadencias de disparo en milisegundos
DWORD cadenciaAutoMs = 500;     // 0.5 segundos (ajustable)
DWORD cadenciaManualMs = 150;   // Disparo rápido con Espacio o Enter
DWORD ultimoDisparoAuto = 0;
DWORD ultimoDisparoManual = 0;

// Tiempos de actualización (ms)
DWORD intervaloMovimientoNave = 55;
DWORD intervaloBalas = 45;
DWORD intervaloEnemigos = 180;
DWORD intervaloSpawnEnemigos = 900;

DWORD ultimoMovNave = 0;
DWORD ultimoMovBalas = 0;
DWORD ultimoMovEnemigos = 0;
DWORD ultimoSpawnEnemigo = 0;

vector<Entidad> balas;
vector<Entidad> enemigos;

void ocultarCursor() {
    HANDLE consola = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO infoCursor;
    infoCursor.dwSize = 1;
    infoCursor.bVisible = FALSE;
    SetConsoleCursorInfo(consola, &infoCursor);
}

void moverCursorArriba() {
    COORD coord = {0, 0};
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), coord);
}

void dispararBala() {
    if (naveY > 1) {
        balas.push_back({naveX, naveY - 1, true});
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

            // Limites del area jugable (dejando margen para bordes)
            if (nuevoX >= 1 && nuevoX <= ANCHO - 2) {
                naveX = nuevoX;
            }
            if (nuevoY >= ALTO / 2 && nuevoY <= ALTO - 2) {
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
        int xAleatoria = 1 + rand() % (ANCHO - 2);
        enemigos.push_back({xAleatoria, 1, true});
        ultimoSpawnEnemigo = ahora;
    }
}

void actualizarJuego(DWORD ahora) {
    spawnearEnemigo(ahora);

    // Mover balas hacia arriba
    if (ahora - ultimoMovBalas >= intervaloBalas) {
        for (auto& b : balas) {
            if (!b.activa) continue;
            b.y -= 1;
            if (b.y < 1) {
                b.activa = false;
            }
        }
        ultimoMovBalas = ahora;
    }

    // Mover enemigos hacia abajo
    if (ahora - ultimoMovEnemigos >= intervaloEnemigos) {
        for (auto& e : enemigos) {
            if (!e.activa) continue;
            e.y += 1;
            if (e.y >= ALTO - 1) {
                e.activa = false;
                vidas--;
                if (vidas <= 0) {
                    gameOver = true;
                }
            }
        }
        ultimoMovEnemigos = ahora;
    }

    // Colisiones bala vs enemigo
    for (auto& b : balas) {
        if (!b.activa) continue;
        for (auto& e : enemigos) {
            if (!e.activa) continue;
            if (b.x == e.x && (b.y == e.y || b.y == e.y + 1)) {
                b.activa = false;
                e.activa = false;
                puntaje += 100;
                break;
            }
        }
    }

    // Colision enemigo vs nave
    for (auto& e : enemigos) {
        if (!e.activa) continue;
        if (e.x == naveX && e.y == naveY) {
            e.activa = false;
            vidas--;
            if (vidas <= 0) {
                gameOver = true;
            }
        }
    }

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

void dibujar() {
    moverCursorArriba();

    char buffer[ALTO][ANCHO + 1];

    for (int y = 0; y < ALTO; y++) {
        for (int x = 0; x < ANCHO; x++) {
            if (y == 0 || y == ALTO - 1 || x == 0 || x == ANCHO - 1) {
                buffer[y][x] = '#';
            } else {
                buffer[y][x] = ' ';
            }
        }
        buffer[y][ANCHO] = '\0';
    }

    // Dibujar enemigos
    for (const auto& e : enemigos) {
        if (e.activa && e.y > 0 && e.y < ALTO - 1 && e.x > 0 && e.x < ANCHO - 1) {
            buffer[e.y][e.x] = 'V';
        }
    }

    // Dibujar balas apuntando hacia arriba
    for (const auto& b : balas) {
        if (b.activa && b.y > 0 && b.y < ALTO - 1 && b.x > 0 && b.x < ANCHO - 1) {
            buffer[b.y][b.x] = '|';
        }
    }

    // Dibujar nave apuntando arriba
    if (!gameOver && naveY > 0 && naveY < ALTO - 1 && naveX > 0 && naveX < ANCHO - 1) {
        buffer[naveY][naveX] = '^';
    }

    for (int y = 0; y < ALTO; y++) {
        cout << buffer[y] << '\n';
    }

    cout << "Puntos: " << puntaje << " | Vidas: " << vidas
         << " | Auto: " << cadenciaAutoMs << "ms   \n";
    cout << "Mover: W A S D (8 dir) | Disparo rapido: ESPACIO / ENTER\n";

    if (gameOver) {
        cout << "\n=== GAME OVER === Puntaje final: " << puntaje << "\n";
    }
}

int main() {
    srand(static_cast<unsigned int>(time(nullptr)));
    ocultarCursor();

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
        Sleep(16); // ~60 FPS logicos
    }

    dibujar();
    return 0;
}