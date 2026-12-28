// =====================================================================
//  avisos.h — luz (NeoPixel, LED RGB o LED rojo), zumbador, aviso de
//  lluvia y alarma de sismo. Prioridad: sismo fuerte > sismo > tormenta > lluvia.
// =====================================================================
#pragma once
#include <Adafruit_NeoPixel.h>
#include <Preferences.h>
#include "config.h"
#include "ajustes.h"
#include "datos.h"

#define ALARMA_SEG_MAX   120    // el zumbador de la advertencia fuerte calla solo a los 2 min
#define AVISO_SEG        30     // luz ámbar de un sismo "normal"
#define SISMO_RECIENTE_S 10800  // solo avisa de sismos de las últimas 3 horas

Adafruit_NeoPixel pixel(1, PIN_NEOPIXEL, NEO_GRB + NEO_KHZ800);

enum NivelSismo { SIS_NADA, SIS_AVISO, SIS_FUERTE };
struct EstadoAviso {
  NivelSismo nivel = SIS_NADA;
  int idx = -1;                 // índice en sismos[]
  Sismo ev;                     // copia del evento que causó el aviso
  uint32_t desde = 0;           // millis() del inicio
  bool silenciado = false;
  bool saltarAPagina = false;   // el sketch muestra la pantalla de alerta / sismos
} aviso;

// ------------------------------ luz ----------------------------------
static void luzRGB(uint8_t r, uint8_t g, uint8_t b) {
  uint16_t k = AJ.brillo;  // 1..255
  r = r * k / 255; g = g * k / 255; b = b * k / 255;
  switch (AJ.tipoLuz) {
    case 1: pixel.setPixelColor(0, pixel.Color(r, g, b)); pixel.show(); break;
    case 2: analogWrite(PIN_LUZ, r); analogWrite(PIN_LUZ_VERDE, g); analogWrite(PIN_LUZ_AZUL, b); break;          // cátodo común
    case 3: analogWrite(PIN_LUZ, 255 - r); analogWrite(PIN_LUZ_VERDE, 255 - g); analogWrite(PIN_LUZ_AZUL, 255 - b); break;  // ánodo común
    case 4: digitalWrite(PIN_LUZ, (r > 20) ? HIGH : LOW); break;      // LED simple: solo enciende con rojo (sismo)
    case 5:                                                            // 1.4: los dos a la vez, el mismo color
      pixel.setPixelColor(0, pixel.Color(r, g, b)); pixel.show();
#if LED_RGB_ANODO_COMUN
      analogWrite(PIN_LUZ, 255 - r); analogWrite(PIN_LUZ_VERDE, 255 - g); analogWrite(PIN_LUZ_AZUL, 255 - b);
#else
      analogWrite(PIN_LUZ, r); analogWrite(PIN_LUZ_VERDE, g); analogWrite(PIN_LUZ_AZUL, b);
#endif
      break;
    default: break;
  }
}
static void luzApagar() { luzRGB(0, 0, 0); }

// ---------------------------- zumbador -------------------------------
static bool zumbando = false;
// 2.0.21 (26-dic, pedido suyo: «la alarma de sismo fuerte queda muda; tengo solo el pasivo; que
// funcione para los dos»): la alarma fuerte (sismo fuerte y tsunami) suena también en el zumbador
// PASIVO, como sirena que sube y baja (1.800 a 3.600 Hz, a todo volumen), con el mismo ritmo del
// activo: 0,8 s sí y 0,2 s no. Si la placa tiene los dos, suenan los dos.
static volatile bool sirenaActiva = false; static volatile uint32_t sirenaDesde = 0;
static void zumbador(bool on) {
  if (on != (bool)sirenaActiva) { if (on) sirenaDesde = millis(); sirenaActiva = on; }
  if (PIN_ZUMBADOR < 0) return;                    // no hay zumbador
  if (on == zumbando) return;
  zumbando = on;
#if ZUMBADOR_PASIVO
  if (on) tone(PIN_ZUMBADOR, 2700); else noTone(PIN_ZUMBADOR);
#else
  digitalWrite(PIN_ZUMBADOR, on ? HIGH : LOW);
#endif
}

// ------------- silencio de noche y melodías (zumbador pasivo) -------------
bool nocheSilencio() {
  if (modoPrueba()) return false;                     // 1.4: modo prueba 24 h
  time_t a = time(nullptr); if (a < 1700000000) return false;
  struct tm t; localtime_r(&a, &t);
  return enSilencio(t.tm_hour, AJ.silDesde, AJ.silHasta);
}
// 2.0.4 (24-dic, pedido suyo: «al conectarse suena un pitido largo y fastidioso, casi un minuto»).
// Causa: la nota se encendía en el loop y se apagaba en la vuelta siguiente; al conectar, el
// tablero baja muchos datos seguidos y el loop tardaba, así que la nota quedaba sonando.
// Arreglo: el sonido va en su propia tarea (FreeRTOS), que corre aunque el loop esté ocupado,
// y cada nota dura lo que debe. Además, volumen más bajo (el ancho del pulso, no la frecuencia).
static volatile const Nota* melAct = nullptr; static volatile int melN = 0, melI = -1; static volatile uint32_t melT = 0;
static bool ledcListo = false;
// 2.0.27 (pedido suyo): el volumen de melodías y avisos se elige en Ajustes (0 a 100 %). El sismo
// fuerte y el tsunami no pasan por aquí: su sirena suena siempre a todo volumen (128).
volatile int volPrueba = -1;                          // el botón «Probar» de Ajustes, sin guardar
uint8_t volumenPct(int pct) { pct = constrain(pct, 0, 100); int v = (pct * 128 + 50) / 100; return (pct > 0 && v < 1) ? 1 : v; }
volatile bool volSuave = false;                       // 2.0.32: la melodía de la siesta suena más bajito
uint8_t volumenMelodia() { int pct = volPrueba >= 0 ? volPrueba : AJ.volumen; if (volSuave && volPrueba < 0) pct = pct * SIESTA_VOL_PCT / 100; return volumenPct(pct); }
static void notaOn(uint16_t f, uint8_t vol) {
  if (PIN_MELODIA < 0 || !f) return;
  if (!ledcListo) { ledcAttach(PIN_MELODIA, 2000, 8); ledcListo = true; }
  ledcChangeFrequency(PIN_MELODIA, f, 8); ledcWrite(PIN_MELODIA, vol);     // vol: 0 a 128 (128 = lo más fuerte)
}
static void notaOff() { if (PIN_MELODIA >= 0 && ledcListo) ledcWrite(PIN_MELODIA, 0); }
uint32_t notasTocadas = 0;                            // para las pruebas en el PC
void probarVolumen(int pct) {                          // 2.0.27: suena aunque el sonido esté apagado o sea de noche
  if (PIN_MELODIA < 0) return;
  static const Nota PRUEBA[] = {{1568,150},{0,40},{2093,150},{0,40},{2637,300}};
  volPrueba = constrain(pct, 0, 100); melN = 5; melI = -1; melT = millis(); melAct = PRUEBA;
}
void tocarMelodia(const Nota* m, int n) {
  if (PIN_MELODIA < 0 || !AJ.zumbarAlertas || nocheSilencio()) return;
  melN = n; melI = -1; melT = millis(); melAct = m;
}
static void melodiaTick() {
  const Nota* m = (const Nota*)melAct;
  if (PIN_MELODIA < 0 || !m) return;
  if (melI >= 0 && millis() - melT < m[melI].ms) return;
  melI = melI + 1; melT = millis();
  if (melI >= melN) { notaOff(); melAct = nullptr; volPrueba = -1; volSuave = false; return; }
  if (m[melI].f) { notaOn(m[melI].f, volumenMelodia()); notasTocadas++; } else notaOff();
}
uint32_t sirenaPasos = 0;                             // para las pruebas en el PC
uint16_t sirenaUltimaF = 0;
static void sirenaTick() {
  static bool sonando = false;
  if (PIN_MELODIA < 0) return;
  if (!sirenaActiva) { if (sonando) { notaOff(); sonando = false; } return; }
  if (melAct) melAct = nullptr;                       // la alarma tapa cualquier melodía
  uint32_t ph = (millis() - sirenaDesde) % 800;       // sube 400 ms y baja 400 ms
  uint16_t f = 1800 + (uint16_t)((ph < 400 ? ph : 800 - ph) * 9 / 2);
  notaOn(f, 128); sonando = true; sirenaPasos++; sirenaUltimaF = f;
}
// 2.0.32 (27-dic, pedido suyo): la hora en punto fuera de Navidad. Tres melodías que rotan, una
// distinta cada hora (escuchadas por él en audio), y en la siesta dos relajantes, bajito.
static const Nota HORA_WESTMINSTER[] = {{1661,400},{0,60},{1480,400},{0,60},{1319,400},{0,60},{988,800},{0,300},
                                        {1319,400},{0,60},{1480,400},{0,60},{1661,400},{0,60},{1319,800}};   // carillón de Westminster (dominio público)
