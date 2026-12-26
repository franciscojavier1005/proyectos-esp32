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
  {0x16, letraArena0}, {0x17, letraArena1}, {0x18, letraArena2}, {0x19, letraArena3} // 2.0.2
};
class PantallaMax7219 : public Pantalla {
  MD_Parola p;
  char buf[260];
  uint8_t anchoPropio[256];                          // 2.0.5: ancho de cada letra propia (0xFF = de la fuente)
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
  void mostrar(const char* t, Efecto entra, Efecto sale, uint16_t pausa, uint16_t vel) override {
    // 2.0: se borra antes de empezar. Si lo anterior quedó quieto (lo que parpadea, la hora fija,
    // "¡Festivo!"), los efectos que corren lo empujaban junto con el texto nuevo y se veían
    // pegados ("...0,6%AZUCAR", "...13.904CACAO NY").
    p.displayClear();
    snprintf(buf, sizeof(buf), "%s", t);
    if (entra == EF_CORRER) p.displayText(buf, PA_LEFT, vel, 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
    // 1.3.1: las transiciones (entrar y salir) van al doble de rápido que el texto que corre
    else p.displayText(buf, PA_CENTER, vel / 2 > 10 ? vel / 2 : 10, pausa, parola(entra), parola(sale));
  }
  void fijo(const char* t) override {
    snprintf(buf, sizeof(buf), "%s", t);
    p.displayText(buf, PA_CENTER, 0, 0, PA_PRINT, PA_NO_EFFECT);
    p.displayAnimate();
  }
  bool termino() override { return p.displayAnimate(); }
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
    MD_MAX72XX* mx = p.getGraphicObject();
    mx->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF); mx->clear();
    for (int x = 0; x < 32; x++) for (int y = 0; y < 8; y++) if (col[x] & (1 << y)) mx->setPoint(y, 31 - x, true);
    mx->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  }
};

// La pantalla que usa el programa (para cambiarla, cambie esta línea)
PantallaMax7219 matriz;
Pantalla& PANT = matriz;
