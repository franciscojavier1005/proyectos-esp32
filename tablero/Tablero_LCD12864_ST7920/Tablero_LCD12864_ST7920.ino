// =====================================================================
//  Tablero informativo — ESP32-C3 SuperMini
//  Divisas (TRM oficial), cripto, oro, petróleo, café, cacao, acciones,
//  clima de Tumaco y otras ciudades, luna, marea, guía de campo
//  tradicional, sismos con alarma y noticias por tema.
//  1.3: íconos del tiempo, flechas de subida/bajada, dólar con gráfico del
//  día, economía (BanRep e inflación) y alertas que parpadean (tsunami,
//  puja muy alta, dólar, goles y Fórmula 1).
//  1.4: letra grande y en negrita, arranque inmediato con los datos guardados,
//  pantallas por categoría, divisas por región, índices, dólar de la semana,
//  alertas por noticias (última hora, energía, agua), varias redes Wi-Fi y
//  pantalla TFT 2,8" ILI9341.
//
//  1) Elija la pantalla y los pines en config.h
//  2) Primera carga por cable USB (ver GUIA.md). Luego, por Wi-Fi.
//  3) Ajustes sin reprogramar: http://tablero.local/  (o la IP en pantalla)
// =====================================================================
#include <WiFi.h>
#include <esp_wifi.h>   // 1.9.5: país del Wi-Fi (Colombia)
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <time.h>
#include "config.h"
#include "logica.h"
#include "pantalla.h"
#include "ajustes.h"
#include "datos.h"
#include "avisos.h"
#include "web.h"
#include "cache.h"
#include "diag.h"       // 2.0.19: diagnóstico de la memoria al arrancar
#include "villancicos.h"   // 1.5
#include "contenidos_familia.h"   // 1.9: versículo, dato curioso, frases, consejos de la casa (compartido con la matriz)

// Tipos de las pantallas. Van aquí arriba, antes de la primera función,
// porque el IDE de Arduino escribe los prototipos antes de esa función
// y dibujarPaso(const Paso&...) necesita conocer Paso.
enum Pag { P_DIVISAS, P_TUMACO, P_DETALLE, P_HORAS, P_DIAS, P_CIUDADES, P_CRIPTO, P_MATERIAS,
           P_ACCIONES, P_SISMOS, P_LUNA, P_GUIA, P_NOTICIA, P_DOLAR, P_ECONOMIA, P_ALERTA, P_ALERTA2, P_INFO, P_SEMANA, P_INDICES, P_LLUVIA, P_CACAO, P_BUSQ, P_FECHA, P_RELOJ, P_NOCHE,
           P_MAR, P_SALUDO, P_FAMILIA, P_RECORDAR, P_MUNDO, P_ONDA, P_DOLAREURO, P_OLAS, P_VIAS };   // 2.0.44: P_VIAS = novedades de las vías Pasto–Tumaco y Cali–Pasto   // 2.0.42: P_OLAS = la ola de ahora dibujada   // 2.0.35: el dólar TRM y el euro en cuadros   // 2.0: hora en el mundo y la onda de la marea   // 1.9: estado del mar, saludo, textos del día, recordatorio de la noche   // 1.6: P_RELOJ y P_NOCHE = modo noche   // 1.5: P_FECHA = hoy, con el día de la semana y el festivo   // 1.4 (20-dic): cacao aparte; P_BUSQ = Última hora, Colombia gana, Cedenar, Aguas
struct Paso { uint8_t pag; uint8_t arg; };
int lineasPag = 0, capacidadPag = 0;              // 2.0.35: cuánto texto tiene la pantalla de texto que se dibujó
// 1.9: categorías de los textos del día para la familia (P_FAMILIA, arg = categoría)
enum { FAM_VERSICULO, FAM_DATO, FAM_EFEMERIDE, FAM_FRASE, FAM_UNIVERSAL, FAM_TUMACO, FAM_PLANTA,
       FAM_SALUD, FAM_MATAS, FAM_MASCOTA, FAM_PENSAR, FAM_RETO, FAM_N };

// Va aquí arriba para que el IDE de Arduino la conozca antes de los prototipos que genera solo
struct FormaNoticia { const uint8_t* f; int alto, lineas, paginas; };
struct FormaAviso { const uint8_t* f3; int h3, l3, n2, paginas, y0; };

// ------------------------------ utilidades ---------------------------
char horaTxt[10] = "sin hora";   // 1.9.4: sin Internet no hay hora; se dice en vez de "--:--"
// Si los datos de una pantalla están viejos (todas las descargas fallaron),
// arriba a la derecha sale "*14:05" = hora del último dato bueno, en vez del reloj.
const char* horaCab = nullptr; char horaVieja[12];
long long ahoraLocal();
void horaDe(long long segLocal, char* out, size_t n);
long long marcaCuando = 0;
void marcarSiViejo(long long cuando, int maxMin) {
  if (!datoViejo(ahoraLocal(), cuando, maxMin)) return;
  if (horaCab && marcaCuando <= cuando) return;     // ya se marcó uno más viejo en esta pantalla
  marcaCuando = cuando;
  char h[10]; horaDe(cuando, h, sizeof(h));
  snprintf(horaVieja, sizeof(horaVieja), "*%s", h); horaCab = horaVieja;
}
void actualizarHora() {
  struct tm t; time_t ahora = time(nullptr);
  if (ahora < 1700000000) return;
  localtime_r(&ahora, &t);
#if RELOJ_12H
  int h = t.tm_hour % 12; if (!h) h = 12;
  snprintf(horaTxt, sizeof(horaTxt), "%d:%02d%c", h, t.tm_min, t.tm_hour < 12 ? 'a' : 'p');
#else
  snprintf(horaTxt, sizeof(horaTxt), "%02d:%02d", t.tm_hour, t.tm_min);
#endif
}
// ¿Estamos en horario de mercados? Fuera de él solo se muestra el clima.
bool horarioValores() {
  if (modoPrueba()) return true;                     // 1.4: modo prueba 24 h
  time_t ahora = time(nullptr);
  if (ahora < 1700000000) return true;               // sin hora todavía: mostrar todo
  struct tm t; localtime_r(&ahora, &t);
  return t.tm_hour >= AJ.horaApertura && t.tm_hour < AJ.horaCierre;
}
// Nombre corto para índices de Yahoo
const char* nombreAccion(const char* s) {
  if (!strcmp(s, "^IXIC")) return "Nasdaq";
  if (!strcmp(s, "^NDX"))  return "Nasdaq 100";
  if (!strcmp(s, "^GSPC")) return "S&P 500";
  if (!strcmp(s, "^DJI"))  return TAM == 0 ? "Dow" : "Dow Jones";
  if (!strcmp(s, "^SOX"))  return "Semicond.";        // índice de semiconductores de Filadelfia
  if (!strcmp(s, "^COLCAP")) {                         // 2.0.3: cierre mensual del BanRep, con su mes
    extern int colcapMes; static const char* MC[13] = {"", "ene", "feb", "mar", "abr", "may", "jun", "jul", "ago", "sep", "oct", "nov", "dic"};
    static char b[20]; if (colcapMes >= 1 && colcapMes <= 12) { snprintf(b, sizeof(b), "COLCAP %s", MC[colcapMes]); return b; }
    return "COLCAP"; }
  // 2.0.47: Espressif (los chips ESP32), en yuanes; si su dato no llega, Qualcomm (en dólares) en su lugar
  if (!strcmp(s, "688018.SS")) { extern bool espressifConQcom; return espressifConQcom ? "Qualcomm" : "Espressif US$"; }   // 2.0.48: en dólares, con la moneda (2.0.49: US$, como cripto)
  if (!strcmp(s, "QCOM"))  return "Qualcomm";
  if (!strcmp(s, "EC"))    return "Ecopetrol";
  if (!strcmp(s, "CIB"))   return "Bancolombia";
  if (!strcmp(s, "AVAL"))  return "Grupo Aval";
  if (!strcmp(s, "TGLS"))  return "Tecnoglass";
  if (!strcmp(s, "TSM"))   return "TSMC";
  if (!strcmp(s, "MCHP"))  return "Microchip";
  if (!strcmp(s, "MSFT"))  return "Microsoft";
  if (!strcmp(s, "NVDA"))  return "Nvidia";
  if (!strcmp(s, "AMD"))   return "AMD";
  if (!strcmp(s, "INTC"))  return "Intel";
  if (!strcmp(s, "GOOGL")) return "Google";
  if (!strcmp(s, "AAPL"))  return "Apple";
  if (!strcmp(s, "AMZN"))  return "Amazon";
  if (!strcmp(s, "META"))  return "Meta";
  if (!strcmp(s, "005930.KS")) return "Samsung KRW";
  if (!strcmp(s, "6724.T"))    return "Epson JPY";
  return s;
}
// hora local "HH:MM" de unos segundos "locales"
void horaDe(long long segLocal, char* out, size_t n) {
  long long s = ((segLocal % 86400) + 86400) % 86400;
  int h = (int)(s / 3600), m = (int)(s % 3600 / 60);
#if RELOJ_12H
  int h12 = h % 12; if (!h12) h12 = 12;
  snprintf(out, n, "%d:%02d%c", h12, m, h < 12 ? 'a' : 'p');
#else
  snprintf(out, n, "%02d:%02d", h, m);
#endif
}
// 1.9: mientras entra una pantalla de precios, los números suben hasta su valor (animFactor < 1)
float animFactor = 1.0f;
void num(float v, int dec, char* out, size_t n) { if (isnan(v)) snprintf(out, n, "--"); else fmtNum(v * animFactor, dec, out, n); }
void pct(float v, char* out, size_t n) { if (isnan(v)) out[0] = 0; else fmtPct(v, out, n); }
// Porcentaje sin signo: la flecha ya dice si sube o baja
void pctSin(float v, char* out, size_t n) { if (isnan(v)) out[0] = 0; else { fmtNum(fabs(v), 1, out, n); strlcat(out, "%", n); } }
uint16_t colorVar(float v) { return isnan(v) ? COL.tenue : (v >= 0 ? COL.verde : COL.rojo); }
const char* cieloCorto(int c) {
  static const char* const N[] = {"Despejado", "Parcial", "Nublado", "Niebla", "Llovizna", "Lluvia", "Tormenta", "--"};
  return c < 0 ? "--" : N[tipoCielo(c)];
}

// ------------------------------ filas --------------------------------
// Las pantallas de tabla llenan filas; si no caben, se reparten solas
// en varias "subpantallas" (así sirve igual en la OLED y en la de 2").
struct Fila { char et[28]; char val[28]; char ext[24]; char nota[16]; char nota2[10]; char nota3[6]; uint16_t cv, ce; int8_t tend; int16_t ico; bool dia; bool inv; bool alarma; bool resalta; };
#define MAX_FILAS 28   // 2.0.32: 24 ciudades
Fila filas[MAX_FILAS]; int nFilas = 0;
int filaOla = -1, estOla = 0;   // 2.0.37: fila que lleva la ola del estado del mar
void filasLimpiar() { nFilas = 0; filaOla = -1; }
void agregar(const char* et, const char* val, uint16_t cv = 0xFFFF, const char* ext = "", uint16_t ce = 0xFFFF) {
  if (nFilas >= MAX_FILAS) return;
  Fila& f = filas[nFilas++];
  snprintf(f.et, sizeof(f.et), "%s", et); snprintf(f.val, sizeof(f.val), "%s", val); snprintf(f.ext, sizeof(f.ext), "%s", ext);
  f.cv = cv == 0xFFFF ? COL.texto : cv; f.ce = ce == 0xFFFF ? COL.tenue : ce;
  f.tend = TEND_NADA; f.ico = -2; f.dia = true; f.inv = false; f.alarma = false; f.resalta = false; f.nota[0] = 0; f.nota2[0] = 0; f.nota3[0] = 0;
}
// 1.5: el cielo en palabras ("Parcial", "Lluvia"...) entre la etiqueta y los números.
// Solo se dibuja si cabe en el hueco: nunca quita ni achica nada de lo que ya estaba.
const char* cieloMini(int c) {                     // la forma corta, si la larga no cabe
  static const char* const N[] = {"Sol", "Parcial", "Nubes", "Niebla", "Llovizna", "Lluvia", "Tormenta", ""};
  return c < 0 ? "" : N[tipoCielo(c)];
}
// 2.0 (23-dic, pedido suyo): el cielo en palabras, más preciso según el código WMO, en tres largos:
// 0 = palabra, 1 = corta, 2 = sigla de 4 letras. «Sereno» es la llovizna leve; «Diluvio», lluvia fuerte.
const char* palabraCielo(int c, bool dia, int largo) {
  static const char* const P[][3] = {
    {"Soleado", "Sol", "Sol"}, {"Despejado", "Claro", "Clar"}, {"Parcial", "Parcial", "Parc"}, {"Nublado", "Nubes", "Nubl"},
    {"Neblina", "Niebla", "Nieb"}, {"Sereno", "Sereno", "Sere"}, {"Llovizna", "Lloviz.", "Llov"}, {"Lluvia", "Lluvia", "Lluv"},
    {"Chubasco", "Chubas.", "Lluv"}, {"Diluvio", "Diluvio", "Dilu"}, {"Tormenta", "Torm.", "Torm"}, {"Nieve", "Nieve", "Niev"}};
  int k;
  if (c < 0) return "";
  if (c == 0) k = dia ? 0 : 1;
  else if (c <= 2) k = 2;
  else if (c == 3) k = 3;
  else if (c == 45 || c == 48) k = 4;
  else if (c == 51 || c == 56) k = 5;
  else if (c >= 53 && c <= 57) k = 6;
  else if (c == 61 || c == 63 || c == 66 || c == 81) k = 7;
  else if (c == 80) k = 8;
  else if (c == 65 || c == 67 || c == 82) k = 9;
  else if (c >= 95) k = 10;
  else if ((c >= 71 && c <= 77) || c == 85 || c == 86) k = 11;
  else k = 3;
  return P[k][largo < 0 ? 0 : (largo > 2 ? 2 : largo)];
}
void conNota(int cod) {
  if (!nFilas || cod < 0) return;
  Fila& f = filas[nFilas - 1];
  snprintf(f.nota, sizeof(f.nota), "%s", palabraCielo(cod, f.dia, 0));
  snprintf(f.nota2, sizeof(f.nota2), "%s", palabraCielo(cod, f.dia, 1));
  snprintf(f.nota3, sizeof(f.nota3), "%s", palabraCielo(cod, f.dia, 2));
}
// Flecha de la última fila agregada. inv = subir es malo (inflación): ▲ rojo, ▼ verde.
void conTend(int t, bool inv = false) { if (nFilas) { filas[nFilas - 1].tend = t; filas[nFilas - 1].inv = inv; } }
// Ícono del tiempo de la última fila agregada
void conIcono(int cod, bool dia = true) { if (nFilas) { filas[nFilas - 1].ico = cod < 0 ? -1 : cod; filas[nFilas - 1].dia = dia; } }
// Color de la variación según la flecha
uint16_t colorTend(int t) { return t == 1 ? COL.verde : (t == -1 ? COL.rojo : COL.tenue); }
int yCuerpo(const char* titulo, uint16_t color) { return cabecera(titulo, color, horaCab ? horaCab : horaTxt) + altoLinea - 2; }
int filasPorPantalla() { return (H - 2 - (altoCab + 1)) / altoLinea; }
int subpantallasFilas() { int k = filasPorPantalla(); return nFilas == 0 ? 1 : (nFilas + k - 1) / k; }
// 1.4: las filas se reparten parejo entre las subpantallas (10 filas = 4+3+3, no 4+4+2)
// y, si sobran renglones, se separan más para llenar la pantalla.
void rangoSub(int sub, int& desde, int& hasta) {
  int n = subpantallasFilas(), base = nFilas / n, resto = nFilas % n;
  desde = sub * base + (sub < resto ? sub : resto);
  hasta = desde + base + (sub < resto ? 1 : 0);
}
void dibujarFilas(const char* titulo, uint16_t color, int sub) {
  int y = yCuerpo(titulo, color);
  int k = filasPorPantalla(), desde, hasta; rangoSub(sub, desde, hasta);
  bool hayExtra = false, hayTend = false, hayIco = false;
  for (int i = 0; i < nFilas; i++) {
    if (filas[i].ext[0]) hayExtra = true;
    if (filas[i].tend != TEND_NADA) hayTend = true;
    if (filas[i].ico != -2) hayIco = true;
  }
  int wExtra = 0;                                // ancho de la columna extra: el mayor de esta pantalla
  fuente(F_TXT);
  for (int i = desde; i < hasta; i++) { int w = ancho(filas[i].ext); if (w > wExtra) wExtra = w; }
  int nAqui = hasta - desde, alto = altoLinea;
  if (nAqui > 0 && nAqui < k) {                  // pocas filas: un poco más de aire y el bloque centrado
    int libre = H - 3 - (y - altoLinea + 2);      // desde el tope de la primera fila hasta abajo
    // 1.8: como mucho 3 px más entre filas (antes hasta el doble, y parecía un renglón vacío)
    alto = libre / nAqui; if (alto > altoLinea + 3) alto = altoLinea + 3;
    // 2.0.1 (pedido suyo): si la lista sigue en otra pantalla, empieza arriba, bajo el título
    if (nFilas <= k) y += (libre - nAqui * alto) / 2 + (alto - altoLinea) / 2;
  }
  // columna del cielo en palabras: justo después de la etiqueta más ancha de esta pantalla
  notaX = 0; fuente(F_TXT);
  for (int i = desde; i < hasta; i++) { char et[48]; snprintf(et, sizeof(et), "%s", filas[i].et); if (TAM == 0) mayusculas(et); int w = ancho(et); if (w > notaX) notaX = w; }
  notaX += (hayIco ? 2 + altoLinea - 1 + 3 : 2) + (TAM == 0 ? 2 : 8);   // 2.0: 2 px en 128x64 (cabe la sigla)
  // 1.9.9 (23-dic, pedido suyo): el cielo en palabras va en cada fila donde quepa (la larga, o la
  // corta si no); antes, si en una fila no cabía, se quitaba de todas y quedaba un espacio largo.
  bool notasCaben = true;
  fuente(F_TXT);
  for (int i = desde; i < hasta; i++) {
    const Fila& f = filas[i];
    notaTxt = notasCaben ? f.nota : nullptr; notaTxt2 = notasCaben ? f.nota2 : nullptr; notaTxt3 = notasCaben ? f.nota3 : nullptr;
    valorAlarma = f.alarma;                            // 1.9.9
    valorResalta = f.resalta;                          // 2.0.3: el dólar, siempre destacado
    olaEnFila = (i == filaOla) ? estOla : -1;          // 2.0.37
    fila(y, f.et, f.val, f.cv, hayExtra ? f.ext : nullptr, f.ce, wExtra, f.tend, hayTend,
         hayIco ? (f.ico == -2 ? -1 : f.ico) : -2, f.dia,
         f.inv ? COL.rojo : 0xFFFF, f.inv ? COL.verde : 0xFFFF);
    y += alto - altoLinea;
  }
  valorAlarma = false; valorResalta = false; olaEnFila = -1;
  notaTxt = notaTxt2 = notaTxt3 = nullptr;
  if (nFilas == 0) linea(y, "Cargando datos...", COL.tenue);
  int n = subpantallasFilas();
  if (n > 1) marcarPaginas(sub, n);
}

void coloresAlerta(uint16_t fondoNormal, uint16_t& fondo, uint16_t& tinta);   // prototipo (lo usa dibujarAlerta)
// ---------------------------- pantallas ------------------------------
Paso orden[96]; int nOrden = 0, posOrden = 0;   // 1.4 (20-dic): hasta 96 pantallas en la vuelta

// 1.4 (20-dic): temas de noticias que son deportes (van primero dentro de Noticias)
bool esDeporte(const char* nombre) {
  static const char* const D[] = {"América de Cali", "Bayern Múnich", "Selección Colombia", "Colombianos afuera", "Fútbol colombiano", "David Alonso",
                                  "Aprilia", "MotoGP", "Ferrari", "Fórmula 1", "Ciclismo", "Más deportes", "Pesas", "Voleibol"};   // 2.0.47
  for (const char* d : D) if (!strcmp(nombre, d)) return true;
  return false;
}
// 1.6: temas de noticias que también salen de noche (lo más relevante)
bool esRelevanteNoche(const char* nombre) {
  static const char* const R[] = {"Geopolítica", "Guerras", "Pandemias", "Medio ambiente", "Colombia"};
  for (const char* r : R) if (!strcmp(nombre, r)) return true;
  return false;
}
// 1.6: modo noche = en las horas de silencio (y no en modo prueba)
bool nocheSilencio();
bool modoNocturno() { return AJ.modoNoche && nocheSilencio(); }
// 2.0.32: ¿el minuto m (desde medianoche) cae en la siesta? (desde == hasta: sin siesta)
bool enSiesta(int m) { int d = AJ.siestaDesde, h = AJ.siestaHasta; if (d == h) return false; return d < h ? (m >= d && m < h) : (m >= d || m < h); }
// 1.7: los villancicos (villancicos.h, el mismo archivo de la matriz) suenan sin detener la
// pantalla: cada nota se pasa a Hz y se divide en sonido (90 %) y silencio (10 %), como en la matriz.
static Nota bufVillancico[2 * 100];
const char* tocarVillancicoSinPausa(int i) {
  if (N_VILLANCICOS == 0) return "";
  (void)tocarVillancico; (void)epocaVillancicos;   // las versiones de la matriz (con pausas) no se usan aquí
  const Villancico& v = VILLANCICOS[((i % N_VILLANCICOS) + N_VILLANCICOS) % N_VILLANCICOS];
  int k = 0;
  for (uint16_t j = 0; j < v.n && k + 1 < (int)(sizeof(bufVillancico) / sizeof(bufVillancico[0])); j++) {
    uint16_t d = v.notas[j].ms, f = hzMidi(v.notas[j].midi);
    bufVillancico[k++] = {f, (uint16_t)(d * 9 / 10)};
    bufVillancico[k++] = {0, (uint16_t)(d - d * 9 / 10)};
  }
  tocarMelodia(bufVillancico, k);
  return v.nombre;
}
// 2.0.21: cuánto dura (en segundos, redondeado hacia arriba) el villancico número i
uint32_t segVillancico(int i) {
  if (N_VILLANCICOS == 0) return 0;
  const Villancico& v = VILLANCICOS[((i % N_VILLANCICOS) + N_VILLANCICOS) % N_VILLANCICOS];
  uint32_t ms = 0; for (uint16_t j = 0; j < v.n && j < 100; j++) ms += v.notas[j].ms;
  return (ms + 999) / 1000;
}
// 2.0.21: «Son las 3:00 p. m.» (como se dice en Colombia)
void textoHoraEnPunto(int h24, char* b, size_t n) {
  int h = h24 % 12; if (h == 0) h = 12;
  snprintf(b, n, "Son las %d:00 %s", h, h24 < 12 ? "a. m." : "p. m.");
  if (h == 1) snprintf(b, n, "Es la 1:00 %s", h24 < 12 ? "a. m." : "p. m.");
}
void construirOrden() {
  nOrden = 0;
  auto p = [](uint8_t pg, uint8_t a = 0) { if (nOrden < 96) orden[nOrden++] = {pg, a}; };
  // 1.6 (21-dic): de noche, la hora fija (AJ.nocheMin minutos) y luego, una vez cada uno: el clima
  // de Tumaco (temperatura, cielo y humedad), la fase de la luna y los titulares más importantes
  // (Colombia gana, Última hora y los temas del mundo). Una pantalla sin datos no sale.
  bool tsu = alertaTsunamiActiva() && AJ.verSismos;   // 1.9: con alerta de tsunami, Sismos va primero
  if (modoNocturno()) {
    if (tsu) p(P_SISMOS);
    p(P_RELOJ); p(P_NOCHE);
    if (AJ.verCampo) p(P_LUNA, 1);
    p(P_BUSQ, 3); p(P_BUSQ, 0);
    for (int i = 0; AJ.verNoticias && i < AJ.nTemas; i++) if (esRelevanteNoche(AJ.temas[i].nombre)) p(P_NOTICIA, i);
    return;
  }
  // 1.4 (20-dic): por categorías, en este orden (pedido del dueño):
  // 1. El tiempo: Tumaco ahora, detalle, próximas horas, lluvia, próximos días, ciudades
  if (tsu) p(P_SISMOS);
  // 1.9: el recordatorio de la noche (solo la media hora antes del silencio) y el saludo
  p(P_RECORDAR); p(P_SALUDO);
  // 0. Hoy: la fecha con el día de la semana (y el festivo, si lo es) (1.5)
  p(P_FECHA);
  p(P_TUMACO); p(P_DETALLE); p(P_HORAS); p(P_LLUVIA); p(P_DIAS); p(P_CIUDADES);
  // 2. Luna y mareas (con el saber tradicional: sembrar, podar, cosechar, pescar)
  if (AJ.verCampo) { p(P_LUNA); p(P_ONDA); p(P_MAR); p(P_GUIA); }   // 2.0.45: «Olas ahora» sale siempre tras la marea (ver avanzar)   // 2.0.42: la ola de ahora, junto a la marea   // 1.9: el estado del mar junto a la marea; 2.0: la onda
  // 3. Sismos que pueden afectar a Tumaco (y su impacto)
  if (AJ.verSismos && !tsu) p(P_SISMOS);
  // 1.9 (22-dic): para la familia: versículo, dato curioso, efeméride, frases, historia de
  // Tumaco, planta medicinal, consejos de la casa, la mascota y el reto de matemáticas
  if (AJ.verFamilia) for (int k = 0; k < FAM_N; k++) p(P_FAMILIA, k);
  // 4. Mercados: divisas, dólar, índices, acciones, materias primas, cacao, cripto
  p(P_DOLAREURO);                                  // 2.0.35 (pedido suyo): el dólar TRM y el euro en cuadros, primero
  p(P_DIVISAS, 0); p(P_DIVISAS, 1); p(P_DIVISAS, 2); p(P_MUNDO); p(P_DOLAR); p(P_SEMANA);   // 2.0: la hora en el mundo
  p(P_INDICES); p(P_ACCIONES, 0); p(P_ACCIONES, 1);
  p(P_MATERIAS, 0); p(P_MATERIAS, 1); p(P_MATERIAS, 2); p(P_MATERIAS, 3); p(P_CACAO); p(P_CRIPTO);
  // 5. Economía de Colombia
  p(P_ECONOMIA);
  // 6. Noticias: deportes primero (Colombia gana y los temas de deporte), luego Última hora
  //    (con el título parpadeando), el resto de temas en su orden, y los servicios de Tumaco.
  //    Una pantalla sin noticias no sale.
  p(P_BUSQ, 3);
  for (int i = 0; AJ.verNoticias && i < AJ.nTemas; i++) if (esDeporte(AJ.temas[i].nombre)) p(P_NOTICIA, i);
  p(P_BUSQ, 0);
  for (int i = 0; AJ.verNoticias && i < AJ.nTemas; i++) if (!esDeporte(AJ.temas[i].nombre)) p(P_NOTICIA, i);
  p(P_VIAS);                                       // 2.0.44: las vías, solo si hay novedad
  p(P_BUSQ, 1); p(P_BUSQ, 2);
}

// 1.4: el clima se queda más tiempo (Ajustes: "segc", 15 s de fábrica)
extern int subActual;
uint32_t msPaso(const Paso& s) {
  if (s.pag == P_RELOJ) return (uint32_t)AJ.nocheMin * 60000UL;                 // 1.6: la hora, de noche
  if (s.pag == P_CACAO) {                          // 1.6: el kilo en Colombia se queda más que la bolsa de Nueva York
    if (subActual == 0) return (uint32_t)AJ.segCacao * 1000UL;
    uint32_t ny = (uint32_t)AJ.segCacao * 600UL, n = (uint32_t)AJ.segPantalla * 1000UL;
    return ny < n ? (ny < 3000 ? 3000 : ny) : n;
  }
  if (s.pag == P_NOCHE) return (uint32_t)AJ.segClima * 1000UL;
  bool clima = s.pag == P_TUMACO || s.pag == P_DETALLE || s.pag == P_HORAS || s.pag == P_DIAS || s.pag == P_LLUVIA || s.pag == P_CIUDADES;
  uint32_t ms = (uint32_t)(clima ? AJ.segClima : AJ.segPantalla) * 1000UL;
  // 2.0.35 (pedido suyo): en las pantallas de texto (versículo, frases, datos, efemérides, noticias,
  // titulares) el tiempo va con la cantidad de texto: la pantalla llena dura lo de siempre, una
  // con dos renglones dura menos. Nunca menos de 4 s.
  bool texto = s.pag == P_FAMILIA || s.pag == P_NOTICIA || s.pag == P_BUSQ || s.pag == P_RECORDAR;
  if (texto && lineasPag > 0 && capacidadPag > 0 && lineasPag < capacidadPag) {
    uint32_t p = ms * (uint32_t)lineasPag / (uint32_t)capacidadPag; ms = p < 4000 ? (ms < 4000 ? ms : 4000) : p;
  }
  return ms;
}
// Cuántas subpantallas tiene cada página (y si hay algo que mostrar)
int subpantallas(const Paso& s);