static const Nota HORA_ARPEGIO[]     = {{1047,180},{0,40},{1319,180},{0,40},{1568,180},{0,40},{2093,450},{0,150},{2093,250}};
static const Nota HORA_DINGDONG[]    = {{1568,450},{0,80},{1319,650},{0,250},{1568,450},{0,80},{1319,800}};
// 2.0.39 (28-dic, pedido suyo: las de antes eran muy básicas): dos piezas más elegantes y completas,
// bajito; las mismas notas que la matriz 2.0.37 (dominio público).
static const Nota SIESTA_BRAHMS[] = {{523,113}, {0,35}, {659,113}, {0,35}, {784,113}, {0,35}, {1047,235}, {0,35}, {0,270}, {659,190}, {0,35}, {659,190}, {0,35}, {784,865}, {0,35}, {659,190}, {0,35}, {659,190}, {0,35}, {784,865}, {0,35}, {659,190}, {0,35}, {784,190}, {0,35}, {1047,415}, {0,35}, {988,640}, {0,35}, {880,190}, {0,35}, {880,415}, {0,35}, {784,415}, {0,35}, {587,190}, {0,35}, {659,190}, {0,35}, {698,415}, {0,35}, {587,415}, {0,35}, {587,190}, {0,35}, {659,190}, {0,35}, {698,865}, {0,35}, {587,190}, {0,35}, {698,190}, {0,35}, {988,190}, {0,35}, {880,190}, {0,35}, {784,415}, {0,35}, {988,415}, {0,35}, {1047,865}, {0,35}, {523,190}, {0,35}, {523,190}, {0,35}, {1047,865}, {0,35}, {880,190}, {0,35}, {698,190}, {0,35}, {784,865}, {0,35}, {659,190}, {0,35}, {523,190}, {0,35}, {698,415}, {0,35}, {784,415}, {0,35}, {880,415}, {0,35}, {784,865}, {0,35}, {523,190}, {0,35}, {523,190}, {0,35}, {1047,865}, {0,35}, {880,190}, {0,35}, {698,190}, {0,35}, {784,865}, {0,35}, {659,190}, {0,35}, {523,190}, {0,35}, {698,415}, {0,35}, {659,415}, {0,35}, {587,415}, {0,35}, {523,1315}};
static const Nota SIESTA_SATIE[] = {{740,575}, {0,45}, {880,575}, {0,45}, {784,575}, {0,45}, {740,575}, {0,45}, {554,575}, {0,45}, {494,575}, {0,45}, {554,575}, {0,45}, {587,575}, {0,45}, {440,1505}, {0,45}, {370,1815}, {0,45}, {0,620}, {740,575}, {0,45}, {880,575}, {0,45}, {784,575}, {0,45}, {740,575}, {0,45}, {554,575}, {0,45}, {494,575}, {0,45}, {554,575}, {0,45}, {587,575}, {0,45}, {440,1505}, {0,45}, {554,1505}, {0,45}, {740,1505}, {0,45}, {659,2435}};
struct MelodiaHora { const char* nombre; const Nota* m; int n; };
static const MelodiaHora MEL_HORA[]   = {{"Carillón de Westminster", HORA_WESTMINSTER, N_MEL(HORA_WESTMINSTER)},
                                         {"Arpegio de reloj", HORA_ARPEGIO, N_MEL(HORA_ARPEGIO)}, {"Ding-dong", HORA_DINGDONG, N_MEL(HORA_DINGDONG)}};
static const MelodiaHora MEL_SIESTA[] = {{"Canción de cuna de Brahms", SIESTA_BRAHMS, N_MEL(SIESTA_BRAHMS)}, {"Gymnopédie n.º 1 de Satie", SIESTA_SATIE, N_MEL(SIESTA_SATIE)}};
// Toca la melodía número cual (rotan) y devuelve su nombre; ms = lo que dura
const char* tocarHora(int cual, bool siesta, uint32_t* ms) {
  const MelodiaHora* L = siesta ? MEL_SIESTA : MEL_HORA; int n = siesta ? 2 : 3;
  const MelodiaHora& m = L[((cual % n) + n) % n];
  uint32_t t = 0; for (int i = 0; i < m.n; i++) t += m.m[i].ms; if (ms) *ms = t;
  tocarMelodia(m.m, m.n); if (melAct == m.m) volSuave = siesta;
  return m.nombre;
}
// 2.0.32 (pedido suyo: probarlas en la placa): Ajustes toca cualquiera de las cinco (0-2 de la hora,
// 3-4 de la siesta), aunque el sonido esté apagado o sea de noche; la de la siesta, bajito como sonará.
void probarMelodiaHora(int k, int pct) {
  if (PIN_MELODIA < 0 || k < 0 || k > 4) return;
  const MelodiaHora& m = k < 3 ? MEL_HORA[k] : MEL_SIESTA[k - 3];
  pct = constrain(pct, 0, 100); if (k >= 3) pct = pct * SIESTA_VOL_PCT / 100;
  volPrueba = pct; melN = m.n; melI = -1; melT = millis(); melAct = m.m;
}
void callarMelodia() { if (PIN_MELODIA >= 0 && melAct) { notaOff(); melAct = nullptr; } }
// 2.0.4 (pedido suyo: «una melodía suave, agradable, relajante mientras se está conectando»):
// mientras busca y se conecta al encender suena, bajito, una melodía corta y tranquila (original,
// escala pentatónica, notas largas y ligadas), con una pausa de unos 3 s entre vuelta y vuelta.
// Calla al conectar, si la primera búsqueda no encuentra nada, de noche y con el zumbador
// apagado en Ajustes. Los reintentos de cada 3 minutos van callados.
volatile bool esperaWifi = false;
static const Nota TONO_ESPERA[] = {                   // «Canción de espera» (original): sol-mi-re-mi, do-re-mi-sol, la-sol-mi-re, do
  {784, 420}, {0, 40}, {659, 420}, {0, 40}, {587, 420}, {0, 40}, {659, 700}, {0, 220},
  {523, 420}, {0, 40}, {587, 420}, {0, 40}, {659, 420}, {0, 40}, {784, 700}, {0, 220},
  {880, 420}, {0, 40}, {784, 420}, {0, 40}, {659, 420}, {0, 40}, {587, 420}, {0, 40}, {523, 1100}};
