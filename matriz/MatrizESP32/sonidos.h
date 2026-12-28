// =====================================================================
//  sonidos.h — zumbador de la matriz: pasivo (piezo, de fábrica) o activo (2.0.15).
//  1.3 (20-dic-2026): las 23 melodías de la prueba del zumbador del tablero (PruebaZumbador.ino),
//  cada una con su evento. Todo entre 1,5 y 4,5 kHz, donde un piezo pequeño suena más.
//  De noche (22 a 5) solo suenan sismo y tsunami.
//  Himno de la alegría y Para Elisa: Beethoven, dominio público (quedan como extra). Lo demás,
//  sonidos propios. Triunfo colombiano: tadá + fanfarria de victoria propia (1.3).
// =====================================================================
#pragma once
#define E6  1319
#define F6  1397
#define G6  1568
#define A6  1760
#define B6  1976
#define C7  2093
#define D7  2349
#define DS7 2489
#define E7  2637
#define F7  2794
#define FS7 2960
#define G7  3136
#define GS7 3322
#define A7  3520
#define AS7 3729
#define B7  3951
#define C8  4186
#define SIL 0

enum Sonido : uint8_t { SON_NADA, SON_GOL_AMERICA, SON_GOL_BAYERN, SON_GOL_OTRO, SON_SISMO, SON_TSUNAMI, SON_LUZ, SON_AGUA, SON_WIFI,
                        SON_ULTIMA, SON_COLOMBIA, SON_DOLAR_SUBE, SON_DOLAR_BAJA, SON_CACAO,              // 1.3
                        SON_WIFI_NO, SON_SISMO_LEJANO, SON_LLUVIA, SON_TORMENTA, SON_PUJA, SON_F1, SON_MOTO,
                        SON_CLAUDE, SON_HIMNO, SON_ELISA, SON_ARRANQUE, SON_VICTORIA, SON_INICIO };   // 2.0.21: SON_INICIO
void luzDeSonido(Sonido s);   // 2.0.21: luz.h (LED RGB de 4 patas)

// 2.0.15: zumbador pasivo (piezo: tonos por PWM con tone) o activo (pita solo al darle 3,3 V; sin tonos,
// así que las melodías salen como pitidos con su ritmo). Se elige en config.h (ZUMBADOR_ACTIVO) o en Ajustes.
extern bool zumbadorActivo;
extern int zumbadorModo;   // 2.0.25: 0 pasivo, 1 activo, 2 los dos (pasivo GPIO 10 y activo PIN_ZUMBADOR2)
// 2.0.28: mientras suena una melodía, cada pausa llama a mientrasSuena (la matriz hace parpadear el aviso)
extern void (*mientrasSuena)();
// 2.0.38 (28-dic, pedido suyo): un toque corto del botón BOOT silencia la alarma que está sonando. La
// interrupción del botón pone cortarSonido; desde ahí no suena ni una nota más de esa melodía (la pausa
// termina de una vez y los tonos no prenden). Cada sonido nuevo empieza con cortarSonido = false.
extern volatile bool cortarSonido;
static void pausaZ(uint32_t ms) { uint32_t t0 = millis(); while (millis() - t0 < ms && !cortarSonido) { if (mientrasSuena) mientrasSuena(); delay(1); } }
// 2.0.31 (26-dic, pedido suyo): volumen de melodías y avisos en Ajustes (10 a 100 %). El pasivo suena con PWM
// propio (LEDC, 10 bits): el volumen es el ancho del pulso (50 % = todo el volumen). Sismo y tsunami, siempre a
// todo volumen. El activo solo prende o apaga: no se le puede bajar el volumen.
extern int volumenZ; extern bool sonandoUrgente; extern bool volSuave;   // 2.0.33: volSuave = siesta, bajito
static bool zLedcListo = false;
static inline uint32_t zDuty() { int v = sonandoUrgente ? 100 : volSuave ? volumenZ * SIESTA_VOL_PCT / 100 : volumenZ; if (v >= 100) return 512; if (v < 5) v = 5;
  uint32_t d = 512UL * v * v / 10000UL; return d < 3 ? 3 : d; }   // al cuadrado: la mitad del volumen suena como la mitad