// ---------- Divisas ----------
// 1.4: tres páginas por región: 0 = dólar, euro, libra y otras; 1 = Asia; 2 = Latinoamérica
int regionMoneda(const char* c) {
  static const char* const ASIA[] = {"CNY","KRW","JPY","INR","SGD","HKD","TWD","THB","IDR","MYR","PHP","VND"};
  static const char* const LATAM[] = {"MXN","BRL","CLP","PEN","ARS","UYU","PYG","BOB","VES","CRC","GTQ","DOP","PAB"};
  for (const char* a : ASIA) if (!strcmp(c, a)) return 1;
  for (const char* l : LATAM) if (!strcmp(c, l)) return 2;
  return 0;
}
const char* nombreMoneda(const char* c) {
  if (TAM == 0) return c;                       // en la OLED, el código (más grande y legible)
  static const char* const T[][2] = {{"EUR","Euro"},{"GBP","Libra"},{"CNY","Yuan"},{"KRW","Won"},{"JPY","Yen"},{"INR","Rupia"},
    {"SGD","Dólar Singapur"},{"MXN","Peso mexicano"},{"BRL","Real"},{"CLP","Peso chileno"},{"PEN","Sol peruano"},{"ARS","Peso argentino"}};
  for (auto& t : T) if (!strcmp(c, t[0])) return t[1];
  return c;
}
const char* const TIT_DIVISAS[3] = {"Divisas en pesos", "Asia en pesos", "Latinoamérica"};
// 2.0 (23-dic, pedido suyo): la hora local del país de cada moneda y una pantalla con la hora
// en el mundo. Las zonas van en formato POSIX, con su horario de verano donde lo hay.
const char* zonaDeMoneda(const char* m) {
  static const char* const Z[][2] = {
    {"EUR", "CET-1CEST,M3.5.0,M10.5.0/3"}, {"GBP", "GMT0BST,M3.5.0/1,M10.5.0"}, {"CHF", "CET-1CEST,M3.5.0,M10.5.0/3"},
    {"USD", "EST5EDT,M3.2.0,M11.1.0"}, {"CAD", "EST5EDT,M3.2.0,M11.1.0"}, {"CNY", "CST-8"}, {"KRW", "KST-9"}, {"JPY", "JST-9"},
    {"INR", "IST-5:30"}, {"AUD", "AEST-10AEDT,M10.1.0,M4.1.0/3"}, {"MXN", "CST6"}, {"BRL", "<-03>3"}, {"ARS", "<-03>3"},
    {"CLP", "<-04>4<-03>,M9.1.6/24,M4.1.6/24"}, {"PEN", "<-05>5"}, {"UYU", "<-03>3"}, {"VES", "<-04>4"}, {"PAB", "EST5"}};
  for (auto& z : Z) if (!strcmp(m, z[0])) return z[1];
  return nullptr;
}
// 2.0.1 (pedido suyo): la hora de cada moneda es la de la ciudad más importante de su huso
// horario (la plaza financiera); en las pantallas grandes se escribe su nombre al lado.
const char* ciudadDeMoneda(const char* m) {
  static const char* const C[][2] = {
    {"EUR", "Fráncfort"}, {"GBP", "Londres"}, {"CHF", "Zúrich"}, {"USD", "Nueva York"}, {"CAD", "Toronto"},
    {"CNY", "Shanghái"}, {"KRW", "Seúl"}, {"JPY", "Tokio"}, {"INR", "Bombay"}, {"AUD", "Sídney"},
    {"MXN", "C. México"}, {"BRL", "São Paulo"}, {"ARS", "B. Aires"}, {"CLP", "Santiago"}, {"PEN", "Lima"},
    {"UYU", "Montevideo"}, {"VES", "Caracas"}, {"PAB", "Panamá"}};
  for (auto& c : C) if (!strcmp(m, c[0])) return c[1];
  return nullptr;
}
// Hora (HH:MM) en una zona; vacía si aún no hay hora de Internet
void horaEnZona(const char* tz, char* out, size_t n, int* diaDif = nullptr) {
  out[0] = 0; if (diaDif) *diaDif = 0;
  time_t a = time(nullptr); if (!tz || a < 1700000000) return;
  struct tm aqui, alla; localtime_r(&a, &aqui);
  const char* viejo = getenv("TZ"); char guardado[64]; snprintf(guardado, sizeof(guardado), "%s", viejo ? viejo : "<-05>5");
  setenv("TZ", tz, 1); tzset(); localtime_r(&a, &alla);
  setenv("TZ", guardado, 1); tzset();
  snprintf(out, n, "%02d:%02d", alla.tm_hour, alla.tm_min);
  if (diaDif) { int d = alla.tm_yday - aqui.tm_yday; if (d > 1) d = -1; if (d < -1) d = 1; *diaDif = d; }
}
struct CiudadHora { const char* nombre; const char* corto; const char* tz; };
static const CiudadHora MUNDO[] = {
  {"Tumaco", "Tumaco", "<-05>5"}, {"Nueva York", "N. York", "EST5EDT,M3.2.0,M11.1.0"}, {"São Paulo", "S. Paulo", "<-03>3"},
  {"Madrid", "Madrid", "CET-1CEST,M3.5.0,M10.5.0/3"}, {"Londres", "Londres", "GMT0BST,M3.5.0/1,M10.5.0"},
  {"Pekín", "Pekín", "CST-8"}, {"Tokio", "Tokio", "JST-9"}, {"Sídney", "Sídney", "AEST-10AEDT,M10.1.0,M4.1.0/3"}};
#define N_MUNDO (int)(sizeof(MUNDO) / sizeof(MUNDO[0]))
// 2.0.32 (27-dic, pedido suyo): en 128x64, la hora en el mundo en una sola pantalla, como tabla:
// fila 1 las siglas de 4 ciudades (sin fondo distinto), fila 2 la hora debajo de cada una; filas
// 3 y 4 igual con las otras 4.
static const char* const SIGLA_MUNDO[] = {"TUM", "NY", "SAO", "MAD", "LON", "PEK", "TOK", "SYD"};
void dibujarMundoTabla() {
  int top = cabecera("Hora en el mundo", COL.verde, horaCab ? horaCab : horaTxt);
  int libre = H - 1 - top, paso = libre / 4, colW = W / 4;
  char h[8]; int dd;
  for (int i = 0; i < N_MUNDO && i < 8; i++) {
    int fila = i / 4, col = i % 4, xc = col * colW + colW / 2;
    int ySig = top + fila * 2 * paso + paso - 2, yHora = ySig + paso;
    fuente(F_TXT); textoCentroEn(xc, ySig, SIGLA_MUNDO[i], i == 0 ? COL.ambar : COL.tenue);
    horaEnZona(MUNDO[i].tz, h, sizeof(h), &dd);
    fuente(F_TXT); textoCentroEn(xc, yHora, h[0] ? h : "--", i == 0 ? COL.ambar : COL.texto);
  }
  dsp.drawFastHLine(2, top + 2 * paso - 1, W - 4, COL.tenue);   // separa los dos grupos
}
void llenarMundo() {
  filasLimpiar(); char h[8]; int dd;
  for (int i = 0; i < N_MUNDO; i++) {
    horaEnZona(MUNDO[i].tz, h, sizeof(h), &dd);
    if (!h[0]) continue;
    agregar(TAM == 0 ? MUNDO[i].corto : MUNDO[i].nombre, h, i == 0 ? COL.ambar : COL.texto, dd > 0 ? "mañana" : (dd < 0 ? "ayer" : ""), COL.tenue);
  }
}
// 2.0.27 (pedido suyo, 26-dic): en pantalla los pesos llevan $ y los dólares US$ (antes COP y USD)
void conPesos(char* v, size_t n) { if (!v[0] || v[0] == '-') return; char t[24]; snprintf(t, sizeof(t), "$%s", v); snprintf(v, n, "%s", t); }
void llenarDivisas(int grupo = 0) {
  filasLimpiar(); char v[24], e[16];
  if (grupo == 0) {
    num(trm, 2, v, sizeof(v)); conPesos(v, sizeof(v)); agregar(TAM == 0 ? "TRM" : "Dólar TRM", v, COL.verde, trmFecha); conTend(tendencia(trm, trmAnterior));
    // 2.0.41 (pedido suyo: «si ya me lo muestran en un pantallazo, solamente deben titilar cuando haya
    // cambios importantes»): en la lista, el dólar y la TRM quedan quietos y titilan solo si cambian en
    // el día más del umbral de Ajustes (1 % de fábrica). Los cuadros de «Dólar y euro» siguen igual.
    if (!isnan(trm) && !isnan(trmAnterior) && trmAnterior > 0 && fabsf((trm / trmAnterior - 1.0f) * 100.0f) > AJ.parpUmbral) filas[nFilas - 1].resalta = true;
    if (!isnan(dolar.precio) && !datoViejo(ahoraLocal(), fDolar.cuando, 60)) {      // mercado en vivo (Yahoo)
      int t = tendenciaVar(dolar.var);
      num(dolar.precio, 2, v, sizeof(v)); conPesos(v, sizeof(v)); pctSin(dolar.var, e, sizeof(e)); agregar(TAM == 0 ? "Mercado" : "Dólar merc.", v, COL.texto, e, colorTend(t)); conTend(t); if (!isnan(dolar.var) && fabsf(dolar.var) > AJ.parpUmbral) filas[nFilas - 1].resalta = true;   // 2.0.41
    } else if (!isnan(usdMercado)) {
      num(usdMercado, 2, v, sizeof(v)); conPesos(v, sizeof(v)); agregar(TAM == 0 ? "Mercado" : "Dólar merc.", v); conTend(ref.tend(REF_USD, usdMercado));   // 2.0.41: sin el cambio del día no titila
    }
  }
  for (int i = 0; i < AJ.nMonedas; i++) {
    if (regionMoneda(AJ.monedas[i]) != grupo) continue;
    num(monedaCop[i], 2, v, sizeof(v)); conPesos(v, sizeof(v));
    char hz[24]; horaEnZona(zonaDeMoneda(AJ.monedas[i]), hz, sizeof(hz));   // 2.0: la hora del país de la moneda
    const char* cm = ciudadDeMoneda(AJ.monedas[i]);
    if (TAM == 2 && cm && hz[0]) { char t2[24]; snprintf(t2, sizeof(t2), "%s %s", cm, hz); snprintf(hz, sizeof(hz), "%s", t2); }   // 2.0.1
    agregar(nombreMoneda(AJ.monedas[i]), v, COL.texto, hz, COL.tenue); conTend(ref.tend(REF_MONEDA0 + i, monedaCop[i]));
  }
}
// ---------- Cripto ----------
void llenarCripto() {
  // 1.4 (20-dic): 8 filas = dos pantallas llenas: Bitcoin y Ethereum en dólares y en pesos,
  // y Solana, XRP, BNB y Cardano en dólares
  filasLimpiar(); char v[24], e[16]; int t;
  t = tendenciaVar(btc.var);
  num(btc.usd, 2, v, sizeof(v)); pctSin(btc.var, e, sizeof(e)); agregar("BTC US$", v, COL.texto, e, colorTend(t)); conTend(t);
  num(btc.cop / 1e6, 2, v, sizeof(v)); strlcat(v, " M", sizeof(v)); agregar("BTC $", isnan(btc.cop) ? "--" : v); conTend(t);
  t = tendenciaVar(eth.var);
  num(eth.usd, 2, v, sizeof(v)); pctSin(eth.var, e, sizeof(e)); agregar("ETH US$", v, COL.texto, e, colorTend(t)); conTend(t);
  num(eth.cop / 1e6, 2, v, sizeof(v)); strlcat(v, " M", sizeof(v)); agregar("ETH $", isnan(eth.cop) ? "--" : v); conTend(t);
  for (int i = 0; i < N_ALT; i++) {
    char et[12]; snprintf(et, sizeof(et), "%s US$", CRIPTO_COD[i]);
    t = tendenciaVar(alt[i].var);
    num(alt[i].usd, 2, v, sizeof(v)); pctSin(alt[i].var, e, sizeof(e)); agregar(et, v, COL.texto, e, colorTend(t)); conTend(t);
  }
}
// ---------- Materias primas (+ conversión a pesos con la TRM) ----------
// 1.4 (20-dic): cuatro pantallas de 4 filas, cada una con su título: metales, energía, agro y
// granos. El cacao tiene su propia pantalla. Los precios en "kg" son pesos por kilo.
const char* const TIT_MATERIAS[4] = {"Metales US$", "Energía", "Agro", "Granos y gas"};
void filaMateria(const char* et, int i, float precio) {      // una fila con su variación del día
  char v[24], e[16]; int t = tendenciaVar(materia[i].var);
  num(precio, 2, v, sizeof(v)); pctSin(materia[i].var, e, sizeof(e));
  agregar(et, v, COL.texto, e, colorTend(t)); conTend(t);
}
void llenarMaterias(int grupo = 0) {
  filasLimpiar(); char v[24];
  float tasa = !isnan(trm) ? trm : usdMercado;
  if (grupo == 0) {                                            // metales, USD (onza troy y libra)
    const char* nomMetal[3] = {TAM == 0 ? "Oro oz" : "Oro US$/oz", TAM == 0 ? "Plata oz" : "Plata US$/oz", TAM == 0 ? "Platino oz" : "Platino US$/oz"};
    for (int i = 0; i < 3; i++) {
      int t = ref.tend(REF_METAL0 + i, metalUsd[i]);
      num(metalUsd[i], 2, v, sizeof(v)); agregar(nomMetal[i], v, i == 0 ? COL.ambar : COL.texto); conTend(t);
    }
    filaMateria(TAM == 0 ? "Cobre lb" : "Cobre US$/lb", 5, materia[5].precio);
  } else if (grupo == 1) {                                     // energía (Colombia vende su crudo con referencia al Brent)
    filaMateria(TAM == 0 ? "Brent" : "Brent US$", 1, materia[1].precio);
    filaMateria(TAM == 0 ? "WTI" : "WTI US$", 0, materia[0].precio);
    filaMateria(TAM == 0 ? "Carbón t" : CARBON_NOMBRE, 4, materia[4].precio);
    filaMateria(TAM == 0 ? "Gas nat." : "Gas natural US$/MMBtu", 10, materia[10].precio);
  } else if (grupo == 2) {                                     // agro
    float cafe = materia[2].precio / 100.0f;                   // Yahoo da el café en centavos de dólar por libra
    filaMateria(TAM == 0 ? "Café lb" : "Café US$/lb", 2, cafe);
    filaMateria(TAM == 0 ? "Café kg" : "Café $/kg", 2, cafe * 2.20462f * tasa);
    filaMateria(TAM == 0 ? "Azúcar kg" : "Azúcar $/kg", 6, materia[6].precio / 100.0f * 2.20462f * tasa);
    float arroz = materia[7].precio > 100 ? materia[7].precio / 100.0f : materia[7].precio;   // por si llega en centavos
    filaMateria(TAM == 0 ? "Arroz kg" : "Arroz $/kg", 7, arroz * tasa / 45.3592f);          // quintal = 45,36 kg
  } else {                                                     // granos (bushel) y gas de cilindro
    filaMateria(TAM == 0 ? "Maíz kg" : "Maíz $/kg", 8, materia[8].precio / 100.0f * tasa / 25.4012f);   // bushel de maíz = 25,4 kg
    filaMateria(TAM == 0 ? "Trigo kg" : "Trigo $/kg", 11, materia[11].precio / 100.0f * tasa / 27.2155f); // bushel de trigo = 27,2 kg
    filaMateria(TAM == 0 ? "Soya kg" : "Soya $/kg", 12, materia[12].precio / 100.0f * tasa / 27.2155f);
    filaMateria(TAM == 0 ? "GLP kg" : "Propano (GLP) $/kg", 9, materia[9].precio * tasa / 1.923f);       // galón = 1,92 kg
  }
}
// 2.0.35 (27-dic, pedido suyo): el dólar (la TRM) y el euro en cuadros destacados, como el kilo
// de cacao. Lo que parpadea es el número (aparece y desaparece), no el fondo.
int idxEuro() { for (int i = 0; i < AJ.nMonedas; i++) if (!strcmp(AJ.monedas[i], "EUR")) return i; return -1; }
extern bool faseAlarma, pantallaAnimada;
// 2.0.41 (pedido suyo): en los cuadros, una flechita de sube o baja junto al valor (sin porcentaje), el
// valor con sus dos decimales si caben, y el número titila solo si cambió en el día más del umbral de
// Ajustes (1 % de fábrica); si no, queda quieto.
static void cuadroValor(int y0, int h, const char* et, float v, int tend, float pct) {
  uint16_t cMarco = ES_COLOR ? COL.verde : 1;
  dsp.drawRect(1, y0, W - 2, h, cMarco); if (TAM > 0) dsp.drawRect(2, y0 + 1, W - 4, h - 2, cMarco);
  fuente(F_TXT); int aE = u8f.getFontAscent(), xE = TAM == 0 ? 5 : 10;
  texto(xE, y0 + (h + aE) / 2, et, COL.texto);
  int aw = (tend == TEND_NADA) ? 0 : anchoFlecha() + 2;
  int libre = W - 2 * xE - ancho(et) - 6 - aw;
  char t[24]; const uint8_t* fv = F_TXT;
  const uint8_t* cand[] = {F_ENORME, F_GRANDE, u8g2_font_helvB12_tf, u8g2_font_helvB10_tf, F_TXT};
  bool listo = false;
  // 2.0.44 (pedido suyo, 28-dic): en los cuadros, el valor con sus dos decimales (en la 2.0.42 iba redondo)
  for (auto f : cand) { if (isnan(v)) snprintf(t, sizeof(t), "--"); else { num(v, 2, t, sizeof(t)); conPesos(t, sizeof(t)); }
    fuente(f); if (ancho(t) <= libre && u8f.getFontAscent() <= h - 4) { fv = f; listo = true; break; } }
  (void)listo;
  fuente(fv); int aV = u8f.getFontAscent();
  int xV = W - xE - ancho(t), yV = y0 + (h + aV) / 2;
  bool titila = !isnan(pct) && fabsf(pct) > AJ.parpUmbral;
  if (titila) pantallaAnimada = true;
  if (!(titila && parpadeoPermitido() && faseAlarma)) texto(xV, yV, t, ES_COLOR ? COL.verde : 1);
  if (aw) { fuente(F_TXT); flecha(xV - aw, y0 + (h + aE) / 2, tend); }
}
void dibujarDolarEuro() {
  int top = cabecera(TAM == 0 ? "Dólar y euro" : "Dólar TRM y euro", COL.verde, horaCab ? horaCab : horaTxt);
  int e = idxEuro(); bool hayE = e >= 0 && !isnan(monedaCop[e]);
  int alto = H - 2 - top, sep = TAM == 0 ? 2 : 6;
  int tT = tendencia(trm, trmAnterior);
  float pT = (!isnan(trm) && !isnan(trmAnterior) && trmAnterior > 0) ? (trm / trmAnterior - 1.0f) * 100.0f : NAN;
  if (hayE) { int h = (alto - sep) / 2;
    float ant = ref.ayer[REF_MONEDA0 + e];
    float pE = (!isnan(ant) && ant > 0) ? (monedaCop[e] / ant - 1.0f) * 100.0f : NAN;
    cuadroValor(top, h, TAM == 0 ? "TRM" : "Dólar TRM", trm, tT, pT);
    cuadroValor(top + h + sep, h, "Euro", monedaCop[e], ref.tend(REF_MONEDA0 + e, monedaCop[e]), pE); }
  else cuadroValor(top, alto, TAM == 0 ? "TRM" : "Dólar TRM", trm, tT, pT);
}
// ---------- Cacao (1.4, 20-dic: pantalla propia) ----------
// Bolsa de Nueva York (USD por tonelada y en pesos por kilo) y la referencia nacional del
// cacao seco (Agronet, a mano en Ajustes: no hay servicio que la placa pueda leer).
void llenarCacao() {
  filasLimpiar(); char v[24];
  float tasa = !isnan(trm) ? trm : usdMercado;
  filaMateria(TAM == 0 ? "Bolsa t" : "Bolsa NY US$/t", 3, materia[3].precio);
  filaMateria(TAM == 0 ? "Bolsa kg" : "Bolsa NY $/kg", 3, materia[3].precio * tasa / 1000.0f);
  // 1.6: el kilo en Colombia tiene su propia pantalla (la primera, quieta y parpadeando)
  float dif = AJ.cacaoRef - materia[3].precio * tasa / 1000.0f;   // lo que paga el mercado nacional frente a la bolsa
  if (isnan(dif)) agregar(TAM == 0 ? "Col. - bolsa" : "Colombia - bolsa $/kg", "--");
  else { num(dif, 0, v, sizeof(v)); agregar(TAM == 0 ? "Col. - bolsa" : "Colombia - bolsa $/kg", v, dif >= 0 ? COL.verde : COL.rojo); }
}
float redondeo500(float x) { return floorf(x / 500.0f + 0.5f) * 500.0f; }   // 2.0.37: cacao en grande
// 1.6 (21-dic): el kilo de cacao en Colombia (referencia nacional, Agronet) en número grande,
// quieto y parpadeando AJ.segCacao segundos (10 de fábrica), antes de la tabla de la bolsa.
extern bool faseParpadeo; bool parpadeoPermitido();
void dibujarCacaoColombia() {
  int top = cabecera("Cacao", COL.ambar, horaCab ? horaCab : horaTxt);
  char v[24], l[48];
  int hG0 = TAM == 0 ? 14 : (TAM == 1 ? 18 : 24);
  int yE = top + (TAM == 0 ? 10 : altoLinea + 2 + (H - top - (altoLinea * 2 + hG0 + 20)) / 2 - altoLinea);
  // 2.0.1 (pedido suyo): el número grande es el kilo en Tumaco = último precio semanal de
  // Agronet (leído por la placa) + lo que se suma en Ajustes (500 de fábrica).
  bool suma = AJ.cacaoSuma > 0;
  fuente(F_TXT); textoCentro(yE, suma ? (TAM == 0 ? "Kilo en Tumaco" : "Kilo de cacao seco en Tumaco")
                                      : (TAM == 0 ? "Kilo en Colombia" : "Kilo de cacao seco en Colombia"), COL.texto);
  // 2.0.1 (pedido suyo): redondeado hacia arriba al siguiente múltiplo de 500 (16.428 → 16.500)
  // 2.0.35 (pedido suyo): el precio de Agronet sin sumar nada, redondeado a la centena más cercana
  // (16.304 -> 16.300; 16.980 -> 17.000); debajo, en letra pequeña, el valor real de Agronet
  // 2.0.37 (pedido suyo, como pagan los compradores): al múltiplo de 500 más cercano; desde 250 sube
  // (16.304 -> 16.500; 16.240 -> 16.000; 16.980 -> 17.000)
  float kgGrande = suma ? kiloCacaoTumaco(AJ.cacaoRef, AJ.cacaoSuma) : (AJ.cacaoRef > 0 ? redondeo500(AJ.cacaoRef) : AJ.cacaoRef);
  num(kgGrande, 0, v, sizeof(v)); snprintf(l, sizeof(l), "$%s", v);
  fuente(F_GRANDE);
  int hG = TAM == 0 ? 14 : (TAM == 1 ? 18 : 24);
  int yN = yE + hG + (TAM == 0 ? 5 : 10);
  bool inv = parpadeoPermitido() && faseParpadeo;
  int w = ancho(l);
  if (inv) {                                        // parpadeo: el número en negativo
#if ES_COLOR
    dsp.fillRect((W - w) / 2 - 4, yN - hG - 2, w + 8, hG + 6, COL.ambar); textoCentro(yN, l, COL.fondo);
#else
    dsp.fillRect((W - w) / 2 - 3, yN - hG - 1, w + 6, hG + 4, 1); textoCentro(yN, l, 0);
#endif
  } else textoCentro(yN, l, COL.ambar);
  fuente(TAM == 0 ? F_CHICA : F_TXT);
  // debajo, de dónde sale: «Agronet dic 15.928 +500»; si la placa no logró leer Agronet en su
  // última vuelta, lo dice: «Agronet dic (guardado)», para que se sepa que es el último leído.
  char sm[12]; num(AJ.cacaoSuma, 0, sm, sizeof(sm)); num(AJ.cacaoRef, 0, v, sizeof(v));
  if (!cacaoAgronetLeido) snprintf(l, sizeof(l), TAM == 0 ? "Guardado %s: $%s" : "Agronet %s: $%s (guardado, sin leer hoy)", AJ.cacaoRefFecha.c_str(), v);
  else if (suma) snprintf(l, sizeof(l), TAM == 0 ? "Agronet %s %s +%s" : "Agronet %s: $%s + %s en Tumaco", AJ.cacaoRefFecha.c_str(), v, sm);
  else snprintf(l, sizeof(l), TAM == 0 ? "Agronet %s: $%s" : "Agronet %s, valor real: $%s", AJ.cacaoRefFecha.c_str(), v);   // 2.0.35: el valor real
  fuente(TAM == 0 ? F_CHICA : F_TXT); if (ancho(l) > W - 2) { fuente(TAM == 0 ? F_DELGADA : F_CHICA); }
  if (ancho(l) > W - 2) snprintf(l, sizeof(l), "Agronet: $%s", v);   // 2.0.35: nunca cortado
  textoCentro(yN + (TAM == 0 ? 12 : altoLinea + 6), l, COL.tenue);
}
// 1.4: todos los indicadores con dos decimales (divisas, cripto, materias, acciones, índices)
// ---------- Acciones e índices ----------
// 1.4: los símbolos que empiezan con ^ (índices) van en su propia pantalla
bool esIndice(const char* s) { return s[0] == '^'; }
// 1.4 (20-dic): acciones colombianas (Ecopetrol, Bancolombia, Grupo Aval, Tecnoglass) aparte
bool esColombiana(const char* s) { return !strcmp(s, "EC") || !strcmp(s, "CIB") || !strcmp(s, "AVAL") || !strcmp(s, "TGLS") || strstr(s, ".CL") != nullptr; }
// 2.0.47 (pedido suyo): Espressif ocupa el espacio que dejó el COLCAP en la pantalla de índices
bool vaEnIndices(const char* s) { return esIndice(s) || !strcmp(s, "688018.SS"); }
int tipoAccion(const char* s) { return vaEnIndices(s) ? 2 : (esColombiana(s) ? 1 : 0); }   // 0 tecnológicas, 1 colombianas, 2 índices
void llenarAcciones(int tipo = 0) {
  filasLimpiar(); char v[24], e[16];
  for (int i = 0; i < AJ.nAcciones; i++) {
    if (tipoAccion(AJ.acciones[i]) != tipo) continue;
    int t = tendenciaVar(accion[i].var);
    num(accion[i].precio, 2, v, sizeof(v)); pctSin(accion[i].var, e, sizeof(e));
    agregar(nombreAccion(AJ.acciones[i]), v, COL.texto, e, colorTend(t)); conTend(t);
  }
}
// ---------- Clima: detalle, horas, días, ciudades ----------
void llenarDetalle() {
  // 1.4: la lluvia de ahora pasó a la pantalla principal; aquí nada repetido
  filasLimpiar(); char v[28];
  if (!fClima.ok && isnan(clima.temp)) return;
  num(clima.viento, 0, v, sizeof(v)); snprintf(v + strlen(v), sizeof(v) - strlen(v), " km/h %s", isnan(clima.vientoDir) ? "" : puntoCardinal(clima.vientoDir));
  agregar("Viento", v);
  // 1.9 (22-dic): la humedad pasó a la pantalla principal y la presión vino aquí (nada repetido)
  num(clima.presion, TAM == 0 ? 0 : 1, v, sizeof(v)); strlcat(v, " hPa", sizeof(v)); agregar("Presión", v);
  num(clima.uv, 1, v, sizeof(v));
  agregar(TAM == 0 ? "UV" : "Índice UV", v, clima.uv >= 8 ? COL.rojo : (clima.uv >= 6 ? COL.ambar : COL.verde), isnan(clima.uv) ? "" : nivelUV(clima.uv));
  snprintf(v, sizeof(v), "%s / %s", clima.salida, clima.puesta); agregar("Sol", v, COL.ambar);
  // 1.4 (20-dic): la pleamar ya no va aquí (dejaba una quinta fila sola en otra pantalla);
  // las mareas están completas en "Marea", junto a la luna.
}
// 1.9 (22-dic): estado del mar en siete puntos de la costa: primero el estado general (el peor
// del día), luego cada punto con su oleaje de ahora y el periodo del mar de fondo.
void llenarMar() {
  filasLimpiar(); if (!fMar.ok && isnan(mar[0].ola) && isnan(mar[1].ola)) return;
  char v[24], e[16]; float fp; int n = nivelMarHoy(&fp);
  uint16_t cn = n >= 2 ? COL.rojo : (n == 1 ? COL.ambar : COL.verde);
  if (!isnan(fp)) { fmtNum(fp, 1, e, sizeof(e)); strlcat(e, " m", sizeof(e)); } else e[0] = 0;
  { char est[32]; snprintf(est, sizeof(est), "%s", TAM == 0 ? (n >= 2 ? "Mar de leva" : (n == 1 ? "Movido" : "Calma")) : textoNivelMar(n));
    if (n >= 2 && AJ.alPuja) mayusculas(est);                    // 2.0: la alarma en MAYÚSCULAS
    agregar(TAM == 0 ? "Hoy" : "Estado hoy", est, cn, TAM == 0 ? "" : e);
    // 2.0.37 (pedido suyo): en el hueco de esta fila, una ola que se mueve con la forma del mar según
    // la fuente: calma casi plana, picado con rizos cortos, oleaje con crestas, leva con crestas grandes
    int kM = puntoMarRep(); const PuntoMar& pm = mar[kM < 0 ? 0 : kM];   // 2.0.42: la ola más alta de la costa ahora
    int eo = estadoMarOnda(pm.ola, nivelMar(pm.ola, pm.fondo, pm.periodo));
    if (n >= 2) eo = 3; else if (n == 1 && eo < 1) eo = 2;
    if (eo < 0) eo = n >= 2 ? 3 : (n == 1 ? 2 : 0);
    filaOla = nFilas - 1; estOla = eo; }
  if (n >= 2 && AJ.alPuja) filas[nFilas - 1].alarma = true;      // 1.9.9: mar de leva: parpadea y suena
  for (int i = 0; i < N_PUNTOS_MAR; i++) {
    num(mar[i].ola, 1, v, sizeof(v)); if (!isnan(mar[i].ola)) strlcat(v, " m", sizeof(v));
    // 2.0.45 (pedido suyo: «no sé qué significa la S»): era el período de la ola en segundos. En 128x64
    // ya no va aquí (lo dice «Olas ahora»: «cada 7 s»); en las grandes, con su palabra: «cada 7 s»
    if (isnan(mar[i].periodo) || TAM == 0) e[0] = 0; else snprintf(e, sizeof(e), "cada %.0f s", mar[i].periodo);
    int k = nivelMar(mar[i].ola, mar[i].fondo, mar[i].periodo);
    agregar(TAM == 0 ? mar[i].corto : mar[i].nombre, v, k >= 2 ? COL.rojo : (k == 1 ? COL.ambar : COL.texto), e);
  }
}
// Título de la pantalla de detalle con la fuente del clima en letra chica
void tituloDetalle(char* t, size_t n) {
  const char* f = clima.fuente[0] ? clima.fuente : "Open-Meteo";
  snprintf(t, n, "%s %s", TAM == 0 ? "Detalle" : "Detalle de", f);
}
void llenarHoras() {
  filasLimpiar(); char et[28], v[24], e[16], h[10];
  for (int i = 1; i < clima.nHoras; i += 2) {                 // cada 2 horas, próximas 12
    horaDe(clima.horaSeg[i], h, sizeof(h));
    if (TAM == 2) snprintf(et, sizeof(et), "%s %s", h, cieloCorto(clima.horaCod[i]));
    else snprintf(et, sizeof(et), "%s", h);                    // en pantallas chicas el ícono dice el cielo
    num(clima.horaTemp[i], 0, v, sizeof(v)); strlcat(v, "°", sizeof(v));
    bool mucha = clima.horaProb[i] >= 60;
    if (clima.horaProb[i] >= 0) snprintf(e, sizeof(e), "%d%%", clima.horaProb[i]);
    else if (!isnan(clima.horaMm[i])) { fmtNum(clima.horaMm[i], 1, e, sizeof(e)); strlcat(e, " mm", sizeof(e)); mucha = clima.horaMm[i] >= 1.0f; }
    else e[0] = 0;
    agregar(et, v, COL.texto, e, mucha ? COL.azul : COL.tenue);
    int hl = (int)(((clima.horaSeg[i] % 86400) + 86400) % 86400 / 3600);
    conIcono(clima.horaCod[i], hl >= 6 && hl < 18);
    if (TAM < 2) conNota(clima.horaCod[i]);          // en la grande ya va en la etiqueta
  }
}
// 1.4: lluvia de los últimos 5 días en barras, de más vieja (izquierda) a ayer (derecha),
// como el pronóstico de varios días pero hacia atrás
void dibujarLluvia() {
  // 2.0 (23-dic, pedido suyo): los 4 días pasados y HOY (la barra de hoy va hueca: es lo que
  // va del día más lo que se espera, según el modelo)
  int top = cabecera(TAM == 0 ? "Lluvia (mm)" : "Lluvia de los últimos días y hoy (mm)", COL.azul, horaCab ? horaCab : horaTxt);
  int maxP = TAM == 0 ? 3 : 4;                       // en 128x64, 3 días y hoy (en negrita no caben 5 columnas)
  int nP = nLluviaDias > maxP ? maxP : nLluviaDias;
  bool hayHoy = !isnan(lluviaHoy);
  int n = nP + (hayHoy ? 1 : 0);
  if (n < 1) { texto(2, top + altoLinea, "Cargando lluvia...", COL.tenue); return; }
  float mmv[5]; for (int i = 0; i < nP; i++) mmv[i] = lluviaDia[nLluviaDias - nP + i];
  if (hayHoy) mmv[nP] = lluviaHoy;
  const float* mm = mmv;
  float mx = 5.0f;                                   // escala mínima de 5 mm: una llovizna no llena la barra
  for (int i = 0; i < n; i++) if (!isnan(mm[i]) && mm[i] > mx) mx = mm[i];
  fuente(F_CHICA);
  int hLetra = TAM == 0 ? 9 : (TAM == 1 ? 10 : 14);
  int yDia = H - 3;                                  // renglón de los días (abajo)
  int yBase = yDia - hLetra - 1;                     // pie de las barras
  int yTecho = top + hLetra + 3;                     // espacio para el valor encima de la barra más alta
  int anchoCol = W / n;
  uint16_t cBarra = ES_COLOR ? COL.azul : 1;
  long long hoy = ahoraLocal();
  for (int i = 0; i < n; i++) {
    int atras = (hayHoy ? n - 1 : n) - i;             // 1 = ayer, 0 = hoy
    char dia[8], val[12];
    if (atras == 0) strlcpy(dia, "Hoy", sizeof(dia));
    else if (atras == 1 && TAM > 0) strlcpy(dia, "Ayer", sizeof(dia));   // en la OLED "AYER" no cabe en la columna
    else if (hoy) strlcpy(dia, DIAS_CORTOS[diaSemana(hoy - 86400LL * atras)], sizeof(dia));
    else snprintf(dia, sizeof(dia), "-%d", atras);
    if (TAM == 0) mayusculas(dia);
    int xc = i * anchoCol + anchoCol / 2;
    texto(xc - ancho(dia) / 2, yDia, dia, COL.texto);
    if (isnan(mm[i])) { texto(xc - ancho("--") / 2, yBase, "--", COL.tenue); continue; }
    int alto = (int)((yBase - yTecho) * (mm[i] / mx) * revelado() + 0.5f);   // 2.0.37: las barras crecen al entrar
    if (alto < 1) alto = 1;                          // 0 mm: una rayita sobre el piso
    int ab = anchoCol - (TAM == 0 ? 8 : 14);
    if (atras == 0) dsp.drawRect(xc - ab / 2, yBase - alto, ab, alto, cBarra);   // hoy: hueca
    else dsp.fillRect(xc - ab / 2, yBase - alto, ab, alto, cBarra);
    fmtNum(mm[i], mm[i] < 10 ? 1 : 0, val, sizeof(val));
    texto(xc - ancho(val) / 2, yBase - alto - 2, val, mm[i] >= 10 ? COL.azul : COL.texto);
  }
  dsp.drawFastHLine(0, yBase, W, ES_COLOR ? COL.tenue : 1);
}
void llenarDias() {
  filasLimpiar(); char et[28], v[24], e[16];
  for (int i = 0; i < clima.nDias; i++) {
    const char* dn = i == 0 ? "Hoy" : DIAS_CORTOS[diaSemana(clima.diaSeg[i])];
    if (TAM == 2) snprintf(et, sizeof(et), "%s %s", dn, cieloCorto(clima.diaCod[i]));
    else snprintf(et, sizeof(et), "%s", dn);
    char mx[8], mn[8]; num(clima.diaMax[i], 0, mx, sizeof(mx)); num(clima.diaMin[i], 0, mn, sizeof(mn));
    if (TAM == 0) snprintf(v, sizeof(v), "%s/%s", mx, mn);    // 2.0: sin ° para que quepa la sigla del cielo
    else snprintf(v, sizeof(v), "%s°/%s°", mx, mn);
    bool mucha = clima.diaProb[i] >= 60;
    if (clima.diaProb[i] >= 0) snprintf(e, sizeof(e), "%d%%", clima.diaProb[i]);
    else if (!isnan(clima.diaMm[i])) { fmtNum(clima.diaMm[i], 0, e, sizeof(e)); strlcat(e, " mm", sizeof(e)); mucha = clima.diaMm[i] >= 10.0f; }
    else e[0] = 0;
    agregar(et, v, COL.texto, e, mucha ? COL.azul : COL.tenue);
    conIcono(clima.diaCod[i], true);
    if (TAM < 2) conNota(clima.diaCod[i]);
  }
}
bool filaMundo[MAX_FILAS];
int8_t filaCiudad[MAX_FILAS];                    // 2.0.3: qué ciudad va en cada fila (para las columnas de 128x64)                   // 1.5: la fila es de una ciudad del mundo (para el título)
const char* tituloCiudades(int sub);           // más abajo
void llenarCiudades() {
  // 1.4: en la OLED, abreviadas (BOG, CAL, MEX, NY...), "24° 28°/20°" y la lluvia con %
  // 1.5: las 5 primeras de la lista son de Colombia; las demás, del mundo
  filasLimpiar(); char v[28], e[16], nom[24];
  int sigReserva = 0;                               // 2.0.32: la próxima ciudad de reserva por usar
  for (int j = 0; j < MAX_CIUDADES; j++) {
    if (!AJ.ciudades[j].nombre[0]) continue;
    int i = j; const char* nombre = AJ.ciudades[j].nombre;
    // 2.0.32 (pedido suyo): si esta no trae datos, entra en su lugar una de reserva que sí traiga
    if (isnan(ciudadDato[j].temp)) {
      while (sigReserva < N_RESERVA && isnan(ciudadDato[MAX_CIUDADES + sigReserva].temp)) sigReserva++;
      if (sigReserva < N_RESERVA) { i = MAX_CIUDADES + sigReserva; nombre = RESERVA[sigReserva].nombre; sigReserva++; }
    }
    CiudadDato& c = ciudadDato[i];
    if (isnan(c.temp)) snprintf(v, sizeof(v), "--");
    // 2.0.3 (pedido suyo): más aire entre la temperatura de ahora y la máx/mín (no parece una sola cifra)
    else snprintf(v, sizeof(v), TAM == 0 ? "%.0f°   %.0f°/%.0f°" : "%.0f°   %.0f°/%.0f°", c.temp, c.max, c.min);
    if (isnan(c.temp)) continue;                    // 1.4: sin datos, no se muestra la fila
    if (c.prob >= 0) snprintf(e, sizeof(e), "%d%%", c.prob); else e[0] = 0;
    if (TAM == 0) abreviarCiudad(nombre, nom, sizeof(nom));
    else snprintf(nom, sizeof(nom), "%s", nombre);
    filaMundo[nFilas] = j >= 5 || i >= MAX_CIUDADES; filaCiudad[nFilas] = i;
    agregar(nom, v, COL.texto, e, c.prob >= 60 ? COL.azul : COL.tenue);
    conIcono(c.codigo, true);
    if (TAM != 0) conNota(c.codigo);                 // 2.0.3: en 128x64 el ícono dice el cielo (deja aire a las cifras)
  }
}
// 2.0.3 (24-dic, pedido suyo): en 128x64 las ciudades van en columnas fijas: ícono y sigla, la
// temperatura de ahora (alineada a la derecha de su columna), un espacio claro, la máx/mín y la
// probabilidad de lluvia. Así la de ahora no se pega a la máx/mín ni se pierde el %.
void dibujarCiudadesCols(int sub) {
  int y = yCuerpo(tituloCiudades(sub), COL.azul);
  int desde, hasta; rangoSub(sub, desde, hasta);
  int n = hasta - desde, k = filasPorPantalla(), alto = altoLinea;
  if (n > 0 && n < k && nFilas <= k) { int libre = H - 3 - (y - altoLinea + 2); alto = libre / n; if (alto > altoLinea + 3) alto = altoLinea + 3; }
  fuente(F_TXT);
  int wP = 0, wM = 0;                                 // anchos de las columnas de esta pantalla
  char mm[16], pr[8], ah[8];
  for (int r = desde; r < hasta; r++) { CiudadDato& c = ciudadDato[filaCiudad[r]];
    snprintf(mm, sizeof(mm), "%.0f°/%.0f°", c.max, c.min); if (ancho(mm) > wM) wM = ancho(mm);
    if (c.prob >= 0) { snprintf(pr, sizeof(pr), "%d%%", c.prob); if (ancho(pr) > wP) wP = ancho(pr); } }
  int s = altoLinea - 1, xe = 2 + s + 3;
  int xP = W - 2, xM = xP - (wP ? wP + 4 : 0);
  // lo que pide la columna de la izquierda (sigla + la temperatura de ahora) en esta pantalla
  int necesita = 0; fuente(F_TXT);
  for (int r = desde; r < hasta; r++) { CiudadDato& c = ciudadDato[filaCiudad[r]]; char et[24]; snprintf(et, sizeof(et), "%s", filas[r].et); mayusculas(et);
    snprintf(ah, sizeof(ah), "%.0f°", c.temp); int w = xe + ancho(et) + 3 + ancho(ah); if (w > necesita) necesita = w; }
  int aire = 7, xA = xM - wM - aire;                  // 7 px de aire entre la de ahora y la máx/mín
  if (xA < necesita) { aire = 4; xA = xM - wM - aire; }
  bool sinGrado = xA < necesita;                      // solo con heladas (Moscú): la máx/mín sin °
  if (sinGrado) { wM = 0; for (int r = desde; r < hasta; r++) { CiudadDato& c = ciudadDato[filaCiudad[r]]; snprintf(mm, sizeof(mm), "%.0f/%.0f", c.max, c.min); if (ancho(mm) > wM) wM = ancho(mm); }
                  xA = xM - wM - aire; }
  for (int r = desde; r < hasta; r++) {
    CiudadDato& c = ciudadDato[filaCiudad[r]];
    iconoAnimado(2, y - altoLinea + 2, s, c.codigo, true); pantallaAnimada = true;   // 2.0.37 (pedido suyo): el sol gira, la nube pasa, la lluvia cae
    fuente(F_TXT); char et[24]; snprintf(et, sizeof(et), "%s", filas[r].et); mayusculas(et); texto(xe, y, et, COL.texto);
    if (sinGrado) snprintf(mm, sizeof(mm), "%.0f/%.0f", c.max, c.min); else snprintf(mm, sizeof(mm), "%.0f°/%.0f°", c.max, c.min);
    snprintf(ah, sizeof(ah), "%.0f°", c.temp);
    int xa = xA; if (xa - ancho(ah) < xe + ancho(et) + 3) xa = xe + ancho(et) + 3 + ancho(ah);
    textoDer(xa, y, ah, COL.texto);
    textoDer(xM, y, mm, COL.tenue);
    if (c.prob >= 0) { snprintf(pr, sizeof(pr), "%d%%", c.prob); textoDer(xP, y, pr, c.prob >= 60 ? COL.azul : COL.tenue); }
    y += alto;
  }
  if (subpantallasFilas() > 1) marcarPaginas(sub, subpantallasFilas());
}
// 1.5: título de cada pantalla de ciudades: Colombia, Mundo o Ciudades (si mezcla)
const char* tituloCiudades(int sub) {
  int k = filasPorPantalla(), d = sub * k, h = d + k; if (h > nFilas) h = nFilas;
  bool col = false, mun = false; for (int i = d; i < h; i++) { if (filaMundo[i]) mun = true; else col = true; }
  return (col && mun) ? "Ciudades" : (mun ? "Mundo" : "Colombia");
}

