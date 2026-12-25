// =====================================================================
//  luz.h — 2.0.21 (25-dic-2026, pedido suyo): LED RGB común de 4 patas (no NeoPixel), como el del
//  tablero. Cada aviso que suena prende el LED con su color, parpadeando despacio unos segundos
//  (15 de fábrica) para que se alcance a ver aunque el texto ya haya pasado. Sismo y tsunami
//  parpadean rápido y el doble de tiempo. De noche solo alumbran los que suenan (sismo y tsunami).
//  Pines: rojo GPIO 0, verde GPIO 20, azul GPIO 21 (los mismos del tablero), cada uno con su
//  resistencia. Cátodo común (pata larga a GND) o ánodo común (pata larga a 3V3): se elige en
//  config.h o en Ajustes, donde también se apaga y se ajusta el brillo.
// =====================================================================
#pragma once
extern int luzTipo, luzSeg, luzBrillo;           // en Ajustes: 0 = sin LED, 1 = cátodo común, 2 = ánodo común
struct LuzColor { uint8_t r, g, b; };
// Mismos colores que el tablero (verde gol, amarillo triunfo, rojo tsunami, ámbar clima, morado F1...)
static LuzColor colorDeSonido(Sonido s) {
  switch (s) {
    case SON_GOL_AMERICA: case SON_GOL_BAYERN: return {0, 255, 40};      // verde: gol
    case SON_GOL_OTRO: case SON_COLOMBIA: case SON_VICTORIA: return {255, 200, 0};   // amarillo: triunfo colombiano
    case SON_SISMO: case SON_TSUNAMI:   return {255, 0, 0};              // rojo
    case SON_SISMO_LEJANO:              return {255, 60, 0};             // naranja: sismo lejano
    case SON_LUZ:                       return {255, 150, 0};            // amarillo cálido: Cedenar
    case SON_AGUA:                      return {0, 150, 255};            // celeste: Aguas de Tumaco
    case SON_WIFI:                      return {0, 90, 120};             // turquesa tenue: Wi-Fi listo
    case SON_WIFI_NO:                   return {90, 40, 0};              // ámbar tenue: Wi-Fi perdido
    case SON_ULTIMA: case SON_CLAUDE:   return {255, 255, 255};          // blanco: noticia
    case SON_DOLAR_SUBE:                return {255, 40, 140};           // rosado: el dólar sube
    case SON_DOLAR_BAJA:                return {0, 210, 170};            // turquesa: el dólar baja
    case SON_CACAO:                     return {200, 70, 0};             // café anaranjado: cacao
    case SON_LLUVIA: case SON_TORMENTA: return {255, 110, 0};            // ámbar: clima
    case SON_PUJA:                      return {0, 80, 255};             // azul: marea
    case SON_F1: case SON_MOTO:         return {160, 0, 255};            // morado: carreras
    case SON_INICIO:                    return {40, 40, 120};            // azul suave: bienvenida
    default:                            return {0, 0, 0};                // sin color (melodías sueltas)
  }
}
static void luzEscribir(uint8_t r, uint8_t g, uint8_t b) {
  if (luzTipo <= 0 || PIN_LUZ_ROJO < 0) return;
  uint16_t k = (uint16_t)constrain(luzBrillo, 1, 100) * 255 / 100;
  r = r * k / 255; g = g * k / 255; b = b * k / 255;
  if (luzTipo == 2) { r = 255 - r; g = 255 - g; b = 255 - b; }       // ánodo común: se prende con LOW
  analogWrite(PIN_LUZ_ROJO, r); analogWrite(PIN_LUZ_VERDE, g); analogWrite(PIN_LUZ_AZUL, b);
}
static void luzApagar() { if (luzTipo > 0 && PIN_LUZ_ROJO >= 0) luzEscribir(0, 0, 0); }
struct LuzEstado { LuzColor c = {0, 0, 0}; uint32_t desde = 0, dur = 0; bool rapido = false; int8_t ultimo = -1; } luzEv;
// Al arrancar: el LED queda apagado (con ánodo común, sin esto podría quedar prendido)
void luzIniciar() { luzApagar(); }
// Una prueba corta al encender: rojo, verde y azul, para ver que está bien conectado
void luzPrueba() {
  if (luzTipo <= 0) return;
  luzEscribir(255, 0, 0); delay(250); luzEscribir(0, 255, 0); delay(250); luzEscribir(0, 0, 255); delay(250); luzApagar();
}
void luzDeSonido(Sonido s) {
  LuzColor c = colorDeSonido(s);
  if (luzTipo <= 0 || (!c.r && !c.g && !c.b)) return;
  bool urgente = s == SON_SISMO || s == SON_TSUNAMI;
  uint32_t seg = (uint32_t)constrain(luzSeg, 3, 120);
  if (s == SON_WIFI || s == SON_WIFI_NO || s == SON_INICIO) seg = 5;  // los de la red y la bienvenida, cortos
  luzEv.c = c; luzEv.desde = millis(); luzEv.dur = (urgente ? 2 : 1) * seg * 1000UL; luzEv.rapido = urgente; luzEv.ultimo = 1;
  luzEscribir(c.r, c.g, c.b);                      // se prende ya: la melodía que sigue no espera al loop
}
// En el loop: parpadeo lento (1,1 s prendido, 0,4 s apagado) o rápido en sismo y tsunami; al final se apaga
void luzActualizar() {
  if (!luzEv.dur) return;
  uint32_t dt = millis() - luzEv.desde;
  if (dt >= luzEv.dur) { luzEv.dur = 0; luzApagar(); return; }
  bool prendido = luzEv.rapido ? (dt % 500) < 300 : (dt % 1500) < 1100;
  int8_t ahora = prendido ? 1 : 0;
  if (ahora != luzEv.ultimo) {
    luzEv.ultimo = ahora;
    if (prendido) luzEscribir(luzEv.c.r, luzEv.c.g, luzEv.c.b); else luzApagar();
  }
}
bool luzEncendida() { return luzEv.dur != 0; }
