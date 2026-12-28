// =====================================================================
//  pantalla.h — capa de dibujo común para las 6 pantallas posibles.
//  Todo se dibuja sobre Adafruit_GFX; el texto (con tildes) lo pone
//  U8g2_for_Adafruit_GFX con fuentes Latin-1 "_tf".
// =====================================================================
#pragma once
#include <Adafruit_GFX.h>
#include <U8g2_for_Adafruit_GFX.h>
#include "config.h"
#include "logica.h"

#define RGB565(r, g, b) ((uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))

// 1.4: vista espejo en la página web. Las TFT no se pueden leer (solo se les escribe),
// así que cada dibujo se copia también, en blanco y negro, a una imagen de 1 bit en la
// memoria (9,6 KB en la de 2,8"). Esa copia solo se crea la primera vez que alguien abre
// el espejo, para no gastar memoria si no se usa.
#if !defined(PANTALLA_SSD1306_128x64) && !defined(PANTALLA_SH1106_128x64) && !defined(PANTALLA_ST7920_128x64)
template <class BASE> class ConEspejo : public BASE {
 public:
  using BASE::BASE;
  GFXcanvas1* sombra = nullptr;
  bool recienActivado = false;
  void espejoActivar() {
    if (sombra) return;
    sombra = new GFXcanvas1(this->width(), this->height());
    if (sombra && !sombra->getBuffer()) { delete sombra; sombra = nullptr; }
    recienActivado = sombra != nullptr;
  }
  // claro u oscuro según el brillo del color RGB565 (así la copia se parece a la pantalla)
  static uint16_t claro(uint16_t c) { return (((c >> 11) & 31) * 2 + ((c >> 5) & 63) * 2 + (c & 31)) > 120 ? 1 : 0; }
  void drawPixel(int16_t x, int16_t y, uint16_t c) { BASE::drawPixel(x, y, c); if (sombra) sombra->drawPixel(x, y, claro(c)); }
  void writePixel(int16_t x, int16_t y, uint16_t c) { BASE::writePixel(x, y, c); if (sombra) sombra->drawPixel(x, y, claro(c)); }
  void writeFillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) { BASE::writeFillRect(x, y, w, h, c); if (sombra) sombra->fillRect(x, y, w, h, claro(c)); }
  void writeFastHLine(int16_t x, int16_t y, int16_t w, uint16_t c) { BASE::writeFastHLine(x, y, w, c); if (sombra) sombra->drawFastHLine(x, y, w, claro(c)); }
  void writeFastVLine(int16_t x, int16_t y, int16_t h, uint16_t c) { BASE::writeFastVLine(x, y, h, c); if (sombra) sombra->drawFastVLine(x, y, h, claro(c)); }
  void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) { BASE::fillRect(x, y, w, h, c); if (sombra) sombra->fillRect(x, y, w, h, claro(c)); }
  void drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t c) { BASE::drawFastHLine(x, y, w, c); if (sombra) sombra->drawFastHLine(x, y, w, claro(c)); }
  void drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t c) { BASE::drawFastVLine(x, y, h, c); if (sombra) sombra->drawFastVLine(x, y, h, claro(c)); }
};
#endif

#if defined(PANTALLA_SSD1306_128x64)
  #include <Wire.h>
  #include <Adafruit_SSD1306.h>
  #define ES_COLOR 0
  Adafruit_SSD1306 dsp(128, 64, &Wire, -1);
#elif defined(PANTALLA_SH1106_128x64)
  #include <Wire.h>
  #include <Adafruit_SH110X.h>
  #define ES_COLOR 0
  Adafruit_SH1106G dsp(128, 64, &Wire, -1);
#elif defined(PANTALLA_ST7920_128x64)
  // 1.8: LCD gráfica 12864 con ST7920, modo serie por software (lento y estable: con SPI rápido
  // salía desordenada). Se dibuja en una memoria de 1 KB con el mismo orden que la OLED (así
  // sirven igual la vista espejo y todo lo demás) y display() la manda por los 3 cables.
  // No usa la librería U8g2 (sus fuentes chocarían con las de U8g2_for_Adafruit_GFX).
  #define ES_COLOR 0
  class PantallaST7920 : public Adafruit_GFX {
   public:
    PantallaST7920() : Adafruit_GFX(128, 64) {}
    uint8_t buf[1024];                    // por páginas de 8 filas, como la SSD1306
    uint8_t enviado[1024];                // lo que ya tiene la LCD, fila por fila (para mandar solo lo que cambia)
    bool primera = true;
    void drawPixel(int16_t x, int16_t y, uint16_t c) {
      if (x < 0 || y < 0 || x >= 128 || y >= 64) return;
      uint8_t& b = buf[x + (y / 8) * 128]; uint8_t m = 1 << (y & 7);
      if (c) b |= m; else b &= ~m;
    }
    void fillScreen(uint16_t c) { memset(buf, c ? 0xFF : 0x00, sizeof(buf)); }
    uint8_t* getBuffer() { return buf; }
    void clearDisplay() { fillScreen(0); }
    void byteSerie(uint8_t b) {           // MSB primero; el ST7920 lee en el flanco de subida
      for (int i = 7; i >= 0; i--) {
        digitalWrite(PIN_ST_DATOS, (b >> i) & 1);
        delayMicroseconds(1); digitalWrite(PIN_ST_RELOJ, HIGH);
        delayMicroseconds(1); digitalWrite(PIN_ST_RELOJ, LOW);
      }
    }
    void enviar(bool dato, uint8_t b) {   // sincronía 0xF8 (orden) o 0xFA (dato), luego dos nibbles
      digitalWrite(PIN_ST_CS, HIGH);
      byteSerie(dato ? 0xFA : 0xF8); byteSerie(b & 0xF0); byteSerie((b << 4) & 0xF0);
      digitalWrite(PIN_ST_CS, LOW);
      delayMicroseconds(dato ? 10 : 80);  // el ST7920 tarda unos 72 µs por orden
    }
    void orden(uint8_t c) { enviar(false, c); }
    bool begin() {
      pinMode(PIN_ST_CS, OUTPUT); pinMode(PIN_ST_DATOS, OUTPUT); pinMode(PIN_ST_RELOJ, OUTPUT);
      digitalWrite(PIN_ST_CS, LOW); digitalWrite(PIN_ST_RELOJ, LOW);
      delay(50);
      orden(0x30); orden(0x30);           // modo básico, 8 bits
      orden(0x0C);                        // pantalla encendida, sin cursor
      orden(0x01); delay(3);              // borra la memoria de texto
      orden(0x06);                        // avance a la derecha
      orden(0x34); orden(0x36);           // modo extendido + gráficos encendidos
      clearDisplay(); primera = true; display();
      return true;
    }
    void encender(bool si) {
      if (si) { orden(0x30); orden(0x0C); orden(0x34); orden(0x36); primera = true; display(); }
      else { orden(0x30); orden(0x08); }
    }
    // La LCD guarda 128x64 como 256x32: las filas 32 a 63 van a la derecha de las 0 a 31.
    // Se manda cada fila (16 bytes, izquierda a derecha, bit alto = píxel de la izquierda).
    void display() {
      for (int y = 0; y < 64; y++) {
        uint8_t fila[16]; bool cambio = primera;
        for (int xb = 0; xb < 16; xb++) {
          uint8_t v = 0;
          for (int k = 0; k < 8; k++) if (buf[xb * 8 + k + (y / 8) * 128] & (1 << (y & 7))) v |= 0x80 >> k;
          fila[xb] = v;
          if (enviado[y * 16 + xb] != v) cambio = true;
        }
        if (!cambio) continue;
        orden(0x80 | (y & 31));             // fila (vertical)
        orden(0x80 | (y < 32 ? 0 : 8));     // columna en palabras de 16 bits (horizontal)
        for (int xb = 0; xb < 16; xb++) { enviar(true, fila[xb]); enviado[y * 16 + xb] = fila[xb]; }
      }
      primera = false;
    }
  };
  PantallaST7920 dsp;