// ---------- Tumaco ahora (pantalla con dibujo) ----------
void dibujarTumaco() {
  // 1.4: temperatura sin decimal, máx/mín del día al lado, cielo y sensación térmica,
  // humedad relativa y lluvia de ahora (1.9: la presión quedó en el detalle).
  // 1.9.7 (23-dic, pedido suyo al verla en la LCD 12864): ícono y temperatura más grandes;
  // a la derecha, en columna: máx/mín, sensación y HR (humedad relativa); debajo el cielo y la lluvia.
  int top = cabecera(AJ.principal.nombre, COL.azul, horaCab ? horaCab : horaTxt);
  if (isnan(clima.temp)) { int y = top + altoLinea; linea(y, "Cargando clima...", COL.tenue); return; }
  char t[16], l[48], a[16], b[16], hr[16];
  // 2.0 (23-dic, pedido suyo): sin los mm de lluvia (pasaron a la gráfica de lluvia); más aire
  // para el ícono y la temperatura
  int s   = TAM == 0 ? 34 : (TAM == 1 ? 48 : 90);           // ícono
  int yT  = top + (TAM == 0 ? 27 : (TAM == 1 ? 38 : 62));   // línea base de la temperatura
  int y1  = top + (TAM == 0 ? 10 : (TAM == 1 ? 13 : 24));   // columna derecha: 1.ª línea
  int dyC = TAM == 0 ? 12 : (TAM == 1 ? 14 : 28);           // y su paso
  if (TAM != 0) { iconoAnimado(1, top + 1, s, clima.codigo, clima.dia); pantallaAnimada = true; }   // 2.0.1: el ícono se anima; 2.0.28: con todos los cielos
  fmtNum(clima.temp, 0, t, sizeof(t)); strlcat(t, "°", sizeof(t));
  // columna derecha
  fuente(F_TXT);
  bool hayMM = clima.nDias > 0 && !isnan(clima.diaMax[0]);
  if (hayMM) { num(clima.diaMax[0], 0, a, sizeof(a)); num(clima.diaMin[0], 0, b, sizeof(b)); snprintf(l, sizeof(l), "%s°/%s°", a, b); }
  num(clima.sensacion, 0, b, sizeof(b));
  char sen[24]; snprintf(sen, sizeof(sen), TAM == 0 ? "Sens. %s°" : "Sensación %s°", b);
  num(clima.humedad, 0, a, sizeof(a)); snprintf(hr, sizeof(hr), "HR %s%%", a);
  int wCol = ancho(sen); if (ancho(hr) > wCol) wCol = ancho(hr); if (hayMM && ancho(l) > wCol) wCol = ancho(l);
  // temperatura: la letra más grande que quepa antes de la columna
  int xT = s + (TAM == 0 ? 3 : 8), limT = W - 2 - wCol - 3;
  if (TAM != 0) { fuente(F_ENORME); if (xT + ancho(t) > limT) fuente(F_GRANDE); texto(xT, yT, t, COL.texto); }
  else {
    // 2.0.40 (pedido suyo, al verla en las placas): el número un poco más pequeño que en la 2.0.38,
    // el ícono animado más grande y el ° de la misma letra que el número (proporcional), todo
    // centrado en el alto del ícono. Prueba helvB18 y luego helvB14, con el ícono de 38 a 30 px,
    // hasta que «27°» quepa entero antes de la columna de la derecha (máx/mín, sensación, humedad).
    const uint8_t* fT[2] = { u8g2_font_helvB18_tf, F_GRANDE };
    static const int SI[5] = { 38, 36, 34, 32, 30 };
    int kF = 1, sI = 30;
    for (int k = 0; k < 2 && kF == 1 && sI == 30; k++) { fuente(fT[k]); int wN = ancho(t);
      for (int q = 0; q < 5; q++) if (SI[q] + 3 + wN + 3 <= limT) { kF = k; sI = SI[q]; break; }   // 6 px de aire con la columna
      if (k == 0 && sI != 30) break; }
    if (top + 1 + sI > H - 3 - altoLinea + 2) sI = H - 3 - altoLinea + 1 - top;   // sin pisar la línea del cielo
    s = sI; xT = s + 3;
    fuente(fT[kF]); int asc = u8f.getFontAscent();
    int yN = top + 1 + (s + asc) / 2;                               // centrado en el alto del ícono
    iconoAnimado(1, top + 1, s, clima.codigo, clima.dia); pantallaAnimada = true;
    texto(xT, yN, t, COL.texto);                                   // «27°»: el ° en la misma letra
  }
  fuente(F_TXT);
  int yc = y1;
  if (hayMM) textoDer(W - 2, yc, l, COL.tenue);
  yc += dyC;
  if (!isnan(clima.sensacion) && clima.sensacion > SENSACION_TITILA) textoParpadeo(W - 2 - ancho(sen), yc, sen, COL.ambar);   // 2.0.42 (pedido suyo): más de 35 °C
  else textoDer(W - 2, yc, sen, COL.ambar);
  yc += dyC; textoDer(W - 2, yc, hr, COL.azul);
  // debajo: el cielo en palabras y la lluvia
  int y = top + s + (TAM == 0 ? 10 : altoLinea);
  if (y < yc + (TAM == 0 ? 11 : altoLinea)) y = yc + (TAM == 0 ? 11 : altoLinea);
  if (TAM == 0) y = H - 3;                         // el cielo en palabras, abajo
  // 2.0.1 (pedido suyo): a la derecha del cielo, la lluvia de ahora en mm, corta («0 mm», «2,4 mm»)
  char mmTxt[16] = "";
  if (!isnan(clima.precip)) { fmtNum(clima.precip, clima.precip > 0 && clima.precip < 10 ? 1 : 0, mmTxt, sizeof(mmTxt)); strlcat(mmTxt, " mm", sizeof(mmTxt)); }
  int wMm = mmTxt[0] ? ancho(mmTxt) + 6 : 0;
  char cielo[1][96]; partirLineas(textoCielo(clima.codigo), W - 4 - wMm, medirUtf8, cielo, 1);
  if (ancho(cielo[0]) > W - 4 - wMm || !cielo[0][0]) partirLineas(cieloCorto(clima.codigo), W - 4 - wMm, medirUtf8, cielo, 1);
  texto(2, y, cielo[0], COL.tenue);
  if (mmTxt[0]) textoDer(W - 2, y, mmTxt, clima.precip > 0 ? COL.azul : COL.texto);
  y += TAM == 0 ? 11 : altoLinea;
  char v[24];
  if (TAM >= 1 && y <= H - 2) {
    int pmax = -1;
    for (int i = 1; i < clima.nHoras && i <= 3; i++) if (clima.horaProb[i] > pmax) pmax = clima.horaProb[i];
    if (pmax >= 0) { snprintf(v, sizeof(v), "%d%%", pmax); fila(y, "Lluvia próx. 3 h", v, pmax >= 60 ? COL.azul : COL.tenue); }
  }
  if (TAM == 2) {                                 // pantallas grandes: hay sitio para más
    num(clima.viento, 0, v, sizeof(v)); snprintf(v + strlen(v), sizeof(v) - strlen(v), " km/h %s", isnan(clima.vientoDir) ? "" : puntoCardinal(clima.vientoDir));
    fila(y, "Viento", v);
  }
}

// ---------- 2.0.1 (23-dic, pedido suyo): pronóstico en columnas en 128x64 ----------
// Íconos grandes (y animados) en vez de palabras: tres columnas por pantalla, cada una con la
// hora (o el día), el ícono del cielo, la temperatura y la probabilidad de lluvia.
int pronoCols(bool horas) {
  if (horas) { int n = 0; for (int i = 1; i < clima.nHoras; i += 2) n++; return n; }
  return clima.nDias;
}
void dibujarPronoCols(bool horas, int sub) {
  int top = cabecera(horas ? "Próximas horas" : "Próximos días", COL.azul, horaCab ? horaCab : horaTxt);
  pantallaAnimada = true;
  int total = pronoCols(horas), desde = sub * 3, n = total - desde; if (n > 3) n = 3;
  int colW = W / 3;
  for (int j = 0; j < n; j++) {
    int k = desde + j, i = horas ? 1 + 2 * k : k;
    int xc = j * colW + colW / 2;
    char et[12], v[16], pr[12];
    bool dia = true; int cod, prob; float t1, t2 = NAN;
    if (horas) {
      horaDe(clima.horaSeg[i], et, sizeof(et));
      int hl = (int)(((clima.horaSeg[i] % 86400) + 86400) % 86400 / 3600); dia = hl >= 6 && hl < 18;
      cod = clima.horaCod[i]; prob = clima.horaProb[i]; t1 = clima.horaTemp[i];
    } else {
      snprintf(et, sizeof(et), "%s", i == 0 ? "Hoy" : DIAS_CORTOS[diaSemana(clima.diaSeg[i])]); mayusculas(et);
      cod = clima.diaCod[i]; prob = clima.diaProb[i]; t1 = clima.diaMax[i]; t2 = clima.diaMin[i];
    }
    fuente(F_CHICA); textoCentroEn(xc, top + 8, et, COL.texto);
    icono(xc - 10, top + 9, 19, cod, dia);
    char a[8], b[8]; num(t1, 0, a, sizeof(a));
    if (horas) snprintf(v, sizeof(v), "%s°", a); else { num(t2, 0, b, sizeof(b)); snprintf(v, sizeof(v), "%s/%s", a, b); }
    fuente(F_TXT); textoCentroEn(xc, top + 39, v, COL.texto);
    if (prob >= 0) { snprintf(pr, sizeof(pr), "%d%%", prob); fuente(F_CHICA); textoCentroEn(xc, top + 48, pr, prob >= 60 ? COL.azul : COL.tenue); }
    if (j > 0) for (int yy = top + 2; yy < top + 50; yy += 3) dsp.drawPixel(j * colW, yy, COL.tenue);   // separador punteado
  }
  if (total > 3) marcarPaginas(sub, (total + 2) / 3);
}
// ---------- Hoy: fecha, día de la semana y festivo (1.5) ----------
// El día grande; debajo la fecha; abajo el festivo de hoy (resaltado) o el próximo festivo.
bool hoyCivil(int& y, int& m, int& d, long& z) {
  long long loc = ahoraLocal(); if (loc < 1700000000LL) return false;
  z = (long)(loc / 86400); civilDeDias(z, y, m, d); return true;
}
// Las 3 primeras letras (UTF-8) en minúscula: "Miércoles" -> "mié", "diciembre" -> "dic"
void corto3(const char* s, char* out, size_t n) {
  size_t k = 0; int letras = 0;
  for (const unsigned char* p = (const unsigned char*)s; *p && letras < 3 && k + 2 < n; letras++) {
    if (*p >= 0xC0) { out[k++] = *p++; if (*p) out[k++] = (*p == 0x89 || *p == 0x81 || *p == 0x8D || *p == 0x93 || *p == 0x9A) ? *p + 0x20 : *p; p++; }
    else { unsigned char c = *p++; out[k++] = (c >= 'A' && c <= 'Z') ? c + 32 : c; }
  }
  out[k] = 0;
}
void dibujarFecha() {
  int y, m, d; long z;
  int top = cabecera("Hoy", COL.verde, horaCab ? horaCab : horaTxt);
  if (!hoyCivil(y, m, d, z)) { int yy = top + altoLinea; linea(yy, "Esperando la hora...", COL.tenue); return; }
  const char* fest = festivoColombia(y, m, d);
  const char* esp = fechaEspecial(y, m, d);          // 2.0.1: Navidad, Nochebuena, Día de la Madre...
  char l[64], fecha[40], dia[16];
  snprintf(fecha, sizeof(fecha), "%d de %s de %d", d, MESES_LARGOS[m - 1], y);
  const char* nom = nullptr; long zf = 0; int k = proximoFestivo(z + 1, 60, &nom, &zf);
  int fy = 0, fm = 1, fd = 0; if (k >= 0) civilDeDias(zf, fy, fm, fd);
  if (k >= 0) { snprintf(dia, sizeof(dia), "%s", DIAS_LARGOS[diaSemanaCivil(zf)]); dia[0] = tolower(dia[0]); }   // "viernes"
#if ES_COLOR
  // Pantallas grandes: el bloque va centrado en el alto libre (sin franjas vacías).
  // Día grande, fecha, y el festivo (de hoy en ámbar, o el próximo con cuántos días faltan).
  int hG = TAM == 1 ? 22 : 30, hT = altoLinea, n = 2 + (fest ? 1 : 0) + (esp ? 1 : 0) + (k >= 0 ? 2 : 0);
  int alto = hG + 6 + hT * (n - 1) + (k >= 0 ? 8 : 0);
  int yy = top + (H - top - alto) / 2 + hG - 2;
  fuente(F_GRANDE); textoCentro(yy, DIAS_LARGOS[diaSemanaCivil(z)], fest ? COL.ambar : COL.texto);
  yy += hT + 6; fuente(F_TXT); textoCentro(yy, fecha, COL.texto);
  // 2.0.1: el festivo de hoy y la fecha especial parpadean (en su sitio, todo el tiempo de la pantalla)
  if (esp) { yy += hT; fuente(F_NEG); textoParpadeo((W - ancho(esp)) / 2, yy, esp, COL.rosa); }
  if (fest && !(esp && strstr(esp, fest))) { yy += hT; snprintf(l, sizeof(l), "Festivo: %s", fest); fuente(F_NEG); if (ancho(l) > W - 6) snprintf(l, sizeof(l), "%s", fest); textoParpadeo((W - ancho(l)) / 2, yy, l, COL.ambar); }
  if (k >= 0) {
    yy += hT + 8; fuente(F_TXT);
    snprintf(l, sizeof(l), "Próximo festivo: %s", nom); if (ancho(l) > W - 6) snprintf(l, sizeof(l), "%s", nom);
    textoCentro(yy, l, COL.tenue);
    int faltan = k + 1;                             // proximoFestivo cuenta desde mañana
    yy += hT;
    if (faltan == 1) snprintf(l, sizeof(l), "%s %d de %s (mañana)", dia, fd, MESES_LARGOS[fm - 1]);
    else snprintf(l, sizeof(l), "%s %d de %s, en %d días", dia, fd, MESES_LARGOS[fm - 1], faltan);
    if (ancho(l) > W - 6) snprintf(l, sizeof(l), "%s %d de %s", dia, fd, MESES_LARGOS[fm - 1]);
    textoCentro(yy, l, COL.tenue);
  }
#else
  int yD = top + 15;
  fuente(F_GRANDE); textoCentro(yD, DIAS_LARGOS[diaSemanaCivil(z)], (fest || esp) ? COL.ambar : COL.texto);
  int yy = yD + 12;
  fuente(F_TXT); textoCentro(yy, fecha, COL.texto); yy += 11;
  if (fest || esp) {                                // 2.0.1: festivo o fecha especial de hoy: parpadea
    if (esp && (!fest || strstr(esp, fest))) snprintf(l, sizeof(l), "%s", esp);   // "¡Feliz Navidad!"
    else snprintf(l, sizeof(l), "Festivo: %s", fest);
    fuente(F_CHICA); if (ancho(l) > W - 6 && fest && !esp) snprintf(l, sizeof(l), "%s", fest);
    if (ancho(l) > W - 6 && esp) { fuente(F_CHICA); }
    textoParpadeo((W - ancho(l)) / 2, yy, l, 1);
    if (fest && esp && !strstr(esp, fest)) { yy += 11; snprintf(l, sizeof(l), "Festivo: %s", fest); if (ancho(l) > W - 6) snprintf(l, sizeof(l), "%s", fest); textoCentro(yy, l, COL.tenue); }
  } else if (k >= 0) {
    // La forma más larga que quepa: "Navidad: viernes 25 de diciembre",
    // "Navidad: vie 25 dic", "Festivo: vie 25 dic" o "Festivo 25 dic".
    char dc[8], mc[8]; corto3(dia, dc, sizeof(dc)); corto3(MESES_LARGOS[fm - 1], mc, sizeof(mc));
    fuente(F_CHICA);
    snprintf(l, sizeof(l), "%s: %s %d de %s", nom, dia, fd, MESES_LARGOS[fm - 1]);
    if (ancho(l) > W - 4) snprintf(l, sizeof(l), "%s: %s %d %s", nom, dc, fd, mc);
    if (ancho(l) > W - 4) snprintf(l, sizeof(l), "Festivo: %s %d %s", dc, fd, mc);
    if (ancho(l) > W - 4) snprintf(l, sizeof(l), "Festivo %d %s", fd, mc);
    textoCentro(yy, l, COL.tenue);
  }
#endif
}

// ---------- Arranque (1.7): la versión del sketch, grande, unos 3 segundos ----------
void digito7(int x, int y, int w, int h, int g, int n, uint16_t c);
void dibujarArranque() {
  limpiar();
  int top = cabecera("Tablero ESP32-C3", COL.verde, "");
#if ES_COLOR
  int hN = H * 28 / 100, bloque = altoLinea + hN + 16 + altoLinea * 2 + 6;
  int y = top + (H - top - bloque) / 2 + altoLinea - 2;
  fuente(F_TXT); textoCentro(y, "Versión", COL.tenue);
  {                                                // el número en 7 segmentos (grande en cualquier pantalla)
    int w = hN * 52 / 100, g = hN / 9 > 2 ? hN / 9 : 2, esp = g * 2, total = 0;
    for (const char* c = VERSION; *c; c++) total += (*c >= '0' && *c <= '9') ? w + esp : g * 2 + esp;
    int x = (W - total + esp) / 2, y0 = y + 8;
    for (const char* c = VERSION; *c; c++) {
      if (*c >= '0' && *c <= '9') { digito7(x, y0, w, hN, g, *c - '0', COL.verde); x += w + esp; }
      else { dsp.fillRect(x, y0 + hN - g, g, g, COL.verde); x += g * 2 + esp; }
    }
    y = y0 + hN;
  }
  y += altoLinea + 8; fuente(F_TXT); textoCentro(y, VERSION_FECHA, COL.texto);
  y += altoLinea + 6; textoCentro(y, "Iniciando...", COL.tenue);
#else
  fuente(F_CHICA); textoCentro(top + 10, "Versión", COL.texto);
  // 2.0.1 (pedido suyo): el número un poco más chico, para que no se monte en las líneas de arriba y abajo
  fuente(F_ENORME); textoCentro(top + 36, VERSION, COL.texto);
  fuente(F_CHICA); textoCentro(H - 1, VERSION_FECHA, COL.texto);
#endif
}

// ---------- Modo noche (1.6) ----------
// La hora grande y quieta, sin barra de título (menos luz), con la fecha debajo. Cada minuto se
// corre un par de píxeles para que la OLED no se marque por tener siempre lo mismo encendido.
// En las pantallas a color la hora va en dígitos de 7 segmentos dibujados (se ven grandes en cualquier tamaño).
void digito7(int x, int y, int w, int h, int g, int n, uint16_t c) {
  static const uint8_t SEG[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};   // a b c d e f g
  uint8_t s = (n >= 0 && n <= 9) ? SEG[n] : 0; int m = h / 2;
  if (s & 0x01) dsp.fillRect(x + g, y, w - 2 * g, g, c);               // a
  if (s & 0x02) dsp.fillRect(x + w - g, y + g, g, m - g, c);           // b
  if (s & 0x04) dsp.fillRect(x + w - g, y + m, g, h - m - g, c);       // c
  if (s & 0x08) dsp.fillRect(x + g, y + h - g, w - 2 * g, g, c);       // d
  if (s & 0x10) dsp.fillRect(x, y + m, g, h - m - g, c);               // e
  if (s & 0x20) dsp.fillRect(x, y + g, g, m - g, c);                   // f
  if (s & 0x40) dsp.fillRect(x + g, y + m - g / 2, w - 2 * g, g, c);   // g
}
void dibujarReloj() {
  int hh = 0, mm = 0; escanearEnteros(horaTxt, "d:d", &hh, &mm);   // la misma hora de la barra de título
  int dx = (mm % 5) - 2, dy = (mm % 3) - 1;
  int yR;
#if ES_COLOR
  {                                                // HH:MM en 7 segmentos, centrado
    int h = H * 45 / 100; if (h > (W - 24) * 100 / 308) h = (W - 24) * 100 / 308;
    int w = h * 52 / 100, g = h / 9 > 2 ? h / 9 : 2, esp = g * 2, dos = g * 3;
    int total = 4 * w + 3 * esp + dos, x = (W - total) / 2 + dx, y0 = (H - h) / 2 - h / 6 + dy;
    int dig[4] = {hh / 10, hh % 10, mm / 10, mm % 10};
    for (int i = 0; i < 4; i++) {
      if (!(i == 0 && dig[0] == 0 && RELOJ_12H)) digito7(x, y0, w, h, g, dig[i], COL.texto);
      x += w + esp;
      if (i == 1) { dsp.fillRect(x + (dos - g) / 2 - esp / 2, y0 + h / 3 - g / 2, g, g, COL.texto); dsp.fillRect(x + (dos - g) / 2 - esp / 2, y0 + h * 2 / 3 - g / 2, g, g, COL.texto); x += dos; }
    }
    yR = y0 + h;
  }
#else
  fuente(F_RELOJ);
  yR = 36 + dy;
  int w = ancho(horaTxt);
  texto((W - w) / 2 + dx, yR, horaTxt, COL.texto);
#endif
  int y, m, d; long z;
  if (hoyCivil(y, m, d, z)) {
    char dia[16], l[48]; snprintf(dia, sizeof(dia), "%s", DIAS_LARGOS[diaSemanaCivil(z)]); dia[0] = tolower(dia[0]);
    snprintf(l, sizeof(l), "%s %d de %s", dia, d, MESES_LARGOS[m - 1]);
    fuente(F_TXT); if (ancho(l) > W - 6) { char mc[8]; corto3(MESES_LARGOS[m - 1], mc, sizeof(mc)); snprintf(l, sizeof(l), "%s %d %s", dia, d, mc); }
    int wl = ancho(l); texto((W - wl) / 2 + dx, yR + (TAM == 0 ? 16 : altoLinea + 14), l, COL.tenue);
  }
}
// El clima de Tumaco, sencillo: temperatura grande con su ícono, el cielo en palabras y la humedad.
void dibujarNoche() {
  // 2.0.38 (pedido suyo): en 128x64 (OLED y LCD), de noche también la pantalla completa de
  // Tumaco: ícono animado, temperatura grande y, a la derecha, máx/mín, sensación y humedad
  if (TAM == 0) { dibujarTumaco(); return; }
  int top = cabecera(AJ.principal.nombre, COL.azul, horaCab ? horaCab : horaTxt);
  char t[16], l[24];
  int s = (TAM == 0) ? 22 : (TAM == 1 ? 40 : 80);
  icono(2, top + (TAM == 2 ? 12 : 2), s, clima.codigo, clima.dia);
  fmtNum(clima.temp, 0, t, sizeof(t)); strlcat(t, "°", sizeof(t));
  fuente(F_GRANDE);
  int yT = top + (TAM == 0 ? 17 : (TAM == 1 ? 30 : 62));
  texto(s + 8, yT, t, COL.texto);
  // humedad a la derecha, a la altura de la temperatura
  num(clima.humedad, 0, l, sizeof(l)); strlcat(l, "%", sizeof(l));
  fuente(F_TXT); textoDer(W - 2, yT, l, COL.azul);
  fuente(TAM == 0 ? F_CHICA : F_TXT); textoDer(W - 2, yT - (TAM == 0 ? 10 : altoLinea + 2), "Humedad", COL.tenue);
  // el cielo en palabras, centrado en lo que queda (una o dos líneas; más grande en color)
  fuente(TAM == 0 ? F_TXT : F_NEG);
  char cielo[2][96]; int n = partirLineas(textoCielo(clima.codigo), W - 6, medirUtf8, cielo, 2);
  int yC = top + s + 4, libre = H - 4 - yC, alto = altoLinea * n;
  int y = yC + (libre - alto) / 2 + altoLinea - 2;
  for (int i = 0; i < n; i++) { textoCentro(y, cielo[i], COL.texto); y += altoLinea; }
}

