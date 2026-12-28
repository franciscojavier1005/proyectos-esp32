// =====================================================================
//  pantalla.h — todo lo que el programa le pide a la pantalla pasa por aquí.
//  Hoy: matriz MAX7219 8x32 con MD_Parola. Para una matriz a color más adelante
//  (WS2812 8x32 o panel HUB75 64x32) se escribe otra clase con estas mismas
//  funciones y se cambia una sola línea al final de este archivo.
//  1.3: para más módulos (por ejemplo 8x64, o dos filas de 16 de alto con zonas de MD_Parola)
//  se cambia N_MODULOS en config.h; columnas() y anchoTexto() ya se ajustan solos.
//  2.0: mostrar() borra la matriz antes de cada texto (nada queda pegado al anterior).
// =====================================================================
#pragma once
#include <MD_Parola.h>
#include <MD_MAX72xx.h>
#include <SPI.h>

// 1.2: la letra de MD_Parola no trae el símbolo de grado; se dibuja a mano en el
// código 0x7F (que no se usa): un circulito de 3x3 arriba. Uso: "28" GRADO "C".
#define GRADO "\x7F"
static uint8_t letraGrado[] = {3, 0x02, 0x05, 0x02};   // ancho, y columnas (bit 0 = fila de arriba)
// 1.2: triangulitos de variación: \x1E sube, \x1F baja (5 de ancho, 3 de alto)
static uint8_t letraSube[] = {5, 0x20, 0x30, 0x38, 0x30, 0x20};
static uint8_t letraBaja[] = {5, 0x08, 0x18, 0x38, 0x18, 0x08};
// 1.3: íconos del estado del tiempo (7x7), junto a la temperatura. Códigos libres 0x10 a 0x15.
// Uso: ICONO_SOL "27" GRADO. Se eligen con iconoCielo() según el código del tiempo de Open-Meteo.
static uint8_t letraSol[] = {7, 0x08, 0x22, 0x1C, 0x5D, 0x1C, 0x22, 0x08};
static uint8_t letraParcial[] = {7, 0x15, 0x2A, 0x25, 0x24, 0x24, 0x28, 0x10};
static uint8_t letraNube[] = {7, 0x18, 0x24, 0x22, 0x22, 0x24, 0x24, 0x18};
static uint8_t letraLluvia[] = {7, 0x24, 0x1A, 0x29, 0x19, 0x29, 0x1A, 0x04};
static uint8_t letraTormenta[] = {7, 0x04, 0x0A, 0x29, 0x79, 0x19, 0x0A, 0x04};
static uint8_t letraLuna[] = {7, 0x1C, 0x3E, 0x63, 0x41, 0x41, 0x00, 0x00};
// 1.4: tildes, eñe, diéresis y signos de apertura dibujados a mano (la letra de MD_Parola no los
// trae). Minúsculas: la letra normal y la tilde en la fila de arriba. Las mayúsculas van sin tilde
// (decisión de Francisco; la Ñ tampoco cabe con su virgulilla en 8 filas, va como N).
// Códigos libres: 0x01-0x07, 0x1C y 0x1D.
static uint8_t letraAa[] = {5, 0x20, 0x54, 0x56, 0x55, 0x78};   // á
static uint8_t letraEe[] = {5, 0x38, 0x54, 0x56, 0x55, 0x18};   // é
static uint8_t letraIi[] = {4, 0x44, 0x7C, 0x42, 0x01};         // í
static uint8_t letraOo[] = {5, 0x38, 0x44, 0x46, 0x45, 0x38};   // ó
static uint8_t letraUu[] = {5, 0x3C, 0x40, 0x42, 0x21, 0x7C};   // ú
static uint8_t letraNn[] = {5, 0x7A, 0x09, 0x0A, 0x0A, 0x71};   // ñ
static uint8_t letraUe[] = {5, 0x3C, 0x41, 0x40, 0x21, 0x7C};   // ü
static uint8_t letraAdm[] = {1, 0xFA};                          // ¡
static uint8_t letraPrg[] = {5, 0x30, 0x48, 0x45, 0x40, 0x20};  // ¿
#define ICONO_SOL "\x10"
#define ICONO_PARCIAL "\x11"
#define ICONO_NUBE "\x12"
#define ICONO_LLUVIA "\x13"
#define ICONO_TORMENTA "\x14"
#define ICONO_LUNA "\x15"
// 2.0.36 (28-dic, pedido suyo): olita junto al oleaje, más alta cuanto más fuerte (8 de ancho).
#define ICONO_OLA1 "\x1A"   // menos de 1 m
#define ICONO_OLA2 "\x1B"   // de 1 m hasta el oleaje fuerte
#define ICONO_OLA3 "\x0F"   // oleaje fuerte
static uint8_t letraOla1[] = {8, 0x70, 0x78, 0x78, 0x78, 0x70, 0x60, 0x60, 0x60};
static uint8_t letraOla2[] = {8, 0x70, 0x78, 0x7C, 0x78, 0x70, 0x60, 0x40, 0x60};
static uint8_t letraOla3[] = {8, 0x70, 0x7C, 0x7E, 0x7C, 0x70, 0x40, 0x40, 0x40};
// 2.0.39 (28-dic, pedido suyo): con UV muy alto, una gorra que se alterna con el frasco de bloqueador
#define ICONO_PROTEGER "\x0C"
static uint8_t letraGorra[] = {8, 0x38, 0x3C, 0x3C, 0x3C, 0x3C, 0x38, 0x20, 0x20};
// 2.0.36: íconos animados. Cuando un texto trae uno, la matriz lo dibuja ella misma (pasando o quieto) y
// el ícono cambia de cuadro mientras se ve: el sol titila, la nube flota, las gotas caen, el rayo
// parpadea, las estrellas junto a la luna titilan y la ola avanza (más rápido cuanto más fuerte).
struct IconoAnim { uint8_t code, ancho, n; uint16_t ms; const uint8_t* q; };
static const uint8_t ANIM_SOL[] = {0x08,0x22,0x1C,0x5D,0x1C,0x22,0x08, 0x08,0x00,0x1C,0x5D,0x1C,0x00,0x08,
                                   0x08,0x22,0x1C,0x5D,0x1C,0x22,0x08, 0x00,0x22,0x1C,0x1C,0x1C,0x22,0x00};
