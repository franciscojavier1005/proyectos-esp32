// animaciones.h — 2.0.29 (26-dic-2026, pedido de Francisco): dibujos que se mueven en la matriz 8x32
// mientras suena la melodía de un aviso. Cada cuadro son 32 columnas de 8 bits (bit 0 = fila de arriba,
// columna 0 = la de la izquierda). Archivo independiente: no usa nada de la placa.
//   Lluvia: gotitas de 2 puntos (sin nube: él dijo que la nube no se entiende en 8 filas) que caen
//           separadas y salpican al llegar abajo. Con lluvia fuerte, más gotas y más rápidas.
//   Tormenta: la lluvia fuerte y, de repente, un rayo (destello de toda la pantalla y luego el rayo en zigzag).
//   Confeti: en los triunfos, puntos que caen en zigzag y titilan.
#pragma once
#include <stdint.h>
#include <string.h>
enum Animacion : uint8_t { AN_NADA, AN_LLUVIA, AN_TORMENTA, AN_CONFETI, AN_SOL, AN_PARCIAL, AN_NUBES, AN_NOCHE };
// 2.0.32 (26-dic, pedido suyo): escenas del clima antes de la pantalla de Tumaco: sol con rayos que giran,
// sol con una nube que pasa, nubes que pasan, luna con estrellas que titilan; con lluvia o tormenta, las gotas.
#define ANIM_CUADRO_MS 50                   // un cuadro cada 50 ms (20 por segundo)
struct EstadoAnim {
  Animacion tipo = AN_NADA; uint8_t fuerza = 1; uint32_t cuadro = 0, azar = 12345;
  struct Punto { int8_t x, y4, dx; uint8_t vivo; } p[40];   // y4 = fila x 4 (cuartos de fila)
  uint16_t rayoEn = 0; uint8_t rayoPaso = 0; int8_t rayoX = 0;
};
static inline uint32_t animAzar(EstadoAnim& e) { e.azar = e.azar * 1103515245u + 12345u; return (e.azar >> 16) & 0x7FFF; }
static inline void animEmpezar(EstadoAnim& e, Animacion t, uint8_t fuerza, uint32_t semilla) {
  memset(e.p, 0, sizeof(e.p)); e.tipo = t; e.fuerza = fuerza < 1 ? 1 : fuerza > 3 ? 3 : fuerza; e.cuadro = 0;
  e.azar = semilla | 1; e.rayoPaso = 0; e.rayoEn = 20 + animAzar(e) % 20;
}
static inline void animPunto(uint8_t* c, int x, int y) { if (x >= 0 && x < 32 && y >= 0 && y < 8) c[x] |= (uint8_t)(1 << y); }
// Gotas: cuántos cuadros tarda en bajar una fila y cuántas nacen (por cada 100 cuadros) según la fuerza
static const uint8_t GOTA_LENTO[4] = {0, 3, 2, 1};          // 150, 100 o 50 ms por fila
static const uint8_t GOTA_NACEN[4] = {0, 22, 55, 150};      // ~6, ~10 y ~16 gotas a la vez
static inline void animLluvia(EstadoAnim& e, uint8_t* c) {
  uint8_t f = e.fuerza, lento = GOTA_LENTO[f];
  int nacen = GOTA_NACEN[f] / 100 + ((int)(animAzar(e) % 100) < GOTA_NACEN[f] % 100 ? 1 : 0);
  for (int k = 0; k < nacen; k++) {
    int x = animAzar(e) % 32; bool libre = true;                  // separadas: sin otra gota al lado cerca de arriba
    for (auto& g : e.p) if (g.vivo && g.y4 < 4 * 4 && (g.x - x <= 1 && x - g.x <= 1)) libre = false;
    if (!libre) continue;
    for (auto& g : e.p) if (!g.vivo) { g.vivo = 1; g.x = x; g.y4 = -4; g.dx = 0; break; }
  }
  for (auto& g : e.p) {
    if (!g.vivo) continue;
    int y = g.y4 / 4;
    if (y < 7) { animPunto(c, g.x, y); animPunto(c, g.x, y - 1); if (f == 3) animPunto(c, g.x, y - 2); }   // fuerte: gotas más largas
    else if (y == 7) animPunto(c, g.x, 7);                                                       // toca el piso
    else { animPunto(c, g.x - 1, 7); animPunto(c, g.x + 1, 7); }                               // salpica
    if (e.cuadro % lento == 0) g.y4 += 4;
    if (g.y4 / 4 > 8) g.vivo = 0;
  }
}
static inline void animRayo(EstadoAnim& e, uint8_t* c) {
  if (!e.rayoPaso) { if (e.rayoEn) { e.rayoEn--; return; } e.rayoPaso = 1; e.rayoX = 4 + animAzar(e) % 24; }
  if (e.rayoPaso == 1) { memset(c, 0xFF, 32); }                    // destello: toda la pantalla un instante
  else if (e.rayoPaso <= 5) {                                      // el rayo en zigzag
    int x = e.rayoX; memset(c, 0, 32);
    static const int8_t zig[8] = {0, 0, 1, 2, 1, 0, 1, 2};
    for (int y = 0; y < 8; y++) { animPunto(c, x - zig[y], y); if (y == 3) animPunto(c, x - zig[y] + 1, y); }
  }
  if (++e.rayoPaso > 6) { e.rayoPaso = 0; e.rayoEn = 25 + animAzar(e) % 30; }   // el siguiente, entre 1,2 y 2,7 s
}
static inline void animConfeti(EstadoAnim& e, uint8_t* c) {
  for (int k = 0; k < 3; k++) for (auto& q : e.p) if (!q.vivo) { q.vivo = 1; q.x = animAzar(e) % 32; q.y4 = 0; q.dx = animAzar(e) % 2 ? 1 : -1; break; }
  for (auto& q : e.p) {
    if (!q.vivo) continue;
    if (animAzar(e) % 100 > 15) animPunto(c, q.x, q.y4 / 4);      // titila
    q.y4 += 2 + (animAzar(e) % 2);                                 // cae a media fila por cuadro, más o menos
    if (animAzar(e) % 3 == 0) q.x = (q.x + q.dx + 32) % 32;        // zigzag
    if (q.y4 / 4 > 7) q.vivo = 0;
  }
}
// --- 2.0.32: escenas del clima ---
static inline void animSolEn(uint8_t* c, int cx, uint32_t cuadro) {
  for (int y = 2; y <= 5; y++) for (int x = cx - 1; x <= cx + 2; x++)
    if (!((y == 2 || y == 5) && (x == cx - 1 || x == cx + 2))) animPunto(c, x, y);   // el disco, con esquinas redondas
  if ((cuadro / 6) % 2 == 0) {                                                       // rayos derechos
    animPunto(c, cx, 0); animPunto(c, cx + 1, 0); animPunto(c, cx, 7); animPunto(c, cx + 1, 7);
    animPunto(c, cx - 3, 3); animPunto(c, cx - 3, 4); animPunto(c, cx + 4, 3); animPunto(c, cx + 4, 4);
  } else {                                                                            // rayos en diagonal: parece que gira
    animPunto(c, cx - 2, 1); animPunto(c, cx + 3, 1); animPunto(c, cx - 2, 6); animPunto(c, cx + 3, 6);
    animPunto(c, cx - 3, 0); animPunto(c, cx + 4, 0); animPunto(c, cx - 3, 7); animPunto(c, cx + 4, 7);
  }
}
static const char* const NUBE_DIBUJO[5] = {"...xx.....", ".xxxxx.xx.", "xxxxxxxxxx", "xxxxxxxxxx", ".xxxxxxxx."};
static inline void animNubeEn(uint8_t* c, int x0, int y0) {
  for (int r = 0; r < 5; r++) for (int k = 0; k < 10; k++) if (NUBE_DIBUJO[r][k] == 'x') animPunto(c, x0 + k, y0 + r);
}
static const char* const LUNA_DIBUJO[6] = {"..xxx", ".xx..", "xx...", "xx...", ".xx..", "..xxx"};
static inline void animEscena(EstadoAnim& e, uint8_t* c) {
  uint32_t k = e.cuadro;
  if (e.tipo == AN_SOL) animSolEn(c, 4 + (int)(k / 5) % 22, k);                       // el sol cruza despacio
  else if (e.tipo == AN_PARCIAL) { animSolEn(c, 12, k); animNubeEn(c, 32 - (int)(k / 2) % 44, 2); }   // una nube pasa por delante
  else if (e.tipo == AN_NUBES) { int d = (int)(k / 3);                               // dos nubes a distinta altura, de derecha a izquierda
    animNubeEn(c, ((28 - d) % 52 + 52) % 52 - 10, 0); animNubeEn(c, ((48 - d) % 52 + 52) % 52 - 10, 3); }
  else if (e.tipo == AN_NOCHE) {
    for (int r = 0; r < 6; r++) for (int q = 0; q < 5; q++) if (LUNA_DIBUJO[r][q] == 'x') animPunto(c, 2 + q, 1 + r);
    static const int8_t EST[8][2] = {{10, 1}, {14, 5}, {17, 2}, {21, 6}, {24, 1}, {27, 4}, {30, 2}, {12, 7}};
    for (int i = 0; i < 8; i++) if (((k + i * 7) / 4) % 3 != 0) animPunto(c, EST[i][0], EST[i][1]);   // titilan
  }
}
// Calcula el cuadro siguiente en c[32]
static inline void animCuadro(EstadoAnim& e, uint8_t* c) {
  memset(c, 0, 32);
  if (e.tipo == AN_LLUVIA || e.tipo == AN_TORMENTA) animLluvia(e, c);
  if (e.tipo == AN_TORMENTA) animRayo(e, c);
  if (e.tipo == AN_CONFETI) animConfeti(e, c);
  if (e.tipo >= AN_SOL) animEscena(e, c);
  e.cuadro++;
}