static int espI = -1; static uint32_t espT = 0, espCiclo = 0;
static void esperaTick() {
  if (!esperaWifi || melAct || PIN_MELODIA < 0 || !AJ.zumbarAlertas || nocheSilencio()) {
    if (espI >= 0) { notaOff(); espI = -1; } return; }
  uint32_t t = millis();
  if (espI < 0) { if (espCiclo && t - espCiclo < 3000UL) return; espI = 0; espT = t; if (TONO_ESPERA[0].f) notaOn(TONO_ESPERA[0].f, VOLUMEN_ESPERA); return; }
  if (t - espT < TONO_ESPERA[espI].ms) return;
  espI++; espT = t;
  if (espI >= (int)(sizeof(TONO_ESPERA) / sizeof(TONO_ESPERA[0]))) { notaOff(); espI = -1; espCiclo = t; return; }   // y 3 s de pausa
  if (TONO_ESPERA[espI].f) { notaOn(TONO_ESPERA[espI].f, VOLUMEN_ESPERA); notasTocadas++; } else notaOff();
}
bool sonidoEnTarea = false;
static void tareaSonido(void*) { for (;;) { sirenaTick(); if (!sirenaActiva) { melodiaTick(); esperaTick(); } vTaskDelay(pdMS_TO_TICKS(5)); } }
void sonidoIniciar() {
  if (PIN_MELODIA < 0) return;
  if (xTaskCreate(tareaSonido, "sonido", 3072, nullptr, 3, nullptr) == pdPASS) sonidoEnTarea = true;
}

// 1.4 (20-dic): prueba al encender. Se toca de una vez (menos de 1 s), porque en setup()
// todavía no corre el loop. Si el zumbador está apagado en Ajustes, no suena.
void sonidoArranque() {
  if (PIN_MELODIA < 0 || !AJ.zumbarAlertas) return;
  for (int i = 0; i < N_MEL(MEL_ARRANQUE); i++) {
    if (MEL_ARRANQUE[i].f) notaOn(MEL_ARRANQUE[i].f, volumenMelodia()); else notaOff();
    delay(MEL_ARRANQUE[i].ms);
  }
  notaOff();
}
void botonIniciar();   // 2.0.34: más abajo
void avisosIniciar() {
  if (PIN_ZUMBADOR >= 0) { pinMode(PIN_ZUMBADOR, OUTPUT); digitalWrite(PIN_ZUMBADOR, LOW); }
  if (PIN_MELODIA >= 0) { pinMode(PIN_MELODIA, OUTPUT); digitalWrite(PIN_MELODIA, LOW); }
  sonidoIniciar();                                    // 2.0.4: el sonido en su propia tarea
  if (PIN_LED_PLACA >= 0) { pinMode(PIN_LED_PLACA, OUTPUT); digitalWrite(PIN_LED_PLACA, HIGH); }   // apagado (activo en bajo)
  if (PIN_PRESENCIA >= 0) pinMode(PIN_PRESENCIA, INPUT_PULLDOWN);       // 1.4: sensor de presencia (si lo hay)
  pinMode(PIN_BOTON, INPUT_PULLUP); botonIniciar();   // 2.0.34
  if (AJ.tipoLuz == 1 || AJ.tipoLuz == 5) { pixel.begin(); pixel.clear(); pixel.show(); }
  if (AJ.tipoLuz == 2 || AJ.tipoLuz == 3 || AJ.tipoLuz == 5) { pinMode(PIN_LUZ, OUTPUT); pinMode(PIN_LUZ_VERDE, OUTPUT); pinMode(PIN_LUZ_AZUL, OUTPUT); }
  else if (AJ.tipoLuz == 4) pinMode(PIN_LUZ, OUTPUT);
  luzApagar();
}

// 2.0.32 (27-dic, pedido suyo): al encender o reiniciar, el LED RGB pasa por rojo, verde, azul y
// las mezclas (amarillo, cian, magenta, blanco), para ver que cada color está conectado y con su
// brillo. Dura lo mismo que la pantalla de arranque (unos 3 s) y termina apagado.
// 2.0.35 (pedido suyo: «que tarde un poco más cada color»): 1,2 s cada uno, sin detener la placa:
// arranca con la pantalla de inicio y sigue sola mientras busca las redes y se conecta.
static uint32_t luzPruebaDesde = 0; static int luzPruebaK = -1; bool luzPruebaActiva = false;
#define LUZ_PRUEBA_MS 1200
void luzPruebaTick() {
  static const uint8_t C[][3] = {{255,0,0},{0,255,0},{0,0,255},{255,180,0},{0,255,255},{255,0,255},{255,255,255}};
  if (!luzPruebaActiva) return;
  int k = (millis() - luzPruebaDesde) / LUZ_PRUEBA_MS;
  if (k >= 7) { luzApagar(); luzPruebaActiva = false; luzPruebaK = -1; return; }
  if (k != luzPruebaK) { luzPruebaK = k; luzRGB(C[k][0], C[k][1], C[k][2]); }   // solo al cambiar de color
}
void pruebaLuzArranque() { luzPruebaActiva = true; luzPruebaDesde = millis(); luzPruebaK = -1; luzPruebaTick(); }

// --------------------- sismos ya avisados (NVS) ----------------------
// Se guardan los últimos 10 ID: tras un corte de luz no vuelve a sonar
// por el mismo sismo.
static bool yaAvisado(const char* id) {
  Preferences p; p.begin("tablero", true);
  String v = p.getString("vistos", ""); p.end();
  return v.indexOf(String(",") + id + ",") >= 0;
}
static void marcarAvisado(const char* id) {
  Preferences p; p.begin("tablero", false);
  String v = p.getString("vistos", ",");
  v += String(id) + ",";
  while (v.length() > 260) { int c = v.indexOf(',', 1); if (c < 0) break; v = v.substring(c); }
  p.putString("vistos", v); p.end();
}

// 1.4: recuerdo de sismo. Un sismo desde AJ.sisMagLuz (4,5) deja la luz ámbar
// repitiéndose 15 s cada 5 minutos durante AJ.sisHoras (8 h), también de noche,
// para que al despertar se vea que hubo uno aunque no se haya sentido. Sin botón.
struct RecuerdoSismo { bool activo = false; uint32_t desde = 0; } sisRec;
// Se llama después de cada descarga de sismos.
void revisarSismos() {
  long long ahora = ahoraUTC();
  if (!ahora) return;
  int mejor = -1; NivelSismo nivelMejor = SIS_NADA;
  for (int i = 0; i < nSismos; i++) {
    const Sismo& s = sismos[i];
    if (ahora - s.segUTC > SISMO_RECIENTE_S) continue;
    if (yaAvisado(s.id)) continue;
    NivelSismo n = (s.distKm <= AJ.sisRadioFuerte && s.mag >= AJ.sisMagFuerte) ? SIS_FUERTE : SIS_AVISO;
    if (n > nivelMejor || (n == nivelMejor && mejor >= 0 && s.mag > sismos[mejor].mag)) { mejor = i; nivelMejor = n; }
  }
  for (int i = 0; i < nSismos; i++)                 // todos los recientes quedan anotados
    if (ahora - sismos[i].segUTC <= SISMO_RECIENTE_S && !yaAvisado(sismos[i].id)) marcarAvisado(sismos[i].id);
  if (mejor < 0) return;
  if (AJ.sisHoras > 0 && sismos[mejor].mag >= AJ.sisMagLuz) { sisRec.activo = true; sisRec.desde = millis(); }
  if (aviso.nivel == SIS_FUERTE && !aviso.silenciado && nivelMejor < SIS_FUERTE) return;   // no tapa una fuerte activa
  aviso.nivel = nivelMejor; aviso.idx = mejor; aviso.ev = sismos[mejor];
  aviso.desde = millis(); aviso.silenciado = false; aviso.saltarAPagina = true;
  if (nivelMejor == SIS_AVISO) tocarMelodia(MEL_SISMO, N_MEL(MEL_SISMO));
  Serial.printf("[SISMO] %s M%.1f a %.0f km -> %s\n", aviso.ev.lugar, aviso.ev.mag, aviso.ev.distKm,
                nivelMejor == SIS_FUERTE ? "ADVERTENCIA FUERTE" : "aviso");
}
bool alertaFuerteActiva() { return aviso.nivel == SIS_FUERTE && !aviso.silenciado; }
void silenciar() { aviso.silenciado = true; zumbador(false); callarMelodia(); luzApagar(); if (aviso.nivel == SIS_AVISO) aviso.nivel = SIS_NADA; }