#elif defined(PANTALLA_ST7735_128x128)
  #include <SPI.h>
  #include <Adafruit_ST7735.h>
  #define ES_COLOR 1
  ConEspejo<Adafruit_ST7735> dsp(PIN_CS, PIN_DC, PIN_RST);
#elif defined(PANTALLA_ST7789_240x240) || defined(PANTALLA_ST7789_240x280) || defined(PANTALLA_ST7789_240x320)
  #include <SPI.h>
  #include <Adafruit_ST7789.h>
  #define ES_COLOR 1
  ConEspejo<Adafruit_ST7789> dsp(PIN_CS, PIN_DC, PIN_RST);
#elif defined(PANTALLA_ILI9341_320x240)
  #include <SPI.h>
  #include <Adafruit_ILI9341.h>
  #define ES_COLOR 1
  ConEspejo<Adafruit_ILI9341> dsp(PIN_CS, PIN_DC, PIN_RST);
#else
  #error "Elija una pantalla en config.h"
#endif

U8G2_FOR_ADAFRUIT_GFX u8f;

// ---------------- Paleta: colores suaves (pastel) sobre fondo oscuro ----
struct Paleta { uint16_t fondo, texto, tenue, verde, rojo, azul, ambar, morado, menta, rosa; };
#if ES_COLOR
const Paleta COL = { RGB565(0x1B, 0x24, 0x30), RGB565(0xF2, 0xEF, 0xE9), RGB565(0xA9, 0xB4, 0xC2),
                     RGB565(0x9B, 0xE3, 0xB0), RGB565(0xFF, 0x9A, 0xA2), RGB565(0xA0, 0xC4, 0xFF),
                     RGB565(0xFF, 0xD6, 0xA5), RGB565(0xCD, 0xB4, 0xDB), RGB565(0xB5, 0xEA, 0xD7),
                     RGB565(0xFF, 0xC8, 0xDD) };
const uint16_t ALERTA_FONDO = RGB565(0xB0, 0x22, 0x2E);
#else
const Paleta COL = { 0, 1, 1, 1, 1, 1, 1, 1, 1, 1 };
const uint16_t ALERTA_FONDO = 1;
#endif

// ---------------- Tamaño y fuentes según la pantalla ----------------
// 2.0.50 (para que quepan las versiones nuevas): en las pantallas de 128x64, TAM es una constante; así el
// compilador deja fuera del programa las letras grandes y el código de las pantallas de 128x128 y 240.
#if defined(PANTALLA_SSD1306_128x64) || defined(PANTALLA_SH1106_128x64) || defined(PANTALLA_ST7920_128x64)
#define TAM_FIJO 1
int W = 128, H = 64; constexpr int TAM = 0;
#else
int W = 128, H = 64, TAM = 0;          // TAM: 0 = 128x64, 1 = 128x128, 2 = 240 o más
#endif
const uint8_t* F_RELOJ = u8g2_font_fub30_tf;
// 2.0.35 (pedido suyo: en la LCD vio mensajes en letra delgada): la letra angosta de respaldo es
// helvR08, salvo en la LCD 12864, donde todo va en negrita (helvB08)
#if defined(PANTALLA_ST7920_128x64)
const uint8_t* F_DELGADA = u8g2_font_helvB08_tf;
#else
const uint8_t* F_DELGADA = u8g2_font_helvR08_tf;
#endif   // 1.6: la hora grande del modo noche
const uint8_t* F_ENORME;   // 1.9.7: la temperatura de la pantalla del clima
const uint8_t* F_TIT;  const uint8_t* F_TXT;  const uint8_t* F_NEG;  const uint8_t* F_GRANDE;  const uint8_t* F_CHICA;  const uint8_t* F_MINI;
int altoLinea = 11, altoCab = 12;

static int medirUtf8(const char* s) { return u8f.getUTF8Width(s); }

void pantallaIniciar() {
#if defined(PANTALLA_SSD1306_128x64)
  Wire.begin(PIN_SDA, PIN_SCL); Wire.setClock(400000);
  dsp.begin(SSD1306_SWITCHCAPVCC, OLED_DIRECCION_I2C);
#elif defined(PANTALLA_SH1106_128x64)
  Wire.begin(PIN_SDA, PIN_SCL); Wire.setClock(400000);
  dsp.begin(OLED_DIRECCION_I2C, true);
#elif defined(PANTALLA_ST7920_128x64)
  dsp.begin();
#elif defined(PANTALLA_ST7735_128x128)
  SPI.begin(PIN_SCK, -1, PIN_MOSI, PIN_CS);
  dsp.initR(INITR_144GREENTAB);
  dsp.setSPISpeed(20000000);
#elif defined(PANTALLA_ILI9341_320x240)
  SPI.begin(PIN_SCK, -1, PIN_MOSI, PIN_CS);      // sin MISO: la placa solo escribe en la pantalla
  dsp.begin(SPI_HZ);
#else
  SPI.begin(PIN_SCK, -1, PIN_MOSI, PIN_CS);
  #if defined(PANTALLA_ST7789_240x240)
    dsp.init(240, 240, PIN_CS < 0 ? SPI_MODE3 : SPI_MODE0);   // las 1,3" sin pin CS usan modo 3
  #elif defined(PANTALLA_ST7789_240x280)
    dsp.init(240, 280);
  #else
    dsp.init(240, 320);
  #endif
  dsp.setSPISpeed(40000000);
#endif
#if PIN_BL >= 0
  pinMode(PIN_BL, OUTPUT); digitalWrite(PIN_BL, HIGH);
#endif
  dsp.setRotation(ROTACION_PANTALLA);
  W = dsp.width(); H = dsp.height();
#ifndef TAM_FIJO
  TAM = (W >= 200 || H >= 200) ? 2 : (H >= 100 ? 1 : 0);
#endif
  if (TAM == 0) {
    // 1.4: OLED de 0,96". Las fuentes helv de u8g2 vienen de las de 100 ppp: helvB08
    // ya tiene mayúsculas de 8 px y helvB10 de 11 px (demasiado grande para 128 px de
    // ancho: en la placa real los nombres se comían las cifras). Todo en helvB08 negrita;
    // la etiqueta se achica (helvR08) o se recorta antes que la cifra, que siempre sale entera.
    // 1.9.8 (23-dic, pedido suyo): TODO en negrita en 128x64 (OLED y LCD 12864); la letra delgada
    // (helvR08) se leía mal. La chica también es helvB08: si algo no cabe, se recorta, nunca delgada.
    F_TIT = u8g2_font_helvB08_tf; F_CHICA = u8g2_font_helvB08_tf; F_MINI = u8g2_font_helvB08_tf;
    F_TXT = u8g2_font_helvB08_tf; F_NEG = u8g2_font_helvB08_tf; F_GRANDE = u8g2_font_helvB14_tf; F_ENORME = u8g2_font_helvB24_tf;
    altoLinea = 12; altoCab = 12;
  } else if (TAM == 1) {
    F_TIT = u8g2_font_helvB08_tf; F_CHICA = u8g2_font_helvR08_tf; F_MINI = u8g2_font_helvR08_tf; F_TXT = u8g2_font_helvB08_tf; F_NEG = u8g2_font_helvB08_tf; F_GRANDE = u8g2_font_helvB18_tf; F_ENORME = u8g2_font_fub30_tf;
    altoLinea = 12; altoCab = 16;
  } else {
    F_TIT = u8g2_font_helvB12_tf; F_CHICA = u8g2_font_helvR08_tf; F_MINI = u8g2_font_helvR08_tf; F_TXT = u8g2_font_helvR12_tf; F_NEG = u8g2_font_helvB12_tf; F_GRANDE = u8g2_font_helvB24_tf; F_ENORME = u8g2_font_fub30_tf;
    altoLinea = 21; altoCab = 26;
  }
  u8f.begin(dsp);
  u8f.setFontMode(1);                 // transparente: no pinta fondo detrás de cada letra
  u8f.setFontDirection(0);
}

