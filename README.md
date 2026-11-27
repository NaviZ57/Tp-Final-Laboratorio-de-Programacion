#Galaxy eternal
---
Es un videojuego estilo *arcade* de disparos espaciales en 2D desarrollado en Python con **tkinter**.
Combina las formaciones oscilantes y ataques en picada inspirados en *Galaga* con el sistema de mejoras activables por las capsulas`[P]`.
Ademas de enfrentamientos contra jefes blindados de estilo *Gradius*.

 ##Características principales
---
* **Movimiento libre en 8 direcciones:** desplazamiento normalizado con `math.hypot` y control de velocidad escalable mediante mejoras `SPEED`.
* **Formaciones y picadas enemigas:** oleadas con enemigos de distintos tipos (`0`, `1` y `2`), oscilación lateral continua y ataques en picada hacia la zona del jugador.
* **Sistema de mejoras Gradius (`[P]`):** recoger cápsulas avanza el medidor `power_meter` (`1` a `5`) y permite activar la mejora seleccionada con `E` o `Enter`.
* **Satélites de apoyo *Option*:** hasta 2 unidades que siguen la estela histórica (`self.trail`) de la nave y replican sus disparos.
* **Jefe final cada 3 oleadas:** acorazado con entrada dramática, torretas laterales destructibles, núcleo central de daño crítico, abanico de disparos, megaláser cargable e invocación de escoltas y cazas.
---
Requisitos e instalación
* **Python 3.x** con soporte estándar de `tkinter` (no requiere dependencias externas; utiliza `tkinter`, `random` y `math`).

Para ejecutar el juego (una vez completado el cierre de `draw()`, `game_loop()` y el arranque `tk.Tk()`):```bash python galadius.py.

#Manual de usuario
---
##1. Controles
---
Acción			Teclas.
Mover nave (8 direcciones)	Flechas o W, A, S, D.
Disparar			Espacio o Z.
Activar mejora seleccionada	E o Enter.
Reiniciar (en Game Over)	R.
Invocar oleada de jefe 	B (cuando no hay jefe activo).
Salir del juego		Escape.

##2. Sistema de cápsulas y mejoras (power_meter)
---
Al destruir enemigos o derrotar al jefe pueden caer cápsulas [P].
 Cada cápsula recogida hace avanzar el medidor de energía de 1 a 5 (y vuelve a 1 tras el 5):

SPEED (1) — +200 pts: aumenta speed_level hasta un máximo de 3 (velocidad base 7.0 + 2.5 por nivel).

MISSILE (2) — +300 pts: activa dos misiles diagonales adicionales al disparar.

LASER (3) — +400 pts: convierte el disparo principal en un láser más rápido y perforante (vy = -16.0), con multiplicador de daño x2 contra el jefe.

OPTION (4) — +500 pts: añade hasta 2 satélites que siguen tu trayectoria (trail[10] y trail[20]) y disparan junto a tu nave.

SHIELD (5) — +500 pts: restaura el escudo a 3 puntos (shield_hp = 3).

Pulsa E o Enter cuando el medidor tenga un valor distinto de 0 para aplicar la mejora y reiniciar power_meter a 0.

##3. Reglas de vida, escudo y oleadas.
---
Escudo (shield_hp): si tienes escudo activo y recibes un impacto, absorbe el golpe, reduce shield_hp en 1 y otorga 30 cuadros de invulnerabilidad sin perder vida.

Pérdida de vida: si no tienes escudo y invuln_timer es 0, pierdes 1 vida, obtienes 80 cuadros de invulnerabilidad y pierdes las mejoras activas (speed_level, has_missile, has_laser y options_count vuelven a su estado inicial).

Oleadas y jefe final: cada oleada normal otorga +1000 pts al completarse. Cada 3 oleadas (wave % 3 == 0) aparece el jefe final (+5000 pts al ser destruido y suelta 3 cápsulas). Golpear su núcleo central inflige daño crítico doble (2 * dmg_mult), y destruir sus torretas laterales otorga +800 pts por torreta y suelta una cápsula.