static const uint8_t ANIM_PARCIAL[] = {0x15,0x2A,0x25,0x24,0x24,0x28,0x10, 0x10,0x28,0x24,0x24,0x24,0x28,0x10};
static const uint8_t ANIM_NUBE[] = {0x18,0x24,0x22,0x22,0x24,0x24,0x18, 0x30,0x48,0x44,0x44,0x48,0x48,0x30};
static const uint8_t ANIM_LLUVIA[] = {0x24,0x1A,0x29,0x19,0x29,0x1A,0x04, 0x44,0x2A,0x49,0x29,0x49,0x2A,0x04, 0x14,0x4A,0x19,0x49,0x19,0x4A,0x04};
static const uint8_t ANIM_TORMENTA[] = {0x04,0x0A,0x29,0x79,0x19,0x0A,0x04, 0x04,0x0A,0x29,0x79,0x19,0x0A,0x04,
                                        0x04,0x0A,0x09,0x09,0x09,0x0A,0x04, 0x04,0x0A,0x29,0x79,0x19,0x0A,0x04};
static const uint8_t ANIM_LUNA[] = {0x1C,0x3E,0x63,0x41,0x41,0x00,0x00, 0x1C,0x3E,0x63,0x41,0x41,0x00,0x02,
                                    0x1C,0x3E,0x63,0x41,0x41,0x10,0x02, 0x1C,0x3E,0x63,0x41,0x41,0x00,0x02};
static const uint8_t ANIM_OLA1[] = {0x70,0x78,0x78,0x78,0x70,0x60,0x60,0x60, 0x78,0x78,0x70,0x60,0x60,0x60,0x70,0x78,
                                    0x70,0x60,0x60,0x60,0x70,0x78,0x78,0x78, 0x60,0x60,0x70,0x78,0x78,0x78,0x70,0x60};