// ---------- Sismos ----------
// 1.4 (20-dic): solo los que pueden afectar a Tumaco (cercanos M4,5+ o lejanos M7+ del
// Pacífico). Una pantalla por sismo: la MAGNITUD en número grande (como la temperatura), y al
// lado el lugar, la distancia, la profundidad y si hay alerta. Después de un sismo fuerte,
// una pantalla más con el titular sobre su impacto (víctimas, daños, países afectados).
// 1.9 (22-dic): solo los de hoy y, a lo sumo, los de ayer (fecha de Colombia); de ellos, los 5
// más fuertes y cercanos (los que más se pueden sentir en Tumaco), sobre el umbral de Ajustes.
// Con "solo los de hoy" en Ajustes, solo los de hoy. Las alarmas siguen igual.
#define SISMOS_EN_PANTALLA 5
int elegidosSismo[SISMOS_EN_PANTALLA], nElegidos = 0;
void elegirSismosAhora() {
  long long a = ahoraUTC();
  long long desde = a ? inicioVentanaSismos(a, DESFASE_COL, AJ.sisSoloHoy) : 0;
  nElegidos = elegirSismos(sismos, nSismos, desde, elegidosSismo, SISMOS_EN_PANTALLA);
}
bool sismoEnMapa(const Sismo& s); void dibujarSismoMapa(const Sismo& s);   // 2.0.5: graficas.h
int idxSismo(int i) { return (i >= 0 && i < nElegidos) ? elegidosSismo[i] : -1; }
int sismosAMostrar() { elegirSismosAhora(); return nElegidos; }
bool alertaTsunamiActiva();                        // avisos.h
// 1.9 (22-dic): la alerta de tsunami va siempre primero en Sismos
FormaNoticia formaNoticia(const char* texto);   // más abajo
void dibujarTsunamiSismos() {
  int top = cabecera("ALERTA TSUNAMI", COL.rojo, horaCab ? horaCab : horaTxt);
  extern TsunamiVigente tsuV;
  char l[200]; snprintf(l, sizeof(l), "%s. %s", tsuV.t2, tsuV.t3);
  FormaNoticia F = formaNoticia(l); fuente(F.f); char r[8][96];
  int n = partirEquilibrado(l, W - 4, medirUtf8, r, F.lineas);
  int y = top + F.alto - 1;
  for (int k = 0; k < n; k++) { texto(2, y, r[k], COL.rojo); y += F.alto; }
}
int subSismos() {
  int n = sismosAMostrar();
  return (alertaTsunamiActiva() ? 1 : 0) + (n > 0 ? n + ((hayImpacto && impacto.texto[0]) ? 1 : 0) : 1);
}
void dibujarSismo(int i) {
  if (alertaTsunamiActiva()) { if (i == 0) { dibujarTsunamiSismos(); return; } i--; }
  int top = cabecera("Sismos", COL.rojo, horaCab ? horaCab : horaTxt);
  int y = top + altoLinea - 2;
  if (!fSismos.ok && nSismos == 0) { linea(y, "Consultando el SGC...", COL.tenue); return; }
  if (sismosAMostrar() == 0) {
    char l[96]; snprintf(l, sizeof(l), "Sin sismos %s que afecten a %s (M%.1f+ cerca o M%.0f+ en el Pacífico)", AJ.sisSoloHoy ? "hoy" : "hoy ni ayer", AJ.principal.nombre, AJ.sisMagLista, SISMO_LEJANO_MAG);
    parrafo(y, l, 4, COL.verde); return;
  }
  if (i >= sismosAMostrar()) {                     // la pantalla del impacto
    y = top + altoLinea - 2;
    fuente(TAM == 0 ? F_CHICA : F_NEG); texto(2, y, "Impacto", COL.ambar); fuente(F_CHICA); if (impacto.fuente[0]) textoDer(W - 2, y, impacto.fuente, COL.tenue);
    y += (TAM == 0 ? 10 : altoLinea + 2); parrafo(y, impacto.texto, lineasLibres(y), COL.texto);
    return;
  }
  const Sismo& s = sismos[idxSismo(i)];
  if (sismoEnMapa(s) && !alertaTsunamiActiva()) { dibujarSismoMapa(s); return; }   // 2.0.5: cerca de la costa, en el mapa
  char m[12], l[96], hm[10], hace[20];
  fmtNum(s.mag, 1, m, sizeof(m));                 // "5,1"
  uint16_t cm = s.mag >= AJ.sisMagFuerte ? COL.rojo : COL.ambar;
  int yM = top + (TAM == 0 ? 15 : (TAM == 1 ? 26 : 48));
  fuente(F_NEG); texto(2, yM, "M", cm); int xN = 2 + ancho("M") + 1;
  fuente(F_GRANDE); texto(xN, yM, m, cm); int xR = xN + ancho(m) + 5;
  // a la derecha del número: distancia y profundidad
  fuente(F_TXT);
  int dk = (int)(s.distKm + 0.5f);
  if (dk >= 1000) snprintf(l, sizeof(l), "%d.%03d km", dk / 1000, dk % 1000); else snprintf(l, sizeof(l), "%d km", dk);
  textoDer(W - 2, yM - (TAM == 0 ? 6 : 12), l, s.distKm <= AJ.sisRadioFuerte ? COL.rojo : COL.texto);
  snprintf(l, sizeof(l), "prof. %.0f km", s.prof);
  fuente(F_CHICA); textoDer(W - 2, yM + (TAM == 0 ? 3 : 1), l, COL.tenue); (void)xR;
  y = yM + (TAM == 0 ? 13 : altoLinea);
  // lugar (una línea, recortada)
  fuente(F_TXT); char lug[2][96]; int nl = partirLineas(s.lugar, W - 4, medirUtf8, lug, TAM == 0 ? 1 : 2);
  for (int i = 0; i < nl; i++) { texto(2, y, lug[i], COL.texto); y += (TAM == 0 ? 11 : altoLinea); }
  if (TAM >= 1) y += altoLinea / 2;                // pantallas grandes: más aire
  // alerta y hora
  long long loc = s.segUTC + DESFASE_COL;
  horaDe(loc, hm, sizeof(hm)); haceCuanto(ahoraUTC(), s.segUTC, hace, sizeof(hace));
  bool tsu = alertaTsunamiActiva();
  const char* al = tsu ? "ALERTA TSUNAMI" : (s.distKm <= AJ.sisRadioFuerte && s.mag >= AJ.sisMagFuerte ? "Alerta" : "Sin alerta");
  if (TAM == 0) {
    fuente(F_CHICA); texto(2, y, al, tsu ? COL.rojo : (al[0] == 'A' ? COL.ambar : COL.verde));
    snprintf(l, sizeof(l), "%s %s", hm, hace); textoDer(W - 2, y, l, COL.tenue);
  } else {                                         // pantallas grandes: alerta y hora en renglones propios
    fuente(F_NEG); texto(2, y, al, tsu ? COL.rojo : (al[0] == 'A' ? COL.ambar : COL.verde)); y += altoLinea;
    fuente(F_TXT); snprintf(l, sizeof(l), "Hora %s, %s", hm, hace); texto(2, y, l, COL.tenue); y += altoLinea;
    snprintf(l, sizeof(l), "Fuente: %s", sismosOficial && s.distKm < 2000 ? "Servicio Geológico Colombiano" : "USGS"); texto(2, y, l, COL.tenue);
  }
}
// ---------- Búsquedas: Última hora, Colombia gana, Cedenar, Aguas de Tumaco ----------
// 1.4 (20-dic): en la rotación, dentro de Noticias. Sale solo si hay un titular reciente.
// En "Última hora" el TÍTULO de la pantalla parpadea (se invierte cada medio segundo).
const char* tituloBusq(int k) {
  static const char* const T[N_BUSQ] = {"Última hora", "Colombia gana", "Energía Cedenar", "Aguas de Tumaco"};
  if (k == 3) return T[1];
  if (k == 1) return T[2];
  if (k == 2) return T[3];
  return T[0];
}
FormaNoticia formaNoticia(const char* texto);   // más abajo
extern long busqPrimerDia[];
int paginasBusq(int k) {
  if (k < 0 || k >= N_BUSQ || !hayBusq[k] || !busq[k].texto[0]) return 0;
  { long long a = ahoraLocal(); if (a && busqPrimerDia[k] && busqPrimerDia[k] < (long)(a / 86400)) return 0; }   // 2.0.4: noticia de otro día: no sale
  return formaNoticia(busq[k].texto).paginas;
}
void dibujarTitular(const char* titulo, const Titular& t, int sub, bool parpadea);
void dibujarBusq(int k, int sub) { dibujarTitular(tituloBusq(k), busq[k], sub, k == 0); }
// 2.0.44 (pedido suyo): novedades de las vías Pasto–Tumaco y Cali–Popayán–Pasto. Primero las de la tabla
// oficial (Policía), las graves con el título parpadeando; al final la noticia de las últimas 24 h (con *).
// Sin novedades, la pantalla no sale.
int nItemsVias() { return nVias + (hayViaNoticia ? 1 : 0); }
const Titular& itemVia(int i) { return i < nVias ? vias[i].t : viaNoticia; }
int paginasVias() { int t = 0; for (int i = 0; i < nItemsVias(); i++) t += formaNoticia(itemVia(i).texto).paginas; return t; }
void dibujarVias(int sub) {
  for (int i = 0; i < nItemsVias(); i++) {
    int p = formaNoticia(itemVia(i).texto).paginas;
    if (sub < p) { dibujarTitular("Vías", itemVia(i), sub, i < nVias && vias[i].grave); return; }
    sub -= p;
  }
}
bool faseParpadeo = false;                       // cambia cada 0,5 s (alertas y Última hora)
// ---------- Forma de un titular (noticias y última hora) ----------
// 1.8: se usa la letra más grande con la que el titular llena la pantalla sin renglones vacíos:
// titular corto = letra grande; mediano = normal; largo = chica (OLED) o dos pantallas
// repartidas por igual (nunca una palabra sola en la segunda).
FormaNoticia formaNoticia(const char* texto) {
  // 1.8: la letra más grande con la que el titular cabe entero en una pantalla (así la llena,
  // sin renglones vacíos). Si ni con la chica cabe, dos pantallas repartidas por igual.
  FormaNoticia F; char l[8][96]; int y0 = altoCab + 1, libre = H - 3 - y0;
  struct Op { const uint8_t* f; int alto; };
  Op opc[5]; int no = 0;
  // 2.0.45 (pedido suyo, 28-dic: la respuesta del reto salía en letra muy grande; «habíamos quedado en
  // unificar»): en las tres pantallas de 128x64 todos los textos (noticias, reto y su respuesta, textos
  // de la familia, vías, recordatorio) van con la misma letra, como ya iba la LCD desde la 2.0.35:
  // negrita en la OLED de 1,3" y la LCD; la delgada en la OLED de 0,96". Si no caben en una pantalla, en dos.
  // Las cifras grandes (temperatura, inflación, dólar...) no son textos y no cambian.
  if (TAM == 0) { const uint8_t* base = LETRA_PARRAFO_DELGADA ? F_DELGADA : F_TXT; opc[no++] = {base, altoLinea}; opc[no++] = {base, altoLinea}; }
  else if (TAM == 1) { opc[no++] = {F_GRANDE, 21}; opc[no++] = {u8g2_font_helvB12_tf, 15}; opc[no++] = {u8g2_font_helvB10_tf, 13}; opc[no++] = {F_TXT, altoLinea}; }
  else               { opc[no++] = {F_GRANDE, 30}; opc[no++] = {u8g2_font_helvB18_tf, 24}; opc[no++] = {F_NEG, altoLinea}; opc[no++] = {F_TXT, altoLinea}; }
  // Se elige, de mayor a menor: 1) la que llena la pantalla sin palabra sola abajo;
  // 2) la que la llena aunque quede una; 3) la primera en que cabe.
  int n[5], cab[5];
  for (int k = 0; k < no; k++) { fuente(opc[k].f); cab[k] = libre / opc[k].alto; n[k] = partirEquilibrado(texto, W - 4, medirUtf8, l, 8);
    bool viuda = n[k] > 1 && !strchr(l[n[k] - 1], ' '); if (viuda) n[k] = -n[k]; }   // negativo = deja palabra sola
  int elegida = -1;
  for (int pasada = 0; pasada < 3 && elegida < 0; pasada++)
    for (int k = 0; k < no && elegida < 0; k++) {
      int m = n[k] < 0 ? -n[k] : n[k]; bool viuda = n[k] < 0, llena = m >= cab[k] - 1;
      if (m > cab[k]) continue;
      bool chica = k == no - 1 && TAM == 0;           // la letra chica (la última) solo si ninguna otra sirve
      if ((pasada == 0 && llena && !viuda && !chica) || (pasada == 1 && llena && !chica) || pasada == 2) elegida = k;
    }
  if (elegida >= 0) { F.f = opc[elegida].f; F.alto = opc[elegida].alto; F.lineas = cab[elegida]; F.paginas = 1; return F; }
  F.f = (TAM == 0 && LETRA_PARRAFO_DELGADA) ? F_DELGADA : F_TXT; F.alto = altoLinea; F.lineas = libre / F.alto; F.paginas = 2; return F;
}
// ---------- Pantalla de alerta (fija mientras dure la advertencia) ----------
void dibujarAlerta(int sub) {
  bool fuerte = aviso.nivel == SIS_FUERTE;
#if ES_COLOR
  uint16_t base = fuerte ? ALERTA_FONDO : RGB565(0x8A, 0x5A, 0x00);
#else
  uint16_t base = 1;
#endif
  uint16_t fondo, tinta;
  if (fuerte) coloresAlerta(base, fondo, tinta);              // el sismo fuerte parpadea
  else { fondo = base; tinta = ES_COLOR ? COL.texto : 0; }
  limpiar(fondo);
  fuente(F_NEG);
  int y = altoLinea;
  textoCentro(y, fuerte ? "¡SISMO FUERTE CERCA!" : "Sismo en la región", tinta); y += altoLinea + 2;
  char l[96];
  snprintf(l, sizeof(l), "M%.1f a %.0f km al %s", aviso.ev.mag, aviso.ev.distKm, aviso.ev.rumbo ? aviso.ev.rumbo : "");
  fuente(F_TXT); textoCentro(y, l, tinta); y += altoLinea;
  const char* consejo[] = {
    fuerte ? "Si lo sintió fuerte: vaya YA a zona alta, sin esperar al aparato."
           : "Si lo sintió fuerte, aléjese de la costa hacia zona alta.",
    "Tumaco tiene riesgo de tsunami. Siga UNGRD, DIMAR y su alcaldía.",
    "Este aviso llega minutos después: NO es alerta temprana.",
    "Botón = silenciar"
  };
  if (TAM == 0) {                       // en la OLED, los consejos se turnan
    int k = sub % 4;
    char lin[3][96]; int n = partirLineas(consejo[k], W - 4, medirUtf8, lin, 3);
    for (int i = 0; i < n; i++) { textoCentro(y, lin[i], tinta); y += altoLinea; }
  } else {
    char lin[3][96];
    for (int k = 0; k < 4 && y < H - 4; k++) {
      int n = partirLineas(consejo[k], W - 8, medirUtf8, lin, 3);
      for (int i = 0; i < n && y < H - 2; i++) { textoCentro(y, lin[i], tinta); y += altoLinea; }
      y += 3;
    }
  }
}


// ---------- Parpadeo de las alertas ----------
void coloresAlerta(uint16_t fondoNormal, uint16_t& fondo, uint16_t& tinta) {
#if ES_COLOR
  fondo = fondoNormal; tinta = COL.texto;
  if (parpadeoPermitido() && faseParpadeo) { fondo = COL.texto; tinta = fondoNormal; }
#else
  (void)fondoNormal;
  fondo = 1; tinta = 0;                          // la OLED invierte: fondo encendido
  if (parpadeoPermitido() && faseParpadeo) { fondo = 0; tinta = 1; }
#endif
}

// ---------- 2.0.1: forma de un aviso para que quepa entero en una pantalla ----------
// 2.0.2: FormaAviso se movió arriba, junto a FormaNoticia (el IDE pone los prototipos antes)
// ¿Cuántas líneas ocupa s con la letra f? (16 = no cabe ni en 16)
static int lineasCon(const char* s, const uint8_t* f) {
  if (!s || !s[0]) return 0;
  fuente(f); char l[16][96]; return partirLineas(s, W - 6, medirUtf8, l, 16);
}
FormaAviso formaAviso(const char* t1, const char* t2, const char* t3) {
  (void)t1;
  struct Op { const uint8_t* f; int h; };
  Op opc[3]; int no = 0;
  // 2.0.29: en la 0,96 el texto del aviso va en letra delgada; en la 1,3 y la LCD siempre en negrita
  // (si no cabe en una pantalla, va en dos), sin achicarse a delgada
  if (TAM == 0 && LETRA_PARRAFO_DELGADA) { opc[no++] = {F_DELGADA, altoLinea}; opc[no++] = {F_DELGADA, 10}; opc[no++] = {u8g2_font_5x7_tf, 8}; }
  else if (TAM == 0) { opc[no++] = {F_TXT, altoLinea}; opc[no++] = {F_TXT, 10}; }
  else { opc[no++] = {F_TXT, altoLinea}; opc[no++] = {F_CHICA, TAM == 2 ? 16 : 10}; }
  int alto0 = altoLinea + (TAM == 0 ? 1 : 6);                    // título
  int libre = H - 3;
  int n2full = lineasCon(t2, F_NEG); if (n2full > 2) n2full = 2;
  FormaAviso A = {F_TXT, altoLinea, 0, n2full, 1, altoLinea};
  int pruebas2[3] = {n2full, n2full > 1 ? 1 : n2full, 0};       // fuente entera, en una línea, sin fuente
  for (int k = 0; k < no; k++)
    for (int j = 0; j < 3; j++) {
      int n2 = pruebas2[j]; int sep = n2 ? (TAM == 0 ? 0 : 4) : 0;
      int n3 = lineasCon(t3, opc[k].f);
      int alto = alto0 + n2 * altoLinea + sep + n3 * opc[k].h;
      if (alto <= libre) {
        A.f3 = opc[k].f; A.h3 = opc[k].h; A.l3 = n3 ? n3 : 1; A.n2 = n2; A.paginas = 1;
        int sobra = libre - alto; A.y0 = altoLinea - 1 + sobra / 2 + (TAM == 2 ? 4 : 0);
        return A;
      }
    }
  // ni con la letra más chica: dos páginas, sin la fuente, con la letra normal
  A.f3 = (TAM == 0 && LETRA_PARRAFO_DELGADA) ? F_DELGADA : F_TXT; A.h3 = altoLinea; A.n2 = 0; A.paginas = 2;
  A.l3 = (libre - alto0) / altoLinea; A.y0 = altoLinea - 1;
  return A;
}
// ---------- Alerta general: tsunami, puja muy alta, dólar, gol, Fórmula 1 ----------
// 2.0.22: gotas cayendo de una nube (y un rayo si es tormenta) mientras suena la melodía de lluvia
void dibujarLluviaAnimada(uint16_t fondo, uint16_t tinta) {
  uint32_t t = millis() - alerta.desde;
  bool tormenta = !strncmp(alerta.t1, "Tormenta", 8);
  int cx = W / 2, cy = H / 6 + (TAM == 0 ? 2 : 6), r = H / 9 + 1;      // nube: tres bultos y una base
  dsp.fillCircle(cx - r - r / 2, cy + r / 3, r * 3 / 4, tinta); dsp.fillCircle(cx, cy, r, tinta);
  dsp.fillCircle(cx + r + r / 2, cy + r / 3, r * 3 / 4, tinta);
  dsp.fillRect(cx - 2 * r, cy + r / 3, 4 * r, r * 3 / 4 + 1, tinta);
  fuente(F_TXT); int y0 = cy + r + 3, y1 = H - altoLinea - 3;          // zona de las gotas, sobre el letrero (no lo tocan)
  int nG = TAM == 0 ? 18 : 34, largo = TAM == 0 ? 3 : 7;
  for (int i = 0; i < nG; i++) {
    int x = 4 + (i * 53 + 17) % (W - 8);
    uint32_t vel = (uint32_t)(H * (70 + (i * 29) % 50)) / 64;          // pixeles por segundo, distinta para cada gota
    int y = y0 + (int)((t * vel / 1000 + i * 37) % (uint32_t)(y1 - y0));
    dsp.drawFastVLine(x, y, largo, tinta);
    if (y + largo >= y1) { y = y1 - largo; dsp.drawFastHLine(x - 1, y1, 3, tinta); } // salpica al llegar abajo
  }
  if (tormenta && (t % 1400) < 140) {                                   // rayo: zigzag corto cada 1,4 s
    int bx = cx + r / 2, by = cy + r;
    dsp.drawLine(bx, by, bx - 4, by + H / 6, tinta); dsp.drawLine(bx - 4, by + H / 6, bx + 2, by + H / 6, tinta);
    dsp.drawLine(bx + 2, by + H / 6, bx - 3, by + H / 3, tinta);
  }
  fuente(F_TXT); textoCentro(H - 2, alerta.t1, tinta);                 // el nombre del aviso abajo (nunca sola la pantalla)
}
// 2.0.24 (26-dic, pedido suyo): confeti para los triunfos colombianos. Papelitos de tamaños
// distintos que caen meciéndose de lado a lado; el nombre del aviso va abajo.
void dibujarConfeti(uint16_t fondo, uint16_t tinta) {
  uint32_t t = millis() - alerta.desde;
  fuente(F_TXT); int yMax = H - altoLinea - 3;
  int n = TAM == 0 ? 36 : 70;
#if ES_COLOR
  static const uint16_t COLS[5] = {RGB565(0xFF, 0xD2, 0x00), RGB565(0x00, 0x38, 0xA8), RGB565(0xCE, 0x11, 0x26), RGB565(0xFF, 0xFF, 0xFF), RGB565(0x2E, 0xCC, 0x71)};
#endif
  for (int i = 0; i < n; i++) {
    uint32_t vel = (uint32_t)(H * (35 + (i * 17) % 40)) / 64;           // pixeles por segundo
    int y = (int)((t * vel / 1000 + i * 41) % (uint32_t)(yMax + 6)) - 4;
    float fase = (t / 1000.0f) * (2.0f + (i % 5) * 0.6f) + i;
    int x = 3 + (i * 47 + 13) % (W - 6) + (int)(sinf(fase) * (TAM == 0 ? 3 : 6));
    int lado = TAM == 0 ? 1 + (i % 3) : 2 + (i % 3);
    if (y < 0 || y + lado > yMax) continue;
    uint16_t c = tinta;
#if ES_COLOR
    c = COLS[i % 5];
#endif
    if ((i + (int)(t / 250)) % 3 == 0) dsp.drawFastHLine(x, y + lado / 2, lado + 1, c);   // papelito de canto, gira
    else dsp.fillRect(x, y, lado, lado, c);
  }
  textoCentro(H - 2, alerta.t1, tinta);
}
void dibujarAlertaGeneral() {
  uint16_t base;
  switch (alerta.tipo) {
    case AL_TSUNAMI: base = ALERTA_FONDO; break;
#if ES_COLOR
    case AL_PUJA:  base = RGB565(0x1F, 0x4E, 0x8C); break;
    case AL_DOLAR: base = alerta.dir > 0 ? RGB565(0x9C, 0x2A, 0x66) : RGB565(0x0E, 0x6E, 0x66); break;   // rosado / turquesa
    case AL_CLIMA: base = RGB565(0x8A, 0x5A, 0x00); break;                                                // ámbar
    case AL_F1:    base = RGB565(0x5B, 0x2A, 0x8C); break;                                                // morado
    case AL_NOTICIA: base = RGB565(0x24, 0x3A, 0x7A); break;                                              // azul oscuro: noticias
    default:       base = RGB565(0x1E, 0x6B, 0x3A); break;     // gol
#else
    default: base = 1; break;
#endif
  }
  uint16_t fondo, tinta; coloresAlerta(base, fondo, tinta);
  limpiar(fondo);
  if (lluviaAnimando()) { if (alerta.tipo == AL_TRIUNFO) dibujarConfeti(fondo, tinta); else dibujarLluviaAnimada(fondo, tinta); return; }   // 2.0.22 y 2.0.24
  if (alerta.tipo == AL_HORA) {                   // 2.0.32 (pedido suyo): la hora en punto, en letra grande
    // t1 = "Son las 3:00 p. m." -> arriba "Son las", al centro "3:00" lo más grande que quepa,
    // debajo "p. m." y, si queda sitio, el villancico que suena
    char pre[16] = "", hh[8] = "", ap[12] = ""; const char* q = alerta.t1; size_t k = 0;
    while (*q && !(*q >= '0' && *q <= '9') && k + 1 < sizeof(pre)) pre[k++] = *q++;
    while (k > 0 && pre[k - 1] == ' ') k--; pre[k] = 0;
    k = 0; while (*q && *q != ' ' && k + 1 < sizeof(hh)) hh[k++] = *q++; hh[k] = 0;
    while (*q == ' ') q++; strlcpy(ap, q, sizeof(ap));
    const uint8_t* cand[] = {F_RELOJ, F_ENORME, F_GRANDE, F_NEG};
    fuente(F_NEG); int aT = u8f.getFontAscent();
    const uint8_t* fg = F_NEG;
    for (auto f : cand) { fuente(f); if (ancho(hh) <= W - 6 && u8f.getFontAscent() + 2 * (aT + 3) <= H - 2) { fg = f; break; } }
    fuente(fg); int aG = u8f.getFontAscent(), bloque = aT + 3 + aG + 3 + aT;
    int y = (H - bloque) / 2 + aT; if (y < aT + 1) y = aT + 1;
    fuente(F_NEG); textoCentro(y, pre, tinta);
    y += 3 + aG; fuente(fg); textoCentro(y, hh, tinta);
    y += 3 + aT; fuente(F_NEG); textoCentro(y, ap, tinta);
    if (alerta.t3[0] && y + aT + 2 <= H - 1) { char nm[48]; strlcpy(nm, alerta.t3, sizeof(nm)); fuente(F_TXT); recortarAncho(nm, W - 4); textoCentro(y + aT + 2, nm, tinta); }
    return;
  }
  if (alerta.tipo == AL_NOTICIA) {                // 1.4: el titular a pantalla completa
    // 1.4: el título va entero a la izquierda; la fuente, a la derecha solo en el espacio que
    // sobra (recortada o fuera), para que nunca se monten una sobre la otra
    fuente(F_TIT); int y = altoCab - 3;
    // (pedido del dueño: mientras sale el titular, en la barra solo va el título)
    char t1[40]; strlcpy(t1, alerta.t1, sizeof(t1));
    recortarAncho(t1, W - 4);
    texto(2, y, t1, tinta);
    dsp.drawFastHLine(0, altoCab - 1, W, tinta);
    FormaNoticia F = formaNoticia(alerta.t3); fuente(F.f); char l[16][96];
    // 2.0.1: si el titular no cabe en una pantalla, sus dos mitades se turnan cada 4 s (nunca cortado)
    int n = partirEquilibrado(alerta.t3, W - 4, medirUtf8, l, F.lineas * F.paginas);
    int pag = F.paginas > 1 ? (int)((millis() / 4000UL) % 2) : 0, por = F.paginas > 1 ? (n + 1) / 2 : n;
    int desde = pag * por, hasta = desde + por; if (hasta > n) hasta = n;
    y = altoCab + F.alto - 1;
    if (F.paginas == 1 && hasta - desde < F.lineas) y += (F.lineas - (hasta - desde)) * F.alto / 2;   // 1.4: titular corto, centrado (en dos páginas, arriba)
    for (int i = desde; i < hasta; i++) { texto(2, y, l[i], tinta); y += F.alto; }
    if (F.paginas > 1) marcarPaginas(pag, 2);
    return;
  }
  // 2.0.1 (pedido suyo: «Once Caldas campeón de la…» salía cortado): el aviso sale ENTERO.
  // Se prueba, de mejor a peor: todo en letra normal; la fuente (quién lo dice) en una sola
  // línea; sin la fuente; letra más chica; y si ni así cabe, dos páginas que se turnan cada
  // 4 segundos (con sus puntos abajo). Nunca se corta una palabra ni una frase.
  FormaAviso A = formaAviso(alerta.t1, alerta.t2, alerta.t3);
  int pag = A.paginas > 1 ? (int)((millis() / 4000UL) % A.paginas) : 0;
  int y = A.y0;
  fuente(F_NEG); if (ancho(alerta.t1) > W - 2) fuente(F_TXT);    // título largo: letra normal para que quepa
  textoCentro(y, alerta.t1, tinta); y += altoLinea + (TAM == 0 ? 1 : 6);
  char lin[16][96];
  if (A.n2 > 0) { fuente(F_NEG); int n = partirLineas(alerta.t2, W - 6, medirUtf8, lin, A.n2);
                  for (int i = 0; i < n; i++) { textoCentro(y, lin[i], tinta); y += altoLinea; } y += (TAM == 0 ? 0 : 4); }
  if (alerta.t3[0]) {
    fuente(A.f3); int n = partirEquilibrado(alerta.t3, W - 6, medirUtf8, lin, A.l3 * A.paginas);
    int por = A.paginas > 1 ? (n + 1) / 2 : n, desde = pag * por, hasta = desde + por; if (hasta > n) hasta = n;
    y += A.h3 - altoLinea;
    for (int i = desde; i < hasta; i++) { textoCentro(y, lin[i], tinta); y += A.h3; }
  }
  if (A.paginas > 1) marcarPaginas(pag, A.paginas);
}