static void zTono(int pin, unsigned f) {
  if (pin < 0) return;
  if (cortarSonido) f = 0;                         // 2.0.38: silenciada con el botón
  if (!f) { if (zLedcListo) ledcWrite(pin, 0); return; }
  if (!zLedcListo) { zLedcListo = ledcAttach(pin, f, 10); if (!zLedcListo) { tone(pin, f); return; } }
  else ledcChangeFrequency(pin, f, 10);
  ledcWrite(pin, zDuty());
}
static void zSilencio(int pin) { if (pin < 0) return; if (zLedcListo) ledcWrite(pin, 0); else noTone(pin); }
static inline void zOn(unsigned f) { if (PIN_ZUMBADOR < 0) return; if (zumbadorActivo) digitalWrite(PIN_ZUMBADOR, cortarSonido ? LOW : HIGH); else zTono(PIN_ZUMBADOR, f); }
static inline void zOff() { if (PIN_ZUMBADOR < 0) return; if (zumbadorActivo) digitalWrite(PIN_ZUMBADOR, LOW); else zSilencio(PIN_ZUMBADOR); }
// 2.0.25: alarmas fuertes: también el segundo zumbador (activo), si está elegido "los dos"
// aPaso: el pasivo da el tono f; el activo (en el GPIO 10 o el segundo) se prende o se apaga para marcar el ritmo
static inline void aPaso(unsigned f, bool activoPrendido) {
  if (PIN_ZUMBADOR >= 0) { if (zumbadorActivo) digitalWrite(PIN_ZUMBADOR, activoPrendido ? HIGH : LOW); else zTono(PIN_ZUMBADOR, f); }
  if (zumbadorModo == 2 && PIN_ZUMBADOR2 >= 0) digitalWrite(PIN_ZUMBADOR2, activoPrendido && !cortarSonido ? HIGH : LOW);
}
static inline void aOff() { zOff(); if (zumbadorModo == 2 && PIN_ZUMBADOR2 >= 0) digitalWrite(PIN_ZUMBADOR2, LOW); }
static void notasPiezo(const Nota* m, int n) {
  if (PIN_ZUMBADOR < 0) return;
  for (int i = 0; i < n; i++) {
    uint32_t d = m[i].ms;
    if (m[i].f) zOn(m[i].f); else zOff();
    pausaZ(d * 9 / 10); zOff(); pausaZ(d - d * 9 / 10);
  }
  zOff();
}
// 2.0.21: igual, pero con apenas 25 ms entre nota y nota, para que la melodía fluya (legato)
static void notasLigadas(const Nota* m, int n) {
  if (PIN_ZUMBADOR < 0) return;
  for (int i = 0; i < n; i++) {
    uint32_t d = m[i].ms, s = d > 60 ? 25 : 0;
    if (m[i].f) zOn(m[i].f); else zOff();
    pausaZ(d - s); zOff(); pausaZ(s);
  }
  zOff();
}
static void barridoPiezo(int desde, int hasta, int ms) {
  int pasos = ms / 8; if (pasos < 1) pasos = 1;
  for (int i = 0; i <= pasos; i++) { zOn(desde + (long)(hasta - desde) * i / pasos); pausaZ(8); }
  zOff();
}
#define N_NOTAS(x) ((int)(sizeof(x) / sizeof((x)[0])))
// 2.0.33 (27-dic, como el tablero 2.0.32): la hora en punto todo el año. Fuera de Navidad rotan tres
// melodías (escuchadas por él en audio); en la siesta, dos relajantes, bajito. Las mismas notas del tablero.
static const Nota HORA_WESTMINSTER[] = {{1661,400},{0,60},{1480,400},{0,60},{1319,400},{0,60},{988,800},{0,300},
                                        {1319,400},{0,60},{1480,400},{0,60},{1661,400},{0,60},{1319,800}};   // carillón de Westminster (dominio público)