static const uint8_t ANIM_OLA2[] = {0x70,0x78,0x7C,0x78,0x70,0x60,0x40,0x60, 0x7C,0x78,0x70,0x60,0x40,0x60,0x70,0x78,
                                    0x70,0x60,0x40,0x60,0x70,0x78,0x7C,0x78, 0x40,0x60,0x70,0x78,0x7C,0x78,0x70,0x60};
static const uint8_t ANIM_OLA3[] = {0x70,0x7C,0x7E,0x7C,0x70,0x40,0x40,0x40, 0x7E,0x7C,0x70,0x40,0x40,0x40,0x70,0x7C,
                                    0x70,0x40,0x40,0x40,0x70,0x7C,0x7E,0x7C, 0x40,0x40,0x70,0x7C,0x7E,0x7C,0x70,0x40};
static const uint8_t ANIM_PROTEGER[] = {0x38,0x3C,0x3C,0x3C,0x3C,0x38,0x20,0x20, 0x38,0x3C,0x3C,0x3C,0x3C,0x38,0x20,0x20,
                                        0x00,0x00,0x7C,0x47,0x47,0x7C,0x00,0x00, 0x00,0x00,0x7C,0x47,0x47,0x7C,0x00,0x00};   // gorra, gorra, bloqueador, bloqueador
static const IconoAnim ICONOS_ANIM[] = {
  {0x10, 7, 4, 300, ANIM_SOL}, {0x11, 7, 2, 450, ANIM_PARCIAL}, {0x12, 7, 2, 500, ANIM_NUBE}, {0x13, 7, 3, 180, ANIM_LLUVIA},
  {0x14, 7, 4, 160, ANIM_TORMENTA}, {0x15, 7, 4, 350, ANIM_LUNA},
  {0x1A, 8, 4, 320, ANIM_OLA1}, {0x1B, 8, 4, 220, ANIM_OLA2}, {0x0F, 8, 4, 140, ANIM_OLA3}, {0x0C, 8, 4, 450, ANIM_PROTEGER}};
static inline const IconoAnim* iconoAnimado(uint8_t c) {
  for (const IconoAnim& x : ICONOS_ANIM) if (x.code == c) return &x;
  return nullptr;
}
static inline const uint8_t* cuadroIcono(const IconoAnim* ic, uint32_t ms) { return ic->q + ((ms / ic->ms) % ic->n) * ic->ancho; }


// Efectos de entrada y salida, con nombres propios (no dependen de la librería)
enum Efecto : uint8_t {
  EF_FIJO,        // aparece de una vez
  EF_CORRER,      // pasa de derecha a izquierda (para textos largos)
  EF_CAER,        // baja desde arriba
  EF_SUBIR,       // sube desde abajo
  EF_ABRIR,       // se abre desde el centro
  EF_CERRAR,      // se cierra hacia el centro
  EF_CRECER,      // crece desde abajo
  EF_BARRER,      // un cursor lo va descubriendo
  EF_PERSIANA,    // como persiana
  EF_DISOLVER,    // puntos que aparecen
  EF_TAJADA,      // columna por columna
  EF_DIAGONAL,    // entra en diagonal
  N_EFECTOS
};

// 2.0.2: reloj de arena de 4 cuadros (la arena va bajando) para la espera al encender, mientras
// busca el Wi-Fi y la hora. Códigos 0x16 a 0x19; ancho 5, columnas con el bit 0 = fila de arriba.
static uint8_t letraArena0[] = {5, 0xC3, 0xA7, 0x9F, 0xA7, 0xC3};
static uint8_t letraArena1[] = {5, 0xC3, 0xA5, 0xDF, 0xA5, 0xC3};
static uint8_t letraArena2[] = {5, 0xC3, 0xE5, 0xDD, 0xA5, 0xC3};
static uint8_t letraArena3[] = {5, 0xC3, 0xE5, 0xF9, 0xE5, 0xC3};