// ---------- Dólar del día con gráfico ----------
// Hoy en vivo (Yahoo, cada 15 min) o, si no hay, la TRM de los últimos 15 días hábiles.
bool dolarEnVivo() { return dolar.n >= 2 && !isnan(dolar.precio) && !datoViejo(ahoraLocal(), fDolar.cuando, 60); }
void dibujarDolar() {
  bool vivo = dolarEnVivo();
  int top = cabecera(vivo ? "Dólar hoy" : "TRM 15 días", COL.verde, horaCab ? horaCab : horaTxt);
  const float* serie; int n; float refLinea, actual, varPct;
  if (vivo) { serie = dolar.serie; n = dolar.n; refLinea = dolar.cierreAnt; actual = dolar.precio; varPct = dolar.var; }
  else if (nTrmSerie >= 2) {
    serie = trmSerie; n = nTrmSerie; refLinea = NAN; actual = trm;
    varPct = (!isnan(trm) && !isnan(trmAnterior) && trmAnterior > 0) ? (trm / trmAnterior - 1.0f) * 100.0f : NAN;
  } else { int y = top + altoLinea; texto(2, y, "Cargando dólar...", COL.tenue); return; }
  int t = tendenciaVar(varPct);
  char v[24], e[16];
  fmtNum(actual, 2, v, sizeof(v)); conPesos(v, sizeof(v)); pctSin(varPct, e, sizeof(e));
  // renglón de arriba: valor grande, flecha y porcentaje
  int y = top + altoLinea + (TAM == 2 ? 14 : 1);
  fuente(TAM == 2 ? F_GRANDE : F_NEG);
  texto(2, y, v, COL.texto);
  fuente(F_TXT);
  int xe = W - 2 - ancho(e);
  textoDer(W - 2, y, e, colorTend(t));
  flecha(xe - anchoFlecha(), y, t);
  // gráfico
  Escala es; es.mn = 0; es.mx = 1;
  if (!escalaSerie(serie, n, refLinea, es)) return;
  fuente(F_CHICA);
  char sMax[16], sMin[16]; fmtNum(es.mx, 0, sMax, sizeof(sMax)); fmtNum(es.mn, 0, sMin, sizeof(sMin));
  int anchoEt = ancho(sMax) > ancho(sMin) ? ancho(sMax) : ancho(sMin);
  int gArriba = y + (TAM == 2 ? 10 : 3), gAbajo = H - 3, gIzq = 1, gDer = W - anchoEt - 4;
  if (gAbajo - gArriba < 10) return;
  uint16_t cMarco = ES_COLOR ? COL.tenue : 1;
  dsp.drawFastVLine(gDer + 1, gArriba, gAbajo - gArriba + 1, cMarco);
  textoDer(W - 1, gArriba + 6, sMax, COL.tenue);
  textoDer(W - 1, gAbajo, sMin, COL.tenue);
  if (!isnan(refLinea)) {                                    // cierre de ayer: línea punteada
    int yr = yEnEscala(refLinea, es, gArriba, gAbajo);
    for (int x = gIzq; x < gDer; x += 4) dsp.drawPixel(x, yr, cMarco);
  }
  // los puntos de hoy ocupan el ancho proporcional a la jornada (8 a. m. a 1 p. m. de Nueva York ≈ 26 puntos de 15 min)
  int total = vivo ? (n > 27 ? n : 27) : n;
  int xAnt = -1, yAnt = -1;
  uint16_t cLinea = ES_COLOR ? (t < 0 ? COL.rojo : COL.verde) : 1;
  int nVer = (int)ceilf(n * revelado());             // 2.0.37 (pedido suyo): la línea se dibuja sola al entrar
  for (int i = 0; i < nVer; i++) {
    if (isnan(serie[i])) continue;
    int x = gIzq + (int)((long)(gDer - gIzq - 1) * i / (total > 1 ? total - 1 : 1));
    int yy = yEnEscala(serie[i], es, gArriba, gAbajo);
    if (xAnt >= 0) dsp.drawLine(xAnt, yAnt, x, yy, cLinea);
    if (TAM == 2 && xAnt >= 0) dsp.drawLine(xAnt, yAnt + 1, x, yy + 1, cLinea);   // más gruesa en la pantalla grande
    xAnt = x; yAnt = yy;
  }
  // 2.0.35 (pedido suyo): un punto que titila donde va el dólar ahora, como el de la marea
  if (xAnt >= 0) { pantallaAnimada = true; int r = TAM == 0 ? 3 : (TAM == 1 ? 4 : 6);
    if (faseAlarma) dsp.fillCircle(xAnt, yAnt, r, cLinea); else { dsp.fillCircle(xAnt, yAnt, r, COL.fondo); dsp.drawCircle(xAnt, yAnt, r, cLinea); } }
}

// ---------- Dólar de la semana (TRM de los últimos 7 días hábiles) ----------
// 1.4: siempre visible, también de noche: la TRM es oficial y cambia una vez al día.
void dibujarSemana() {
  int top = cabecera("Dólar semana", COL.verde, horaCab ? horaCab : horaTxt);
  int n = nTrmSerie > 7 ? 7 : nTrmSerie;
  if (n < 2) { int y = top + altoLinea; texto(2, y, "Cargando TRM...", COL.tenue); return; }
  const float* serie = trmSerie + (nTrmSerie - n);
  float primero = serie[0], actual = serie[n - 1];
  float varPct = (primero > 0) ? (actual / primero - 1.0f) * 100.0f : NAN;
  int t = tendenciaVar(varPct);
  char v[24], e[16];
  fmtNum(actual, 2, v, sizeof(v)); conPesos(v, sizeof(v)); pctSin(varPct, e, sizeof(e));
  int y = top + altoLinea + (TAM == 2 ? 14 : 0);
  fuente(TAM == 2 ? F_GRANDE : F_NEG); texto(2, y, v, COL.texto);
  fuente(F_TXT);
  int xe = W - 2 - ancho(e); textoDer(W - 2, y, e, colorTend(t)); flecha(xe - anchoFlecha(), y, t);
  Escala es; es.mn = 0; es.mx = 1;
  if (!escalaSerie(serie, n, NAN, es)) return;
  fuente(F_CHICA);
  char sMax[16], sMin[16]; fmtNum(es.mx, 0, sMax, sizeof(sMax)); fmtNum(es.mn, 0, sMin, sizeof(sMin));
  int anchoEt = ancho(sMax) > ancho(sMin) ? ancho(sMax) : ancho(sMin);
  int gArriba = y + (TAM == 2 ? 10 : 4), gAbajo = H - 4, gIzq = 2, gDer = W - anchoEt - 5;
  if (gAbajo - gArriba < 10) return;
  uint16_t cMarco = ES_COLOR ? COL.tenue : 1;
  dsp.drawFastVLine(gDer + 2, gArriba, gAbajo - gArriba + 1, cMarco);
  textoDer(W - 1, gArriba + 8, sMax, COL.tenue);
  textoDer(W - 1, gAbajo, sMin, COL.tenue);
  uint16_t cLinea = ES_COLOR ? (t < 0 ? COL.rojo : COL.verde) : 1;
  int xAnt = -1, yAnt = -1;
  int nVer = (int)ceilf(n * revelado()); if (nVer < 1) nVer = 1;   // 2.0.37: la línea avanza día por día al entrar
  for (int i = 0; i < nVer; i++) {
    int x = gIzq + (int)((long)(gDer - gIzq - 2) * i / (n - 1));
    int yy = yEnEscala(serie[i], es, gArriba, gAbajo);
    dsp.fillCircle(x, yy, TAM == 2 ? 3 : 1, cLinea);                 // un punto por día
    if (xAnt >= 0) { dsp.drawLine(xAnt, yAnt, x, yy, cLinea); if (!LINEA_SEMANA_DELGADA) dsp.drawLine(xAnt, yAnt + 1, x, yy + 1, cLinea); }   // 2.0.32: una sola línea en la LCD y, de prueba, en la OLED 0,96
    xAnt = x; yAnt = yy;
  }
  // 2.0.35 (pedido suyo): un punto que titila donde va hoy, como el de la marea
  if (xAnt >= 0) { pantallaAnimada = true; int r = TAM == 0 ? 3 : (TAM == 1 ? 4 : 6);
    if (faseAlarma) dsp.fillCircle(xAnt, yAnt, r, cLinea); else { dsp.fillCircle(xAnt, yAnt, r, COL.fondo); dsp.drawCircle(xAnt, yAnt, r, cLinea); } }
}

// ---------- Economía: tasa del Banco de la República e inflación ----------
void llenarEconomia() {
  filasLimpiar(); char v[24], e[16];
  // 1.4 (20-dic): la tasa sale del servicio web del Banco de la República; Ajustes es respaldo
  float tbr = !isnan(tasaBrOf) ? tasaBrOf : AJ.tasaBR;
  float tbrAnt = !isnan(tasaBrOf) ? (isnan(tasaBrOfAnt) ? tasaBrOf : tasaBrOfAnt) : AJ.tasaBRAnt;
  fmtNum(tbr, 2, v, sizeof(v)); strlcat(v, "%", sizeof(v));
  float d = tbr - tbrAnt;
  if (fabs(d) < 0.005f) strlcpy(e, "igual", sizeof(e));
  else { fmtNum(fabs(d), 2, e, sizeof(e)); strlcat(e, " pp", sizeof(e)); }
  int t = tendencia(tbr, tbrAnt, 0.01f);
  agregar(TAM == 0 ? "Tasa BanRep" : "Tasa Banco Rep.", v, COL.texto, e, COL.tenue); conTend(t);
  fmtNum(AJ.inflacion, 2, v, sizeof(v)); strlcat(v, "%", sizeof(v));
  t = tendencia(AJ.inflacion, AJ.inflacionAnt, 0.01f);
  { char mesI[16]; snprintf(mesI, sizeof(mesI), inflacionLeida ? "%s" : "%s*", AJ.inflacionMes.c_str());   // 2.0.1: * = guardado, sin leer hoy
    agregar(TAM == 0 ? "Inflación" : "Inflación año", v, COL.texto, mesI, COL.tenue); conTend(t, true); }   // inflación que sube es mala
  float real = ((1.0f + tbr / 100.0f) / (1.0f + AJ.inflacion / 100.0f) - 1.0f) * 100.0f;
  fmtNum(real, 2, v, sizeof(v)); strlcat(v, "%", sizeof(v));
  agregar("Tasa real", v, real >= 0 ? COL.verde : COL.rojo);
  // 1.4 (20-dic): usura, libranza y CDT salen de la Superfinanciera (datos.gov.co); lo de
  // Ajustes queda solo de respaldo si la consulta falla. Al lado va el mes o la fecha del dato.
  bool usOf = !isnan(usuraOf);
  fmtNum(usOf ? usuraOf : AJ.usura, 2, v, sizeof(v)); strlcat(v, "%", sizeof(v));     // tope de tarjetas
  agregar(TAM == 0 ? "Usura" : "Tasa de usura", v, COL.ambar, usOf ? usuraOfMes : AJ.usuraMes.c_str(), COL.tenue);
  // 1.4 (20-dic): interés bancario corriente de consumo (Superfinanciera), del que sale la usura
  if (!isnan(ibcOf)) { fmtNum(ibcOf, 2, v, sizeof(v)); strlcat(v, "%", sizeof(v)); agregar(TAM == 0 ? "Int. cte." : "Interés corriente", v, COL.texto, usuraOfMes, COL.tenue); }
  else {                                            // 1.8: sin el dato, sale de la usura (la ley la fija en 1,5 veces el interés corriente)
    float us = usOf ? usuraOf : AJ.usura;
    fmtNum(us / 1.5f, 2, v, sizeof(v)); strlcat(v, "%", sizeof(v));
    agregar(TAM == 0 ? "Int. cte." : "Interés corriente", v, COL.texto, usOf ? usuraOfMes : AJ.usuraMes.c_str(), COL.tenue);
  }
  if (!isnan(libOf)) {
    fmtNum(libOf, 2, v, sizeof(v)); strlcat(v, "%", sizeof(v));
    // en la OLED no cabe la fecha: al lado va de quién es (Pop. = Banco Popular, prom. = promedio de los bancos)
    if (TAM == 0) agregar(libEsPopular ? "Libr. Pop." : "Libr. prom.", v);
    else agregar(libEsPopular ? "Popular libranza" : "Libranza promedio", v, COL.texto, libFecha, COL.tenue);
  } else if (AJ.popLibranza > 0) { fmtNum(AJ.popLibranza, 2, v, sizeof(v)); strlcat(v, "%", sizeof(v)); agregar(TAM == 0 ? "Pop. libranza" : "Popular libranza", v, COL.texto, "Ajustes", COL.tenue); }
  if (!isnan(cdtOf)) { fmtNum(cdtOf, 2, v, sizeof(v)); strlcat(v, "%", sizeof(v)); { if (TAM == 0) agregar("CDT Pop.", v, COL.verde); else agregar("Popular CDT 1 año", v, COL.verde, cdtFecha, COL.tenue); } }
  else if (AJ.popCdt > 0) { fmtNum(AJ.popCdt, 2, v, sizeof(v)); strlcat(v, "%", sizeof(v)); agregar(TAM == 0 ? "Pop. CDT" : "Popular CDT", v, COL.verde, "Ajustes", COL.tenue); }
  // 2.0.43 (pedido suyo): después del CDT, el crédito de vivienda y el agropecuario (si hay dato)
  if (!isnan(vivOf)) { fmtNum(vivOf, 2, v, sizeof(v)); strlcat(v, "%", sizeof(v)); agregar(TAM == 0 ? "Vivienda" : "Crédito vivienda", v, COL.texto, TAM == 0 ? "" : vivFecha, COL.tenue); }
  if (!isnan(agroOf)) { fmtNum(agroOf, 2, v, sizeof(v)); strlcat(v, "%", sizeof(v)); agregar(TAM == 0 ? "Agro" : "Crédito agropecuario", v, COL.texto, TAM == 0 ? "" : agroFecha, COL.tenue); }
  // 1.4: desempleo nacional del DANE; subir es malo. 2.0.43 (pedido suyo): al final de todo
  num(desempleoAhora(), 1, v, sizeof(v)); strlcat(v, "%", sizeof(v));
  t = tendencia(desempleoAhora(), desempleoAntes(), 0.05f);
  agregar("Desempleo", v, COL.texto, desempleoMes(), COL.tenue); conTend(t, true);
}

// ---------- Luna y marea ----------
// ---------- 2.0 (23-dic): la marea como una onda, con un punto en el nivel de ahora ----------
// La curva une las pleamares y bajamares con media onda de coseno (como se calcula a mano la
// marea entre dos extremos). Ventana: 4 h atrás y 8 h adelante; el punto late cada medio segundo.
uint32_t faseOnda = 0;
// Altura estimada a una hora (segundos locales). Entre dos extremos guardados, media onda de coseno.
// 2.0.45 (falla que él vio: la curva no arrancaba desde el borde izquierdo): antes del primer extremo y
// después del último se siguen suponiendo pleamares y bajamares alternadas con el mismo intervalo y las
// mismas alturas (la marea de Tumaco es semidiurna), las que hagan falta (hasta 4), así la curva llena
// la ventana de borde a borde a cualquier hora.
float alturaMareaEn(long long t) {
  if (nMareas < 2) return NAN;
  for (int i = 0; i < nMareas - 1; i++) {
    long long s0 = mareas[i].seg, s1 = mareas[i + 1].seg; float h0 = mareas[i].altura, h1 = mareas[i + 1].altura;
    if (t >= s0 && t <= s1 && s1 > s0) { float f = (float)(t - s0) / (float)(s1 - s0); return h0 + (h1 - h0) * (1 - cosf(3.14159f * f)) / 2; }
  }
  bool antes = t < mareas[0].seg;
  const Extremo& A = antes ? mareas[0] : mareas[nMareas - 1];      // el extremo guardado del borde
  const Extremo& B = antes ? mareas[1] : mareas[nMareas - 2];      // su vecino (el otro tipo)
  long long T = antes ? (B.seg - A.seg) : (A.seg - B.seg); if (T <= 0) return NAN;
  long long d = antes ? (A.seg - t) : (t - A.seg);
  long k = (long)(d / T) + 1; if (k > 4) return NAN;                // tramos supuestos desde el borde
  // extremo j (0 = A): alturas alternadas A, B, A, B...
  float hCerca = ((k - 1) % 2 == 0) ? A.altura : B.altura, hLejos = (k % 2 == 0) ? A.altura : B.altura;
  long long sCerca = antes ? A.seg - (k - 1) * T : A.seg + (k - 1) * T;
  float f = (float)(antes ? (sCerca - t) : (t - sCerca)) / (float)T;   // 0 en el cercano, 1 en el lejano
  return hCerca + (hLejos - hCerca) * (1 - cosf(3.14159f * f)) / 2;
}
bool hayOnda() { long long a = ahoraLocal(); return a && !isnan(alturaMareaEn(a)); }
void dibujarOnda() {
  pantallaAnimada = true;
  int top = cabecera(TAM == 0 ? "Marea ahora" : "La marea ahora", COL.morado, horaCab ? horaCab : horaTxt);
  long long a = ahoraLocal(); float hNow = alturaMareaEn(a);
  if (isnan(hNow)) { texto(2, top + altoLinea, "Cargando marea...", COL.tenue); return; }
  bool sube = alturaMareaEn(a + 600) > hNow;
  int prox = -1; for (int i = 0; i < nMareas; i++) if (mareas[i].seg > a) { prox = i; break; }
  char l[40], hm[10], al[12];
  fmtNum(hNow, 2, al, sizeof(al));
  fuente(F_TXT); int y1 = top + (TAM == 0 ? 9 : altoLinea);
  // arriba: la altura de ahora con su flecha (sube o baja) y la próxima pleamar o bajamar
  snprintf(l, sizeof(l), "%s m", al); texto(2, y1, l, sube ? COL.azul : COL.ambar);
  flecha(2 + ancho(l) + 3, y1, sube ? 1 : -1, sube ? COL.azul : COL.ambar, sube ? COL.azul : COL.ambar);
  if (prox >= 0) {
    horaDe(mareas[prox].seg, hm, sizeof(hm));
    snprintf(l, sizeof(l), "%s %s", mareas[prox].alta ? "Pleamar" : "Bajamar", hm);
    textoDer(W - 2, y1, l, COL.tenue);
  }
  // la curva
  const long long antes = 4 * 3600LL, despues = 8 * 3600LL;
  // 2.0.46: los valles de las olitas no pisan el texto de abajo («ahora», «Picado 0,9 m»): el fondo de la
  // curva queda sobre la letra chica, con el espacio de la ola más grande que se dibuja
  int ampMax = TAM == 0 ? 4 : 6;
  fuente(F_CHICA); int yTxt = H - (TAM == 0 ? 2 : 4) - u8f.getFontAscent() - 2;
  int x0 = 2, x1 = W - 3, yT = y1 + (TAM == 0 ? 5 : 8) + ampMax, yB = yTxt - (ampMax * 2) / 5 - 1;
  float mn = 99, mx = -99;
  for (int x = x0; x <= x1; x++) { float h = alturaMareaEn(a - antes + (antes + despues) * (x - x0) / (x1 - x0)); if (!isnan(h)) { if (h < mn) mn = h; if (h > mx) mx = h; } }
  if (mx - mn < 0.5f) { float c = (mx + mn) / 2; mn = c - 0.25f; mx = c + 0.25f; }
  auto yDe = [&](float h) { return yB - (int)((h - mn) / (mx - mn) * (yB - yT) + 0.5f); };
  uint16_t cOnda = ES_COLOR ? COL.azul : 1;
  // 2.0.1 (pedido suyo): el estado del mar se ve en la curva. Con la ola del pronóstico marino
  // (Open-Meteo Marine, primer punto de la costa): calma = curva lisa; picado = rizos chicos;
  // oleaje = crestas; mar de leva = crestas grandes. Las crestas corren cada medio segundo.
  // 2.0.42: el punto de la costa con la ola más alta ahora (antes solo Bocagrande, que casi siempre
  // daba calma); en calma, una onda larga y suave que se mueve despacio (antes la curva quieta)
  int kM = puntoMarRep(); const PuntoMar& pm = mar[kM < 0 ? 0 : kM];
  int est = estadoMarOnda(pm.ola, nivelMar(pm.ola, pm.fondo, pm.periodo));
  int amp = est == 3 ? (TAM == 0 ? 4 : 6) : est == 2 ? (TAM == 0 ? 3 : 4) : est == 1 ? 2 : 1;
  int lam = est == 1 ? 6 : (est == 2 ? 12 : (est == 3 ? 16 : 26));
  int yPrev = -1;
  for (int x = x0; x <= x1; x++) {
    float h = alturaMareaEn(a - antes + (antes + despues) * (x - x0) / (x1 - x0)); if (isnan(h)) { yPrev = -1; continue; }
    int y = yDe(h);
    if (amp && est >= 0) { float fz = 2 * PI_L * (x + (est == 0 ? (int)(faseOnda % lam) : (int)(faseOnda % lam) * (lam / 3 + 1))) / lam; float o = sinf(fz);
               if (est >= 2) o = o > 0 ? o * o : -0.4f * o * o;           // crestas puntudas, valles suaves
               y -= (int)lroundf(amp * o); if (y < yT - ampMax) y = yT - ampMax; if (y > yTxt) y = yTxt; }
    if (yPrev >= 0) dsp.drawLine(x - 1, yPrev, x, y, cOnda); else dsp.drawPixel(x, y, cOnda);
    if (ES_COLOR) dsp.drawFastVLine(x, y + 1, yB - y, RGB565(0x2A, 0x45, 0x66));   // agua debajo, suave
    // 2.0.42: sin el punteado de antes en la OLED y la LCD (se veían «bolitas»)
    yPrev = y;
  }
  // el punto de ahora (late) y su línea
  int xN = x0 + (int)((x1 - x0) * antes / (antes + despues)), yN = yDe(hNow);
  for (int yy = yT; yy <= yB; yy += 2) dsp.drawPixel(xN, yy, COL.tenue);
  int r = (TAM == 0 ? 4 : 6) + ((faseOnda & 1) ? 1 : 0);
  dsp.fillCircle(xN, yN, r, COL.fondo); dsp.fillCircle(xN, yN, r - 1, sube ? COL.azul : COL.ambar);
  if (!ES_COLOR && (faseOnda & 1)) dsp.drawCircle(xN, yN, r, 1);
  // horas abajo
  // abajo: «ahora» bajo el punto; a los lados, la hora de los bordes
  fuente(F_CHICA); int yH = H - (TAM == 0 ? 2 : 4);
  int wA = ancho("ahora"), xA = xN - wA / 2; if (xA < x0) xA = x0;
  texto(xA, yH, "ahora", COL.texto);
  // a la derecha: el estado del mar con la altura de la ola («Picado 0,8 m»); si no hay dato
  // del mar, la hora del borde como antes. «Somero» = mar en calma con la marea muy baja.
  if (est >= 0) {
    bool baja = (hNow - mn) < 0.2f * (mx - mn);
    const char* pal = est == 3 ? "LEVA" : est == 2 ? "Oleaje" : est == 1 ? "Picado" : (baja ? "Somero" : "Calma");
    char ol[12]; fmtNum(pm.ola, 1, ol, sizeof(ol)); snprintf(l, sizeof(l), "%s %s m", pal, ol);
    if (W - 2 - ancho(l) <= xA + wA + 3) snprintf(l, sizeof(l), "%s", pal);
    uint16_t cE = est == 3 ? COL.rojo : est == 2 ? COL.ambar : (est == 1 ? COL.texto : COL.verde);
    if (est == 3) textoParpadeo(W - 2 - ancho(l), yH, l, cE); else textoDer(W - 2, yH, l, cE);
  } else { horaDe(a + despues, hm, sizeof(hm)); if (W - 2 - ancho(hm) > xA + wA + 4) textoDer(W - 2, yH, hm, COL.tenue); }
}
// 2.0.42 (pedido suyo): pantalla de la ola de ahora. A la izquierda, la ola dibujada y en
// movimiento según el oleaje del modelo (Open-Meteo Marine, no oficial: lleva asterisco): en
// calma, una onda larga y suave que se mueve despacio; picado, olitas cortas y puntudas; olas
// altas, crestas grandes; mar de leva, crestas muy grandes que rompen. A la derecha: la altura,
// el estado, el tipo de ola que llega (de fondo o de viento) y cada cuánto llega (período).
// Se toma el punto de la costa con la ola más alta ahora.
void dibujarOlas() {
  pantallaAnimada = true;
  int top = cabecera(TAM == 0 ? "Olas ahora" : "Las olas ahora", COL.azul, horaCab ? horaCab : horaTxt);
  int k = puntoMarRep();
  if (k < 0) { texto(2, top + altoLinea, "Cargando el mar...", COL.tenue); return; }
  const PuntoMar& pm = mar[k];
  int niv = nivelMar(pm.ola, pm.fondo, pm.periodo), est = estadoMarOnda(pm.ola, niv);
  float viento = (!isnan(pm.fondo) && pm.ola > pm.fondo) ? sqrtf(pm.ola * pm.ola - pm.fondo * pm.fondo) : NAN;
  bool deFondo = !isnan(pm.fondo) && (isnan(viento) || pm.fondo >= viento);
  char o[12], l1[16], l3[20], l4[24];
  fmtNum(pm.ola, 1, o, sizeof(o)); snprintf(l1, sizeof(l1), "%s m", o);
  const char* pal = est == 3 ? (TAM == 0 ? "LEVA" : "MAR DE LEVA") : est == 2 ? "Altas" : est == 1 ? "Picado" : "Calma";
  snprintf(l3, sizeof(l3), "%s", deFondo ? (TAM == 0 ? "De fondo" : "Mar de fondo") : (TAM == 0 ? "De viento" : "Olas de viento"));
  if (!isnan(pm.periodo)) snprintf(l4, sizeof(l4), "cada %.0f s", pm.periodo); else l4[0] = 0;
  // la columna de la derecha
  fuente(F_GRANDE); int wC = ancho(l1); fuente(F_TXT);
  if (ancho(pal) > wC) wC = ancho(pal); if (ancho(l3) > wC) wC = ancho(l3); if (ancho(l4) > wC) wC = ancho(l4);
  int xC = W - 2 - wC, dy = TAM == 0 ? 11 : altoLinea + 4;
  int y = top + (TAM == 0 ? 14 : 26);
  fuente(F_GRANDE); textoDer(W - 2, y, l1, COL.texto);
  fuente(F_TXT); y += dy;
  uint16_t cE = est == 3 ? COL.rojo : est == 2 ? COL.ambar : (est == 1 ? COL.texto : COL.verde);
  if (est == 3) textoParpadeo(W - 2 - ancho(pal), y, pal, cE); else textoDer(W - 2, y, pal, cE);
  y += dy; textoDer(W - 2, y, l3, COL.tenue);
  if (l4[0]) { y += dy; if (y <= H - 1) textoDer(W - 2, y, l4, COL.tenue); }
  // la ola, a la izquierda
  int x0 = 2, x1 = xC - (TAM == 0 ? 5 : 10), yA = top + 3, yB = H - 3;
  if (x1 - x0 < 20) return;
  int alto = yB - yA;
  int amp = est == 3 ? alto * 42 / 100 : est == 2 ? alto * 28 / 100 : est == 1 ? alto * 18 / 100 : alto * 12 / 100;   // 2.0.45: picado, olitas más visibles
  if (amp < 1) amp = 1;
  int lam = est == 3 ? (x1 - x0) * 7 / 10 : est == 2 ? (x1 - x0) / 2 : est == 1 ? (TAM == 0 ? 8 : 14) : (x1 - x0);
  if (lam < 6) lam = 6;
  int paso = est == 0 ? 1 : (lam / 6 + 1);                       // en calma se mueve despacio
  int yM = est <= 1 ? yA + (yB - yA) * 45 / 100 : yB - amp - (TAM == 0 ? 3 : 6);   // nivel medio del agua (en calma y picado, a media altura: 2.0.45, sin el hueco de arriba)
  uint16_t cO = ES_COLOR ? COL.azul : 1;
  int yPrev = -1;
  for (int x = x0; x <= x1; x++) {
    float fz = 2 * 3.14159f * (float)(x - x0 + (int)(faseOnda % 1000) * paso) / lam, s = sinf(fz), v;
    if (est >= 2) v = s > 0 ? s * s * s : -0.35f * s * s;       // crestas altas y puntudas, valles anchos
    else if (est == 1) { float f = fz / (2 * 3.14159f); f -= floorf(f); v = f < 0.5f ? 4 * f - 1 : 3 - 4 * f; }   // dientes cortos
    else v = s;                                                    // onda larga y suave
    int yy = yM - (int)lroundf(amp * v);
    if (yy < yA) yy = yA;
    if (yPrev >= 0) dsp.drawLine(x - 1, yPrev, x, yy, cO); else dsp.drawPixel(x, yy, cO);
    if (TAM > 0 || est >= 2) dsp.drawPixel(x, yy + 1, cO);         // la línea de la ola, más firme
    if (ES_COLOR) dsp.drawFastVLine(x, yy + 2, yB - yy - 1, RGB565(0x2A, 0x45, 0x66));
    else if ((x % 3) == 0) dsp.drawFastVLine(x, yy + 3, yB - yy - 2, 1);   // el agua: rayas finas
    yPrev = yy;
  }
  dsp.drawFastHLine(x0, yB, x1 - x0 + 1, cO);
}
void dibujarLunaMarea(int sub) {
  double edad = edadLuna(ahoraUTC());
  if (TAM == 0 && sub == 1) {                      // cacao según la fase (saber tradicional)
    int y = yCuerpo("Cacao y luna", COL.morado);
    linea(y, nombreFase(faseLuna(edad)), COL.ambar, F_NEG);
    parrafo(y, guiaTradicional(edad).cacao, 2, COL.texto);
    linea(y, "Tradición, no ciencia", COL.tenue, F_CHICA);
    return;
  }
  bool soloMarea = (TAM == 0 && sub == 2);
  int top = cabecera(soloMarea ? "Marea" : (TAM == 0 ? "Luna" : "Luna y marea"), COL.morado, horaTxt);
  char l[64]; int y;
  if (!soloMarea) {
    int r = (TAM == 0) ? 17 : (TAM == 1 ? 22 : 40);
    dibujarLuna(r + 3, top + r + 3, r, edad);
    int x = 2 * r + 9; y = top + altoLinea;
    fuente(F_NEG); char lin[2][96]; int n = partirLineas(nombreFase(faseLuna(edad)), W - x - 2, medirUtf8, lin, 2);
    for (int i = 0; i < n; i++) { texto(x, y, lin[i], COL.ambar); y += altoLinea; }
    fuente(F_TXT);
    snprintf(l, sizeof(l), "Luz %.0f%%", iluminacionLuna(edad) * 100); texto(x, y, l); y += altoLinea;
    double dl = diasHasta(edad, MES_SINODICO / 2.0), dn = diasHasta(edad, 0.0);
    if (dl < dn) snprintf(l, sizeof(l), "Llena en %.0f d", dl); else snprintf(l, sizeof(l), "Nueva en %.0f d", dn);
    texto(x, y, l, COL.tenue); y += altoLinea;
    if (y < top + 2 * r + altoLinea) y = top + 2 * r + altoLinea;
    if (AJ.alPuja && pleamarAlta(mareas, nMareas, ahoraLocal(), 24, AJ.pujaUmbral) >= 0) textoAlarma(3, y, "PUJA MUY ALTA HOY", COL.ambar);   // 1.9.9
    else texto(2, y, pujaOQuiebra(edad), COL.menta);
    y += altoLinea + 2;
    if (TAM == 0) return;
    fuente(F_NEG); texto(2, y, "Cacao:", COL.ambar); y += altoLinea;
    parrafo(y, guiaTradicional(edad).cacao, 2, COL.texto); y += 2;
  } else {                                        // en la OLED: puja o quiebra arriba, en letra chica
    y = top + altoLinea - 3;
    fuente(F_CHICA);
    if (AJ.alPuja && pleamarAlta(mareas, nMareas, ahoraLocal(), 24, AJ.pujaUmbral) >= 0) textoAlarma(3, y, "PUJA MUY ALTA HOY", COL.ambar);   // 1.4: sin montarse; 1.9.9: parpadea
    else texto(2, y, pujaOQuiebra(edad), COL.menta);
    fuente(F_TXT); y += altoLinea - 1;
  }
  if (nMareas == 0) { texto(2, y, fMarea.ok ? "Sin datos de marea" : "Cargando marea...", COL.tenue); return; }
  for (int i = 0; i < nMareas && y <= H - 2; i++) {
    char hm[10], al[12]; horaDe(mareas[i].seg, hm, sizeof(hm)); fmtNum(mareas[i].altura, 2, al, sizeof(al));
    long long d = mareas[i].seg / 86400 - ahoraLocal() / 86400;
    snprintf(l, sizeof(l), "%s %s%s", mareas[i].alta ? "Pleamar" : "Bajamar", hm, d > 0 ? (d == 1 ? (TAM == 0 ? " +1d" : " mañana") : " +2 d") : "");
    char al2[16]; snprintf(al2, sizeof(al2), "%s m", al);
    bool alta = mareas[i].alta && mareas[i].altura >= AJ.pujaUmbral;
    fila(y, l, al2, alta ? COL.ambar : (mareas[i].alta ? COL.azul : COL.tenue));
  }
}