static const Nota HORA_ARPEGIO[]     = {{1047,180},{0,40},{1319,180},{0,40},{1568,180},{0,40},{2093,450},{0,150},{2093,250}};
static const Nota HORA_DINGDONG[]    = {{1568,450},{0,80},{1319,650},{0,250},{1568,450},{0,80},{1319,800}};
// 2.0.37 (28-dic, pedido suyo: las de antes eran muy básicas): dos piezas más elegantes y completas, bajito.
static const Nota SIESTA_BRAHMS[] = {{523,113}, {0,35}, {659,113}, {0,35}, {784,113}, {0,35}, {1047,235}, {0,35}, {0,270}, {659,190}, {0,35}, {659,190}, {0,35}, {784,865}, {0,35}, {659,190}, {0,35}, {659,190}, {0,35}, {784,865}, {0,35}, {659,190}, {0,35}, {784,190}, {0,35}, {1047,415}, {0,35}, {988,640}, {0,35}, {880,190}, {0,35}, {880,415}, {0,35}, {784,415}, {0,35}, {587,190}, {0,35}, {659,190}, {0,35}, {698,415}, {0,35}, {587,415}, {0,35}, {587,190}, {0,35}, {659,190}, {0,35}, {698,865}, {0,35}, {587,190}, {0,35}, {698,190}, {0,35}, {988,190}, {0,35}, {880,190}, {0,35}, {784,415}, {0,35}, {988,415}, {0,35}, {1047,865}, {0,35}, {523,190}, {0,35}, {523,190}, {0,35}, {1047,865}, {0,35}, {880,190}, {0,35}, {698,190}, {0,35}, {784,865}, {0,35}, {659,190}, {0,35}, {523,190}, {0,35}, {698,415}, {0,35}, {784,415}, {0,35}, {880,415}, {0,35}, {784,865}, {0,35}, {523,190}, {0,35}, {523,190}, {0,35}, {1047,865}, {0,35}, {880,190}, {0,35}, {698,190}, {0,35}, {784,865}, {0,35}, {659,190}, {0,35}, {523,190}, {0,35}, {698,415}, {0,35}, {659,415}, {0,35}, {587,415}, {0,35}, {523,1315}};   // Canción de cuna de Brahms, op. 49 n.º 4 (1868), completa, con arpegio de entrada (dominio público)
static const Nota SIESTA_SATIE[] = {{740,575}, {0,45}, {880,575}, {0,45}, {784,575}, {0,45}, {740,575}, {0,45}, {554,575}, {0,45}, {494,575}, {0,45}, {554,575}, {0,45}, {587,575}, {0,45}, {440,1505}, {0,45}, {370,1815}, {0,45}, {0,620}, {740,575}, {0,45}, {880,575}, {0,45}, {784,575}, {0,45}, {740,575}, {0,45}, {554,575}, {0,45}, {494,575}, {0,45}, {554,575}, {0,45}, {587,575}, {0,45}, {440,1505}, {0,45}, {554,1505}, {0,45}, {740,1505}, {0,45}, {659,2435}};   // Gymnopédie n.º 1 de Erik Satie (1888), las dos primeras frases, lenta (dominio público)
struct MelodiaHora { const char* nombre; const Nota* m; int n; };
static const MelodiaHora MEL_HORA5[] = {{"Carillón de Westminster", HORA_WESTMINSTER, N_NOTAS(HORA_WESTMINSTER)}, {"Arpegio de reloj", HORA_ARPEGIO, N_NOTAS(HORA_ARPEGIO)},
                                        {"Ding-dong", HORA_DINGDONG, N_NOTAS(HORA_DINGDONG)},
                                        {"Canción de cuna de Brahms", SIESTA_BRAHMS, N_NOTAS(SIESTA_BRAHMS)}, {"Gymnopédie n.º 1 de Satie", SIESTA_SATIE, N_NOTAS(SIESTA_SATIE)}};

// ------------------------- melodías -------------------------
// Himno de la alegría (Beethoven, 9.ª sinfonía, dominio público): igual que antes
static const Nota S_HIMNO[] = {
  {E7,400},{E7,400},{F7,400},{G7,400},{G7,400},{F7,400},{E7,400},{D7,400},
  {C7,400},{C7,400},{D7,400},{E7,400},{E7,600},{D7,200},{D7,800},
  {E7,400},{E7,400},{F7,400},{G7,400},{G7,400},{F7,400},{E7,400},{D7,400},
  {C7,400},{C7,400},{D7,400},{E7,400},{D7,600},{C7,200},{C7,800}
};
// Para Elisa (Beethoven, dominio público), primera frase
static const Nota S_ELISA[] = {
  {E7,200},{DS7,200},{E7,200},{DS7,200},{E7,200},{B6,200},{D7,200},{C7,200},{A6,600},{SIL,200},
  {C7,200},{E7,200},{A7,200},{B7,600},{SIL,200},
  {E7,200},{GS7,200},{B7,200},{C7,600},{SIL,200},
  {E7,200},{DS7,200},{E7,200},{DS7,200},{E7,200},{B6,200},{D7,200},{C7,200},{A6,800}
};

// ------------------------- avisos del tablero -------------------------

// Gol: fanfarria rápida que sube y remata en lo más agudo, dos veces
static const Nota S_GOL[] = { {C7,120},{E7,120},{G7,120},{C8,360},{SIL,120},
                     {C7,120},{E7,120},{G7,120},{C8,180},{G7,120},{C8,600} };