// 2.0.2: "am" y "pm" pegados a la hora. 2.0.4: ya sin glifos propios: van las letras de la fuente
// sin espacio ("9:45pm"), a una sola columna de la hora, como él pidió.
// 2.0.4: dos puntos angostos (1 columna en vez de 2) para la hora, por si una hora ancha llega al
// borde de las 32 columnas. Código 0x0E.
static uint8_t letraDosPuntos[] = {1, 0x6C};

class Pantalla {
public:
  virtual void iniciar() = 0;
  virtual void brillo(uint8_t nivel) = 0;            // 0 a 15
  // Muestra un texto con un efecto de entrada, lo deja quieto pausaMs y sale con otro efecto.
  // Con EF_CORRER el texto pasa completo de derecha a izquierda (pausa y salida no se usan).
  virtual void mostrar(const char* texto, Efecto entra, Efecto sale, uint16_t pausaMs, uint16_t velocidad) = 0;
  virtual void fijo(const char* texto) = 0;          // texto quieto y centrado, sin efecto
  virtual bool termino() = 0;                        // llamar seguido: true cuando ya terminó
  virtual uint16_t columnas() = 0;                   // ancho de la pantalla en puntos (32)
  virtual uint16_t anchoTexto(const char* t) = 0;    // ancho de un texto en puntos
  virtual void encender(bool si) = 0;                // apaga o prende los LED (sigue funcionando por dentro)
  virtual void puntos(const uint8_t* col) = 0;       // 2.0.29: dibuja 32 columnas (bit 0 = arriba, col 0 = izquierda)
  virtual ~Pantalla() {}
};

// 2.0.5: todas las letras e íconos dibujados a mano en una sola lista (si un código se repite, vale el
// último, como en MD_Parola). De aquí salen también sus anchos para medir textos.
struct Propio { uint8_t code; uint8_t* d; };
static const Propio PROPIOS[] = {
  {0x7F, letraGrado}, {0x1E, letraSube}, {0x1F, letraBaja},
  {0x10, letraSol}, {0x11, letraParcial}, {0x12, letraNube}, {0x13, letraLluvia}, {0x14, letraTormenta}, {0x15, letraLuna},   // 1.3
  {0x01, letraAa}, {0x02, letraEe}, {0x03, letraIi}, {0x04, letraOo}, {0x05, letraUu}, {0x06, letraNn}, {0x07, letraUe},     // 1.4
  {0x1C, letraAdm}, {0x1D, letraPrg},                                               // ¡ ¿ (antes 0x1C/0x1D eran A y P chiquitas)
  {0x0E, letraDosPuntos},                                                           // 2.0.4
  {0x16, letraArena0}, {0x17, letraArena1}, {0x18, letraArena2}, {0x19, letraArena3}, // 2.0.2
  {0x1A, letraOla1}, {0x1B, letraOla2}, {0x0F, letraOla3},                          // 2.0.36
  {0x0C, letraGorra}                                                                // 2.0.39
};
class PantallaMax7219 : public Pantalla {
  MD_Parola p;
  char buf[260];
  uint8_t anchoPropio[256];                          // 2.0.5: ancho de cada letra propia (0xFF = de la fuente)
  // 2.0.36: un texto con íconos animados lo dibuja la matriz misma, columna por columna
  bool propio = false, pCorre = false; uint8_t pc[1800]; uint16_t pn = 0;
  struct PosIcono { uint16_t x; const IconoAnim* ic; } pos[24]; uint8_t npos = 0;
  uint16_t pVel = 30, pPausa = 0; Efecto pEntra = EF_FIJO; uint32_t pT0 = 0, pUlt = 0xFFFFFFFF;
  void armar(const char* t) {
    MD_MAX72XX* mx = p.getGraphicObject(); uint8_t tmp[16]; pn = 0; npos = 0;
    for (const uint8_t* q = (const uint8_t*)t; *q; q++) {
      uint8_t a = 0; const uint8_t* d = nullptr;
      for (const Propio& x : PROPIOS) if (x.code == *q) { a = x.d[0]; d = x.d + 1; break; }
      if (!d) { a = mx->getChar(*q, sizeof(tmp), tmp); d = tmp; }
      if (pn + a + 1 >= sizeof(pc)) break;
      const IconoAnim* ic = iconoAnimado(*q);
      if (ic && npos < 24) { pos[npos].x = pn; pos[npos].ic = ic; npos++; }
      memcpy(pc + pn, d, a); pn += a;
      if (a && q[1]) pc[pn++] = 0;                     // una columna entre letras, como MD_Parola
    }
  }
  uint8_t colEn(int i, uint32_t ms) {
    if (i < 0 || i >= (int)pn) return 0;
    for (uint8_t k = 0; k < npos; k++) if (i >= pos[k].x && i < pos[k].x + pos[k].ic->ancho) return cuadroIcono(pos[k].ic, ms)[i - pos[k].x];
    return pc[i];
  }
  void dibujar(int ini, int corre, uint32_t ms) {     // corre > 0: sube esas filas (entra o sale por arriba)
    MD_MAX72XX* mx = p.getGraphicObject();
    mx->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF); mx->clear();
    for (int x = 0; x < 32; x++) { uint8_t v = corre >= 8 ? 0 : colEn(ini + x, ms) >> corre;
      for (int y = 0; y < 8; y++) if (v & (1 << y)) mx->setPoint(y, 31 - x, true); }
    mx->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  }
  static textEffect_t parola(Efecto e) {
    switch (e) {
      case EF_FIJO:     return PA_PRINT;
      case EF_CORRER:   return PA_SCROLL_LEFT;
      case EF_CAER:     return PA_SCROLL_DOWN;
      case EF_SUBIR:    return PA_SCROLL_UP;
      case EF_ABRIR:    return PA_OPENING_CURSOR;
      case EF_CERRAR:   return PA_CLOSING_CURSOR;
      case EF_CRECER:   return PA_GROW_UP;
      case EF_BARRER:   return PA_WIPE_CURSOR;
      case EF_PERSIANA: return PA_BLINDS;
      case EF_DISOLVER: return PA_DISSOLVE;
      case EF_TAJADA:   return PA_SLICE;
      case EF_DIAGONAL: return PA_SCROLL_UP_LEFT;
      default:          return PA_PRINT;
    }
  }