int anchoBarra = 128;                 // la barra de tiempo deja sitio a los puntos de página
void limpiar(uint16_t fondo = COL.fondo) {
  anchoBarra = W;
#if ES_COLOR
  dsp.fillScreen(fondo);
#else
  dsp.clearDisplay();
  if (fondo) dsp.fillRect(0, 0, W, H, 1);
#endif
}
// 1.4: datos para el espejo de la página web. formato 0 = búfer de la OLED (páginas de
// 8 filas, como lo guarda la librería); 1 = imagen de 1 bit por filas (copia de la TFT).
bool espejoDatos(const uint8_t*& datos, size_t& n, uint8_t& formato, uint16_t& w, uint16_t& h) {
#if ES_COLOR
  dsp.espejoActivar();
  if (!dsp.sombra) return false;
  datos = dsp.sombra->getBuffer(); w = dsp.sombra->width(); h = dsp.sombra->height();
  n = (size_t)((w + 7) / 8) * h; formato = 1;
#else
  datos = dsp.getBuffer(); w = 128; h = 64; n = 128 * 64 / 8; formato = 0;
  if (!datos) return false;
#endif
  return true;
}
bool espejoPideRedibujar() {
#if ES_COLOR
  if (dsp.recienActivado) { dsp.recienActivado = false; return true; }
#endif
  return false;
}

// 1.4: apagar y encender la pantalla (modo ahorro). La OLED se apaga del todo con su
// comando (gasta casi nada). La TFT apaga el panel y, si la luz de fondo va a un pin
// (PIN_BL), también la luz, que es lo que más consume.
bool pantallaPrendida = true;
void pantallaEncender(bool si) {
  if (si == pantallaPrendida) return;
  pantallaPrendida = si;
#if ES_COLOR
  dsp.sendCommand(si ? 0x29 : 0x28);                  // DISPON / DISPOFF
  #if PIN_BL >= 0
  digitalWrite(PIN_BL, si ? HIGH : LOW);
  #endif
#elif defined(PANTALLA_ST7920_128x64)
  dsp.encender(si);                                   // 1.8: la luz de fondo de la LCD va fija a 5 V
#else
  Wire.beginTransmission(OLED_DIRECCION_I2C);         // SSD1306 y SH1106: 0xAF prende, 0xAE apaga
  Wire.write((uint8_t)0x00); Wire.write((uint8_t)(si ? 0xAF : 0xAE));
  Wire.endTransmission();
#endif
}

// 1.6: brillo bajo de noche. La OLED baja su contraste (comando 0x81); la TFT baja la luz de
// fondo solo si va a un pin (PIN_BL) con PWM.
bool brilloBajo = false;
void pantallaBrillo(bool bajo) {
  if (bajo == brilloBajo) return;
  brilloBajo = bajo;
#if ES_COLOR
  #if PIN_BL >= 0
  analogWrite(PIN_BL, bajo ? 25 : 255);
  #endif
#elif defined(PANTALLA_ST7920_128x64)
  (void)bajo;                                         // 1.8: la LCD 12864 no tiene brillo por programa (luz de fondo fija)
#else
  Wire.beginTransmission(OLED_DIRECCION_I2C);
  Wire.write((uint8_t)0x00); Wire.write((uint8_t)0x81); Wire.write((uint8_t)(bajo ? 0x01 : 0xCF));
  Wire.endTransmission();
#endif
}

// 1.9.1 (23-dic): la librería del SH1106 (OLED 1,3") solo manda a la pantalla la zona que se
// dibujó desde el último envío. Las transiciones escriben directo en la memoria y esa zona no
// se enteraba: en la pantalla quedaban pedazos de la pantalla anterior. Aquí se marca la pantalla
// entera antes de cada envío (dos puntos en las esquinas, con el mismo valor que ya tienen).
void marcarTodo() {
#if defined(PANTALLA_SH1106_128x64)
  uint8_t* b = dsp.getBuffer(); if (!b) return;
  dsp.drawPixel(0, 0, (b[0] & 0x01) ? 1 : 0);
  dsp.drawPixel(127, 63, (b[127 + 7 * 128] & 0x80) ? 1 : 0);
#endif
}
void mostrar() {
#if !ES_COLOR
  marcarTodo();
  dsp.display();
#endif
}

// 1.9 (22-dic): transiciones suaves entre pantallas, según el contenido (solo en las pantallas
// de un color: OLED y LCD 12864; en las TFT de color el borrado se notaría).
//   1 = el cuerpo nuevo entra de abajo hacia arriba (noticias y textos)
//   2 = el cuerpo nuevo entra deslizándose desde la derecha (clima y lo demás)
//   3 = por mitades: primero la mitad de arriba y luego la de abajo (LCD 12864: su línea
//       serie es lenta y el deslizado se vería a saltos)
// La franja del título cambia de una vez; se mueve solo lo de abajo. Unos 6 cuadros, ~0,2 s.
#if !ES_COLOR
uint8_t bufAntes[128 * 64 / 8], bufNuevo[128 * 64 / 8];
void guardarAntes() { memcpy(bufAntes, dsp.getBuffer(), sizeof(bufAntes)); }
static inline bool pixelDe(const uint8_t* b, int x, int y) { return b[x + (y >> 3) * 128] & (1 << (y & 7)); }
static inline void ponerPixel(uint8_t* b, int x, int y, bool on) { uint8_t m = 1 << (y & 7); if (on) b[x + (y >> 3) * 128] |= m; else b[x + (y >> 3) * 128] &= ~m; }
void transicion(int tipo, int desdeY) {
  uint8_t* b = dsp.getBuffer(); if (!b || tipo <= 0) return;
  memcpy(bufNuevo, b, sizeof(bufNuevo));
  if (tipo == 3) {
    for (int pg = 4; pg < 8; pg++) memcpy(b + pg * 128, bufAntes + pg * 128, 128);   // abajo sigue lo de antes
    mostrar(); delay(150);
    memcpy(b, bufNuevo, sizeof(bufNuevo)); return;
  }
  const int pasos = 6; int alto = 64 - desdeY;
  for (int k = 1; k < pasos; k++) {
    float f = (float)k / pasos; f = 1.0f - (1.0f - f) * (1.0f - f);          // arranca rápido y frena al llegar
    if (tipo == 1) {
      int d = (int)(alto * f + 0.5f), corte = 64 - d;
      for (int y = desdeY; y < 64; y++) for (int x = 0; x < 128; x++)
        ponerPixel(b, x, y, y < corte ? pixelDe(bufAntes, x, y + d) : pixelDe(bufNuevo, x, y - corte + desdeY));
    } else {
      int d = (int)(128 * f + 0.5f), corte = 128 - d;
      for (int y = desdeY; y < 64; y++) for (int x = 0; x < 128; x++)
        ponerPixel(b, x, y, x < corte ? pixelDe(bufAntes, x + d, y) : pixelDe(bufNuevo, x - corte, y));
    }
    mostrar(); delay(15);
  }
  memcpy(b, bufNuevo, sizeof(bufNuevo));
}
#else
void guardarAntes() {}
void transicion(int, int) {}
#endif