// Prueba desde la página web (no guarda nada)
void probarAlarma() {
  aviso.nivel = SIS_FUERTE; aviso.silenciado = false; aviso.desde = millis(); aviso.saltarAPagina = true;
  aviso.idx = -1;
  snprintf(aviso.ev.id, sizeof(aviso.ev.id), "prueba");
  snprintf(aviso.ev.lugar, sizeof(aviso.ev.lugar), "PRUEBA (no es real)");
  aviso.ev.mag = 6.0f; aviso.ev.prof = 20; aviso.ev.distKm = 50; aviso.ev.rumbo = "O"; aviso.ev.segUTC = ahoraUTC();
}

// -------------------------- lluvia y tormenta ------------------------
static bool lloviendo() {
  if (!fClima.ok) return false;
  TipoCielo t = tipoCielo(clima.codigo);
  return t == CIELO_LLOVIZNA || t == CIELO_LLUVIA || t == CIELO_TORMENTA || (clima.precip > 0.05f);
}

// ============ Alertas que interrumpen la rotación (versión 1.3) ============
// Prioridad: tsunami > puja muy alta y dólar > gol y Fórmula 1.
// (El sismo fuerte sigue por su lado y va por encima de todo.)
enum TipoAlerta { AL_NADA, AL_GOL, AL_F1, AL_CLIMA, AL_DOLAR, AL_PUJA, AL_TSUNAMI, AL_NOTICIA, AL_TRIUNFO, AL_HORA };   // 2.0.21: AL_HORA, la hora en punto con su melodía
struct AlertaGeneral {
  TipoAlerta tipo = AL_NADA;
  char t1[40], t2[64], t3[180];
  uint32_t desde = 0, durMs = 0;
  bool silenciada = true, nueva = false;
  int8_t dir = 0;               // dólar: 1 sube, -1 baja
  uint32_t animMs = 0;          // 2.0.22: lluvia o tormenta: gotas animadas mientras suena su melodía
} alerta;
// 2.0.21: la hora en punto es el aviso de menos peso: no corta a ningún otro y cualquiera la corta.
static int prioridad(TipoAlerta t) { return t == AL_TSUNAMI ? 4 : (t == AL_PUJA || t == AL_DOLAR || t == AL_NOTICIA) ? 3 : t == AL_NADA ? 0 : t == AL_HORA ? 1 : 2; }
bool lluviaAnimando() { return (alerta.tipo == AL_CLIMA || alerta.tipo == AL_TRIUNFO) && alerta.animMs && millis() - alerta.desde < alerta.animMs; }   // 2.0.24: también el confeti
bool alertaGeneralActiva() {
  return alerta.tipo != AL_NADA && !alerta.silenciada && millis() - alerta.desde < alerta.durMs;
}
// 1.4: luz de cada aviso. Antes podía verse como un destello; ahora queda encendida
// por lo menos AJ.segLuz segundos (15 de fábrica), parpadeando despacio (1,1 s encendida,
// 0,4 s apagada) para que se alcance a ver el color, aunque la pantalla del aviso ya haya pasado.
struct LuzEvento { uint8_t r = 0, g = 0, b = 0; uint32_t desde = 0, durMs = 0; bool tenue = false; } luzEv;
void luzEvento(uint8_t r, uint8_t g, uint8_t b, uint32_t ms, bool tenue = false) {
  luzEv.r = r; luzEv.g = g; luzEv.b = b; luzEv.desde = millis(); luzEv.durMs = ms; luzEv.tenue = tenue;
}
bool luzEventoActiva() { return luzEv.durMs && millis() - luzEv.desde < luzEv.durMs; }
bool fasePrendida(uint32_t dt) { return (dt % 1500) < 1100; }   // parpadeo lento
void colorDeAlerta(TipoAlerta t, int8_t dir, uint8_t& r, uint8_t& g, uint8_t& b) {
  switch (t) {
    case AL_PUJA:    r = 0;   g = 80;  b = 255; break;                     // azul
    case AL_DOLAR:   if (dir > 0) { r = 255; g = 40; b = 140; } else { r = 0; g = 210; b = 170; } break;   // rosado sube, turquesa baja
    case AL_CLIMA:   r = 255; g = 110; b = 0;   break;                     // ámbar
    case AL_F1:      r = 160; g = 0;   b = 255; break;                     // morado
    case AL_NOTICIA: r = 255; g = 255; b = 255; break;                     // blanco
    case AL_TSUNAMI: r = 255; g = 0;   b = 0;   break;                     // rojo
    case AL_TRIUNFO: r = 255; g = 200; b = 0;   break;                     // amarillo: triunfo colombiano
    case AL_HORA:    r = 255; g = 150; b = 40;  break;                     // 2.0.21: cálido, la hora en punto
    default:         r = 0;   g = 255; b = 40;  break;                     // verde: gol
  }
}
// 2.0.6 (24-dic, pedido suyo): un aviso que llega mientras sale otro más importante ya no se
// pierde: espera en una cola corta y sale apenas termina el otro, con su sonido y su luz. Si uno
// más importante corta a otro que aún tenía tiempo, el cortado vuelve a la cola. En la cola manda
// la importancia y, entre iguales, el que llegó primero. Lo que lleva 30 min esperando se descarta
// (ya no es noticia). De noche solo sale de la cola el tsunami; lo demás espera o se vence.
#define MAX_COLA_AVISOS 4
#define COLA_VENCE_MS (30UL * 60UL * 1000UL)
struct AvisoEnCola { TipoAlerta tipo; char t1[40], t2[64], t3[180]; uint32_t durSeg, llego; int8_t dir; };
AvisoEnCola colaAvisos[MAX_COLA_AVISOS]; int nColaAvisos = 0;
void encolarAviso(TipoAlerta tipo, const char* t1, const char* t2, const char* t3, uint32_t durSeg, int8_t dir) {
  for (int i = 0; i < nColaAvisos; i++)              // el mismo aviso no se repite en la cola
    if (colaAvisos[i].tipo == tipo && !strcmp(colaAvisos[i].t1, t1) && !strcmp(colaAvisos[i].t3, t3)) return;
  int pos = nColaAvisos;
  if (nColaAvisos >= MAX_COLA_AVISOS) {              // llena: sale el menos importante (y entre iguales, el más viejo)
    int peor = 0;
    for (int i = 1; i < nColaAvisos; i++) {
      int pi = prioridad(colaAvisos[i].tipo), pp = prioridad(colaAvisos[peor].tipo);
      if (pi < pp || (pi == pp && colaAvisos[i].llego < colaAvisos[peor].llego)) peor = i;
    }
    if (prioridad(tipo) < prioridad(colaAvisos[peor].tipo)) { Serial.printf("[Alerta] cola llena: %s se descarta\n", t1); return; }
    pos = peor;
  } else nColaAvisos++;
  AvisoEnCola& a = colaAvisos[pos];
  a.tipo = tipo; a.durSeg = durSeg < 15 ? 15 : durSeg; a.llego = millis(); a.dir = dir;
  snprintf(a.t1, sizeof a.t1, "%s", t1); snprintf(a.t2, sizeof a.t2, "%s", t2); snprintf(a.t3, sizeof a.t3, "%s", t3);
  Serial.printf("[Alerta] %s espera su turno (%d en cola)\n", t1, nColaAvisos);
}
bool lanzarAlerta(TipoAlerta tipo, const char* t1, const char* t2, const char* t3, uint32_t durSeg, int8_t dir = 0) {
  if (alertaGeneralActiva() && prioridad(alerta.tipo) > prioridad(tipo)) {
    encolarAviso(tipo, t1, t2, t3, durSeg, dir); return false;   // 2.0.6: espera su turno
  }
  if (alertaGeneralActiva() && (alerta.tipo != tipo || strcmp(alerta.t3, t3))) {   // 2.0.6: el que se corta vuelve a la cola
    uint32_t resta = (alerta.durMs - (millis() - alerta.desde)) / 1000UL;
    if (resta >= 10) encolarAviso(alerta.tipo, alerta.t1, alerta.t2, alerta.t3, resta, alerta.dir);
  }
  alerta.dir = dir;
  switch (tipo) {                                   // melodía corta en el zumbador pasivo (el tsunami usa el activo)
    case AL_GOL:      { int s = sonidoDeGol(t1);                      // 1.4: América, Bayern o colombianos
                        if (s == 1) tocarMelodia(MEL_GOL_BAYERN, N_MEL(MEL_GOL_BAYERN));
                        else if (s == 2) tocarMelodia(MEL_COLOMBIA, N_MEL(MEL_COLOMBIA));
                        else tocarMelodia(MEL_GOL, N_MEL(MEL_GOL)); } break;
    case AL_TRIUNFO:  tocarMelodia(MEL_COLOMBIA, N_MEL(MEL_COLOMBIA)); break;
    case AL_F1:       tocarMelodia(MEL_F1, N_MEL(MEL_F1)); break;
    case AL_CLIMA:    if (!strncmp(t1, "Tormenta", 8)) tocarMelodia(MEL_TORMENTA, N_MEL(MEL_TORMENTA));   // 1.4: gotas y trueno
                      else tocarMelodia(MEL_LLUVIA, N_MEL(MEL_LLUVIA)); break;                      // 1.4: gotas de lluvia
    case AL_NOTICIA:  if (!strcmp(t1, AJ.busqNombre[1])) tocarMelodia(MEL_ENERGIA, N_MEL(MEL_ENERGIA));        // 1.4 (20-dic): Cedenar
                      else if (!strcmp(t1, AJ.busqNombre[2])) tocarMelodia(MEL_AGUA, N_MEL(MEL_AGUA));      // Aguas de Tumaco
                      else tocarMelodia(MEL_NOTICIA, N_MEL(MEL_NOTICIA)); break;
    case AL_PUJA:     tocarMelodia(MEL_PUJA, N_MEL(MEL_PUJA)); break;
    case AL_DOLAR:    if (dir > 0) tocarMelodia(MEL_DOL_SUBE, N_MEL(MEL_DOL_SUBE)); else tocarMelodia(MEL_DOL_BAJA, N_MEL(MEL_DOL_BAJA)); break;
    default: break;
  }
  alerta.tipo = tipo; alerta.desde = millis(); alerta.durMs = durSeg * 1000UL; alerta.silenciada = false; alerta.nueva = true;
  // 2.0.22 (26-dic, pedido suyo: «mientras suena queda sin mensaje»): con lluvia o tormenta, gotas
  // cayendo de una nube mientras dura su melodía de gotas (unos 6 s); después sale el aviso escrito.
  alerta.animMs = 0;
  if (tipo == AL_CLIMA) {
    const Nota* m = !strncmp(t1, "Tormenta", 8) ? MEL_TORMENTA : MEL_LLUVIA;
    int n = !strncmp(t1, "Tormenta", 8) ? N_MEL(MEL_TORMENTA) : N_MEL(MEL_LLUVIA);
    uint32_t ms = 0; for (int i = 0; i < n; i++) ms += m[i].ms;
    alerta.animMs = ms < 3000 ? 3000 : ms;
  }
  // 2.0.24 (26-dic, pedido suyo): confeti cayendo mientras suena la melodía de un triunfo colombiano
  if (tipo == AL_TRIUNFO) {
    uint32_t ms = 0; for (int i = 0; i < N_MEL(MEL_COLOMBIA); i++) ms += MEL_COLOMBIA[i].ms;
    alerta.animMs = ms < 3000 ? 3000 : ms;
  }
  { uint8_t r, g, b; colorDeAlerta(tipo, dir, r, g, b);
    if (tipo == AL_NOTICIA && !strcmp(t1, AJ.busqNombre[1])) { r = 200; g = 255; b = 0; }      // 1.4 (20-dic): Cedenar, verde limón
    else if (tipo == AL_NOTICIA && !strcmp(t1, AJ.busqNombre[2])) { r = 0; g = 200; b = 255; } // Aguas de Tumaco, azul agua
    else if (tipo == AL_NOTICIA && !strcmp(t1, "VÍA")) { r = 255; g = 90; b = 0; }               // 2.0.44: las vías, naranja
    luzEvento(r, g, b, (uint32_t)AJ.segLuz * 1000UL); }
  snprintf(alerta.t1, sizeof(alerta.t1), "%s", t1); snprintf(alerta.t2, sizeof(alerta.t2), "%s", t2);
  snprintf(alerta.t3, sizeof(alerta.t3), "%s", t3);
  Serial.printf("[Alerta] %s | %s | %s\n", t1, t2, t3);
  return true;
}
// 2.0.6: en el loop, cuando no hay aviso en pantalla: saca el siguiente de la cola
bool sacarDeCola() {
  if (alertaGeneralActiva() || nColaAvisos == 0) return false;
  for (int i = 0; i < nColaAvisos; ) {               // lo vencido ya no es noticia
    if (millis() - colaAvisos[i].llego > COLA_VENCE_MS) { colaAvisos[i] = colaAvisos[--nColaAvisos]; } else i++;
  }
  bool noche = nocheSilencio(); int mejor = -1;
  for (int i = 0; i < nColaAvisos; i++) {
    if (noche && colaAvisos[i].tipo != AL_TSUNAMI) continue;   // de noche espera (o se vence)
    if (mejor < 0 || prioridad(colaAvisos[i].tipo) > prioridad(colaAvisos[mejor].tipo) ||
        (prioridad(colaAvisos[i].tipo) == prioridad(colaAvisos[mejor].tipo) && colaAvisos[i].llego < colaAvisos[mejor].llego)) mejor = i;
  }
  if (mejor < 0) return false;
  AvisoEnCola a = colaAvisos[mejor]; colaAvisos[mejor] = colaAvisos[--nColaAvisos];
  Serial.printf("[Alerta] sale de la cola: %s\n", a.t1);
  return lanzarAlerta(a.tipo, a.t1, a.t2, a.t3, a.durSeg, a.dir);
}
void silenciarAlerta() { alerta.silenciada = true; luzEv.durMs = 0; zumbador(false); callarMelodia(); luzApagar(); }
// ¿Puede parpadear la pantalla? De noche solo con tsunami o sismo fuerte.
bool parpadeoPermitido() {
  if (!AJ.parpadeo) return false;
  if (!nocheSilencio()) return true;
  return alertaFuerteActiva() || (alertaGeneralActiva() && alerta.tipo == AL_TSUNAMI);
}