public:
  // Por software (DIN, CLK, CS): así sirven pines cualquiera y cualquier placa.
  PantallaMax7219() : p(TIPO_MODULO, PIN_DIN, PIN_CLK, PIN_CS, N_MODULOS) {
    buf[0] = 0; memset(anchoPropio, 0xFF, sizeof(anchoPropio));
    for (const Propio& x : PROPIOS) anchoPropio[x.code] = x.d[0];
  }
  void iniciar() override { p.begin();
    for (const Propio& x : PROPIOS) p.addChar(x.code, x.d);      // letras e íconos dibujados a mano
    p.displayClear(); p.setIntensity(BRILLO_DEF); }
  void brillo(uint8_t n) override { p.setIntensity(n > 15 ? 15 : n); }
  // 2.0.36: un cuadro del texto propio (lo llama termino() en la placa; la prueba lo llama con su reloj).
  // Pasando: entra por la derecha y sale por la izquierda, una columna cada 'vel' ms, como MD_Parola.
  // Quieto: centrado; "cae" desde arriba si así entra, se queda 'pausa' ms y sale subiendo.
  bool cuadroPropio(uint32_t ahora) {
    if (!propio) return true;
    uint32_t t = ahora - pT0;
    if (pCorre) {
      uint32_t paso = t / (pVel ? pVel : 1);
      if (paso > (uint32_t)pn + 32) { propio = false; return true; }
      uint32_t clave = paso * 64 + (ahora / 40) % 64;
      if (clave != pUlt) { pUlt = clave; dibujar((int)paso - 32, 0, ahora); }
      return false;
    }
    uint32_t v2 = pVel / 2 > 10 ? pVel / 2 : 10, ent = pEntra == EF_CAER ? 8 * v2 : 0;
    int ini = -(32 - (int)pn) / 2, corre;
    if (t < ent) corre = 8 - (int)(t / v2);
    else if (t < ent + pPausa) corre = 0;
    else if (t < ent + pPausa + 8 * v2) corre = 1 + (int)((t - ent - pPausa) / v2);
    else { propio = false; return true; }
    uint32_t clave = (uint32_t)(corre + 1) * 64 + (ahora / 40) % 64;
    if (clave != pUlt) { pUlt = clave; dibujar(ini, corre, ahora); }
    return false;
  }
  bool esPropio() const { return propio; }
  uint16_t columnasPropio() const { return pn; }
  void mostrar(const char* t, Efecto entra, Efecto sale, uint16_t pausa, uint16_t vel) override {
    // 2.0: se borra antes de empezar. Si lo anterior quedó quieto (lo que parpadea, la hora fija,
    // "¡Festivo!"), los efectos que corren lo empujaban junto con el texto nuevo y se veían
    // pegados ("...0,6%AZUCAR", "...13.904CACAO NY").
    p.displayClear();
    snprintf(buf, sizeof(buf), "%s", t);
    propio = false;
    for (const uint8_t* q = (const uint8_t*)buf; *q; q++) if (iconoAnimado(*q)) { propio = true; break; }
    if (propio) { armar(buf); pCorre = entra == EF_CORRER || pn > columnas(); pVel = vel; pPausa = pausa; pEntra = entra; pT0 = millis(); pUlt = 0xFFFFFFFF; }
    if (entra == EF_CORRER) p.displayText(buf, PA_LEFT, vel, 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
    // 1.3.1: las transiciones (entrar y salir) van al doble de rápido que el texto que corre
    else p.displayText(buf, PA_CENTER, vel / 2 > 10 ? vel / 2 : 10, pausa, parola(entra), parola(sale));
  }
  void fijo(const char* t) override {
    propio = false;                                  // 2.0.36
    snprintf(buf, sizeof(buf), "%s", t);
    p.displayText(buf, PA_CENTER, 0, 0, PA_PRINT, PA_NO_EFFECT);
    p.displayAnimate();
  }
  bool termino() override {
    if (propio) {
#ifdef IMITACION_PAROLA
      propio = false; return true;                   // en la prueba del computador el reloj lo lleva la prueba
#else
      return cuadroPropio(millis());
#endif
    }
    return p.displayAnimate();
  }
  uint16_t columnas() override { return N_MODULOS * 8; }
  // 2.0.5: el ancho se calcula aquí, letra por letra, SIN usar getTextColumns de MD_Parola. Esa función
  // usa el mismo búfer donde MD_Parola guarda la letra que está pasando; en la 2.0.4 la hora se medía
  // en cada vuelta del programa (para los dos puntos angostos) y, mientras un texto corría, ese búfer
  // quedaba con la última letra de la hora ("m" de "am"): el texto salía como "mmmmh", ilegible.
  uint16_t anchoTexto(const char* t) override {
    MD_MAX72XX* mx = p.getGraphicObject(); uint8_t tmp[16]; uint16_t w = 0;
    for (const uint8_t* q = (const uint8_t*)t; *q; q++) {
      uint8_t a = anchoPropio[*q];
      if (a == 0xFF) a = mx->getChar(*q, sizeof(tmp), tmp);   // de la tabla de la letra (no toca nada más)
      w += a;
      if (a && q[1]) w += 1;                           // una columna entre letras, como MD_Parola
    }
    return w;
  }
  void encender(bool si) override { p.displayShutdown(!si); }
  // 2.0.29: animaciones (gotas, rayo, confeti). MD_MAX72XX cuenta las columnas desde la derecha y las filas desde arriba.
  void puntos(const uint8_t* col) override {
    propio = false;                                  // 2.0.36
    MD_MAX72XX* mx = p.getGraphicObject();
    mx->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF); mx->clear();
    for (int x = 0; x < 32; x++) for (int y = 0; y < 8; y++) if (col[x] & (1 << y)) mx->setPoint(y, 31 - x, true);
    mx->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  }
};

// La pantalla que usa el programa (para cambiarla, cambie esta línea)
PantallaMax7219 matriz;
Pantalla& PANT = matriz;