// Sismo lejano (aviso): tres toques secos iguales
static const Nota S_SISMO_AVISO[] = { {C7,60},{SIL,300},{C7,60},{SIL,300},{C7,60} };   // suave: toques cortos y más graves
// Dólar alto: tres notas que suben
static const Nota S_DOLAR_SUBE[] = { {C7,180},{E7,180},{G7,500} };
// Dólar bajo: tres notas que bajan
static const Nota S_DOLAR_BAJA[] = { {G7,180},{E7,180},{C7,500} };
// Marea de puja: una ola que sube y baja despacio, dos veces.
// 2.0.41 (28-dic, pedido suyo: el de antes era agudo y desagradable): más grave y ligada, como un vaivén de
// mar en escala pentatónica (sol, si, re, mi), que termina tranquila. Sirve también para mar de leva y oleaje.
static const Nota S_PUJA[] = { {784,260},{988,260},{1175,420},{988,260},{784,460},{0,160},
                               {880,260},{1047,260},{1319,420},{1047,260},{880,460},{0,160},
                               {784,240},{988,240},{1175,240},{1319,300},{1175,260},{988,260},{784,800} };
// Fórmula 1 / MotoGP: semáforo de largada (cuatro toques y la salida aguda)
static const Nota S_CARRERA[] = { {E7,150},{SIL,250},{E7,150},{SIL,250},{E7,150},{SIL,250},{E7,150},{SIL,450},{B7,800} };
// Última hora: tin-tin de noticiero
static const Nota S_NOTICIA[] = { {B7,160},{SIL,60},{B7,160},{SIL,60},{G7,160},{SIL,60},{B7,500} };
// Cedenar (corte o aviso de energía): timbre de dos tonos, din-don grave, una vez
static const Nota S_ENERGIA[] = { {E7,350},{C7,700} };
// Aguas de Tumaco (bombeo): timbre de dos tonos más agudo, din-don dos veces
static const Nota S_AGUA[] = { {B7,250},{G7,400},{SIL,150},{B7,250},{G7,500} };
// Wi-Fi conectado. 2.0.21 (pedido suyo, 25-dic): antes era un pitido agudo y seco (do de 4,2 kHz);
// ahora tres notas suaves que suben, en el registro bajo del piezo (1,6 a 2,6 kHz), como un timbre de espera
static const Nota S_WIFI_SI[] = { {G6,220},{C7,220},{E7,520} };
// Wi-Fi perdido: dos pitidos graves
static const Nota S_WIFI_NO[] = { {G7,200},{SIL,80},{D7,400} };   // cae, pero agudo para que el piezo lo dé
// Gol del Bayern: un "tadá" grave de dos golpes (sol-do), dos veces. Distinto del gol del
// América y del tadá agudo que va antes del Himno en los triunfos colombianos.
static const Nota S_GOL_BAYERN[] = { {G6,150},{SIL,50},{C7,600},{SIL,250},{G6,150},{SIL,50},{C7,800} };
// Arranque: escala rápida que sube; suena sola al encender para comprobar el zumbador
static const Nota S_ARRANQUE[] = { {C7,70},{D7,70},{E7,70},{G7,70},{A7,70},{C8,200} };
// Novedad de Claude y Anthropic: destello corto y luminoso, sube, baja un poco y remata arriba (propio)
static const Nota S_CLAUDE[] = { {E7,80},{A7,80},{C8,80},{SIL,60},{A7,80},{C8,450} };
// Tadá: dos notas, corta y larga, antes del Himno en los triunfos colombianos
static const Nota S_TADA[] = { {G7,130},{SIL,40},{C8,550},{SIL,300} };
// Cacao se mueve fuerte: marimba de currulao, melodía propia. Escala de cinco notas
// (do re mi sol la), golpes cortos y picados, en 6/8 con el acento corrido como en el
// Pacífico. Cada golpe lleva un "rebote" corto antes, como el tablón de la marimba.
// M(f) = golpe de marimba de una corchea; R = corchea en silencio.
#define M(f) {f,25},{SIL,15},{f,70},{SIL,90}
#define R    {SIL,200}
static const Nota S_CACAO[] = {
  M(G7), R,     M(E7), M(G7), M(A7), R,         // compás 1
  M(G7), M(E7), R,     M(D7), M(E7), R,         // compás 2
  M(C7), R,     M(D7), M(E7), M(G7), R,         // compás 3
  M(A7), M(G7), M(E7), R,     M(D7), M(C7),     // compás 4: cierra abajo
  M(E7), R,     M(G7), M(A7), R,     M(C8)      // remate arriba
};
#undef M
#undef R