// Marcas de "ya avisado" que sobreviven a un corte de luz
static String vistoLeer(const char* k) { Preferences p; p.begin("tablero", true); String v = p.getString(k, ""); p.end(); return v; }
static void vistoGuardar(const char* k, const String& v) { Preferences p; p.begin("tablero", false); p.putString(k, v); p.end(); }

// 1.4: alertas por búsqueda (última hora, energía, agua, triunfo colombiano). Un titular nuevo, no
// repetido, con tope de avisos por día. De noche no suena ni alumbra.
// 2.0.4 (pedido suyo): una noticia que ya salió (aunque cambie la redacción) no vuelve a avisar,
// y en la rotación solo sale el día en que apareció. Se recuerdan las 3 últimas de cada búsqueda
// por 4 días, también tras un corte de luz.
long busqPrimerDia[N_BUSQ] = {0, 0, 0, 0};
static long primerDiaNoticia(int k, const char* texto, long hoy) {
  char kk[10]; snprintf(kk, sizeof(kk), "bhis%d", k);
  String h = vistoLeer(kk), nueva = ""; long primero = 0; int guardadas = 0;
  int p = 0;
  while (p < (int)h.length()) {                        // líneas «día|texto»
    int f = h.indexOf('\n', p); if (f < 0) f = h.length();
    String lin = h.substring(p, f); p = f + 1;
    int s = lin.indexOf('|'); if (s <= 0) continue;
    long d = lin.substring(0, s).toInt(); String t = lin.substring(s + 1);
    if (hoy - d > 4) continue;                         // más de 4 días: se olvida
    if (!primero && mismaNoticia(texto, t.c_str())) primero = d;
    if (guardadas < 2) { nueva += lin + "\n"; guardadas++; }
  }
  if (!primero) { primero = hoy; String t = String(texto); if (t.length() > 110) t = t.substring(0, 110); t.replace("\n", " ");
                  nueva = String(hoy) + "|" + t + "\n" + nueva; vistoGuardar(kk, nueva); }
  return primero;
}
void revisarBusqueda(int k) {
  if (k < 0 || k >= N_BUSQ || !hayBusq[k] || !busq[k].texto[0]) return;
  long long a = ahoraLocal(); if (!a) return;
  long hoy = (long)(a / 86400);
  long antes = primerDiaNoticia(k, busq[k].texto, hoy);
  busqPrimerDia[k] = antes;
  if (!AJ.alUltima) return;
  if (antes < hoy) { Serial.printf("[Búsqueda] %d: noticia de días anteriores, no se repite\n", k); return; }
  uint32_t h = 2166136261u; for (const char* p = busq[k].texto; *p; p++) { h ^= (uint8_t)*p; h *= 16777619u; }
  char kv[10], kd[10]; snprintf(kv, sizeof(kv), "bvis%d", k); snprintf(kd, sizeof(kd), "bdia%d", k);
  String clave = String(h);
  if (vistoLeer(kv) == clave) return;
  bool primera = vistoLeer(kv).length() == 0;          // al estrenar no avisa lo viejo
  vistoGuardar(kv, clave);
  if (primera) return;
  String dia = String((long)(a / 86400));
  String cuenta = vistoLeer(kd);                         // "día:cuántos"
  int n = cuenta.startsWith(dia + ":") ? cuenta.substring(dia.length() + 1).toInt() : 0;
  if (n >= AJ.ultimaMax) { Serial.println("[Búsqueda] tope del día alcanzado"); return; }
  vistoGuardar(kd, dia + ":" + String(n + 1));
  // la búsqueda 4 (COLOMBIA GANA) suena con el tadá y el Himno y alumbra en amarillo
  lanzarAlerta(k == 3 ? AL_TRIUNFO : AL_NOTICIA, AJ.busqNombre[k], busq[k].fuente, busq[k].texto, 60);
}
// 2.0.5 (24-dic, pedido suyo): fichaje nuevo del América de Cali: aviso que interrumpe la
// rotación, una vez por noticia (aunque otro medio la cuente con otras palabras) y nunca de noche.
void revisarFichaje() {
  if (!hayFichaje || !fichaje.texto[0]) return;
  long long a = ahoraLocal(); if (!a) return; long hoy = (long)(a / 86400);
  long primero = primerDiaNoticia(7, fichaje.texto, hoy);     // memoria propia: "bhis7"
  if (primero < hoy) return;                                    // ya salió otro día
  uint32_t h = 2166136261u; for (const char* p = fichaje.texto; *p; p++) { h ^= (uint8_t)*p; h *= 16777619u; }
  String clave = String(h), vista = vistoLeer("fichv");
  if (vista == clave) return;
  // dos medios pueden contar el mismo fichaje con otras palabras el mismo día
  String ult = vistoLeer("fichu"); if (ult.length() && mismaNoticia(fichaje.texto, ult.c_str())) { vistoGuardar("fichv", clave); return; }
  vistoGuardar("fichv", clave); vistoGuardar("fichu", String(fichaje.texto).substring(0, 110));
  if (!vista.length()) return;                                   // al estrenar no avisa lo viejo
  lanzarAlerta(AL_NOTICIA, "AMÉRICA: FICHAJE", fichaje.fuente, fichaje.texto, 60);
}
// 2.0.44 (28-dic, pedido suyo): una novedad grave en sus vías (cierre total, derrumbe, explosión, ataque,
// bloqueo...) interrumpe con el aviso «VÍA», luz naranja. Una vez por novedad; la primera lectura tras
// encender solo memoriza. Lo que dicen las noticias (sin confirmar en la tabla oficial) también avisa,
// con el medio y su asterisco, una vez por noticia.
void revisarVias() {
  for (int i = 0; i < nVias; i++) {
    if (!vias[i].grave) continue;
    bool visto = false; for (int k = 0; k < nViasAvisadas; k++) if (viasAvisadas[k] == vias[i].h) visto = true;
    if (visto) continue;
    if (nViasAvisadas < 8) viasAvisadas[nViasAvisadas++] = vias[i].h;
    else { for (int k = 1; k < 8; k++) viasAvisadas[k - 1] = viasAvisadas[k]; viasAvisadas[7] = vias[i].h; }
    if (viasLeidas && AJ.alUltima) lanzarAlerta(AL_NOTICIA, "VÍA", "Policía Nacional", vias[i].t.texto, 60);
  }
  viasLeidas = true;
}
void revisarViaNoticia() {
  if (!hayViaNoticia) return;
  static char ultima[120] = "";
  uint32_t h = hashTexto(viaNoticia.texto);
  if (h == viaNotHash) return;
  bool parecida = ultima[0] && mismaNoticia(viaNoticia.texto, ultima);
  viaNotHash = h; snprintf(ultima, sizeof ultima, "%s", viaNoticia.texto);
  bool primera = !viaNotLeida; viaNotLeida = true;
  if (primera || parecida || !AJ.alUltima) return;
  lanzarAlerta(AL_NOTICIA, "VÍA", viaNoticia.fuente, viaNoticia.texto, 60);
}
// 1.4: el dólar bajó del umbral (TRM o mercado), una vez por día
void revisarDolarAlto();
void revisarDolarBajo() {
  revisarDolarAlto();                               // 1.4: también el umbral de arriba
  if (!AJ.alDolar || AJ.dolarBajo <= 0) return;
  float v = (!isnan(dolar.precio)) ? dolar.precio : trm;
  if (isnan(v) || v >= AJ.dolarBajo) return;
  long long a = ahoraLocal(); if (!a) return;
  String clave = String((long)(a / 86400));
  if (vistoLeer("dolbajovis") == clave) return;      // 2.0.8: antes "dolbajo", que es la clave del umbral
  vistoGuardar("dolbajovis", clave);
  char t2[64], s1[16], s2[16]; fmtNum(v, 2, s1, sizeof(s1)); fmtNum(AJ.dolarBajo, 2, s2, sizeof(s2));
  snprintf(t2, sizeof(t2), "$%s (menos de $%s)", s1, s2);
  lanzarAlerta(AL_DOLAR, "Dólar por debajo", t2, "Buen momento para comprar dólares", 90, -1);
}
// 1.4: aviso si el dólar pasa de un tope (4.500 COP de fábrica), una vez al día
void revisarDolarAlto() {
  if (!AJ.alDolar || AJ.dolarAlto <= 0) return;
  float v = (!isnan(dolar.precio)) ? dolar.precio : trm;
  if (isnan(v) || v <= AJ.dolarAlto) return;
  long long a = ahoraLocal(); if (!a) return;
  String clave = String((long)(a / 86400));
  if (vistoLeer("dolaltovis") == clave) return;      // 2.0.8: antes "dolalto"
  vistoGuardar("dolaltovis", clave);
  char t2[64], s1[16], s2[16]; fmtNum(v, 2, s1, sizeof(s1)); fmtNum(AJ.dolarAlto, 2, s2, sizeof(s2));
  snprintf(t2, sizeof(t2), "$%s (más de $%s)", s1, s2);
  lanzarAlerta(AL_DOLAR, "Dólar por encima", t2, "Ojo con compras y deudas en dólares", 90, 1);
}