// ---------- Guía de campo (saber tradicional) ----------
void dibujarGuia(int sub) {
  double edad = edadLuna(ahoraUTC());
  GuiaCampo g = guiaTradicional(edad);
  const char* tit[4] = {"Sembrar", "Podar", "Cosechar", "Pescar"};
  const char* txt[4] = {g.sembrar, g.podar, g.cosechar, g.pescar};
  int y = yCuerpo("Saber tradicional", COL.menta);
  if (TAM == 0) {                                  // 1.4 (20-dic): dos por pantalla, sin huecos: "Sembrar: texto..."
    y = altoCab + 10;
    for (int k = sub * 2; k < 4 && k < sub * 2 + 2; k++) {
      fuente(F_NEG); char et[16]; snprintf(et, sizeof(et), "%s:", tit[k]); texto(2, y, et, COL.menta); int wl = ancho(et) + 4;
      fuente(F_CHICA);
      // primera línea: las palabras que quepan al lado de la etiqueta; el resto, en la segunda
      char a[96] = "", prueba[96]; const char* q = txt[k]; const char* corte = q;
      while (*q) {
        const char* f = q; while (*f && *f != ' ') f++;
        snprintf(prueba, sizeof(prueba), "%s%s%.*s", a, a[0] ? " " : "", (int)(f - q), q);
        if (ancho(prueba) > W - 4 - wl) break;
        strlcpy(a, prueba, sizeof(a)); corte = f; q = f; while (*q == ' ') q++;
      }
      texto(2 + wl, y, a, COL.texto);
      while (*corte == ' ') corte++;
      if (*corte) { char l[1][96]; partirLineas(corte, W - 4, medirUtf8, l, 1); texto(2, y + 11, l[0], COL.texto); }
      y += 25;
    }
    return;
  }
  int porPag = 4;
  for (int k = sub * porPag; k < 4 && k < (sub + 1) * porPag; k++) {
    linea(y, tit[k], COL.menta, F_NEG);
    parrafo(y, txt[k], TAM == 0 ? 3 : 2, COL.texto);
    if (TAM == 2) y += 4;
  }
  if (TAM >= 1 && y <= H - 2) linea(y, "Tradición, no ciencia", COL.tenue, F_CHICA);
}

// ---------- Noticias ----------
// 1.4: la noticia más destacada de cada tema, a pantalla completa y en letra
// legible; si el titular no cabe, sigue en una segunda pantalla. La fuente va
// arriba a la derecha, en la franja del título.
// Elige la letra: la normal si el titular cabe en una pantalla; si no, la negrita
// chica (un renglón más); si aún no cabe, dos pantallas con la normal.
int paginasNoticia(int tema) {
  if (tema >= AJ.nTemas || nTitulares[tema] == 0) return 0;
  return formaNoticia(titulares[tema][0].texto).paginas;
}
void dibujarNoticia(int tema, int sub) {
  if (nTitulares[tema] == 0) {
    int top = cabecera(AJ.temas[tema].nombre, COL.rosa, horaCab ? horaCab : horaTxt);
    int y = top + altoLinea - 2; linea(y, "Buscando titulares...", COL.tenue); return;
  }
  dibujarTitular(AJ.temas[tema].nombre, titulares[tema][0], sub, false);
}
// Un titular a pantalla completa. parpadea = el título se invierte (Última hora).
void dibujarTitular(const char* titulo, const Titular& tt, int sub, bool parpadea) {
  const char* fte = tt.fuente;
  // 2.0.32 (falla que él vio en la LCD): la franja invertida la dibuja la misma cabecera, con la
  // misma letra que la franja normal. Antes se redibujaba siempre en negrita y, si la normal había
  // quedado en letra delgada (título largo con la fuente al lado), el título cambiaba de letra al parpadear.
  cabeceraInvertida = parpadea && faseParpadeo;
  int top = cabecera(titulo, COL.rosa, fte[0] ? fte : (horaCab ? horaCab : horaTxt));
  cabeceraInvertida = false;
  FormaNoticia F = formaNoticia(tt.texto);
  fuente(F.f); char l[8][96];
  int n = partirEquilibrado(tt.texto, W - 4, medirUtf8, l, 8);
  // 1.8: en dos pantallas, las líneas se reparten por igual (5 = 3 + 2, nunca 4 + 1)
  int porPag = F.paginas > 1 ? (n + F.paginas - 1) / F.paginas : F.lineas;
  if (porPag > F.lineas) porPag = F.lineas;
  int desde = sub * porPag, hasta = desde + porPag; if (hasta > n) hasta = n;
  int usadas = hasta - desde, alto = F.alto, libre = H - 3 - top;
  // 1.8: renglones seguidos (como mucho 3 px más separados) y el bloque centrado en el alto
  if (usadas > 0 && usadas * F.alto < libre) { alto = libre / usadas; if (alto > F.alto + 3) alto = F.alto + 3; }
  int y = top + (libre - usadas * alto) / 2 + alto - 2;
  // 2.0.1 (pedido suyo): en dos pantallas, las dos empiezan arriba, justo bajo el título
  if (F.paginas > 1) { alto = F.alto; y = top + alto - 1; }
  for (int i = desde; i < hasta; i++) { texto(2, y, l[i], COL.texto); y += alto; }
  if (F.paginas > 1) marcarPaginas(sub, F.paginas);
  lineasPag = usadas; capacidadPag = porPag > 0 ? porPag : F.lineas;   // 2.0.35: para el tiempo en pantalla
}

// ---------- 1.9 (22-dic): saludo y textos del día para la familia ----------
// El tablero va en la sala: saludo para todos según la hora, sin nombres. Los textos vienen de
// contenidos_familia.h (el mismo archivo de la matriz) y cambian cada día. Los consejos van en
// tono de recordatorio general, nunca como orden.
bool fechaHoy(struct tm& t) { time_t a = time(nullptr); if (a < 1700000000) return false; localtime_r(&a, &t); return true; }
int diaDelAnio() { struct tm t; return fechaHoy(t) ? t.tm_yday + (t.tm_year % 4) * 366 : 0; }   // cambia cada día y no repite el mismo día del año siguiente
// 2.0.1: saludo de la temporada o de la fecha especial de hoy, para el pie del saludo.
// Del 16 al 25 de diciembre, «¡Feliz Navidad!»; del 26 al 1 de enero, «¡Feliz Año Nuevo!»;
// otro día especial, «¡Feliz Día de la Madre!» y así. Devuelve false si hoy no hay nada.
bool mensajeTemporada(char* out, size_t n, bool* hoyEsElDia = nullptr) {
  out[0] = 0; if (hoyEsElDia) *hoyEsElDia = false;
  int y, m, d; long z; if (!hoyCivil(y, m, d, z)) return false;
  const char* e = fechaEspecial(y, m, d);
  if (e) {                                             // el día mismo: parpadea
    if (hoyEsElDia) *hoyEsElDia = true;
    if (e[0] == '\xC2') snprintf(out, n, "%s", e);    // ya trae «¡»
    else snprintf(out, n, "¡Feliz %s!", e);
    return true;
  }
  const char* f = festivoColombia(y, m, d);            // 2.0.3: un festivo sin saludo propio
  if (f) { if (hoyEsElDia) *hoyEsElDia = true; snprintf(out, n, "¡Feliz festivo!"); return true; }
  if (m == 12 && d >= 16 && d <= 24) { snprintf(out, n, "¡Feliz Navidad!"); return true; }   // la temporada, sin parpadear
  if ((m == 12 && d >= 26) || (m == 1 && d == 1)) { snprintf(out, n, "¡Feliz Año Nuevo!"); return true; }
  return false;
}
void dibujarSaludo() {
  struct tm t; int h = fechaHoy(t) ? t.tm_hour : 12;
  limpiar();
  const char* s = saludoFamilia(h);
  // 2.0.1/2.0.3 (pedido suyo): el pie lleva el saludo de la ocasión; el DÍA de la fecha especial
  // (Navidad, Día de la Mujer, del Hombre, Independencia, un festivo…) parpadea. Si no cabe en un
  // renglón, se usa letra más delgada y, si hace falta, dos renglones: nunca se corta.
  char temp[64]; bool hoyEs = false, hayTemp = mensajeTemporada(temp, sizeof(temp), &hoyEs);
  const char* nom = hayTemp ? temp : NOMBRE_TABLERO;
  const uint8_t* fPie = TAM == 0 ? F_CHICA : F_TXT; fuente(fPie);
  if (!hayTemp && ancho(nom) > W - 4) nom = "Tablero de Tumaco";              // 1.9.8: en negrita no cabe entero en 128 px
  if (ancho(nom) > W - 4) { fPie = TAM == 0 ? F_DELGADA : F_CHICA; fuente(fPie); }
  char pie[2][96]; int nPie = partirEquilibrado(nom, W - 4, medirUtf8, pie, 2);
  int hPie = TAM == 0 ? 10 : altoLinea;
  // el saludo, en la letra más grande con la que cabe (en dos renglones si el pie usa uno)
  const uint8_t* fs[] = {F_GRANDE, u8g2_font_helvB12_tf, u8g2_font_helvB10_tf, F_TXT};
  const int as[] = {TAM == 0 ? 17 : (TAM == 1 ? 21 : 30), 15, 13, altoLinea};
  char l[3][96]; int n = 0, k = 0;
  for (; k < 4; k++) { fuente(fs[k]); n = partirEquilibrado(s, W - 4, medirUtf8, l, 3);
    if (n <= 2 && n * as[k] + 4 + nPie * hPie <= H - 2) break; }
  if (k >= 4) k = 3;
  int alto = n * as[k] + 4 + nPie * hPie, y = (H - alto) / 2 + as[k] - 3;
  fuente(fs[k]);
  for (int i = 0; i < n; i++) { texto((W - ancho(l[i])) / 2, y, l[i], COL.ambar); y += as[k]; }
  y += 2; fuente(fPie);
  for (int i = 0; i < nPie; i++) {
    int x = (W - ancho(pie[i])) / 2;
    if (hayTemp && hoyEs) textoParpadeo(x, y, pie[i], COL.ambar);
    else texto(x, y, pie[i], hayTemp ? COL.ambar : COL.tenue);
    y += hPie;
  }
}
static const char* const TIT_FAMILIA[FAM_N] = {"Versículo del día", "¿Sabías que...?", "Efeméride", "Frase del día", "Pensamiento",
                                               "Historia de Tumaco", "Planta medicinal", "Salud en casa", "Las matas", "{M}", "", "Reto matemático"};
// Arma el texto del día de la categoría k. Devuelve false si no hay nada que mostrar.
// 1.9.3: ¿el texto cabe entero en las pantallas de un titular (una o dos)?
bool cabeEnPantallas(const char* tx) {
  FormaNoticia F = formaNoticia(tx); fuente(F.f); char l[8][96];
  int n = partirEquilibrado(tx, W - 4, medirUtf8, l, 8);
  return n < 8 && n <= F.lineas * F.paginas;
}
uint32_t semillaReto = 1;                          // 1.9.7: cambia cada vez que sale el reto
// 2.0.4 (pedido suyo): la respuesta del reto no sale enseguida sino PASOS_RESPUESTA pantallas después
#define PASOS_RESPUESTA 5
uint32_t semillaRespuesta = 0; bool respuestaPendiente = false; int pasosDesdeReto = 0;
// 2.0.5: los textos llevan {N}, {A}, {M} y {F}; aquí se cambian por los nombres de Ajustes
bool textoFamiliaBase(int k, Titular& t, char* titulo, size_t nt, int sub);
bool textoFamilia(int k, Titular& t, char* titulo, size_t nt, int sub = 0) {
  bool ok = textoFamiliaBase(k, t, titulo, nt, sub);
  { char b[sizeof(t.texto)]; snprintf(b, sizeof b, "%s", t.texto); conNombres(b, t.texto, sizeof(t.texto)); }
  { char b[64]; snprintf(b, sizeof b, "%s", titulo); conNombres(b, titulo, (int)nt); }
  return ok;
}
bool textoFamiliaBase(int k, Titular& t, char* titulo, size_t nt, int sub) {
  struct tm f; bool hayFecha = fechaHoy(f); int d = diaDelAnio();
  t.fuente[0] = 0; t.texto[0] = 0; snprintf(titulo, nt, "%s", k >= 0 && k < FAM_N ? TIT_FAMILIA[k] : "");
  switch (k) {
    case FAM_VERSICULO: {
      if (versoRedHoy() && cabeEnPantallas(versoRed)) { snprintf(t.texto, sizeof(t.texto), "%s", versoRed); if (TAM == 0) snprintf(titulo, nt, "Versículo"); break; }   // 1.9.3: el de bible-api.com
      const TextoFamilia& v = VERSICULOS[delDia(d, N_VERSICULOS)];
      snprintf(t.texto, sizeof(t.texto), "«%s» %s", v.texto, v.autor); if (TAM == 0) snprintf(titulo, nt, "Versículo"); break; }
    case FAM_DATO: snprintf(t.texto, sizeof(t.texto), "%s", DATOS_CURIOSOS[delDia(d, N_DATOS_CURIOSOS, 3)]); break;
    case FAM_EFEMERIDE: {
      if (!hayFecha) return false;
      // 1.9.2: primero la de Wikipedia en español (hechos del día); si no hay, la guardada en la placa
      if (efeWikiHoy()) { snprintf(titulo, nt, "Un día como hoy"); snprintf(t.texto, sizeof(t.texto), "%s", efeWiki); break; }
      int dif = 0, i = efemerideCercana(f.tm_mon + 1, f.tm_mday, dif); if (i < 0) return false;
      const Efemeride& e = EFEMERIDES[i];
      if (dif == 0) { snprintf(titulo, nt, "Un día como hoy"); snprintf(t.texto, sizeof(t.texto), "%s", e.texto); }
      else snprintf(t.texto, sizeof(t.texto), "%d de %s, %s", e.dia, MESES_LARGOS[e.mes - 1], e.texto);
      break; }
    case FAM_FRASE: { const TextoFamilia& v = FRASES_INSPIRAN[delDia(d, N_FRASES_INSPIRAN, 5)];
      snprintf(t.texto, sizeof(t.texto), "«%s» %s", v.texto, v.autor); break; }
    case FAM_UNIVERSAL: { const TextoFamilia& v = FRASES_UNIVERSALES[delDia(d, N_FRASES_UNIVERSALES, 7)];
      snprintf(t.texto, sizeof(t.texto), "«%s» %s", v.texto, v.autor); break; }
    case FAM_TUMACO: snprintf(t.texto, sizeof(t.texto), "%s", HISTORIA_TUMACO[delDia(d, N_HISTORIA_TUMACO, 2)]); if (TAM == 0) snprintf(titulo, nt, "Tumaco ayer"); break;
    case FAM_PLANTA: { const TextoFamilia& v = PLANTAS_MEDICINALES[delDia(d, N_PLANTAS_MEDICINALES, 1)];
      snprintf(t.texto, sizeof(t.texto), "%s %s", v.texto, NOTA_PLANTAS); if (TAM == 0) snprintf(titulo, nt, "Plantas"); break; }
    case FAM_MATAS: {
      // con la lluvia del día (pronóstico de hoy) después de las 2 de la tarde; si no, un consejo
      int h = hayFecha ? f.tm_hour : 0; float mm = clima.nDias > 0 ? clima.diaMm[0] : NAN;
      if (h >= 14 && !isnan(mm) && mm < 1.0f) { snprintf(t.texto, sizeof(t.texto), "%s", CONSEJO_MATAS_SECO); break; }
      if (h >= 14 && !isnan(mm) && mm >= 5.0f) { snprintf(t.texto, sizeof(t.texto), "%s", CONSEJO_MATAS_LLUVIA); break; }
    } [[fallthrough]];                                 // sigue: un consejo de las matas
    case FAM_SALUD: case FAM_MASCOTA: {
      int tema = k == FAM_SALUD ? 0 : (k == FAM_MASCOTA ? 4 : 3);
      if (k == FAM_MASCOTA && d % 15 == 0) { snprintf(t.texto, sizeof(t.texto), "%s", CONSEJO_MASCOTA_VACUNAS); break; }
      int n = 0; for (int i = 0; i < N_CONSEJOS; i++) if (CONSEJOS[i].tema == tema) n++;
      int cual = delDia(d, n), j = 0;
      for (int i = 0; i < N_CONSEJOS; i++) if (CONSEJOS[i].tema == tema && j++ == cual) { snprintf(t.texto, sizeof(t.texto), "%s", CONSEJOS[i].texto); break; }
      break; }
    case FAM_PENSAR: {                                 // uno de los demás temas, distinto cada día
      int n = 0; for (int i = 0; i < N_CONSEJOS; i++) { int te = CONSEJOS[i].tema; if (te != 0 && te != 3 && te != 4) n++; }
      int cual = delDia(d * 7 / 3 + d, n), j = 0;
      for (int i = 0; i < N_CONSEJOS; i++) { int te = CONSEJOS[i].tema; if (te == 0 || te == 3 || te == 4) continue;
        if (j++ == cual) { snprintf(t.texto, sizeof(t.texto), "%s", CONSEJOS[i].texto); snprintf(titulo, nt, "%s", TEMAS_CONSEJO[te]); break; } }
      if (TAM == 0 && !strcmp(titulo, "Ciencia y tecnología")) snprintf(titulo, nt, "Ciencia y TIC");
      break; }
    case FAM_RETO: { char q[180], r[48]; retoMatematico(semillaReto, q, sizeof(q), r, sizeof(r));   // 1.9.7: uno nuevo cada vez
      snprintf(t.texto, sizeof(t.texto), "%s", q); (void)sub;        // 2.0.4: solo la pregunta; la respuesta, más adelante
      break; }
    case FAM_N: { char q[180], r[48]; retoMatematico(semillaRespuesta, q, sizeof(q), r, sizeof(r));   // 2.0.4: la respuesta, varias pantallas después
      snprintf(titulo, nt, TAM == 0 ? "Respuesta del reto" : "Respuesta del reto de hace un rato");
      snprintf(t.texto, sizeof(t.texto), "%s", r); break; }
    default: return false;
  }
  return t.texto[0] != 0;
}
Titular famTmp; char famTit[40];
int paginasFamilia(int k) {
  if (!textoFamilia(k, famTmp, famTit, sizeof(famTit))) return 0;
  int p = formaNoticia(famTmp.texto).paginas;
  return p;                                        // 2.0.4: la respuesta va aparte, más adelante
}
void dibujarFamilia(int k, int sub) {
  int sk = sub;
  textoFamilia(k, famTmp, famTit, sizeof(famTit));
  dibujarTitular(famTit, famTmp, sk, false);
}
// 1.9: recordatorio de la noche, la media hora antes del silencio (de fábrica, 9:30 a 10 p. m.)
// 2.0.5: el recordatorio de la noche se escribe en Ajustes (el de fábrica es general)
void textoRecordatorio(char* out, int n) { conNombres(AJ.recordatorio.length() ? AJ.recordatorio.c_str() : RECORDATORIO_NOCHE, out, n); }
bool horaRecordatorio() {
  struct tm t; if (!fechaHoy(t)) return false;
  int m = t.tm_hour * 60 + t.tm_min, fin = AJ.silDesde * 60;
  return m >= fin - 30 && m < fin;
}
void dibujarRecordatorio(int sub) {
  Titular r; textoRecordatorio(r.texto, sizeof(r.texto)); r.fuente[0] = 0;
  dibujarTitular(TAM == 0 ? "Antes de dormir" : "Recordatorio de la noche", r, sub, false);
}

// ---------- Información (pulsación larga o sin Wi-Fi) ----------
bool modoAP = false;
// 1.4: estado de la conexión, en letra chica para que quepa entero en la OLED.
// Sale al arrancar y al comienzo de cada vuelta mientras no haya Wi-Fi.
extern int redActual; extern bool redLista;
const String& ssidRed(int i); bool hayRed();
int barrasDeSenal(int rssi);                        // más abajo
void dibujarInfo() {
  bool con = WiFi.isConnected();
  int y = yCuerpo(!con ? "Wi-Fi sin conexión" : (estadoRed == 1 ? "Wi-Fi sin Internet" : "Wi-Fi conectado"), con && estadoRed != 1 ? COL.verde : COL.ambar);
  const uint8_t* f = nullptr;                      // letra normal en negrita
  char l[64];
  if (con) {
    // 2.0.31 (27-dic, pedido suyo): la dirección IP grande, para leerla de lejos y escribirla en el
    // celular. Sale al sostener el botón BOOT 2 s (5 s desde la 2.0.32) y apenas la placa se conecta.
    static const char* const S[5] = {"muy débil", "débil", "regular", "buena", "excelente"};
    // 2.0.34 (pedido suyo: «Señal excelente…» salía cortada): cada línea completa; si no cabe, se
    // quita lo que sobra (el «Red:», los dBm) o se usa la letra angosta, nunca puntos suspensivos
    fuente(F_TXT); snprintf(l, sizeof(l), "Red: %s", WiFi.SSID().c_str());
    if (ancho(l) > W - 4) snprintf(l, sizeof(l), "%s", WiFi.SSID().c_str());
    const uint8_t* fr = f; fuente(F_TXT); if (ancho(l) > W - 4) fr = F_CHICA;
    linea(y, l, COL.texto, fr);
    String ip = WiFi.localIP().toString();
    const uint8_t* fs[] = {F_GRANDE, u8g2_font_helvB12_tf, u8g2_font_helvB10_tf, F_TXT};   // la más grande que quepa
    const int as[] = {TAM == 0 ? 17 : (TAM == 1 ? 21 : 30), 15, 13, altoLinea};
    int kIp = 0; for (; kIp < 3; kIp++) { fuente(fs[kIp]); if (ancho(ip.c_str()) <= W - 4) break; }
    fuente(fs[kIp]); int aIp = as[kIp];
    y += aIp - altoLinea; textoCentro(y, ip.c_str(), COL.verde); y += altoLinea + (TAM == 0 ? 0 : 4);
    // 2.0.35 (pedido suyo: «disminuye la fuente de esa línea»): la señal va en letra más pequeña y
    // completa, con los dBm; centrada y sin cortar nunca (si ni así cabe, sin espacios y luego sin dBm)
    { int rs = WiFi.RSSI(); const char* q = S[barrasDeSenal(rs)];
      fuente(TAM == 0 ? F_DELGADA : F_TXT);
      snprintf(l, sizeof(l), "Señal %s (%d dBm)", q, rs);
      if (ancho(l) > W - 2) snprintf(l, sizeof(l), "Señal %s %ddBm", q, rs);
      if (ancho(l) > W - 2) snprintf(l, sizeof(l), "Señal %s", q);
      textoCentro(y, l, COL.tenue); y += altoLinea; }
    if (TAM > 0) { snprintf(l, sizeof(l), "Tablero " VERSION); linea(y, l, COL.tenue, f); }
  } else if (hayRed() && !modoAP) {
    int nRedes = 0, orden = 0;
    for (int i = 0; i < 4; i++) if (ssidRed(i).length()) { nRedes++; if (i == redActual) orden = nRedes; }
    snprintf(l, sizeof(l), "Probando red %d de %d:", orden, nRedes); linea(y, l, COL.ambar, f);
    snprintf(l, sizeof(l), "%s", ssidRed(redActual).c_str()); linea(y, l, COL.texto, f);
    linea(y, "Espere...", COL.tenue, f);
    snprintf(l, sizeof(l), "Tablero " VERSION); linea(y, l, COL.tenue, f);
  } else {
    // 2.0.9: el nombre de la red propia siempre entero (si no cabe con «Red:», va solo; si
    // tampoco, en dos líneas, partido en un guion si se puede)
    fuente(F_TXT); String n = nombreRedPropia(), r1 = String("Red: ") + n, r2; int lim = W - 4;
    if (ancho(r1.c_str()) > lim) {
      r1 = n;
      if (ancho(n.c_str()) > lim) {
        int corte = 1;
        for (int i = n.length() - 1; i > 0; i--) {
          if (((uint8_t)n[i] & 0xC0) == 0x80) continue;                 // no partir una letra con tilde
          if (ancho(n.substring(0, i).c_str()) <= lim) { corte = i;
            for (int j = i; j > i / 2; j--) if (n[j - 1] == '-' || n[j - 1] == '_') { corte = j; break; }
            break; }
        }
        r1 = n.substring(0, corte); r2 = n.substring(corte);
      }
    }
    linea(y, r1.c_str(), COL.texto, f); if (r2.length()) linea(y, r2.c_str(), COL.texto, f);
    snprintf(l, sizeof(l), "Clave: %s", AP_CLAVE); linea(y, l, COL.texto, f);
    linea(y, "Abra 192.168.4.1", COL.verde, f);
    if (!r2.length()) linea(y, hayRed() ? "Revise su Wi-Fi" : "y escriba su Wi-Fi", COL.ambar, f);
  }
}