// 1.3 (20-dic): fanfarria de victoria, propia (tipo videojuego, corta y subiendo): dos arpegios
// rápidos que suben, tres golpes y un remate con trino arriba. Reemplaza al Himno en los triunfos
// colombianos (Selección, deportistas y goles de los clubes de los colombianos). Unos 2,9 s con el tadá.
static const Nota S_VICTORIA[] = {
  {C7,70},{E7,70},{G7,70},{C8,180},{SIL,60},
  {D7,70},{F7,70},{A7,70},{B7,180},{SIL,60},
  {G7,100},{G7,100},{G7,100},{C8,40},{B7,40},{C8,40},{B7,40},{C8,40},{B7,40},{C8,450} };

// 2.0.21 (25-dic, pedido suyo): bienvenida al encender, melódica y suave, como la música de espera de una
// llamada. Antes sonaba la fanfarria de victoria (rápida y aguda). Melodía propia en 3/4, como un vals lento,
// en el registro bajo del piezo (1,3 a 2,8 kHz), que suena más redondo y menos chillón que el agudo.
// Notas ligadas (el silencio entre una y otra es corto). Unos 5,7 segundos. El volumen no cambia.
static const Nota S_INICIO[] = {
  {E7,270},{D7,135},{C7,135},{D7,270},{G6,540},          // la frase baja y descansa en sol
  {C7,270},{E7,270},{G7,405},{F7,135},{E7,540},{D7,270},  // sube con calma y vuelve
  {C7,270},{B6,135},{A6,135},{G6,270},{C7,270},           // baja como una pregunta
  {E7,270},{D7,270},{C7,810} };                           // y cierra en casa (do)

// Sonidos que no son una lista de notas (copiados de la prueba del zumbador)
static void sLluvia() {            // gotas cortas a destiempo, 6 segundos
  uint32_t t0 = millis();
  while (millis() - t0 < 6000) {
    uint32_t t = millis() - t0;
    int pausa = (t < 1500 || t > 4500) ? random(120, 300) : random(30, 110);
    zOn(random(3000, 4500)); pausaZ(random(18, 35));
    zOff(); pausaZ(pausa);
  }
}
static void sTormenta() {          // gotas y un rayo (descarga de agudo a grave) con chisporroteo
  uint32_t t0 = millis();
  while (millis() - t0 < 3000) { zOn(random(3000, 4500)); pausaZ(random(18, 35)); zOff(); pausaZ(random(30, 120)); }
  pausaZ(200);
  for (int i = 0; i < 40; i++) {
    int base = 4000 - i * 80;
    zOn(base + random(-400, 400)); pausaZ(random(4, 12));
    if (random(0, 4) == 0) { zOff(); pausaZ(random(3, 10)); }
  }
  zOff(); pausaZ(60);
  for (int i = 0; i < 25; i++) { zOn(random(1500, 4500)); pausaZ(random(3, 8)); zOff(); pausaZ(random(15, 60)); }
}
static void sMoto() {              // moto de MotoGP que acelera con tres cambios
  int base = 1100;
  for (int marcha = 0; marcha < 3; marcha++) {
    int tope = base + 1400;
    for (int f = base; f < tope; f += 12) { zOn(f + ((f / 12) % 2 ? 90 : -90)); pausaZ(7); }
    zOff(); pausaZ(60); base += 500;
  }
  for (int k = 0; k < 40; k++) { zOn(3300 + (k % 2 ? 120 : -120)); pausaZ(10); }
  zOff();
}