// Tsunami: boletín de amenaza o vigilancia de las últimas 3 horas, cerca
// 1.4: el tsunami es crítico. La alerta dura AJ.tsuMin minutos (60) con luz roja fija y,
// si alguien la silencia o se acaba, vuelve a sonar y alumbrar cada AJ.tsuRep minutos (10)
// mientras el boletín siga vigente (3 horas desde que lo emitió la NOAA).
struct TsunamiVigente { bool activo = false; long long segUTC = 0; char t1[40], t2[64], t3[96]; uint32_t ultima = 0; } tsuV;
bool alertaTsunamiActiva() { return tsuV.activo; }   // 1.4 (20-dic): para la pantalla de sismos
void repetirTsunami() {
  if (!tsuV.activo || !AJ.alTsunami) return;
  long long a = ahoraUTC();
  if (a && a - tsuV.segUTC > 3 * 3600) { tsuV.activo = false; return; }       // el boletín ya no está vigente
  if (AJ.tsuRep <= 0) return;
  if (alertaGeneralActiva() && alerta.tipo == AL_TSUNAMI) { tsuV.ultima = millis(); return; }
  if (millis() - tsuV.ultima >= (uint32_t)AJ.tsuRep * 60000UL) {
    tsuV.ultima = millis();
    lanzarAlerta(AL_TSUNAMI, tsuV.t1, tsuV.t2, tsuV.t3, (uint32_t)AJ.tsuMin * 60UL);
  }
}
void revisarTsunami() {
  if (!AJ.alTsunami) return;
  long long a = ahoraUTC(); if (!a) return;
  for (int i = 0; i < nBoletines; i++) {
    const BoletinTsunami& b = boletines[i];
    int nv = nivelTsunami(b.categoria);
    if (nv == 0 || a - b.segUTC > 3 * 3600 || isnan(b.lat)) continue;
    double d = distanciaKm(AJ.principal.lat, AJ.principal.lon, b.lat, b.lon);
    if (d > AJ.tsuRadio) continue;
    String clave = String((long)(b.segUTC / 60));
    if (vistoLeer("tsuvisto") == clave) continue;
    vistoGuardar("tsuvisto", clave);
    char t2[64], t3[96];
    snprintf(t2, sizeof(t2), "%s (%.0f km)", b.region, d);
    snprintf(t3, sizeof(t3), "NOAA: %s. Aléjese de la costa si se lo indican DIMAR, UNGRD o la alcaldía.", b.categoria);
    const char* t1 = nv == 2 ? "¡AMENAZA DE TSUNAMI!" : "Vigilancia de tsunami";
    lanzarAlerta(AL_TSUNAMI, t1, t2, t3, (uint32_t)AJ.tsuMin * 60UL);
    tsuV.activo = true; tsuV.segUTC = b.segUTC; tsuV.ultima = millis();
    strlcpy(tsuV.t1, t1, sizeof(tsuV.t1)); strlcpy(tsuV.t2, t2, sizeof(tsuV.t2)); strlcpy(tsuV.t3, t3, sizeof(tsuV.t3));
    return;
  }
}
// Marea de puja muy alta: pleamar por encima del umbral en las próximas 6 horas
void revisarPuja() {
  if (!AJ.alPuja || nMareas == 0) return;
  long long a = ahoraLocal(); if (!a) return;
  int i = pleamarAlta(mareas, nMareas, a, 6, AJ.pujaUmbral);
  if (i < 0) return;
  String clave = String((long)(mareas[i].seg / 60));
  if (vistoLeer("pujavisto") == clave) return;
  vistoGuardar("pujavisto", clave);
  char hm[8], al[12], t2[64];
  long long s = ((mareas[i].seg % 86400) + 86400) % 86400;
  snprintf(hm, sizeof(hm), "%02d:%02d", (int)(s / 3600), (int)(s % 3600 / 60));
  fmtNum(mareas[i].altura, 2, al, sizeof(al));
  snprintf(t2, sizeof(t2), "Pleamar de %s m a las %s", al, hm);
  lanzarAlerta(AL_PUJA, "Marea de puja muy alta", t2, "Cuidado en playas, esteros y embarcaderos.", 90);
}
// 1.9 (22-dic): mar de leva, o pleamar de puja con mar de fondo fuerte (una vez por día).
// Es del modelo Open-Meteo Marine, no un boletín de la DIMAR: el aviso lo dice.
void revisarMar() {
  if (!AJ.alPuja) return;
  long long a = ahoraLocal(); if (!a) return;
  float fondo; int n = nivelMarHoy(&fondo);
  bool alta = nMareas > 0 && pleamarAlta(mareas, nMareas, a, 12, AJ.pujaUmbral) >= 0;
  if (!avisoMar(n, alta, fondo)) return;
  String clave = String((long)(a / 86400)) + (n >= 2 ? "L" : "P");
  if (vistoLeer("marvisto") == clave) return;
  vistoGuardar("marvisto", clave);
  char f[12], t2[64]; fmtNum(fondo, 1, f, sizeof(f));
  if (n >= 2) snprintf(t2, sizeof(t2), "Mar de fondo de hasta %s m hoy", f);
  else snprintf(t2, sizeof(t2), "Pleamar alta con mar de fondo de %s m", f);
  lanzarAlerta(AL_PUJA, n >= 2 ? "Mar de leva" : "Pleamar y oleaje fuerte", t2,
               "Cuidado en playas y embarcaderos.", 90);
}
// Dólar: movimiento fuerte frente al cierre de ayer (una vez por día y sentido)
void revisarDolar() {
  if (!AJ.alDolar || isnan(dolar.var) || fabs(dolar.var) < AJ.dolarUmbral) return;
  long long a = ahoraLocal(); if (!a) return;
  String clave = String((long)(a / 86400)) + (dolar.var > 0 ? "+" : "-");
  if (vistoLeer("dolvisto") == clave) return;
  vistoGuardar("dolvisto", clave);
  char p[16], v[16], t2[64];
  fmtNum(dolar.precio, 2, v, sizeof(v)); fmtNum(fabs(dolar.var), 2, p, sizeof(p));
  snprintf(t2, sizeof(t2), "%s pesos, %s %s %% hoy", v, dolar.var > 0 ? "sube" : "baja", p);
  lanzarAlerta(AL_DOLAR, dolar.var > 0 ? "El dólar sube fuerte" : "El dólar baja fuerte", t2, "Frente al cierre de ayer (mercado).", 60,
               dolar.var > 0 ? 1 : -1);
}
// Gol de un equipo seguido
void revisarGoles(int k) {
  if (!AJ.alGoles || k < 0 || k >= AJ.nEquipos || golesNuevos[k] <= 0) return;
  const PartidoVivo& P = partido[k];
  char t1[40], t2[64];
  snprintf(t1, sizeof(t1), "¡GOL de %s!", AJ.equipos[k].nombre);
  snprintf(t2, sizeof(t2), "%s %d - %d %s", AJ.equipos[k].nombre, P.goles, P.golesRival, P.rival);
  lanzarAlerta(AL_GOL, t1, t2, strcmp(P.estado, "post") ? "En vivo (ESPN)" : "Final (ESPN)", 60);
  golesNuevos[k] = 0;
}
// Fórmula 1: pole, podio o top 10 de la escudería (una vez por sesión)
void revisarF1() {
  if (!AJ.alF1 || f1.nivel == 0 || !f1.clave[0]) return;
  if (vistoLeer("f1visto") == f1.clave) return;
  vistoGuardar("f1visto", f1.clave);
  char t1[40];
  String eq = AJ.f1Equipo; if (eq.length()) eq.setCharAt(0, toupper(eq[0]));
  snprintf(t1, sizeof(t1), "%s: %s", eq.c_str(), f1.nivel == 3 ? "¡POLE!" : (f1.nivel == 2 ? "¡PODIO!" : "entre los 10"));
  lanzarAlerta(AL_F1, t1, f1.texto, "Fórmula 1 (Jolpica)", 60);
}
// Lluvia o tormenta: según el pronóstico que ya baja el tablero (Open-Meteo o MET Norway).
// Avisa cuando el nivel sube (nada -> lluvia, nada o lluvia -> tormenta), no a cada rato.
void revisarClima() {
  static int nivelAntes = 0;
  if (!AJ.alClima || !fClima.ok) return;
  int n = nivelClimaAlerta(clima.codigo, clima.horaCod, clima.nHoras);
  if (n > nivelAntes) {
    if (n == 2) lanzarAlerta(AL_CLIMA, "Tormenta eléctrica", "Ahora o en las próximas 3 horas",
                             "Desconecte equipos y evite el mar y los esteros.", 60);
    else lanzarAlerta(AL_CLIMA, "Viene lluvia", "Ahora o en las próximas 2 horas", "Recoja la ropa y el cacao al sol.", 45);
  }
  nivelAntes = n;
}
// Prueba desde la página web
void probarAlertaGol() {
  lanzarAlerta(AL_GOL, "¡GOL! (prueba)", "América de Cali 1 - 0 Rival", "PRUEBA: no es real", 20);
}