// setFont() de la librería vuelve a poner el modo opaco cada vez que cambia la fuente;
// sin el setFontMode(1) cada letra pinta un recuadro negro sobre las barras y fondos de color.
void fuente(const uint8_t* f) { u8f.setFont(f); u8f.setFontMode(1); }
void texto(int x, int y, const char* s, uint16_t c = COL.texto) { u8f.setForegroundColor(c); u8f.drawUTF8(x, y, s); }
int ancho(const char* s) { return u8f.getUTF8Width(s); }
void textoDer(int xDer, int y, const char* s, uint16_t c = COL.texto) { texto(xDer - ancho(s), y, s, c); }
void textoCentro(int y, const char* s, uint16_t c = COL.texto) { texto((W - ancho(s)) / 2, y, s, c); }
void textoCentroEn(int xc, int y, const char* s, uint16_t c = COL.texto) { texto(xc - ancho(s) / 2, y, s, c); }

// Mayúsculas en UTF-8 para el español (á é í ó ú ñ ü también)
void mayusculas(char* s) {
  for (unsigned char* p = (unsigned char*)s; *p; p++) {
    if (*p >= 'a' && *p <= 'z') *p -= 32;
    else if (*p == 0xC3 && p[1] >= 0xA0 && p[1] <= 0xBE && p[1] != 0xB7) { p[1] -= 0x20; p++; }
  }
}
// Recorta al ancho dado sin partir una letra con tilde
void recortarAncho(char* t, int w) {
  while (ancho(t) > w && strlen(t) > 1) { size_t L = strlen(t) - 1; while (L > 0 && ((unsigned char)t[L] & 0xC0) == 0x80) L--; t[L] = 0; }
}

// Abreviatura de ciudad para la OLED: tres letras en mayúscula, sin tilde (Bogotá = BOG)
void abreviarCiudad(const char* nombre, char* out, size_t n) {
  // 1.5: abreviaturas de las capitales del mundo
  // En la OLED solo caben 3 letras con temperatura, máx/mín y lluvia en la misma fila.
  static const char* const A[][2] = {{"Buenos Aires","BUE"},{"Ciudad de M","MEX"},{"Nueva York","NY"},{"San Jos","SJO"},{"La Habana","HAB"},
                                     {"Tokio","TOK"},{"Pekín","PEK"},{"Seúl","SEU"},{"París","PAR"},{"Madrid","MAD"},{"Lima","LIM"},{"Brasilia","BSB"},
                                     {"São Paulo","SAO"},{"Río de Janeiro","RIO"},{"Sídney","SYD"},{"Moscú","MOS"},
                                     {"Londres","LON"},{"Múnich","MUN"},{"Caracas","CCS"},
                                     {"Nueva Delhi","DEL"},{"Tel Aviv","TLV"},{"Teherán","THR"},{"Pretoria","PRE"},{"El Cairo","CAI"},{"Roma","ROM"}};   // 1.9; 2.0.32
  for (auto& a : A) if (!strncmp(nombre, a[0], strlen(a[0]))) { snprintf(out, n, "%s", a[1]); return; }
  size_t k = 0;
  for (const unsigned char* p = (const unsigned char*)nombre; *p && k < 3 && k + 1 < n; p++) {
    unsigned char c = *p;
    if (c == 0xC3 && p[1]) { unsigned char d = *++p; c = (d >= 0xA0 && d <= 0xA5) || (d >= 0x80 && d <= 0x85) ? 'A' : (d >= 0xA8 && d <= 0xAB) || (d >= 0x88 && d <= 0x8B) ? 'E' :
                              (d >= 0xAC && d <= 0xAF) || (d >= 0x8C && d <= 0x8F) ? 'I' : (d >= 0xB2 && d <= 0xB6) || (d >= 0x92 && d <= 0x96) ? 'O' :
                              (d >= 0xB9 && d <= 0xBC) || (d >= 0x99 && d <= 0x9C) ? 'U' : (d == 0xB1 || d == 0x91) ? 'N' : 0; if (!c) continue; }
    else if (c == ' ' || c == '.' || c >= 0x80) continue;
    out[k++] = (c >= 'a' && c <= 'z') ? c - 32 : c;
  }
  out[k] = 0;
}