// 2.0.25 (26-dic, pedido suyo): las alarmas fuertes suenan como sirena en el pasivo y, con "los dos", el
// activo pita al mismo ritmo. Sismo fuerte cercano: sirena de dos tonos rápida (2,0 y 2,7 kHz, como la de
// una ambulancia), unos 6 s. Tsunami: sirena que sube y baja despacio (1,8 a 4 kHz), tres veces, unos 4,2 s.
static void sirenaSismo() {
  for (int i = 0; i < 16; i++) { aPaso(2000, true); pausaZ(190); aPaso(2700, false); pausaZ(190); }   // el activo: pita, calla, pita...
  aOff();
}
static void sirenaTsunami() {
  for (int v = 0; v < 3; v++) {
    for (int k = 0; k <= 87; k++) { aPaso(1800 + 2200L * k / 87, true); pausaZ(8); }    // sube: el activo suena
    for (int k = 87; k >= 0; k--) { aPaso(1800 + 2200L * k / 87, false); pausaZ(8); }  // baja: el activo calla
  }
  aOff();
}
// Qué suena con cada evento de la matriz
void sonar(Sonido s) {
  cortarSonido = false;                            // 2.0.38: sonido nuevo
  luzDeSonido(s);                                  // 2.0.21: el LED RGB toma el color del aviso
  if (PIN_ZUMBADOR < 0) return;
  sonandoUrgente = s == SON_SISMO || s == SON_TSUNAMI;   // 2.0.31: estos dos, siempre a todo volumen
  switch (s) {
    case SON_GOL_AMERICA: notasPiezo(S_GOL, N_NOTAS(S_GOL)); break;                       // fanfarria
    case SON_GOL_BAYERN:  notasPiezo(S_GOL_BAYERN, N_NOTAS(S_GOL_BAYERN)); break;         // tadá grave doble
    case SON_GOL_OTRO:                                                                     // clubes de colombianos: triunfo colombiano
    case SON_COLOMBIA:    notasPiezo(S_TADA, N_NOTAS(S_TADA)); notasPiezo(S_VICTORIA, N_NOTAS(S_VICTORIA)); break;   // tadá + fanfarria de victoria
    case SON_HIMNO:       notasPiezo(S_HIMNO, N_NOTAS(S_HIMNO)); break;
    case SON_SISMO:       sirenaSismo(); break;                                                      // 2.0.25: sirena (antes pitidos de un tono)
    case SON_SISMO_LEJANO: notasPiezo(S_SISMO_AVISO, N_NOTAS(S_SISMO_AVISO)); break;
    case SON_TSUNAMI:     sirenaTsunami(); break;                                                    // 2.0.25: también en el activo
    case SON_LUZ:         notasPiezo(S_ENERGIA, N_NOTAS(S_ENERGIA)); break;                // Cedenar: din-don grave
    case SON_AGUA:        notasPiezo(S_AGUA, N_NOTAS(S_AGUA)); break;                      // Aguas de Tumaco: din-don agudo doble
    case SON_WIFI:        notasPiezo(S_WIFI_SI, N_NOTAS(S_WIFI_SI)); break;
    case SON_WIFI_NO:     notasPiezo(S_WIFI_NO, N_NOTAS(S_WIFI_NO)); break;
    case SON_ULTIMA:      notasPiezo(S_NOTICIA, N_NOTAS(S_NOTICIA)); break;                // tin-tin de noticiero
    case SON_DOLAR_SUBE:  notasPiezo(S_DOLAR_SUBE, N_NOTAS(S_DOLAR_SUBE)); break;
    case SON_DOLAR_BAJA:  notasPiezo(S_DOLAR_BAJA, N_NOTAS(S_DOLAR_BAJA)); break;
    case SON_CACAO:       notasPiezo(S_CACAO, N_NOTAS(S_CACAO)); break;                    // marimba de currulao
    case SON_LLUVIA:      sLluvia(); break;
    case SON_TORMENTA:    sTormenta(); break;
    case SON_PUJA:        notasLigadas(S_PUJA, N_NOTAS(S_PUJA)); break;                    // ola que sube y baja (2.0.41: ligada y suave)
    case SON_F1:          notasPiezo(S_CARRERA, N_NOTAS(S_CARRERA)); break;                // semáforo de largada
    case SON_MOTO:        sMoto(); break;                                                  // David Alonso, Aprilia
    case SON_CLAUDE:      notasPiezo(S_CLAUDE, N_NOTAS(S_CLAUDE)); break;
    case SON_ELISA:       notasPiezo(S_ELISA, N_NOTAS(S_ELISA)); break;                    // melodía extra (sin evento propio)
    case SON_ARRANQUE:    notasPiezo(S_ARRANQUE, N_NOTAS(S_ARRANQUE)); break;
    case SON_VICTORIA:    notasPiezo(S_VICTORIA, N_NOTAS(S_VICTORIA)); break;      // fanfarria (antes, también la bienvenida)
    case SON_INICIO:      notasLigadas(S_INICIO, N_NOTAS(S_INICIO)); break;         // 2.0.21: bienvenida suave
    default: break;
  }
}
void sonarArranque() { sonar(SON_ARRANQUE); }