// ---------------- número de subpantallas de cada paso ----------------
#include "graficas.h"   // 2.0.5 (24-dic): las siete gráficas que eligió el dueño
int subpantallas(const Paso& s) {
  switch (s.pag) {
    // de noche (bolsas cerradas) las pantallas de valores se saltan
    // 1.4 (20-dic): los mercados salen también de noche, con el último valor (el del cierre);
    // de noche no se descargan. Antes se saltaban y de noche no se veían.
    case P_DIVISAS:  llenarDivisas(s.arg); return nFilas ? subpantallasFilas() : 0;
    case P_CRIPTO:   llenarCripto();   return subpantallasFilas();
    case P_MATERIAS: llenarMaterias(s.arg); return subpantallasFilas();
    case P_CACAO:    llenarCacao();    return 1 + (hayGraficaCacao() ? 1 : 0) + subpantallasFilas();   // 1.6: + el kilo en Colombia; 2.0.5: + por semana
    case P_ACCIONES: llenarAcciones(s.arg); return nFilas ? subpantallasFilas() : 0;
    case P_INDICES:  llenarAcciones(2); return nFilas ? subpantallasFilas() : 0;
    case P_BUSQ:     return paginasBusq(s.arg);
    case P_FECHA:    return 1;
    case P_TUMACO:   return isnan(clima.temp) ? 0 : 1;   // 1.4: sin datos, se salta
    case P_DETALLE:  return paginasDetalle();   // 2.0.5: viento, índice UV y el sol, en gráficas
    case P_HORAS:    return paginasHorasGrafica();   // 2.0.5: curva de temperatura y barras de lluvia
                     llenarHoras();    return nFilas ? subpantallasFilas() : 0;
    case P_DIAS:     if (TAM == 0) return pronoCols(false) ? (pronoCols(false) + 2) / 3 : 0;
                     llenarDias();     return nFilas ? subpantallasFilas() : 0;
    case P_CIUDADES: llenarCiudades(); return nFilas ? subpantallasFilas() : 0;
    case P_SISMOS:   return subSismos();          // 1.9: tsunami primero, luego los 5 de hoy y ayer
    case P_DOLAR:    return (dolarEnVivo() || nTrmSerie >= 2) ? 1 : 0;
    case P_DOLAREURO: { int e = idxEuro(); return (!isnan(trm) || (e >= 0 && !isnan(monedaCop[e]))) ? 1 : 0; }
    case P_ECONOMIA: return paginasEconomia();   // 2.0.5: primero la gráfica de inflación, meta y tasa
    case P_LUNA:     return s.arg == 1 ? 1 : (TAM == 0 ? 3 : 1);   // 1.6: arg 1 = solo la fase (de noche)
    case P_NOCHE:    return isnan(clima.temp) ? 0 : 1;
    case P_GUIA:     return TAM == 0 ? 2 : 1;
    case P_NOTICIA:  return paginasNoticia(s.arg);
    case P_SEMANA:   return nTrmSerie >= 2 ? 1 : 0;
    case P_LLUVIA:   return (nLluviaDias >= 2 || !isnan(lluviaHoy)) ? 1 : 0;
    case P_MAR:      llenarMar(); return nFilas ? subpantallasFilas() : 0;   // 1.9
    case P_SALUDO:   return 1;
    case P_FAMILIA:  return paginasFamilia(s.arg);
    case P_RECORDAR: { if (!horaRecordatorio()) return 0; char b[200]; textoRecordatorio(b, sizeof b); return formaNoticia(b).paginas; }
    case P_MUNDO:    llenarMundo(); return nFilas ? (TAM == 0 ? 1 : subpantallasFilas()) : 0;   // 2.0; 2.0.32: en 128x64, una tabla
    case P_OLAS:     return puntoMarRep() >= 0 ? 1 : 0;                           // 2.0.42
    case P_VIAS:     return paginasVias();                                         // 2.0.44
    case P_ONDA:     return hayOnda() ? 1 : 0;                                   // 2.0
    default:         return 1;
  }
}
// Minutos tras los que el dato de cada pantalla se considera viejo
// (unas 3 veces su intervalo de descarga). TRM y monedas cambian una vez al día.
void marcarPagina(const Paso& s) {
  horaCab = nullptr;
  switch (s.pag) {
    case P_TUMACO: case P_DETALLE: case P_HORAS: case P_DIAS: case P_NOCHE: marcarSiViejo(fClima.cuando, 45); break;
    case P_CIUDADES: marcarSiViejo(fCiudades.cuando, 90); break;
    case P_DIVISAS:  marcarSiViejo(fTrm.cuando, 26 * 60); marcarSiViejo(fMonedas.cuando, 12 * 60); break;
    case P_CRIPTO:   marcarSiViejo(fCripto.cuando, 20); break;
    case P_MATERIAS: if (s.arg == 0) for (int i = 0; i < 3; i++) marcarSiViejo(fMetal[i].cuando, 40);
                     for (int i = 0; i < N_MATERIAS; i++) marcarSiViejo(materia[i].f.cuando, 45); break;
    case P_CACAO:    marcarSiViejo(materia[3].f.cuando, 45); break;
    case P_ACCIONES: case P_INDICES: for (int i = 0; i < AJ.nAcciones; i++) if (tipoAccion(AJ.acciones[i]) == (s.pag == P_INDICES ? 2 : s.arg)) marcarSiViejo(accion[i].f.cuando, 45); break;
    case P_SISMOS:   marcarSiViejo(fSismos.cuando, 15); break;
    case P_DOLAR:    if (dolarEnVivo()) marcarSiViejo(fDolar.cuando, 40); else marcarSiViejo(fTrm.cuando, 26 * 60); break;
    case P_SEMANA:   marcarSiViejo(fTrm.cuando, 26 * 60); break;
    case P_LLUVIA:   marcarSiViejo(fLluvia7.cuando, 6 * 60); break;
    case P_MAR:      marcarSiViejo(fMar.cuando, 4 * 60); break;
    default: break;
  }
}
// 1.4 (20-dic): ¿los datos de esta pantalla vienen de una fuente NO oficial? (título con "*")
bool pantallaNoOficial(const Paso& s) {
  switch (s.pag) {
    case P_DIVISAS: case P_CRIPTO: case P_MATERIAS: case P_ACCIONES: case P_INDICES: case P_SEMANA: case P_CACAO:   // Yahoo, ExchangeRate-API, CoinGecko, Gold API
    case P_TUMACO: case P_DETALLE: case P_HORAS: case P_DIAS: case P_CIUDADES: case P_LUNA: case P_NOCHE: case P_MAR: case P_ONDA: case P_OLAS:   // pronóstico y marea: modelos (Open-Meteo, MET Norway)
      return true;
    case P_DOLAR:   return dolarEnVivo();          // el dólar en vivo es de Yahoo; la TRM es oficial
    case P_SISMOS: case P_ALERTA: return !sismosOficial;
    case P_LLUVIA:  return !lluviaOficial;
    case P_FAMILIA: return s.arg == FAM_EFEMERIDE && efeWikiHoy();   // 1.9.2: la efeméride de Wikipedia
    case P_ALERTA2: return alerta.tipo == AL_GOL || alerta.tipo == AL_F1 || alerta.tipo == AL_CLIMA || alerta.tipo == AL_PUJA ||
                           (alerta.tipo == AL_DOLAR && dolarEnVivo());
    default: return false;                         // economía, noticias, guía, información
  }
}
void dibujarPaso(const Paso& s, int sub) {
  limpiar(); lineasPag = 0; capacidadPag = 0;
  hayAlarmaEnPantalla = false; pantallaAnimada = false;                     // 1.9.9: la pantalla dice si trae una alarma que parpadea
  marcarPagina(s);
  tituloNoOficial = pantallaNoOficial(s);
  switch (s.pag) {
    case P_DIVISAS:  llenarDivisas(s.arg); dibujarFilas((TAM == 0 && s.arg % 3 == 0) ? "Divisas" : TIT_DIVISAS[s.arg % 3], COL.verde, sub); break;   // 1.4: en la OLED corto, para que quepan el "*" y la hora
    case P_CRIPTO:   llenarCripto();   dibujarFilas("Cripto", COL.ambar, sub); break;
    case P_MATERIAS: llenarMaterias(s.arg); dibujarFilas(TIT_MATERIAS[s.arg % 4], COL.ambar, sub); break;
    case P_CACAO:    if (sub == 0) dibujarCacaoColombia();
                     else if (sub == 1 && hayGraficaCacao()) dibujarCacaoSemanas();   // 2.0.5
                     else { llenarCacao(); dibujarFilas(TAM == 0 ? "Cacao bolsa NY" : "Cacao, bolsa NY", COL.ambar, sub - 1 - (hayGraficaCacao() ? 1 : 0)); } break;
    case P_RELOJ:    dibujarReloj(); break;
    case P_NOCHE:    dibujarNoche(); break;
    case P_ACCIONES: llenarAcciones(s.arg); dibujarFilas(s.arg == 1 ? (TAM == 0 ? "Colombianas" : "Acciones colombianas US$") : (TAM == 0 ? "Tecnológicas" : "Tecnológicas US$"), COL.menta, sub); break;
    case P_INDICES:  llenarAcciones(2); dibujarFilas("Índices de bolsa", COL.menta, sub); break;
    case P_BUSQ:     dibujarBusq(s.arg, sub); break;
    case P_DETALLE:  dibujarDetalleGrafica(sub); break;   // 2.0.5
    case P_HORAS:    dibujarHorasGrafica(); break;   // 2.0.5
    case P_DIAS:     if (TAM == 0) dibujarPronoCols(false, sub); else { llenarDias(); dibujarFilas("Próximos días", COL.azul, sub); } break;
    case P_CIUDADES: llenarCiudades(); if (TAM == 0) dibujarCiudadesCols(sub); else dibujarFilas(tituloCiudades(sub), COL.azul, sub); break;
    case P_TUMACO:   dibujarTumaco(); break;
    case P_FECHA:    dibujarFecha(); break;
    case P_SISMOS:   dibujarSismo(sub); break;
    case P_LUNA:     dibujarLunaMarea(s.arg == 1 ? 0 : sub); break;
    case P_GUIA:     dibujarGuia(sub); break;
    case P_NOTICIA:  dibujarNoticia(s.arg, sub); break;
    case P_ALERTA:   dibujarAlerta(sub); break;
    case P_ALERTA2:  dibujarAlertaGeneral(); break;
    case P_DOLAR:    dibujarDolar(); break;
    case P_DOLAREURO: dibujarDolarEuro(); break;
    case P_SEMANA:   dibujarSemana(); break;
    case P_LLUVIA:   dibujarLluvia(); break;
    case P_ECONOMIA: dibujarEconomia(sub); break;   // 2.0.5
    case P_INFO:     dibujarInfo(); break;
    case P_MAR:      llenarMar(); dibujarFilas(TAM == 0 ? "Mar: olas" : "Estado del mar", COL.azul, sub); break;   // 1.9
    case P_MUNDO:    if (TAM == 0) { dibujarMundoTabla(); break; }   // 2.0.32: tabla en una pantalla
                     llenarMundo(); dibujarFilas("La hora en el mundo", COL.verde, sub); break;   // 2.0
    case P_VIAS:     dibujarVias(sub); break;                                                                                 // 2.0.44
    case P_OLAS:     dibujarOlas(); break;                                                                                    // 2.0.42
    case P_ONDA:     dibujarOnda(); break;                                                                                    // 2.0
    case P_SALUDO:   dibujarSaludo(); break;
    case P_FAMILIA:  dibujarFamilia(s.arg, sub); break;
    case P_RECORDAR: dibujarRecordatorio(sub); break;
  }
  tituloNoOficial = false;
}

// --------------------------- descargas -------------------------------
// Cada fuente tiene su intervalo. Se baja UNA a la vez (la más atrasada),
// en cada cambio de pantalla y también entre pantallas cuando algo ya
// está vencido, para que el clima y los valores se renueven a tiempo
// aunque haya muchas pantallas. Prioridad: sismos, luego clima.
enum Tarea { T_SISMOS, T_CLIMA, T_TRM, T_MONEDAS, T_CRIPTO, T_ORO, T_PLATA, T_PLATINO, T_CIUDADES, T_MAREA,
             T_MATERIA0, T_MATERIA1, T_MATERIA2, T_MATERIA3, T_MATERIA4, T_MATERIA5, T_MATERIA6, T_MATERIA7, T_MATERIA8, T_MATERIA9,
             T_MATERIA10, T_MATERIA11, T_MATERIA12, T_IMPACTO,
             T_DOLAR, T_TSUNAMI, T_F1, T_LLUVIA7, T_TASAS, T_MAR, T_EFE, T_VERSO, T_BUSQ0, T_BUSQ1, T_BUSQ2, T_BUSQ3, T_FICHAJE, T_VIAS, T_VIANOT, T_GOL0, T_ACCION0 = T_GOL0 + MAX_EQUIPOS,
             T_TEMA0 = T_ACCION0 + MAX_ACCIONES, T_TOTAL = T_TEMA0 + MAX_TEMAS };
uint32_t ultimo[T_TOTAL]; bool hecho[T_TOTAL];
bool logrado[T_TOTAL];                              // 1.8: la tarea ya bajó datos bien al menos una vez
uint32_t intervaloMin(int t) {
  switch (t) {
    case T_SISMOS: return 3;    case T_CLIMA: return 15;  case T_TRM: return 120;      case T_MONEDAS: return 180;
    case T_CRIPTO: return 5;    case T_CIUDADES: return 30;  case T_MAREA: return 180;
    case T_ORO: case T_PLATA: case T_PLATINO: return 10;
    case T_DOLAR: return 15;    case T_TSUNAMI: return 5;    case T_F1: return 20;    case T_LLUVIA7: return 180;
    case T_TASAS: return 360;
    case T_MAR: return 120;      // 1.9: estado del mar cada 2 h
    case T_EFE: return efeWikiHoy() ? 720 : 60;
    case T_VERSO: return versoRedPedidoHoy() ? 720 : 60;   // 1.9.3: versículo de bible-api.com, una vez al día   // 1.9.2: efeméride de Wikipedia, una vez al día (si falla, cada hora)
    case T_IMPACTO: return 30;  // 1.4 (20-dic): noticias del impacto de un sismo fuerte   // 1.4: usura, libranza y CDT (Superfinanciera), cada 6 h
    case T_BUSQ0: case T_BUSQ1: case T_BUSQ2: case T_BUSQ3: return 15;
    case T_FICHAJE: return 30;   // 2.0.5
    case T_VIAS: return 30; case T_VIANOT: return 20;   // 2.0.44: las vías
    default:
      if (t >= T_GOL0 && t < T_GOL0 + MAX_EQUIPOS) return partidoCerca(t - T_GOL0) ? 1 : 30;   // en partido, cada minuto
      return t < T_TEMA0 ? 15 : 30;      // Yahoo cada 15 min, noticias cada 30
  }
}
bool tareaActiva(int t) {
  if (t == T_CLIMA || t == T_CIUDADES) return true;
  if (t == T_SISMOS) return AJ.verSismos;
  if (t == T_MAREA) return AJ.verCampo || AJ.alPuja;
  if (t == T_TSUNAMI) return AJ.alTsunami;
  if (t == T_LLUVIA7) return true;
  if (t == T_TASAS) return true;
  if (t == T_MAR) return AJ.verCampo || AJ.alPuja;   // 1.9
  if (t == T_EFE) return AJ.verFamilia && !efeWikiHoy();   // 1.9.2
  if (t == T_VERSO) return AJ.verFamilia && !versoRedPedidoHoy();   // 1.9.3                     // 1.4: tasas oficiales, también de noche
  if (t == T_IMPACTO) return AJ.verSismos && sismoGrandeReciente();   // 1.4 (20-dic): solo tras un sismo fuerte
  if (t >= T_BUSQ0 && t <= T_BUSQ3) return AJ.alUltima && AJ.busqConsulta[t - T_BUSQ0].length() > 0;
  if (t == T_F1) return AJ.alF1 && AJ.f1Equipo.length() > 0;
  if (t == T_FICHAJE) return fichajesActivos();   // 2.0.5: hasta que arranque la Liga
  if (t == T_VIAS || t == T_VIANOT) return true;     // 2.0.44: las vías, de día y de noche
  if (t >= T_GOL0 && t < T_GOL0 + MAX_EQUIPOS) return AJ.alGoles && t - T_GOL0 < AJ.nEquipos;
  if (t >= T_TEMA0) return AJ.verNoticias && t - T_TEMA0 < AJ.nTemas;
  // 1.8: fuera del horario no se piden cotizaciones, salvo una vez si aún no hay ninguna
  // (placa recién cargada de noche o en fin de semana): así sale el último cierre.
  if (!horarioValores() && logrado[t]) return false;
  if (t >= T_ACCION0) return t - T_ACCION0 < AJ.nAcciones;
  return true;
}
bool ejecutar(int t) {
  if (t == T_SISMOS) { bool ok = bajarSismos(); if (ok && AJ.alarmaSismo) revisarSismos(); return ok; }
  if (t == T_CLIMA) { bool ok = bajarClima(); if (ok) revisarClima(); return ok; }
  if (t == T_TRM) { bool ok = bajarTrm(); if (ok) revisarDolarBajo(); return ok; }
  if (t == T_MONEDAS) return bajarMonedas();
  if (t == T_CRIPTO) return bajarCripto();
  if (t >= T_ORO && t <= T_PLATINO) return bajarMetal(t - T_ORO);
  if (t == T_CIUDADES) return bajarCiudades();
  if (t == T_MAREA) { bool ok = bajarMarea(); if (ok) revisarPuja(); return ok; }
  if (t == T_DOLAR) { bool ok = bajarDolar(); if (ok) { revisarDolar(); revisarDolarBajo(); } return ok; }
  if (t == T_TSUNAMI) { bool ok = bajarTsunami(); if (ok) revisarTsunami(); return ok; }
  if (t == T_LLUVIA7) return bajarLluvia7();
  if (t == T_TASAS) return bajarTasasOficiales();
  if (t == T_MAR) { bool ok = bajarMar(); if (ok) revisarMar(); return ok; }
  if (t == T_EFE) return bajarEfemeride();
  if (t == T_VERSO) return bajarVersiculo();
  if (t >= T_BUSQ0 && t <= T_BUSQ3) { bool ok = bajarBusqueda(t - T_BUSQ0); if (ok) revisarBusqueda(t - T_BUSQ0); return ok; }
  if (t == T_F1) { bool ok = bajarF1(); if (ok) revisarF1(); return ok; }
  if (t == T_FICHAJE) { bool ok = bajarFichaje(); if (ok) revisarFichaje(); return ok; }
  if (t == T_VIAS) { bool ok = bajarViasPolicia(); if (ok) revisarVias(); return ok; }      // 2.0.44
  if (t == T_VIANOT) { bool ok = bajarViaNoticia(); if (ok) revisarViaNoticia(); return ok; }
  if (t >= T_GOL0 && t < T_GOL0 + MAX_EQUIPOS) { bool ok = bajarGoles(t - T_GOL0); if (ok) revisarGoles(t - T_GOL0); return ok; }
  if (t == T_IMPACTO) return bajarImpacto();
  if (t >= T_MATERIA0 && t <= T_MATERIA12) return bajarYahoo(MATERIAS_SIMB[t - T_MATERIA0], materia[t - T_MATERIA0]);
  if (t >= T_ACCION0 && t < T_TEMA0) return bajarAccion(t - T_ACCION0);   // 2.0.47: Espressif, o Qualcomm si no llega
  return bajarTema(t - T_TEMA0);
}
// Devuelve true si descargó algo
bool ultimaFallo = false;
// 1.4: estado de Internet (lo actualiza vigilarRed y cada descarga buena)
bool internetOk = false; uint8_t fallosInternet = 0; uint32_t tChequeo = 0; int8_t estadoAntes = -1;
bool descargarUna() {
  if (!WiFi.isConnected()) return false;
  uint32_t ahora = millis(); int elegida = -1; float peor = 1.0f;
  for (int t = 0; t < T_TOTAL; t++) {
    if (!tareaActiva(t)) continue;
    float atraso = hecho[t] ? (float)(ahora - ultimo[t]) / (intervaloMin(t) * 60000.0f) : 1000.0f - t;   // lo nunca bajado, primero y en orden
    if (!hecho[t] && (t == T_CLIMA || t == T_CIUDADES)) atraso = 2000.0f - t;   // 1.4: el clima y las ciudades, lo primero
    if ((t == T_SISMOS || t == T_TSUNAMI) && atraso >= 1.0f) { elegida = t; break; }
    if (t == T_CLIMA && hecho[t] && atraso >= 1.0f) atraso += 100.0f;   // vencido: pasa adelante
    if (atraso >= peor) { peor = atraso; elegida = t; }
  }
  if (elegida < 0) return false;
  if (PIN_LED_PLACA >= 0) digitalWrite(PIN_LED_PLACA, LOW);
  bool ok = ejecutar(elegida);
  if (PIN_LED_PLACA >= 0) digitalWrite(PIN_LED_PLACA, HIGH);
  hecho[elegida] = true; if (ok) logrado[elegida] = true;
  // si falla, reintenta en 5 minutos (no espera el intervalo completo)
  uint32_t iv = intervaloMin(elegida) * 60000UL, espera = iv < 300000UL ? iv : 300000UL;
  if (elegida == T_CLIMA || elegida == T_CIUDADES) espera = 60000UL;   // 1.4: el clima se reintenta al minuto
  ultimo[elegida] = ok ? millis() : millis() - iv + espera;
  ultimaFallo = !ok;
  if (ok) { internetOk = true; fallosInternet = 0; }        // 1.4: una descarga buena confirma Internet
  Serial.printf("[Datos] tarea %d %s, memoria libre %lu\n", elegida, ok ? "ok" : "FALLÓ", (unsigned long)ESP.getFreeHeap());
  return true;
}

// ----------------------------- Wi-Fi ---------------------------------
// 1.4: arranque rápido. No se espera al Wi-Fi: el tablero empieza de una vez con
// los datos guardados y el Wi-Fi conecta por detrás. Si a los 45 s no hay red
// (o no hay ninguna guardada), se abre la red propia Tablero-Config.
uint32_t tArranque = 0, tRed = 0; bool redLista = false; int redActual = 0;
// 1.4: hasta tres redes; se prueban en orden si una no conecta
#define N_REDES 4   // 1.4: hasta cuatro redes, probadas en rueda
const String& ssidRed(int i) { return i == 0 ? AJ.wifiSsid : (i == 1 ? AJ.wifiSsid2 : (i == 2 ? AJ.wifiSsid3 : AJ.wifiSsid4)); }
const String& claveRed(int i) { return i == 0 ? AJ.wifiClave : (i == 1 ? AJ.wifiClave2 : (i == 2 ? AJ.wifiClave3 : AJ.wifiClave4)); }
bool hayRed() { return AJ.wifiSsid.length() || AJ.wifiSsid2.length() || AJ.wifiSsid3.length() || AJ.wifiSsid4.length(); }
// 1.9.5 (23-dic): el radio Wi-Fi para encontrar y sostener mejor la red. La sensibilidad del
// receptor la fija el chip; lo que sí se ajusta: sin ahorro de energía (el radio queda siempre
// escuchando), búsqueda en todos los canales y conexión a la de mejor señal, país Colombia
// (canales 1 a 13) y la potencia de transmisión de Ajustes. En muchas C3 Super Mini la antena
// queda mal ajustada y a potencia plena conectan PEOR: por eso de fábrica va en 8,5 dBm.
wifi_power_t potenciaWifi() {
  switch (AJ.wifiPot) {
    case 110: return WIFI_POWER_11dBm;  case 130: return WIFI_POWER_13dBm;  case 150: return WIFI_POWER_15dBm;
    case 170: return WIFI_POWER_17dBm;  case 195: return WIFI_POWER_19_5dBm; default: return WIFI_POWER_8_5dBm;
  }
}
void ajustarRadio() {
  WiFi.setSleep(false);
  WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);
  WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL);
  esp_wifi_set_country_code("CO", true);
}
void probarRed(int i) {
  redActual = i; tRed = millis();
  if (!ssidRed(i).length()) return;
  Serial.printf("[Wi-Fi] probando %s\n", ssidRed(i).c_str());
  WiFi.disconnect(); delay(50);
  WiFi.begin(ssidRed(i).c_str(), claveRed(i).c_str());
  WiFi.setTxPower(potenciaWifi());                 // 1.9.5: la de Ajustes (8,5 dBm de fábrica)
}
// 1.9.6: mientras alguien esté conectado a Tablero-Config (cambiando ajustes), no se busca
// ni se prueba otra red: el radio cambiaría de canal y esa red se caería.
bool alguienEnConfig() { return modoAP && WiFi.softAPgetStationNum() > 0; }
void siguienteRed() { if (alguienEnConfig()) { tRed = millis(); return; } for (int k = 1; k <= N_REDES; k++) { int i = (redActual + k) % N_REDES; if (ssidRed(i).length()) { probarRed(i); return; } } tRed = millis(); }
void abrirRedPropia() {
  WiFi.mode(hayRed() ? WIFI_AP_STA : WIFI_AP);
  WiFi.softAP(nombreRedPropia(), AP_CLAVE);
  if (hayRed() && redLista) probarRed(redActual);   // 1.9.7: antes de conectar por 1.ª vez la búsqueda sigue su curso
  modoAP = true;
}
void conectarWifi() {
  WiFi.persistent(false);          // 1.4: las redes las maneja el tablero, no la memoria del Wi-Fi
  WiFi.setAutoReconnect(false);    // si se cae, el tablero decide si reintenta o pasa a la otra red
  WiFi.mode(WIFI_STA);
  ajustarRadio();                                  // 1.9.5
  WiFi.setHostname(hostRed());
  if (hayRed()) { redActual = N_REDES - 1; siguienteRed(); }      // la primera red que tenga nombre
  else abrirRedPropia();
}
// ------------------- 1.9.7 (23-dic): conexión al encender, discreta -------------------
// Pedido suyo: al encender, el tablero muestra de una vez lo de siempre (la hora y lo guardado)
// y busca sus redes en segundo plano, sin mostrar nada del proceso. Ordena las redes guardadas
// que aparecen de la mejor a la peor señal y prueba cada una 3 veces de 10 s. Las que no
// aparecen no las intenta; si no encuentra ninguna, no insiste: vuelve a mirar en silencio
// cada 3 minutos. Solo cuando conecta lo dice («¡Conexión exitosa!»), saluda y empieza a
// bajar los datos. Todo el proceso queda en el Monitor Serie (115200).
// (1.9.4 a 1.9.6 mostraban un círculo de espera; se quitó por su pedido del 23-dic.)
#define INTENTOS_POR_RED 3
#define SEG_POR_INTENTO  10
#define MIN_REINTENTO    3          // minutos entre búsquedas si no encontró ninguna red
// Línea que se desplaza si no cabe (nunca se corta): el texto pasa de derecha a izquierda
// y vuelve a entrar. Si cabe, va centrado y quieto.
void lineaDesplazada(int y, const char* t, uint16_t c, int fase) {
  int w = ancho(t), libre = W - 4;
  if (w <= libre) { textoCentro(y, t, c); return; }
  int ciclo = w + 24, off = (fase * 3) % ciclo;
  texto(2 - off, y, t, c); texto(2 - off + ciclo, y, t, c);
}
int barrasDeSenal(int rssi);                        // más abajo
// 1.9.5: al conectar, un mensaje claro: «¡Conexión exitosa!», la red (completa) y la señal
void dibujarConexionExitosa(const char* red, int rssi, int fase) {
  limpiar();
  int b = barrasDeSenal(rssi);
  static const char* const S[5] = {"muy débil", "débil", "regular", "buena", "excelente"};
  int cx = W / 2, cy = TAM == 0 ? 11 : H / 4, r = TAM == 0 ? 8 : H / 10;   // círculo con el chulo
  dsp.fillCircle(cx, cy, r, COL.verde);
  int g = TAM == 0 ? 1 : 2;
  for (int k = -g; k <= g; k++) {
    dsp.drawLine(cx - r / 2, cy + k, cx - r / 8, cy + r / 2 + k, COL.fondo);
    dsp.drawLine(cx - r / 8, cy + r / 2 + k, cx + r / 2 + 1, cy - r / 2 + k, COL.fondo);
  }
  int y = cy + r + (TAM == 0 ? 11 : altoLinea + 4);
  fuente(F_TXT); textoCentro(y, "¡Conexión exitosa!", COL.verde);
  y += TAM == 0 ? 11 : altoLinea + 2;
  lineaDesplazada(y, red, COL.texto, fase);
  y += TAM == 0 ? 10 : altoLinea + 2;
  char t[48]; snprintf(t, sizeof(t), "Señal %s (%d dBm)", S[b], rssi);
  fuente(TAM == 0 ? F_DELGADA : F_CHICA);   // 2.0.35: letra más pequeña, completa con los dBm
  if (ancho(t) > W - 2) snprintf(t, sizeof(t), "Señal %s %ddBm", S[b], rssi);
  if (ancho(t) > W - 2) snprintf(t, sizeof(t), "Señal %s", S[b]);
  textoCentro(y, t, COL.tenue);
  mostrar();
}
enum Arranque : uint8_t { ARR_NADA, ARR_BUSCAR, ARR_PROBAR, ARR_ESPERA, ARR_LISTO };
Arranque arr = ARR_NADA;
int ordenRedes[N_REDES], rssiRedes[N_REDES], nVisibles = 0, arrK = 0, arrIntento = 0;
String nombreVisto[N_REDES];                       // 2.0.15: el nombre tal como lo anuncia la red (mayúsculas, espacios)
static String sinEspacios(String t) { t.trim(); t.toLowerCase(); return t; }
uint32_t arrT = 0;
// Con el resultado de la búsqueda: sus redes que aparecen, de la mejor a la peor señal
int ordenarVisibles(int n) {
  nVisibles = 0;
  int mejor[N_REDES];
  for (int i = 0; i < N_REDES; i++) { mejor[i] = -999; nombreVisto[i] = ""; }
  Serial.printf("[Wi-Fi] redes al alcance: %d\n", n > 0 ? n : 0);
  for (int k = 0; k < n; k++) {
    String s = WiFi.SSID(k); int r = WiFi.RSSI(k);
    Serial.printf("[Wi-Fi]   %s  %d dBm\n", s.c_str(), r);
    // 2.0.15: también si solo difieren en mayúsculas o espacios al principio o al final
    for (int i = 0; i < N_REDES; i++) if (ssidRed(i).length() && (s == ssidRed(i) || sinEspacios(s) == sinEspacios(ssidRed(i))) && r > mejor[i]) {
      mejor[i] = r; nombreVisto[i] = s;
      if (s != ssidRed(i)) Serial.printf("[Wi-Fi]   (la red guardada «%s» se anuncia como «%s»)\n", ssidRed(i).c_str(), s.c_str());
    }
  }
  for (int i = 0; i < N_REDES; i++) if (mejor[i] > -999) {            // inserción, de mayor a menor señal
    int p = nVisibles++;
    while (p > 0 && rssiRedes[p - 1] < mejor[i]) { ordenRedes[p] = ordenRedes[p - 1]; rssiRedes[p] = rssiRedes[p - 1]; p--; }
    ordenRedes[p] = i; rssiRedes[p] = mejor[i];
  }
  for (int k = 0; k < nVisibles; k++) Serial.printf("[Wi-Fi] suya, al alcance: %s  %d dBm\n", ssidRed(ordenRedes[k]).c_str(), rssiRedes[k]);
  return nVisibles;
}
void arrBuscar() {
  if (alguienEnConfig()) { arr = ARR_ESPERA; arrT = millis(); return; }   // no tumbar Tablero-Config
  Serial.println("[Wi-Fi] buscando sus redes (sin mostrar nada)");
  WiFi.scanNetworks(true, false, false, 300);
  arr = ARR_BUSCAR; arrT = millis();
}
void arrProbar() {
  int i = ordenRedes[arrK];
  Serial.printf("[Wi-Fi] probando %s (%d dBm), intento %d de %d\n", ssidRed(i).c_str(), rssiRedes[arrK], arrIntento, INTENTOS_POR_RED);
  WiFi.disconnect(); delay(50);
  WiFi.begin((nombreVisto[i].length() ? nombreVisto[i] : ssidRed(i)).c_str(), claveRed(i).c_str());   // 2.0.15
  WiFi.setTxPower(potenciaWifi());               // 1.9.5
  redActual = i; tRed = arrT = millis();
}
void arrEsperar(const char* por) {
  Serial.printf("[Wi-Fi] %s; vuelvo a buscar en %d min\n", por, MIN_REINTENTO);
  WiFi.disconnect(); arr = ARR_ESPERA; arrT = millis();
  esperaWifi = false;                              // 2.0.4: los reintentos de cada 3 min van callados
}
// Arranca la búsqueda (se llama una vez, en setup)
void iniciarRedes() {
  WiFi.persistent(false); WiFi.setAutoReconnect(false);
  WiFi.mode(WIFI_STA); ajustarRadio(); WiFi.setHostname(hostRed());
  esperaWifi = true;                               // 2.0.4: tono de espera suave mientras busca y conecta
  arrBuscar();
}
// En cada vuelta de loop(): avanza sin detener la pantalla
void gestorArranque() {
  if (arr == ARR_NADA || arr == ARR_LISTO) return;
  if (WiFi.status() == WL_CONNECTED) { arr = ARR_LISTO; esperaWifi = false; Serial.printf("[Wi-Fi] conectado a %s  %d dBm\n", WiFi.SSID().c_str(), WiFi.RSSI()); return; }
  switch (arr) {
    case ARR_BUSCAR: {
      int n = WiFi.scanComplete();
      if (n == WIFI_SCAN_RUNNING && millis() - arrT < 15000UL) return;
      ordenarVisibles(n);
      if (n > 0) WiFi.scanDelete();
      if (!nVisibles) {
        // 2.0.15: al encender, una búsqueda puede no ver el celular (tarda en anunciarse). Antes de
        // esperar 3 minutos se busca otra vez, dos veces, cada 20 s. Sigue sin intentar redes que no aparecen.
        static uint8_t repasos = 0;
        if (!redLista && repasos < 2) { repasos++; Serial.println("[Wi-Fi] no vi sus redes; vuelvo a buscar en 20 s"); arr = ARR_ESPERA; arrT = millis() - (MIN_REINTENTO * 60000UL - 20000UL); return; }
        arrEsperar("no encontré ninguna de sus redes"); return;
      }
      arrK = 0; arrIntento = 1; arr = ARR_PROBAR; arrProbar(); return; }
    case ARR_PROBAR:
      if (alguienEnConfig()) { arrEsperar("alguien está en Tablero-Config"); return; }
      if (millis() - arrT < SEG_POR_INTENTO * 1000UL) return;
      Serial.printf("[Wi-Fi] %s no respondió\n", ssidRed(ordenRedes[arrK]).c_str());
      if (++arrIntento > INTENTOS_POR_RED) { arrIntento = 1; if (++arrK >= nVisibles) { arrEsperar("ninguna respondió"); return; } }
      arrProbar(); return;
    case ARR_ESPERA:
      if (millis() - arrT >= MIN_REINTENTO * 60000UL) arrBuscar();
      return;
    default: return;
  }
}


// --------------------------- OTA por el IDE --------------------------
void otaIniciar() {
  ArduinoOTA.setHostname(hostRed());
  ArduinoOTA.setPassword(AJ.webClave.c_str());
  ArduinoOTA.onStart([] { zumbador(false); luzApagar(); });
  ArduinoOTA.onProgress([](unsigned int hecho, unsigned int total) {
    static int ult = -1; int p = total ? hecho * 100 / total : 0;
    if (p == ult) return;
    ult = p;
    limpiar(); int y = yCuerpo("Actualizando", COL.verde);
    char l[24]; snprintf(l, sizeof(l), "%d%%", p); linea(y, l, COL.texto, F_GRANDE);
    dsp.fillRect(2, H - 8, (W - 4) * p / 100, 5, COL.verde); mostrar();
  });
  ArduinoOTA.onError([](ota_error_t e) { Serial.printf("[OTA] error %u\n", e); });
  ArduinoOTA.begin();
}

// ------------------------------ setup --------------------------------
Paso pasoActual; int subActual = 0, subTotal = 1;
uint32_t inicioPaso = 0, duracionPaso = 0, tEntreDescargas = 0;
bool mostrandoAlerta = false;