// Cabecera: franja de color con el título a la izquierda y la hora a la derecha.
// Devuelve la coordenada Y donde empieza el cuerpo.
// 1.4: indicador de conexión en la barra del título. estadoRed: 0 sin Wi-Fi, 1 Wi-Fi sin
// Internet, 2 con Internet. barrasRed: 0 a 4 según la señal (RSSI). Lo pone el .ino.
int8_t estadoRed = 0, barrasRed = 0;
int anchoIconoRed() { return TAM == 0 ? 11 : (TAM == 1 ? 13 : 19); }
void iconoRed(int x, int yAbajo, uint16_t c) {
  int paso = TAM == 2 ? 4 : 3, ab = TAM == 2 ? 3 : 2, alto = TAM == 2 ? 14 : 8;
  for (int i = 0; i < 4; i++) {
    int h = alto * (i + 1) / 4; if (h < 2) h = 2;
    int xi = x + i * paso;
    if (estadoRed > 0 && i < barrasRed) dsp.fillRect(xi, yAbajo - h, ab, h, c);
    else dsp.drawFastHLine(xi, yAbajo - 1, ab, c);          // barra vacía: solo el piso
  }
  int xf = x + 4 * paso - 1;
  if (estadoRed == 0) {                                     // sin Wi-Fi: una X
    dsp.drawLine(x, yAbajo - alto, xf, yAbajo - 1, c); dsp.drawLine(x, yAbajo - 1, xf, yAbajo - alto, c);
  } else if (estadoRed == 1) {                              // sin Internet: un signo de admiración
    dsp.drawFastVLine(xf + 1, yAbajo - alto, alto - 3, c); dsp.drawPixel(xf + 1, yAbajo - 1, c);
  }
}
// 1.4 (20-dic): true mientras se dibuja una pantalla con datos de fuente NO oficial: el título lleva "*"
bool tituloNoOficial = false;
int tituloDelgado = 0;                              // 1.9.8: cuántas veces un título usó la letra angosta
bool cabeceraInvertida = false;   // 2.0.32: franja invertida (el parpadeo de «Última hora»)
int cabecera(const char* titulo, uint16_t color, const char* hora) {
#if ES_COLOR
  if (cabeceraInvertida) color = COL.rojo;
  dsp.fillRect(0, 0, W, altoCab, color);
  uint16_t ct = cabeceraInvertida ? COL.texto : COL.fondo;
#else
  (void)color;
  uint16_t ct = 0;
  if (cabeceraInvertida) { dsp.fillRect(0, 0, W, altoCab - 1, 0); dsp.drawRect(0, 0, W, altoCab - 1, 1); ct = 1; }
  else dsp.fillRect(0, 0, W, altoCab - 1, 1);
#endif
  fuente(F_TIT);
  int base = altoCab - (TAM == 0 ? 3 : (TAM == 1 ? 4 : 7));
  int xh = W - 3 - ancho(hora) - anchoIconoRed() - 3;
  // título recortado si choca con la hora y el indicador de red
  char t[48]; snprintf(t, sizeof(t), "%s%s", titulo, tituloNoOficial ? "*" : "");
  bool sinHora = false, sinRed = false;
  if (ancho(t) > xh - 6) { fuente(F_CHICA); if (ancho(t) > xh - 6) fuente(F_TIT); }   // 1.4: primero letra más angosta
  // 1.9.8: con todo en negrita, antes de quitar la hora se quita el indicador de señal
  if (ancho(t) > xh - 6) { sinRed = true; xh = W - 3 - ancho(hora) - 2; }
  // y si aún no cabe, solo ese título va en la letra angosta de antes, para no perder la hora
  // 2.0.29 (pedido suyo): en la OLED 1,3 y la LCD 12864 el título no se achica a letra delgada
  if (ancho(t) > xh - 4 && (TAM > 0 || LETRA_PARRAFO_DELGADA)) { fuente(F_DELGADA); if (ancho(t) <= xh - 4) tituloDelgado++; }
  if (ancho(t) > xh - 4) { sinHora = true; xh = W - 3; fuente(F_TIT); }   // título muy largo: se quita también la hora
#ifdef VER_TITULOS
  if (ancho(t) > xh - (sinRed && !sinHora ? 4 : 6)) fprintf(stderr, "TITULO RECORTADO: %s\n", t);
  if (sinHora) fprintf(stderr, "TITULO SIN HORA: %s\n", t);
#endif
  while (ancho(t) > xh - (sinRed && !sinHora ? 4 : 6) && strlen(t) > 1) { size_t L = strlen(t) - 1; while (L > 0 && ((unsigned char)t[L] & 0xC0) == 0x80) L--; t[L] = 0; }
  texto(3, base, t, ct);
  if (!sinHora) {
    fuente(F_TIT);
    textoDer(W - 3, base, hora, ct);
    if (!sinRed) iconoRed(W - 3 - ancho(hora) - anchoIconoRed() - 2, base, ct);
  }
  return altoCab + 1;
}

// ---------------- Íconos simples del tiempo ----------------
void nube(int x, int y, int s, uint16_t c) {           // x,y = esquina sup. izq., s = tamaño
  dsp.fillCircle(x + s * 3 / 10, y + s * 6 / 10, s * 2 / 10, c);
  dsp.fillCircle(x + s * 55 / 100, y + s * 45 / 100, s * 27 / 100, c);
  dsp.fillCircle(x + s * 78 / 100, y + s * 62 / 100, s * 18 / 100, c);
  dsp.fillRect(x + s * 3 / 10, y + s * 6 / 10, s * 48 / 100, s * 2 / 10, c);
}
uint8_t faseIcono = 0;   // 2.0.1: los íconos se animan (la lluvia cae, el sol brilla, el rayo titila)
void icono(int x, int y, int s, int codigo, bool dia = true) {
  TipoCielo t = tipoCielo(codigo);
  uint16_t sol = ES_COLOR ? COL.ambar : 1, gris = ES_COLOR ? COL.tenue : 1, agua = ES_COLOR ? COL.azul : 1;
  uint16_t fondo = ES_COLOR ? COL.fondo : 0;
  int f = faseIcono & 1;
  if (t == CIELO_DESPEJADO || t == CIELO_PARCIAL) {
    int cx = x + s / 2 - (t == CIELO_PARCIAL ? s / 8 : 0), cy = y + s / 2 - (t == CIELO_PARCIAL ? s / 8 : 0), r = s / 5;
    if (dia) {
      dsp.fillCircle(cx, cy, r, sol);
      for (int k = 0; k < 8; k++) {                    // los rayos se alargan y se acortan (brilla)
        float a = k * PI_L / 4; int r1 = r + 2 + s / 20, r2 = r + 2 + s / 6 + ((f + k) & 1 ? 1 : -1) * (s >= 20 ? 1 : 0);
        dsp.drawLine(cx + cos(a) * r1, cy + sin(a) * r1, cx + cos(a) * r2, cy + sin(a) * r2, sol);
      }
    } else {                                           // 2.0.1: luna más llena (gibosa) y una estrellita que titila
      int rl = r + 1 + s / 12;
      dsp.fillCircle(cx, cy, rl, sol);
      dsp.fillCircle(cx + rl * 3 / 4, cy - rl / 3, rl * 2 / 3, fondo);
      int sx = x + s - s / 6, sy = y + s / 6, e = s >= 20 ? 2 + f : 1 + f;
      dsp.drawFastHLine(sx - e, sy, 2 * e + 1, sol); dsp.drawFastVLine(sx, sy - e, 2 * e + 1, sol);
    }
    if (t == CIELO_PARCIAL) nube(x + s / 5, y + s / 4, s * 8 / 10, gris);
    return;
  }
  nube(x, y, s, gris);
  if (t == CIELO_NIEBLA) {
    for (int k = 0; k < 3; k++) dsp.drawFastHLine(x + s / 6 + ((k + f) & 1 ? 2 : 0), y + s * 82 / 100 + k * (s / 12 + 1), s * 2 / 3 - 2, gris);
  } else if (t == CIELO_LLOVIZNA || t == CIELO_LLUVIA) {
    int n = (t == CIELO_LLUVIA) ? 4 : 2, dy = f ? s / 10 : 0;   // las gotas bajan un poco cada medio segundo
    for (int k = 0; k < n; k++) {
      int xx = x + s * (25 + k * 18) / 100, d2 = (k & 1) ? s / 10 - dy : dy;
      if (t == CIELO_LLOVIZNA) dsp.fillCircle(xx, y + s * 86 / 100 + d2, s >= 20 ? 1 : 0, agua);
      else dsp.drawLine(xx, y + s * 82 / 100 + d2, xx - s / 12, y + s * 94 / 100 + d2, agua);
    }
  } else if (t == CIELO_TORMENTA) {
    int xx = x + s / 2;
    {                                                  // el rayo titila: en una fase relleno, en la otra solo su trazo
      if (f) { dsp.drawLine(xx, y + s * 70 / 100, xx - s / 8, y + s * 88 / 100, sol); dsp.drawLine(xx - s / 8, y + s * 88 / 100, xx + s / 30, y + s * 86 / 100, sol);
               dsp.drawLine(xx + s / 30, y + s * 84 / 100, xx - s / 12, y + s, sol); dsp.drawLine(xx - s / 12, y + s, xx + s / 10, y + s * 82 / 100, sol); }
      else   { dsp.fillTriangle(xx, y + s * 70 / 100, xx - s / 8, y + s * 88 / 100, xx + s / 30, y + s * 86 / 100, sol);
               dsp.fillTriangle(xx + s / 30, y + s * 84 / 100, xx - s / 12, y + s, xx + s / 10, y + s * 82 / 100, sol); }
    }
  }
}