// ------------------- motor de avisos (llamar seguido) ----------------
void avisosTick() {
  uint32_t t = millis();
  if (!sonidoEnTarea) { sirenaTick(); if (!sirenaActiva) { melodiaTick(); esperaTick(); } }   // 2.0.4: si no hay tarea (PC), lo mueve el loop
  repetirTsunami();
  bool noche = nocheSilencio();
  // 1) advertencia fuerte de sismo: luz roja fija + zumbador (calla a los 2 min)
  if (alertaFuerteActiva()) {
    uint32_t dt = t - aviso.desde;
    luzRGB(255, 0, 0);
    zumbador(dt < ALARMA_SEG_MAX * 1000UL && ((dt / 100) % 10) < 8);   // 800 ms sonando, 200 ms pausa
    return;
  }
  // 1b) alertas generales. Tsunami: zumbador activo como el sismo fuerte y luz roja fija,
  // también de noche. Las demás: melodía corta (al lanzarse) y su color, y nada de noche.
  if (alertaGeneralActiva()) {
    uint32_t dt = t - alerta.desde;
    if (alerta.tipo == AL_TSUNAMI) {
      zumbador(AJ.zumbarAlertas && dt < ALARMA_SEG_MAX * 1000UL && ((dt / 100) % 10) < 8);
      luzRGB(255, 0, 0);
      return;
    }
    zumbador(false);
    if (noche) { luzApagar(); return; }
    uint8_t r, g, bl; colorDeAlerta(alerta.tipo, alerta.dir, r, g, bl);
    if (alerta.tipo == AL_CLIMA) { uint8_t b = brilloRespira(dt, 4000); luzRGB(r * b / 255, g * b / 255, 0); }   // ámbar que respira
    else if (fasePrendida(dt)) luzRGB(r, g, bl); else luzApagar();      // 1.4: parpadeo lento, no destello
    return;
  }
  zumbador(false);
  // 2) aviso normal de sismo: melodía de 3 pitidos (al llegar) y luz ámbar 30 s
  if (aviso.nivel == SIS_AVISO && !aviso.silenciado) {
    uint32_t dt = t - aviso.desde;
    if (dt < AVISO_SEG * 1000UL) { luzRGB(255, 140, 0); return; }     // 1.4: también de noche (sin sonido)
    aviso.nivel = SIS_NADA; luzApagar();
  }
  // 2a) 1.4: recuerdo de sismo: 15 s de ámbar parpadeando despacio cada 5 min, de día y de noche
  if (sisRec.activo) {
    uint32_t dt = t - sisRec.desde;
    if (dt > (uint32_t)AJ.sisHoras * 3600000UL) sisRec.activo = false;
    else if (dt % 300000UL < 15000UL) { if (fasePrendida(dt)) luzRGB(255, 140, 0); else luzApagar(); return; }
  }
  // 2b) 1.4: la luz del último aviso sigue hasta completar sus segundos (aunque la pantalla
  // del aviso ya haya pasado), y la del Wi-Fi (más tenue y corta)
  if (luzEventoActiva()) {
    if (noche) { luzApagar(); return; }
    uint32_t dt = t - luzEv.desde;
    if (fasePrendida(dt)) luzRGB(luzEv.r, luzEv.g, luzEv.b); else luzApagar();
    return;
  }
  // 3) lluvia o tormenta en curso: ámbar que respira lento (3 respiraciones de 4 s) cada N minutos
  if (!noche && AJ.minLluvia > 0 && lloviendo() && AJ.tipoLuz != 4) {   // el LED rojo simple no avisa lluvia
    uint32_t fase = t % (AJ.minLluvia * 60000UL);
    if (fase < 12000) { uint8_t b = brilloRespira(fase, 4000); luzRGB(255 * b / 255, 110 * b / 255, 0); return; }
  }
  luzApagar();
}