// 1.4: vigilancia de la conexión. Conectado al Wi-Fi no basta (el punto de acceso del
// celular puede no tener datos): cada minuto se pide una página mínima de Google
// (responde 204). Si una red no conecta en 15 s, o conecta pero falla Internet dos
// veces seguidas, se pasa a la siguiente de las tres, en rueda, hasta que alguna sirva.
bool probarInternet() {
  WiFiClient cli; HTTPClient http;
  http.setConnectTimeout(2500); http.setTimeout(2500);
  if (!http.begin(cli, "http://connectivitycheck.gstatic.com/generate_204")) return false;
  int cod = http.GET(); http.end();
  return cod == 204;
}
int barrasDeSenal(int rssi) { return rssi >= -55 ? 4 : rssi >= -65 ? 3 : rssi >= -75 ? 2 : rssi >= -85 ? 1 : 0; }
// 1.4: la luz de la red ya no es un destello de 1 s: 5 s parpadeando despacio, tenue,
// para no confundirla con un gol (verde vivo). Celeste tenue al quedar con Internet;
// ámbar tenue si se pierde. Nunca tapa la luz de un aviso.
// 1.4 (20-dic): luz de la red: celeste = conectado, ámbar = se cayó, morado = pasó a otra red
void avisoLuzRed(int8_t nuevo, bool otraRed = false) {
  if (alertaGeneralActiva() || aviso.nivel != SIS_NADA || luzEventoActiva()) return;
  if (nuevo == 2) { if (otraRed) luzEvento(50, 0, 70, 5000, true); else luzEvento(0, 60, 90, 5000, true); }
  else luzEvento(70, 35, 0, 5000, true);
}
void vigilarRed() {
  bool wifi = WiFi.status() == WL_CONNECTED;
  if (!wifi) {
    internetOk = false;
    if (hayRed() && redLista && millis() - tRed > 15000UL && !alguienEnConfig()) { fallosInternet = 0; siguienteRed(); }   // 1.9.7: antes de la 1.ª conexión manda gestorArranque
  } else {
    tRed = millis();
    uint32_t cada = internetOk ? 60000UL : 15000UL;          // sin Internet confirmado, revisa más seguido
    if (tChequeo == 0 || millis() - tChequeo > cada) {
      tChequeo = millis();
      if (probarInternet()) { internetOk = true; fallosInternet = 0; }
      else if (++fallosInternet >= 2) {
        internetOk = false; fallosInternet = 0;
        Serial.printf("[Wi-Fi] %s sin Internet, paso a la siguiente\n", WiFi.SSID().c_str());
        int otras = 0; for (int i = 0; i < N_REDES; i++) if (i != redActual && ssidRed(i).length()) otras++;
        if (otras) { siguienteRed(); wifi = false; }
      }
    }
  }
  if (!wifi) tChequeo = 0;
  estadoRed = !wifi ? 0 : (internetOk ? 2 : 1);
  barrasRed = wifi ? barrasDeSenal(WiFi.RSSI()) : 0;
  if (estadoRed != estadoAntes) {
    // 1.4 (20-dic): cada cambio de la red avisa con luz y sonido distintos:
    //   conectado (o reconectado a la misma red): celeste y un pitido agudo
    //   pasó a otra de las 4 redes: morado y tres notas que suben, y sale 4 s la pantalla con el nombre de la red
    //   se cayó Internet: ámbar y dos notas que bajan
    static String ultimaRed = "";
    if (estadoRed == 2) {
      String ahora = WiFi.SSID();
      bool otra = ultimaRed.length() && ahora != ultimaRed;
      if (estadoAntes >= 0) avisoLuzRed(2, otra);
      if (otra) tocarMelodia(MEL_WIFI_OTRA, N_MEL(MEL_WIFI_OTRA)); else tocarMelodia(MEL_WIFI_SI, N_MEL(MEL_WIFI_SI));
      if (ultimaRed.length() && !mostrandoAlerta && redLista) {        // reconexión: muestra a qué red quedó
        pasoActual = {P_INFO, 0}; subActual = 0; subTotal = 1; dibujarPaso(pasoActual, 0); mostrar();
        inicioPaso = millis(); duracionPaso = 4000;
      }
      ultimaRed = ahora;
    } else if (estadoAntes == 2) {
      avisoLuzRed(estadoRed);
      tocarMelodia(MEL_WIFI_NO, N_MEL(MEL_WIFI_NO));
    }
    estadoAntes = estadoRed;
  }
}

// Lo que necesita la red, apenas conecta por primera vez
void alConectar() {
  redLista = true;
  if (MDNS.begin(hostRed())) MDNS.addService("http", "tcp", 80);
  otaIniciar();
  arr = ARR_LISTO; esperaWifi = false;
  // 1.9.7: lo confirma («¡Conexión exitosa!», unos 3 s), saluda y la vuelta sigue con datos nuevos
  for (int k = 0; k < 25; k++) { dibujarConexionExitosa(WiFi.SSID().c_str(), WiFi.RSSI(), k); delay(110); }
  Serial.printf("[Wi-Fi] IP %s\n", WiFi.localIP().toString().c_str());
  // 2.0.31 (pedido suyo): luego la dirección IP, grande, unos 5 s (2.0.32); después el saludo y la vuelta
  pasoActual = {P_INFO, 0}; subActual = 0; subTotal = 1;
  for (int k = 0; k < nOrden; k++) if (orden[k].pag == P_SALUDO) posOrden = (k + nOrden - 1) % nOrden;   // lo que sigue es el saludo
  dibujarPaso(pasoActual, 0); mostrar();
  inicioPaso = millis(); duracionPaso = 5000;   // 2.0.32: 5 s (pedido suyo)
}

void siguientePaso();
// 2.0.30 (27-dic, pedido suyo): la prueba por GitHub salió bien, así que la placa que tenga puesta la
// carpeta de prueba (o ninguna) pasa sola a la carpeta normal, sin pegar nada. Lo hace una sola vez
// (marca «urlmig» en la memoria), para que más adelante se pueda volver a probar pegando la de prueba.
// No toca redes ni datos: solo esa dirección.
bool pasarACarpetaNormal() {
  Preferences p; p.begin("tablero", true); bool hecho = p.getInt("urlmig", 0) >= 30; p.end();
  if (hecho) return false;
  String u = AJ.urlGithub; u.trim();
  bool cambia = !u.length() || u.indexOf("/prueba-2019/") >= 0;
  if (cambia) { AJ.urlGithub = URL_GITHUB_DEF; guardarTexto("urlgh", AJ.urlGithub); diagGuardar("Carpeta de GitHub: pasó sola de la de prueba a la normal\n"); }
  guardarEntero("urlmig", 30);
  return cambia;
}
void setup() {
  Serial.begin(115200);
  diagnosticoAlArrancar();                         // 2.0.19: antes de tocar nada, qué hay en la memoria
  { int n = restaurarCopiaCompleta();              // 2.0.19: si la memoria amaneció vacía, se repone TODO de la copia
    if (n) diagGuardar("Copia completa repuesta: " + String(n) + " ajustes\n"); }
  otaArranque();                                   // 2.0.5: si la versión nueva no arranca bien, vuelve a la anterior
  cargarAjustes();
  if (restaurarRespaldo()) cargarAjustes();        // 2.0.16: memoria sin redes: se recuperan de la copia de respaldo
  aplicarRespaldoRedes();                          // 2.0.18: si la memoria aún no tiene redes, se usan las del archivo
  pasarACarpetaNormal();                           // 2.0.30: la carpeta de prueba de GitHub pasa sola a la normal (una vez)
  respaldarAjustes();                              // 2.0.16: y la copia queda al día
  respaldarTodo(false);                            // 2.0.19: copia completa de todos los ajustes
  Serial.printf("[Diagnóstico] después de cargar: %s", diagMemoriaAhora().c_str());
  // 2.0.5: los nombres de la casa salen de Ajustes (en el código solo hay nombres de ejemplo)
  CASA.familia = AJ.casaFamilia.c_str();
  CASA.nino = AJ.casaNino.length() ? AJ.casaNino.c_str() : PRIV_NINO;
  CASA.adulto = AJ.casaAdulto.length() ? AJ.casaAdulto.c_str() : PRIV_ADULTO;
  CASA.mascota = AJ.casaMascota.length() ? AJ.casaMascota.c_str() : PRIV_MASCOTA;
  pantallaIniciar();
  avisosIniciar();
  sonidoArranque();                                // 1.4 (20-dic): escala corta: el zumbador funciona
  dibujarArranque(); mostrar();                    // 1.7: la versión del sketch, bien visible
  pruebaLuzArranque();                             // 2.0.32; 2.0.35: 1,2 s cada color, sigue mientras busca y se conecta
  for (int i = 0; i < 30; i++) { delay(100); luzPruebaTick(); }   // la pantalla de arranque, 3 s
  for (int i = 0; i < MAX_MONEDAS; i++) monedaCop[i] = NAN;
  cargarRef();                                     // valores de ayer para las flechas
  cargarCopia();                                   // 1.4: últimos datos guardados (respaldo si no hay red)
  configTzTime("<-05>5", "pool.ntp.org", "time.google.com", "time.nist.gov");   // Colombia, UTC-5
  semillaReto = esp_random();                      // 1.9.7
  webIniciar();
  construirOrden();
  tArranque = millis();
  if (hayRed()) {
    // 1.9.7: busca sus redes en segundo plano; mientras, lo de siempre (la hora y lo guardado)
    iniciarRedes();
    posOrden = nOrden - 1; subActual = 0; subTotal = 0;
    siguientePaso();
    inicioPaso = millis(); duracionPaso = msPaso(pasoActual);
  } else {                                         // sin redes guardadas: el estado (modo configuración)
    conectarWifi();
    pasoActual = {P_INFO, 0}; subActual = 0; subTotal = 1; posOrden = nOrden - 1;
    dibujarPaso(pasoActual, 0); mostrar();
    inicioPaso = millis(); duracionPaso = msPaso(pasoActual);
  }
}

// 1.4: modo ahorro. La pantalla se apaga si hay sensor de presencia y nadie pasa por
// delante en AJ.ahorroMin minutos, o (si se eligió) en las horas de silencio de noche.
// Zumbador y luces siguen avisando; con cualquier aviso la pantalla se prende sola y
// queda prendida esos minutos después.
uint32_t tPresencia = 0;
void ahorroTick() {
  uint32_t ahora = millis();
  bool aviso2 = alertaFuerteActiva() || (aviso.nivel == SIS_AVISO && !aviso.silenciado) || alertaGeneralActiva();
  bool sensor = AJ.presencia && PIN_PRESENCIA >= 0;
  if (sensor && digitalRead(PIN_PRESENCIA) == HIGH) tPresencia = ahora;
  if (aviso2) tPresencia = ahora;
  bool alguien = ahora - tPresencia < (uint32_t)AJ.ahorroMin * 60000UL;
  bool apagar = (sensor && !alguien) || (AJ.apagarNoche && nocheSilencio() && !alguien);
  pantallaEncender(!apagar || aviso2);
}

// ------------------------------- loop --------------------------------
// 1.9 (22-dic): qué transición lleva cada pantalla (ver transicion() en pantalla.h)
// 1 = de abajo hacia arriba (noticias y textos), 2 = deslizado lateral (clima y demás),
// 4 = números que suben (precios). En la LCD 12864, siempre por mitades (3).
int tipoTransicion(const Paso& s) {
  switch (s.pag) {
    case P_NOTICIA: case P_BUSQ: case P_FAMILIA: case P_RECORDAR: case P_SALUDO: case P_VIAS: return 1;
    case P_DIVISAS: case P_CRIPTO: case P_MATERIAS: case P_ACCIONES: case P_INDICES: case P_CACAO:
    case P_ECONOMIA: case P_DOLAR: case P_SEMANA: return 4;
    default: return 2;
  }
}
void animarEntrada(const Paso& s, int sub) {
#if !ES_COLOR
  if (!AJ.transiciones || modoNocturno()) return;
  int t = tipoTransicion(s);
  #if defined(PANTALLA_ST7920_128x64)
  t = 3;
  #endif
  if (t == 4) {                                    // los números suben hasta su valor
    static const float F[] = {0.80f, 0.90f, 0.95f, 0.98f};
    for (float f : F) { animFactor = f; dibujarPaso(s, sub); mostrar(); delay(35); }
    animFactor = 1.0f; dibujarPaso(s, sub);
    return;
  }
  transicion(t, altoCab);
#else
  (void)s; (void)sub;
#endif
}
// 1.9.9: si la pantalla trae una alarma del mar, suena el aviso de ola (como mucho cada 15 min,
// y nunca en las horas de silencio de la noche: tocarMelodia ya lo respeta)
uint32_t tAvisoAlarma = 0; bool avisoAlarmaYa = false;
void avisarAlarmaEnPantalla() {
  if (!hayAlarmaEnPantalla) return;
  if (avisoAlarmaYa && millis() - tAvisoAlarma < 15UL * 60000UL) return;
  avisoAlarmaYa = true; tAvisoAlarma = millis();
  tocarMelodia(MEL_PUJA, N_MEL(MEL_PUJA));
}
void siguientePaso() {
  guardarAntes();                                  // 1.9: la pantalla que sale, para la transición
  if (++subActual < subTotal) { dibujarPaso(pasoActual, subActual); animarEntrada(pasoActual, subActual); return; }
  int antes = posOrden; bool estabaEnInfo = pasoActual.pag == P_INFO;
  for (int intento = 0; intento < nOrden; intento++) {
    posOrden = (posOrden + 1) % nOrden;
    int n = subpantallas(orden[posOrden]);
    if (n > 0) { pasoActual = orden[posOrden]; subActual = 0; subTotal = n; break; }
  }
  if (pasoActual.pag == P_FAMILIA && pasoActual.arg == FAM_RETO && subActual == 0) {   // 1.9.7: reto nuevo
    if (respuestaPendiente) { pasoActual = {P_FAMILIA, (uint8_t)FAM_N}; subActual = 0; subTotal = subpantallas(pasoActual);   // 2.0.4: primero la respuesta del anterior
                              respuestaPendiente = false; posOrden = (posOrden + nOrden - 1) % nOrden; }
    else { semillaReto = esp_random(); subTotal = subpantallas(pasoActual);
           semillaRespuesta = semillaReto; respuestaPendiente = true; pasosDesdeReto = 0; }
  } else if (respuestaPendiente && pasoActual.pag != P_INFO && ++pasosDesdeReto >= PASOS_RESPUESTA) {   // 2.0.4: ya pasaron varias pantallas
    pasoActual = {P_FAMILIA, (uint8_t)FAM_N}; subActual = 0; subTotal = subpantallas(pasoActual);
    respuestaPendiente = false; posOrden = (posOrden + nOrden - 1) % nOrden;          // la que tocaba sale después
  }
  // 2.0.32 (27-dic, pedido suyo): el clima de Tumaco y la marea salen al menos cada 5 minutos, y el
  // dólar y el cacao cada 10, intercalados en la vuelta (la pantalla que tocaba sale después).
  // Nunca dos de estas seguidas, ni de noche, ni en vez del reto o de la pantalla de conexión.
  // 2.0.45 (pedido suyo: no vio la pantalla de la ola): «Olas ahora» sale siempre justo después de
  // «Marea ahora», también cuando la marea se repite cada 5 minutos (antes salía una vez por vuelta)
  static bool olasTras = false;
  if (olasTras && pasoActual.pag != P_OLAS && !modoNocturno() && pasoActual.pag != P_INFO && !estabaEnInfo &&
      !(pasoActual.pag == P_FAMILIA && (pasoActual.arg == FAM_RETO || pasoActual.arg == FAM_N))) {
    Paso q = {P_OLAS, 0}; int n = subpantallas(q);
    if (n > 0) { pasoActual = q; subActual = 0; subTotal = n; posOrden = (posOrden + nOrden - 1) % nOrden; }
  }
  olasTras = false;
  {
    struct Rec { uint8_t pag; uint32_t ms; };
    static const Rec REC[] = {{P_TUMACO, 5UL * 60000UL}, {P_ONDA, 5UL * 60000UL}, {P_DOLAREURO, 10UL * 60000UL}, {P_CACAO, 10UL * 60000UL}};
    static uint32_t ult[4] = {0, 0, 0, 0}; static bool ultimaFueRepetida = false;
    bool repetida = false;
    for (int r = 0; r < 4; r++) if (!ult[r]) ult[r] = millis() | 1;
    if (!modoNocturno() && !ultimaFueRepetida && pasoActual.pag != P_INFO && pasoActual.pag != P_FAMILIA && !estabaEnInfo)
      for (int r = 0; r < 4; r++) {
        if (pasoActual.pag == REC[r].pag || millis() - ult[r] < REC[r].ms) continue;
        if (REC[r].pag == P_ONDA && !AJ.verCampo) continue;
        Paso q = {REC[r].pag, 0}; int n = subpantallas(q); if (n <= 0) continue;
        pasoActual = q; subActual = 0; subTotal = n; posOrden = (posOrden + nOrden - 1) % nOrden; repetida = true; break;
      }
    ultimaFueRepetida = repetida;
    for (int r = 0; r < 4; r++) if (pasoActual.pag == REC[r].pag) ult[r] = millis() | 1;
  }
  if (pasoActual.pag == P_ONDA) olasTras = true;   // 2.0.45: la ola va enseguida de la marea
  // 1.4: sin Wi-Fi, cada vuelta empieza mostrando el estado de la conexión
  if (!WiFi.isConnected() && redLista && !estabaEnInfo && posOrden <= antes) {   // 1.9.7: antes de la 1.ª conexión, sin mostrar el proceso
    pasoActual = {P_INFO, 0}; subActual = 0; subTotal = 1; posOrden = nOrden - 1;
  }
  faseAlarma = false;
  dibujarPaso(pasoActual, subActual);
  animarEntrada(pasoActual, subActual);
  avisarAlarmaEnPantalla();
}

void loop() {
  luzPruebaTick();                                 // 2.0.35: la prueba de colores del LED sigue sola
  webAtender();
  ArduinoOTA.handle();
  if (otaPorcentaje >= 0) {                       // subida por la página web en curso
    static int ult = -2;
    if (otaPorcentaje != ult) { ult = otaPorcentaje; limpiar(); int y = yCuerpo("Actualizando", COL.verde); linea(y, "Recibiendo programa..."); mostrar(); }
    return;
  }
  avisosTick();
  ahorroTick();                                    // 1.4: modo ahorro (pantalla apagada sin nadie)
  if (espejoPideRedibujar() && !mostrandoAlerta) { dibujarPaso(pasoActual, subActual); mostrar(); }   // 1.4: primera vista espejo en TFT

  // botón BOOT
  Boton b = leerBoton();
  if (b == BOTON_CORTO) {
    if (aviso.nivel != SIS_NADA && !aviso.silenciado) silenciar();
    else if (alertaGeneralActiva()) silenciarAlerta();
    else if (melAct) callarMelodia();              // 2.0.41 (pedido suyo): el toque corto calla lo que suene (la hora, la siesta)
    else { siguientePaso(); mostrar(); inicioPaso = millis(); duracionPaso = msPaso(pasoActual); }
  } else if (b == BOTON_LARGO) {
    pasoActual = {P_INFO, 0}; subActual = 0; subTotal = 1; dibujarPaso(pasoActual, 0); mostrar();
    inicioPaso = millis(); duracionPaso = 5000;          // 2.0.32 (pedido suyo): 5 s, antes 10
  } else if (b == BOTON_MUY_LARGO) {                     // 2.0.41 (pedido suyo): ~4 s = buscar versión nueva a mano
    if (!WiFi.isConnected()) { limpiar(); int y = yCuerpo("GitHub", COL.verde); parrafo(y, "Sin Wi-Fi: no se puede buscar versión ahora.", 3); mostrar();
                               inicioPaso = millis(); duracionPaso = 5000; }
    else pedirGithub = true;
  }

  // fase del parpadeo (0,5 s encendido / 0,5 s invertido)
  static uint32_t tFase = 0; bool cambioFase = false;
  if (millis() - tFase >= 500) { tFase = millis(); faseParpadeo = !faseParpadeo; cambioFase = parpadeoPermitido(); }

  // alarma de sismo: pantalla fija mientras dure
  bool alertaSismo = alertaFuerteActiva() || (aviso.nivel == SIS_AVISO && !aviso.silenciado);
  // 2.0.21 (26-dic, pedido suyo: «sin perder la secuencia»): al entrar un aviso se anota en qué
  // pantalla, en qué parte y cuánto le faltaba; al terminar, sigue justo ahí.
  static int subAntesAviso = 0; static uint32_t restaAntesAviso = 0;
  if (!mostrandoAlerta && (alertaSismo || alertaGeneralActiva() || nColaAvisos > 0)) {
    uint32_t pasado = millis() - inicioPaso;
    subAntesAviso = subActual; restaAntesAviso = pasado < duracionPaso ? duracionPaso - pasado : 0;
  }
  if (alertaSismo) {
    static uint32_t tAlerta = 0; static int subA = 0;
    bool redibujar = cambioFase && alertaFuerteActiva();
    if (!mostrandoAlerta || aviso.saltarAPagina || millis() - tAlerta > 4000) {
      if (aviso.saltarAPagina) subA = 0; else if (mostrandoAlerta) subA++;
      aviso.saltarAPagina = false; mostrandoAlerta = true; tAlerta = millis(); redibujar = true;
    }
    if (redibujar) { dibujarPaso({P_ALERTA, 0}, subA); mostrar(); }
    return;
  }
  // alertas generales (tsunami, puja, dólar, gol, F1): interrumpen la rotación y parpadean
  sacarDeCola();                                 // 2.0.6: si terminó un aviso, sale el que esperaba su turno
  if (alertaGeneralActiva()) {
    // 2.0.22: con lluvia, la animación se redibuja seguido (la LCD gráfica es más lenta: menos cuadros)
    static uint32_t tAnim = 0; static bool animaba = false;
    bool anima = lluviaAnimando();
    #if defined(PANTALLA_ST7920_128x64)
    const uint32_t msCuadro = 220;
#else
    const uint32_t msCuadro = 90;
#endif
    bool cuadro = anima && millis() - tAnim >= msCuadro;
    if (!mostrandoAlerta || alerta.nueva || cambioFase || cuadro || (animaba && !anima)) {
      alerta.nueva = false; mostrandoAlerta = true; tAnim = millis();
      dibujarPaso({P_ALERTA2, 0}, 0); mostrar();
    }
    animaba = anima;
    return;
  }
  if (mostrandoAlerta) {                         // terminó la alerta
    mostrandoAlerta = false;
    if (aviso.nivel != SIS_NADA) {               // fue un sismo: deja la lista de sismos
      pasoActual = {P_SISMOS, 0}; subActual = 0; subTotal = subpantallas(pasoActual);
      dibujarPaso(pasoActual, 0); mostrar(); inicioPaso = millis(); duracionPaso = AJ.segPantalla * 2000UL;
    } else {                                     // otra alerta: sigue la rotación donde iba
      subTotal = subpantallas(pasoActual); if (subTotal < 1) subTotal = 1;
      subActual = subAntesAviso < subTotal ? subAntesAviso : 0;   // 2.0.21: la misma parte de la pantalla
      dibujarPaso(pasoActual, subActual); mostrar(); inicioPaso = millis();
      duracionPaso = restaAntesAviso >= 3000 ? restaAntesAviso : 3000;   // y el tiempo que le faltaba (mínimo 3 s)
    }
  }
  guardarRefSiToca();
  copiaSiToca();

  // actualización desde GitHub: pedida en la página web, o cada madrugada a las 3 si está activada
  // 2.0.5 (24-dic, pedido suyo): revisa sola 3 minutos después de encender y luego cada 6 horas
  otaConfirmarSiToca();
  static uint32_t tGithub = 0; static bool primeraGithub = true;
  if (AJ.autoGithub && AJ.urlGithub.length() && WiFi.isConnected() && !mostrandoAlerta) {
    uint32_t espera = primeraGithub ? 180000UL : HORAS_REVISAR_GITHUB * 3600000UL;
    if (millis() - tGithub >= espera && millis() >= 180000UL) { tGithub = millis(); primeraGithub = false; pedirGithub = true; }
  }
  if (pedirGithub) {
    pedirGithub = false;
    limpiar(); int y = yCuerpo("GitHub", COL.verde); parrafo(y, "Buscando versión nueva...", 3); mostrar();
    buscarGithub();                                // si hay versión nueva, se instala y reinicia
    inicioPaso = millis(); duracionPaso = 5000;
    limpiar(); y = yCuerpo("GitHub", COL.verde); parrafo(y, estadoGithub.c_str(), 4); mostrar();
  }

  // 1.5 (21-dic): un villancico a cada hora en punto, del 1 de diciembre al 6 de enero
  // 2.0.32 (27-dic, pedido suyo): la hora en punto interrumpe TODO el año (en letra grande) y luego
  // vuelve lo que estaba. Fuera de Navidad rotan tres melodías; en la siesta suena una relajante,
  // bajito. De noche (horas de silencio) no sale ni suena.
  {
    static int horaTocada = -1, cualVillancico = 0, cualHora = 0;
    time_t a = time(nullptr);
    if (a > 1700000000 && !mostrandoAlerta) {
      struct tm t; localtime_r(&a, &t);
      if (t.tm_min == 0 && t.tm_hour != horaTocada && !nocheSilencio()) {
        horaTocada = t.tm_hour;
        char h[32]; textoHoraEnPunto(t.tm_hour, h, sizeof h);
        if (AJ.villancicos && epocaNavidad(t.tm_mon + 1, t.tm_mday)) {
          // 2.0.21 (26-dic, pedido suyo): el aviso interrumpe la pantalla y parpadea mientras suena
          // la melodía; al terminar, la rotación sigue donde iba.
          int cual = cualVillancico++; uint32_t seg = segVillancico(cual);
          lanzarAlerta(AL_HORA, h, "Villancico", VILLANCICOS[((cual % N_VILLANCICOS) + N_VILLANCICOS) % N_VILLANCICOS].nombre, seg + 1 < 8 ? 8 : seg + 1);
          Serial.printf("[Villancico] %s\n", tocarVillancicoSinPausa(cual));
        } else {
          bool sie = enSiesta(t.tm_hour * 60 + t.tm_min);
          lanzarAlerta(AL_HORA, h, sie ? "Siesta" : "Hora", "", 8);
          uint32_t ms = 0; const char* nom = tocarHora(cualHora++, sie, &ms);
          Serial.printf("[Hora] %s%s\n", nom, sie ? " (siesta, bajito)" : "");
        }
      }
    }
  }
  // 1.4 (20-dic): en "Última hora" el título parpadea
  if (cambioFase && pasoActual.pag == P_CACAO && subActual == 0) { dibujarPaso(pasoActual, 0); barraTiempo(1.0f - (float)(millis() - inicioPaso) / duracionPaso); mostrar(); }   // 1.6
  if (cambioFase && pasoActual.pag == P_BUSQ && pasoActual.arg == 0) { dibujarPaso(pasoActual, subActual); barraTiempo(1.0f - (float)(millis() - inicioPaso) / duracionPaso); mostrar(); }
  // 2.0 (23-dic): la alarma del mar parpadea (y la onda de la marea se mueve) durante TODA la pantalla,
  // cada medio segundo, con su propio reloj (antes solo entre descargas, y parecía que se detenía)
  static uint32_t tAlarmaFase = 0;
#if defined(PANTALLA_ST7920_128x64)
  const uint32_t msFase = 500;                                   // la LCD 12864 dibuja despacio
#else
  const uint32_t msFase = (pasoActual.pag == P_TUMACO && !hayAlarmaEnPantalla) ? 250 : 500;   // 2.0.28: el clima se mueve más suave
#endif
  if ((hayAlarmaEnPantalla || pantallaAnimada) && !mostrandoAlerta && millis() - tAlarmaFase >= msFase) {
    tAlarmaFase = millis(); faseAlarma = !faseAlarma; faseOnda++; faseIcono++;
    dibujarPaso(pasoActual, subActual);
    barraTiempo(1.0f - (float)(millis() - inicioPaso) / duracionPaso); mostrar();
  }
  // reloj y rotación
  static uint32_t tReloj = 0;
  if (millis() - tReloj > 1000) {
    tReloj = millis();
    char antes[12]; snprintf(antes, sizeof(antes), "%s", horaTxt);
    actualizarHora();
    // 1.6: modo noche. Al entrar o salir se rehace la vuelta y empieza por su primera pantalla.
    static int8_t nocheAntes = -1;
    int8_t noche = modoNocturno() ? 1 : 0;
    static int8_t tsuAntes = 0; int8_t tsuAhora = alertaTsunamiActiva() ? 1 : 0;   // 1.9
    bool cambioTsu = tsuAhora != tsuAntes; tsuAntes = tsuAhora;
    if (noche != nocheAntes || cambioTsu) {
      bool primera = nocheAntes < 0; nocheAntes = noche;
      construirOrden();
      if (!primera && !mostrandoAlerta) { posOrden = nOrden - 1; subActual = 0; subTotal = 0; duracionPaso = 0; }
    }
    pantallaBrillo(noche && !mostrandoAlerta);      // brillo bajo de noche (alto durante una alarma)
    if (pasoActual.pag == P_RELOJ && !mostrandoAlerta && strcmp(antes, horaTxt)) { dibujarPaso(pasoActual, 0); mostrar(); }
  }
  if (millis() - inicioPaso >= duracionPaso) {
    siguientePaso();
    barraTiempo(0); mostrar();
    uint32_t t0 = millis();
    if (subActual == 0) descargarUna();          // una descarga, con la pantalla nueva ya visible
    inicioPaso = millis();
    uint32_t gastado = inicioPaso - t0;
    uint32_t ms = msPaso(pasoActual);
    duracionPaso = ms > gastado + 2000 ? ms - gastado : 2000;
  } else if (WiFi.isConnected() && millis() - tEntreDescargas > (ultimaFallo ? 30000UL : 4000UL)
             && millis() - inicioPaso < duracionPaso / 2 && !hayAlarmaEnPantalla && !pantallaAnimada) {   // 2.0: no corta el parpadeo
    // entre pantallas: si algo ya está vencido, se baja ahora (en la primera mitad
    // de la pantalla; 1.4: ya no se le suma ese tiempo a la pantalla).
    // Tras un fallo espera 30 s para no congelar la pantalla si no hay Internet.
    tEntreDescargas = millis();
    uint32_t t0 = millis();
    if (descargarUna()) tEntreDescargas = millis();   // 1.4: el tiempo de la pantalla no se alarga
    (void)t0;
  } else {
    static uint32_t tBarra = 0;                   // barra de tiempo (cada 0,5 s)
    if (millis() - tBarra > 500) {
      tBarra = millis();
      barraTiempo(1.0f - (float)(millis() - inicioPaso) / duracionPaso); mostrar();
    }
  }

  // Wi-Fi: si se cae, reintenta; si conectó estando en modo AP, apaga la red propia
  gestorArranque();                                // 1.9.7: la búsqueda de redes, en segundo plano
  if (!redLista && WiFi.status() == WL_CONNECTED) alConectar();
  vigilarRed();                                    // 1.4: valida Internet y rota entre las tres redes
  if (!modoAP && !redLista && millis() - tArranque > 45000UL) abrirRedPropia();
  // 2.0.9 (pedido suyo: «no puedo ajustar si no puedo entrar»): si ya había conectado y pierde
  // la red por más de 3 minutos, abre también su red propia (sigue buscando las suyas a la vez),
  // para poder entrar a Ajustes por 192.168.4.1. Se cierra sola cuando vuelve a conectar.
  { static uint32_t sinRedDesde = 0;
    if (WiFi.status() == WL_CONNECTED) sinRedDesde = 0; else if (!sinRedDesde) sinRedDesde = millis() | 1;
    if (!modoAP && redLista && sinRedDesde && millis() - sinRedDesde > 180000UL) {
      Serial.println("[Wi-Fi] 3 min sin red: abro la red propia para entrar a Ajustes"); abrirRedPropia(); } }
  static uint32_t tWifi = 0;
  if (millis() - tWifi > 30000) {
    tWifi = millis();
    if (modoAP && WiFi.status() == WL_CONNECTED) { WiFi.softAPdisconnect(true); WiFi.mode(WIFI_STA); modoAP = false; }

  }
  delay(5);
}