// 2.0.28 (26-dic, pedido suyo: «cuando es soleado o nublado no aparece una nube»): el ícono grande
// de la pantalla de Tumaco se anima con todos los cielos, no solo con lluvia: el sol gira sus rayos,
// las nubes pasan despacio, la luna tiene estrellas que titilan y las gotas caen en tres pasos.
// Todo queda dentro del cuadro del ícono (s x s), sin tapar los datos. Avanza con faseIcono.
static int vaivenIcono(int k, int n) { int p = k % (2 * n); return p < n ? p : 2 * n - p; }   // 0..n..0
static void nubeConBorde(int x, int y, int s, uint16_t c, uint16_t fondo) {
  // el borde del color del fondo separa esta nube de lo que tenga detrás (en blanco y negro también)
  nube(x - 1, y, s, fondo); nube(x + 1, y, s, fondo); nube(x, y - 1, s, fondo); nube(x, y + 1, s, fondo);
  nube(x, y, s, c);
}
static void solGirando(int cx, int cy, int r, int s, int k, uint16_t c) {
  dsp.fillCircle(cx, cy, r, c);
  float giro = (k % 4) * PI_L / 16;                          // un cuarto de vuelta entre rayo y rayo
  for (int i = 0; i < 8; i++) {
    float a = i * PI_L / 4 + giro; int r1 = r + 2 + s / 20, r2 = r + 2 + s / 6 + (((k / 2) + i) & 1 ? 1 : 0) * (s >= 20 ? 1 : 0);
    dsp.drawLine(cx + cos(a) * r1, cy + sin(a) * r1, cx + cos(a) * r2, cy + sin(a) * r2, c);
  }
}
static void lunaConEstrellas(int x, int y, int s, int cx, int cy, int rl, int k, uint16_t c, uint16_t fondo) {
  dsp.fillCircle(cx, cy, rl, c);
  dsp.fillCircle(cx + rl * 3 / 4, cy - rl / 3, rl * 2 / 3, fondo);
  const int ex[3] = {80, 76, 10}, ey[3] = {12, 86, 8};           // en % del cuadro (lejos de la temperatura: no se lee «+28°»)
  for (int i = 0; i < 3; i++) {
    int f = (k + i * 2) % 6; if (f >= 4) continue;              // cada estrella se apaga un momento
    int e = (s >= 20 ? 1 : 0) + (f == 1 || f == 2 ? 1 : 0);
    int sx = x + s * ex[i] / 100, sy = y + s * ey[i] / 100;
    if (e <= 0) { dsp.drawPixel(sx, sy, c); continue; }
    dsp.drawFastHLine(sx - e, sy, 2 * e + 1, c); dsp.drawFastVLine(sx, sy - e, 2 * e + 1, c);
  }
}
void iconoAnimado(int x, int y, int s, int codigo, bool dia) {
  TipoCielo t = tipoCielo(codigo);
  uint16_t sol = ES_COLOR ? COL.ambar : 1, gris = ES_COLOR ? COL.tenue : 1, agua = ES_COLOR ? COL.azul : 1;
  uint16_t fondo = ES_COLOR ? COL.fondo : 0;
  int k = faseIcono;
  if (t == CIELO_DESPEJADO) {
    int cx = x + s / 2, cy = y + s / 2, r = s / 5;
    if (dia) solGirando(cx, cy, r, s, k, sol);
    else lunaConEstrellas(x, y, s, cx - s / 12, cy + s / 12, r + 1 + s / 12, k, sol, fondo);
    return;
  }
  if (t == CIELO_PARCIAL) {                                    // sol (o luna) y una nube que pasa
    int cx = x + s * 38 / 100, cy = y + s * 36 / 100, r = s / 6;
    if (dia) solGirando(cx, cy, r, s, k, sol);
    else lunaConEstrellas(x, y, s, cx, cy, r + 1 + s / 14, k, sol, fondo);
    int dx = vaivenIcono(k, 6) * s / 30;                         // 0 a s/5 y de vuelta
    nubeConBorde(x + s / 8 + dx, y + s * 30 / 100, s * 66 / 100, gris, fondo);
    return;
  }
  if (t == CIELO_NUBLADO || t == CIELO_OTRO) {                 // dos nubes: la de atrás quieta, la de adelante pasa
    nube(x + s / 10, y + s / 20, s * 70 / 100, gris);
    int dx = vaivenIcono(k, 6) * s / 30;
    nubeConBorde(x + dx, y + s * 30 / 100, s * 72 / 100, gris, fondo);
    return;
  }
  if (t == CIELO_LLOVIZNA || t == CIELO_LLUVIA) {              // las gotas caen en tres pasos
    nube(x, y - s / 10, s, gris);
    int n = (t == CIELO_LLUVIA) ? 4 : 3;
    for (int i = 0; i < n; i++) {
      int paso = (k + i) % 3, xx = x + s * (22 + i * 20) / 100, yy = y + s * 70 / 100 + paso * s / 10;
      if (t == CIELO_LLOVIZNA) dsp.fillCircle(xx, yy, s >= 20 ? 1 : 0, agua);
      else dsp.drawLine(xx, yy, xx - s / 14, yy + s / 9, agua);
    }
    return;
  }
  icono(x, y, s, codigo, dia);                                 // niebla y tormenta: como antes (ya se mueven)
}

// Flecha de comportamiento: ▲ sube (verde), ▼ baja (rojo), = igual (gris).
// x = borde izquierdo, y = línea base del texto.
int anchoFlecha() { int h = altoLinea * 6 / 11; if (h < 5) h = 5; return h + 2; }
void flecha(int x, int y, int t, uint16_t cSube = 0xFFFF, uint16_t cBaja = 0xFFFF) {
  if (t == TEND_NADA) return;
  int h = altoLinea * 6 / 11; if (h < 5) h = 5;
  int w = h + (h % 2 == 0 ? 1 : 0);                   // ancho impar: punta centrada
  int yb = y - 1, ya = y - h;
#if ES_COLOR
  uint16_t cs = cSube == 0xFFFF ? COL.verde : cSube, cb = cBaja == 0xFFFF ? COL.rojo : cBaja, cg = COL.tenue;
#else
  uint16_t cs = 1, cb = 1, cg = 1; (void)cSube; (void)cBaja;
#endif
  if (t > 0) dsp.fillTriangle(x, yb, x + w - 1, yb, x + w / 2, ya, cs);
  else if (t < 0) dsp.fillTriangle(x, ya, x + w - 1, ya, x + w / 2, yb, cb);
  else { dsp.drawFastHLine(x + 1, ya + h / 3, w - 2, cg); dsp.drawFastHLine(x + 1, ya + h * 2 / 3 + 1, w - 2, cg); }
}