// ------------------------------ botón --------------------------------
// Pulsación corta: silencia si hay alarma, si no pasa de pantalla.
// Pulsación larga (2 s): muestra la pantalla de información (IP).
// 2.0.34 (27-dic, falla que él vio: sostener BOOT no mostraba la IP en la 0,96 ni en la 1,3).
// Causa: el botón solo se leía en el loop; mientras la placa dibuja una pantalla, baja datos o una
// actualización, el loop no pasa por ahí y el sostenido se perdía (o salía como toque corto). Ahora
// una interrupción anota el instante exacto en que se oprime y en que se suelta, aunque el loop
// esté ocupado; el loop solo decide después: 1,8 s o más es sostenido.
// 2.0.41 (28-dic, pedido suyo): sostenido unos 4 s busca versión nueva en GitHub a mano. A los 1,8 s
// sale primero la pantalla de la red, la IP y la versión, como antes; si se sigue sosteniendo
// hasta los 4 s, la placa busca la versión nueva. El toque corto silencia la alarma.
enum Boton { BOTON_NADA, BOTON_CORTO, BOTON_LARGO, BOTON_MUY_LARGO };
static volatile uint32_t botonBaja = 0, botonSube = 0; static volatile bool botonAbajo = false, botonSoltado = false;
void IRAM_ATTR botonCambio() {
  bool abajo = digitalRead(PIN_BOTON) == LOW; uint32_t t = millis();
  if (abajo && !botonAbajo) { botonBaja = t; botonAbajo = true; }
  else if (!abajo && botonAbajo) { botonSube = t; botonAbajo = false; botonSoltado = true; }
}
void botonIniciar() { attachInterrupt(digitalPinToInterrupt(PIN_BOTON), botonCambio, CHANGE); }
#define BOTON_MS_LARGO 1800
#define BOTON_MS_MUY_LARGO 4000
Boton leerBoton() {
  static bool largoDado = false, muyLargoDado = false; static uint32_t bajaVista = 0;
  // por si la interrupción no llegó (o en el PC), también se mira el pin
  bool ahora = digitalRead(PIN_BOTON) == LOW;
  noInterrupts();
  if (ahora && !botonAbajo) { botonAbajo = true; botonBaja = millis(); }
  if (!ahora && botonAbajo) { botonAbajo = false; botonSube = millis(); botonSoltado = true; }
  bool abajo = botonAbajo, soltado = botonSoltado; uint32_t tb = botonBaja, ts = botonSube; botonSoltado = false;
  interrupts();
  if (tb != bajaVista) { bajaVista = tb; largoDado = false; muyLargoDado = false; }   // un toque nuevo
  if (abajo && !muyLargoDado && millis() - tb >= BOTON_MS_MUY_LARGO) { largoDado = true; muyLargoDado = true; return BOTON_MUY_LARGO; }
  if (abajo && !largoDado && millis() - tb >= BOTON_MS_LARGO) { largoDado = true; return BOTON_LARGO; }
  if (soltado) {
    uint32_t d = ts - tb;
    if (!muyLargoDado && d >= BOTON_MS_MUY_LARGO) { largoDado = true; muyLargoDado = true; return BOTON_MUY_LARGO; }   // sostenido mientras la placa estaba ocupada
    if (!largoDado && d >= BOTON_MS_LARGO) { largoDado = true; return BOTON_LARGO; }   // se sostuvo mientras la placa estaba ocupada
    if (!largoDado && d > 40) return BOTON_CORTO;
  }
  return BOTON_NADA;
}