// Fila de tabla: [ícono] etiqueta | valor | [flecha] extra (variación con color)
// 'y' es la línea base; se avanza sola. Devuelve false si ya no cabe.
// tend: 1 sube, -1 baja, 0 igual, TEND_NADA sin flecha. reservarTend deja el
// hueco de la flecha aunque esta fila no tenga, para que la tabla quede alineada.
// ico: código del tiempo (WMO) para dibujar su ícono; -1 = hueco sin ícono; -2 = sin columna.
// 1.5: cielo en palabras de la fila (lo pone dibujarFilas); se dibuja solo si cabe
const char* notaTxt = nullptr; const char* notaTxt2 = nullptr; const char* notaTxt3 = nullptr; int notaX = 0;   // 2.0: nota3 = sigla
// 1.9.9 (23-dic, pedido suyo): las alarmas del mar (puja muy alta, mar de leva) parpadean en su
// sitio: cada medio segundo se alterna el texto normal y el texto en un recuadro lleno (invertido).
bool hayAlarmaEnPantalla = false, faseAlarma = false, valorAlarma = false, valorResalta = false;
bool pantallaAnimada = false;                      // 2.0: la pantalla se redibuja cada medio segundo (sin sonido)
// 2.0.37 (pedido suyo: animar todo lo que se pueda, también en la LCD): las gráficas se dibujan
// solas al entrar (la línea avanza y las barras crecen) durante 1,6 s. En la LCD 12864, que se
// redibuja cada medio segundo, son 3 o 4 cuadros y no se traba. Devuelve de 0 (empieza) a 1 (completa).
extern uint32_t inicioPaso; uint16_t msRevelar = 1600;
float revelado() {
  if (!msRevelar) return 1.0f;
  uint32_t t = millis() - inicioPaso;
  if (t >= msRevelar) return 1.0f;
  pantallaAnimada = true;
  float f = (float)t / msRevelar; return f < 0.15f ? 0.15f : f;
}
// 2.0.37 (pedido suyo): una ola pequeña que se mueve, con la forma del estado del mar que da la
// fuente (Open-Meteo Marine): 0 calma (casi plana), 1 picado (rizos cortos), 2 oleaje (crestas),
// 3 mar de leva (crestas grandes). Va en el hueco de la fila «Hoy» del estado del mar.
int olaEnFila = -1;                                // la ola va en esta fila (estado 0..3) o en ninguna (-1)
extern uint32_t faseOnda;
void olaMini(int x0, int x1, int yc, int est) {
  if (x1 - x0 < 10) return;
  pantallaAnimada = true;
  int amp = est >= 3 ? 4 : (est == 2 ? 3 : (est == 1 ? 2 : 1));
  int lam = est >= 3 ? 14 : (est == 2 ? 10 : (est == 1 ? 5 : 16));
  uint16_t c = ES_COLOR ? (est >= 3 ? COL.rojo : (est == 2 ? COL.ambar : COL.azul)) : 1;
  int yPrev = -1;
  for (int x = x0; x <= x1; x++) {
    float fz = 2 * 3.14159f * (x - x0 + (faseOnda % lam) * (lam / 4 + 1)) / lam, o = sinf(fz);
    if (est >= 2) o = o > 0 ? o * o : -0.4f * o * o;                  // crestas puntudas
    else if (est == 1) o = o > 0 ? 1 : -1;                             // picado: dientes cortos
    int y = yc - (int)lroundf(amp * o);
    if (yPrev >= 0) dsp.drawLine(x - 1, yPrev, x, y, c); else dsp.drawPixel(x, y, c);
    yPrev = y;
  }
}
// 2.0.1: texto que parpadea sin ser alarma (fecha especial): igual, pero no suena el zumbador
void textoParpadeo(int x, int y, const char* t, uint16_t c) {
  pantallaAnimada = true;
  if (faseAlarma) {
    int a = u8f.getFontAscent(), dsc = -u8f.getFontDescent();
    dsp.fillRect(x - 2, y - a, ancho(t) + 4, a + dsc + 1, c);
    texto(x, y, t, COL.fondo);
  } else texto(x, y, t, c);
}
void textoAlarma(int x, int y, const char* t, uint16_t c) {
  hayAlarmaEnPantalla = true;
  if (faseAlarma) {
    int a = u8f.getFontAscent(), dsc = -u8f.getFontDescent();
    dsp.fillRect(x - 2, y - a, ancho(t) + 4, a + dsc + 1, c);   // sin tocar las filas de arriba y de abajo
    texto(x, y, t, COL.fondo);
  } else texto(x, y, t, c);
}
const uint8_t* fuenteNota() { return TAM == 2 ? F_TXT : F_CHICA; }   // nunca letra diminuta
bool fila(int& y, const char* etiqueta, const char* valor, uint16_t cValor = COL.texto,
          const char* extra = nullptr, uint16_t cExtra = COL.tenue, int anchoExtra = -1,
          int tend = TEND_NADA, bool reservarTend = false, int ico = -2, bool dia = true,
          uint16_t cSube = 0xFFFF, uint16_t cBaja = 0xFFFF) {
  if (y > H - 1) return false;
  char et[48]; snprintf(et, sizeof(et), "%s", etiqueta);
  if (TAM == 0) mayusculas(et);                      // en la OLED las etiquetas van en mayúscula
  int xe = 2, s = altoLinea - 1;
  if (ico != -2) xe = 2 + s + 3;
  int af = reservarTend ? anchoFlecha() + 2 : 0;
  // ¿Cabe todo en la letra normal? Si no: 1) etiqueta en negrita chica,
  // 2) sin la columna extra, 3) se recorta la etiqueta. Nunca letra diminuta.
  fuente(F_TXT);
  int wv = ancho(valor);
  int we = (extra && extra[0]) ? (anchoExtra > 0 ? anchoExtra : ancho(extra)) : 0;
  bool conExtra = extra != nullptr;
  auto libre = [&](bool ex) { return W - 2 - (ex && we ? we + 4 : 0) - af - wv - 4 - xe; };
  const uint8_t* fEt = F_TXT;
  fuente(F_TXT);
  if (ancho(et) > libre(conExtra)) {
    fuente(F_CHICA);
    if (ancho(et) <= libre(conExtra)) fEt = F_CHICA;
    else {
      fuente(F_TXT);
      if (TAM == 0 && conExtra && ancho(et) <= libre(false)) conExtra = false;
      else { fuente(F_CHICA); fEt = F_CHICA; if (TAM == 0 && conExtra && ancho(et) > libre(true)) conExtra = false; }
    }
  }
  fuente(F_TXT);
  int xr = W - 2;
  if (conExtra) {
    if (extra[0]) { fuente(F_TXT); textoDer(xr, y, extra, cExtra); }
    if (we) xr -= we + 4;
  }
  if (reservarTend) {
    flecha(xr - af + 3, y, tend, cSube, cBaja);
    xr -= af;
  }
  if (ico >= 0) { iconoAnimado(2, y - altoLinea + 2, s, ico, dia); pantallaAnimada = true; }   // 2.0.37: los íconos se mueven
  fuente(fEt);
  recortarAncho(et, xr - wv - 4 - xe);
  texto(xe, y, et, TAM == 0 ? COL.texto : COL.tenue);
  int finEt = xe + ancho(et);
  fuente(F_TXT);
  if (valorAlarma) textoAlarma(xr - ancho(valor), y, valor, cValor);   // 1.9.9: la alarma parpadea
  else if (valorResalta) { pantallaAnimada = true; if (!faseAlarma) texto(xr - ancho(valor), y, valor, ES_COLOR ? COL.verde : 1); }   // 2.0.35 (pedido suyo): parpadea el número, no el fondo   // 2.0.4 (pedido suyo): el dólar parpadea, como el cacao (sin sonar)
  else textoDer(xr, y, valor, cValor);
  if (olaEnFila >= 0) {                              // 2.0.37: la ola del estado del mar, en el hueco
    fuente(F_TXT); int x0 = finEt + (TAM == 0 ? 5 : 10), x1 = xr - ancho(valor) - (TAM == 0 ? 5 : 10);
    olaMini(x0, x1, y - u8f.getFontAscent() / 2, olaEnFila);
  }
  if (notaTxt && notaTxt[0]) {                       // en el hueco entre la etiqueta y los números
    int x0 = notaX > finEt + 2 ? notaX : finEt + 2, lim = xr - ancho(valor) - (TAM == 0 ? 2 : 8);   // 2.0: 2 px en 128x64
    fuente(fuenteNota());
    const char* n = notaTxt;
    if (x0 + ancho(n) > lim && notaTxt2 && notaTxt2[0]) n = notaTxt2;
    if (x0 + ancho(n) > lim && notaTxt3 && notaTxt3[0]) n = notaTxt3;   // 2.0: la sigla, si ni la corta cabe
    if (x0 + ancho(n) > lim && finEt + (TAM == 0 ? 2 : 6) < x0) x0 = finEt + (TAM == 0 ? 2 : 6);   // 2.0: y si no, junto a la etiqueta (2.0.3: con aire en color)
    if (x0 + ancho(n) <= lim) texto(x0, y, n, COL.tenue);
    fuente(F_TXT);
  }
  y += altoLinea;
  return true;
}
// Línea de texto libre (recortada al ancho)
bool linea(int& y, const char* s, uint16_t c = COL.texto, const uint8_t* f = nullptr, int x = 2) {
  if (y > H - 1) return false;
  fuente(f ? f : F_TXT);
  char l[1][96]; partirLineas(s, W - x - 2, medirUtf8, l, 1);
  texto(x, y, l[0], c);
  y += altoLinea;
  return true;
}
// Párrafo envuelto en varias líneas; devuelve cuántas usó
int parrafo(int& y, const char* s, int maxLineas, uint16_t c = COL.texto, const uint8_t* f = nullptr, int x = 2) {
  fuente(f ? f : ((TAM == 0 && LETRA_PARRAFO_DELGADA) ? F_DELGADA : F_TXT));   // 2.0.29: 0,96 delgada
  char l[8][96]; if (maxLineas > 8) maxLineas = 8;
  int n = partirLineas(s, W - x - 2, medirUtf8, l, maxLineas);
  for (int i = 0; i < n; i++) { texto(x, y, l[i], c); y += altoLinea; }
  return n;
}
int lineasLibres(int y) { int n = (H - (y - altoLinea + 2)) / altoLinea; return n < 0 ? 0 : n; }

// Barra fina de tiempo restante de la pantalla actual
void barraTiempo(float frac) {
  if (frac < 0) frac = 0;
  if (frac > 1) frac = 1;
  int w = (int)(anchoBarra * frac);
#if ES_COLOR
  dsp.drawFastHLine(0, H - 1, anchoBarra, COL.fondo);       // borra la barra anterior
  dsp.drawFastHLine(0, H - 1, w, COL.tenue);
#else
  dsp.drawFastHLine(0, H - 1, anchoBarra, 0);
  dsp.drawFastHLine(0, H - 1, w, 1);
#endif
}
// Puntos de página abajo a la derecha, en la misma línea de la barra (no tapan el texto)
void marcarPaginas(int sub, int n) {
  int x0 = W - 1 - n * 5;
  anchoBarra = x0 - 3;
  for (int i = 0; i < n; i++) {
#if ES_COLOR
    dsp.fillRect(x0 + i * 5, H - 2, 3, 2, i == sub ? COL.texto : COL.tenue);
#else
    if (i == sub) dsp.fillRect(x0 + i * 5, H - 2, 4, 2, 1); else dsp.drawPixel(x0 + i * 5 + 1, H - 1, 1);
#endif
  }
}

// Luna dibujada con su fase real (parte iluminada a la derecha si crece,
// visto desde el hemisferio norte/ecuador: muy parecido en Tumaco).
void dibujarLuna(int cx, int cy, int r, double edad) {
#if defined(PANTALLA_ST7920_128x64)
  // 2.0.5 (24-dic, pedido suyo): en la LCD el punto encendido es OSCURO sobre fondo claro; la luna
  // llena salía negra y parecía luna nueva. Aquí la parte iluminada va clara y la sombra oscura.
  uint16_t luz = 0, sombra = 1;
#else
  uint16_t luz = ES_COLOR ? COL.ambar : 1, sombra = ES_COLOR ? RGB565(0x3A, 0x44, 0x55) : 0;
#endif
  dsp.fillCircle(cx, cy, r, sombra);
  double f = edad / MES_SINODICO;                       // 0..1
  double k = cos(2 * PI_L * f);                         // 1 nueva, -1 llena
  for (int dy = -r; dy <= r; dy++) {
    double semi = sqrt((double)r * r - (double)dy * dy);
    double xt = semi * k;                              // posición del terminador
    int x0, x1;
    if (f < 0.5) { x0 = (int)round(xt); x1 = (int)round(semi); }    // crece: luz a la derecha
    else         { x0 = (int)round(-semi); x1 = (int)round(-xt); }  // mengua: luz a la izquierda
    if (x1 > x0) dsp.drawFastHLine(cx + x0, cy + dy, x1 - x0 + 1, luz);
#if defined(PANTALLA_ST7920_128x64)
    // la parte iluminada lleva una trama suave de puntos (como el relieve de la luna): se ve clara y «llena»
    if (x1 > x0 && ((dy + r) % 3 == 1)) for (int x = x0 + 1; x < x1; x++) if (((x + cx) + 2 * ((dy + r) / 3)) % 4 == 0) dsp.drawPixel(cx + x, cy + dy, 1);
#endif
  }
#if defined(PANTALLA_ST7920_128x64)
  {   // tres cráteres pequeños, solo donde está iluminado
    static const int8_t CR[3][3] = {{-3, -2, 2}, {2, 1, 3}, {-1, 4, 1}};   // x, y (en décimos del radio), radio
    for (int i = 0; i < 3; i++) {
      int x = cx + CR[i][0] * r / 10, y = cy + CR[i][1] * r / 10, rc = CR[i][2] * r / 20; if (rc < 1) rc = 1;
      double semi = sqrt((double)r * r - (double)(y - cy) * (y - cy)), xt = semi * k; int dx = x - cx;
      bool ilum = f < 0.5 ? (dx > xt + rc) : (dx < -xt - rc);
      if (ilum) dsp.drawCircle(x, y, rc, 1);
    }
  }
#endif
  dsp.drawCircle(cx, cy, r, ES_COLOR ? COL.tenue : 1);
}
