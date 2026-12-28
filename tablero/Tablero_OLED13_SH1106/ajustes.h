// =====================================================================
//  ajustes.h — ajustes guardados en la memoria de la placa (NVS).
//  Se cambian en http://<IP>/ajustes sin reprogramar.
// =====================================================================
#pragma once
#include <Preferences.h>
#include <nvs_flash.h>        // 2.0.11: borrar la memoria de ajustes desde la página
#include <nvs.h>              // 2.0.17: guardar directo y saber el motivo de un fallo
#include "config.h"

#define MAX_CIUDADES 24   // 2.0.32: 5 de Colombia y 19 del mundo = 6 pantallas llenas de 4 en 128x64
#define MAX_TEMAS    40   // 2.0.1: 37 de fábrica (con NASA). 1.9: 36 de fábrica (con Mercado del cacao) y sitio para 4 más. 1.4 (20-dic): más categorías de noticias (cine, música, audio, mundo)
#define MAX_MONEDAS  10
#define MAX_ACCIONES 20
#define MAX_EQUIPOS  14

struct Lugar { char nombre[24]; float lat, lon; };
struct Tema  { char nombre[28]; char consulta[120]; };
struct Equipo { char liga[24]; char nombre[32]; };

struct Ajustes {
  String wifiSsid, wifiClave, webClave;
  String nombrePlaca, nombreAP;    // 2.0.9: nombre de la placa en la red y de su red propia (Ajustes)
  String wifiSsid2, wifiClave2, wifiSsid3, wifiClave3, wifiSsid4, wifiClave4;   // 1.4: redes de respaldo
  Lugar principal;                 // Tumaco
  Lugar ciudades[MAX_CIUDADES];    // ciudades del pronóstico (hasta 4)
  float mareaLat, mareaLon;        // punto de mar frente a Tumaco
  char monedas[MAX_MONEDAS][4]; int nMonedas;
  char acciones[MAX_ACCIONES][12]; int nAcciones;
  Tema temas[MAX_TEMAS]; int nTemas;
  int segPantalla;                 // segundos por pantalla
  int segClima;                    // 1.4: segundos de las pantallas del clima
  float sisMagLista;               // magnitud mínima para listar
  bool  sisSoloHoy;                // 1.5: solo los sismos de hoy (desde la medianoche de Colombia)
  int   sisRadioLista;             // km
  float sisMagFuerte;              // advertencia fuerte si M >= esto...
  int   sisRadioFuerte;            // ...y a menos de estos km
  bool  alarmaSismo;
  int   tipoLuz;                   // 0 ninguna, 1 NeoPixel, 2 RGB cátodo común, 3 RGB ánodo común, 4 LED rojo, 5 NeoPixel y RGB
  int   brillo;                    // 1..255
  int   minLluvia;                 // 0 = sin aviso de lluvia; 2 o 5 minutos
  int   segLuz;                    // 1.4: segundos mínimos de la luz de cada aviso
  uint32_t pruebaHasta;      // 1.4 (20-dic): modo prueba 24 h: hora (UTC, s) en que termina; 0 = apagado; 1 = espera la hora
  bool  presencia, apagarNoche; int ahorroMin;
  int   wifiPot;                   // 1.9.5: potencia del Wi-Fi en décimas de dBm (85 = 8,5 dBm de fábrica)   // 1.4: modo ahorro (sensor de presencia, pantalla apagada de noche)
  float sisMagLuz; int sisHoras;   // 1.4: recuerdo de sismo con luz (magnitud y horas)
  int   tsuMin, tsuRep;            // 1.4: tsunami: minutos de alerta y cada cuántos minutos se repite (0 = no repite)
  // Fases: lo que está apagado no se descarga ni se muestra (ahorra memoria y tiempo)
  bool  verSismos, verCampo, verNoticias;
  bool  verFamilia, transiciones;   // 1.9: transiciones suaves entre pantallas (OLED y LCD)
                 // 1.9: saludo, versículo, dato curioso, frases, consejos de la casa, la mascota y reto
  bool  villancicos;                // 1.5: villancicos a la hora en punto (1 dic a 6 ene)
  bool  modoNoche; int nocheMin;    // 1.6: de noche, la hora fija y cada tantos minutos clima, luna y titulares
  int   segCacao;                   // 1.6: segundos del kilo de cacao en Colombia (quieto y parpadeando)
  int   horaApertura, horaCierre;  // fuera de esta franja solo se muestra el clima
  String urlGithub;                // carpeta de descargas de la última versión en GitHub
  bool  autoGithub;                // 2.0.5: buscar e instalar versión nueva sola (al encender y cada 6 h)
  // 2.0.5: nombres de la casa (el código es público: los nombres solo viven en la placa)
  String casaFamilia, casaNino, casaAdulto, casaMascota, recordatorio;
  String fichajesVentanas;         // 2.0.5: pretemporadas con aviso de fichajes ("01-12 al 23-01, 10-06 al 12-07"; vacío = apagado)
  // Economía (manual)
  float tasaBR, tasaBRAnt, inflacion, inflacionAnt; String inflacionMes;
  float desempleo, desempleoAnt; String desempleoMes;   // 1.4 (20-dic): DANE, a mano
  float cacaoRef; String cacaoRefFecha;                  // 1.4 (20-dic): referencia nacional (Agronet), a mano
  float cacaoSuma;                                      // 2.0.1: lo que se suma en Tumaco a Agronet (COP/kg)
  float usura; String usuraMes;    // 1.4: tasa de usura de la Superfinanciera
  float popLibranza, popCdt;       // 1.4: Banco Popular (manual; 0 = no se muestra)
  // Alertas que interrumpen la rotación
  bool  alTsunami, alPuja, alDolar, alGoles, alF1, parpadeo, zumbarAlertas;
  int   volumen;                     // 2.0.27: volumen de melodías y avisos, 0 a 100 %
  bool  alUltima; int ultimaMax;                          // 1.4: alertas por búsqueda de noticias
#define N_BUSQ 4
  char busqNombre[N_BUSQ][20]; String busqConsulta[N_BUSQ]; String txtBusq[N_BUSQ];
  int dolarBajo, dolarAlto;                                           // 1.4: aviso si el dólar baja de esto (COP)
  int siestaDesde = SIESTA_DESDE_DEF, siestaHasta = SIESTA_HASTA_DEF;   // 2.0.32: minutos desde medianoche
  bool  alClima; int silDesde, silHasta;   // alerta de lluvia/tormenta y silencio de noche
  int   tsuRadio; float pujaUmbral, dolarUmbral, parpUmbral; int uvAlerta;   // 2.0.41: parpUmbral; 2.0.42: uvAlerta
  Equipo equipos[MAX_EQUIPOS]; int nEquipos; String txtEquipos; String f1Equipo;
  // textos originales (para mostrarlos en el formulario)
  String txtPrincipal, txtCiudades, txtMarea, txtMonedas, txtAcciones, txtTemas;
};
Ajustes AJ;

// 1.4: la noticia más destacada de cada tema (búsqueda de Google Noticias, Colombia).
// Se editan en Ajustes. Cada tema se consulta cada 30 minutos, uno a la vez.
static const char* TEMAS_DEF =
  // 1.4 (20-dic): por categorías y en el orden en que salen. Cada tema trae su ventana
  // ("when:3d" = últimos 3 días) para que salga solo lo reciente y lo más relevante; si un
  // tema no tiene noticias en esa ventana, su pantalla no sale.
  // Deportes (primero en Noticias)
  // 2.0.47 (pedido suyo): todas las noticias del América (técnicos, plantel, primera A y el equipo femenino),
  // solo del América; Ferrari y Aprilia con espacio propio; Fórmula 1 y MotoGP generales; el fútbol colombiano
  "América de Cali|\"América de Cali\" (fútbol OR femenino OR técnico OR fichaje OR partido OR Liga) when:2d\n"
  "Bayern Múnich|Bayern Múnich OR \"Bayern Munich\" when:3d\n"
  "Selección Colombia|\"Selección Colombia\" when:3d\n"
  "Colombianos afuera|\"Luis Díaz\" OR \"James Rodríguez\" OR \"colombianos en el exterior\" when:3d\n"
  "Fútbol colombiano|\"Liga BetPlay\" OR \"fútbol colombiano\" OR \"Liga Femenina\" Colombia when:2d\n"
  "David Alonso|\"David Alonso\" MotoGP OR Moto2 OR Honda OR LCR when:7d\n"
  "Aprilia|Aprilia MotoGP OR Bezzecchi OR \"Jorge Martín\" when:7d\n"
  "MotoGP|MotoGP when:3d\n"
  "Ferrari|Ferrari (\"Fórmula 1\" OR F1 OR Leclerc OR Hamilton) when:3d\n"
  "Fórmula 1|\"Fórmula 1\" OR \"Gran Premio\" F1 when:3d\n"
  "Ciclismo|\"ciclismo colombiano\" OR \"ciclista colombiano\" OR BMX Colombia when:3d\n"
  "Más deportes|(pesas OR patinaje OR atletismo OR natación OR gimnasia OR voleibol) colombiano OR colombiana medalla when:3d\n"
  // Mundo: geopolítica, guerras, pandemias y medio ambiente
  "Geopolítica|geopolítica OR Trump OR OTAN OR ONU OR sanciones when:2d\n"
  "Guerras|guerra Ucrania OR Gaza OR Israel OR Irán when:2d\n"
  "Pandemias|pandemia OR epidemia OR \"brote\" OMS when:7d\n"
  "Medio ambiente|\"El Niño\" OR \"Súper Niño\" OR \"capa de ozono\" OR \"calentamiento global\" OR \"cambio climático\" when:7d\n"
  // Claude
  "Claude y Anthropic|Anthropic OR \"Claude AI\" OR \"Claude de Anthropic\" OR \"modelo Claude\" when:7d\n"
  // Ciencia y tecnología
  "Ciencia|ciencia descubrimiento científicos when:3d\n"
  "Tecnología|tecnología novedades when:3d\n"
  "IA|\"inteligencia artificial\" when:3d\n"
  "Apple|Apple iPhone OR Mac OR iPad OR chip OR procesador when:7d\n"
  "Procesadores|Nvidia OR Intel OR AMD OR Qualcomm chip OR procesador when:7d\n"
  "Starlink y SpaceX|Starlink OR SpaceX when:7d\n"
  "NASA|NASA (misión OR espacial OR Artemis OR telescopio OR astronautas OR Marte OR Luna) when:7d\n"   // 2.0.1 (pedido suyo)
  // 2.0.1 (pedido suyo): Spotify primero, pero también las otras de música por suscripción
  "Audio y streaming|Spotify OR \"Amazon Music\" OR \"Apple Music\" OR Tidal OR Qobuz OR \"YouTube Music\" OR altavoces OR parlantes when:7d\n"
  "Microchip|\"Microchip Technology\" OR \"Microchip PIC\" OR microcontrolador when:7d\n"
  "Arduino y ESP32|Arduino OR ESP32 OR Espressif when:7d\n"
  "Robótica educativa|\"robótica educativa\" when:7d\n"
  // Colombia y educación
  "Min. Educación|\"Ministerio de Educación\" Colombia when:3d\n"
  "Educación Tumaco|\"Secretaría de Educación\" Tumaco when:7d\n"
  "Colombia|Colombia Gobierno OR Congreso noticia nacional when:2d\n"
  // Cine y música
  "Cine|taquilla OR estreno película OR Netflix OR \"Disney+\" OR \"Paramount+\" when:3d\n"
  "Hollywood|actor OR actriz Hollywood when:3d\n"
  "Música latina|cantante latino pop OR rap OR reguetón when:3d\n"
  "Pausini y Ramazzotti|\"Laura Pausini\" OR \"Eros Ramazzotti\" when:7d\n"
  "Dua Lipa|\"Dua Lipa\" when:7d\n"
  "Pop rock 80 y 90|banda pop rock \"años 80\" OR \"años 90\" gira OR regreso when:7d\n"
  "Reggae|\"Alpha Blondy\" OR reggae when:7d\n"
  // Campo
  "Cacao y café|precio cacao OR café Colombia when:7d\n"
  // 1.9 (22-dic): el mercado del cacao: bolsa, clima en África y la norma europea antideforestación
  "Mercado del cacao|cacao bolsa OR futuros OR \"Costa de Marfil\" OR Ghana OR \"antideforestación\" OR EUDR when:7d";

static bool leerLugar(const String& s, Lugar& L) {      // "Tumaco;1.807;-78.765"
  int a = s.indexOf(';'), b = s.indexOf(';', a + 1);
  if (a <= 0 || b <= a) return false;
  snprintf(L.nombre, sizeof(L.nombre), "%s", s.substring(0, a).c_str());
  L.lat = s.substring(a + 1, b).toFloat(); L.lon = s.substring(b + 1).toFloat();
  return true;
}
static int leerLista(const String& s, char dest[][12], int maxN, int maxLen) {   // "AMZN, MSFT"
  int n = 0, i = 0;
  while (i < (int)s.length() && n < maxN) {
    int j = s.indexOf(',', i); if (j < 0) j = s.length();
    String t = s.substring(i, j); t.trim(); t.toUpperCase();
    if (t.length() > 0 && (int)t.length() < maxLen) { snprintf(dest[n], maxLen, "%s", t.c_str()); n++; }
    i = j + 1;
  }
  return n;
}

void interpretarAjustes() {
  if (!leerLugar(AJ.txtPrincipal, AJ.principal)) leerLugar(CIUDAD_PRINCIPAL_DEF, AJ.principal);
  // ciudades: una por línea
  int n = 0, i = 0; String c = AJ.txtCiudades;
  while (i < (int)c.length() && n < MAX_CIUDADES) {
    int j = c.indexOf('\n', i); if (j < 0) j = c.length();
    String l = c.substring(i, j); l.trim();
    if (l.length() && leerLugar(l, AJ.ciudades[n])) n++;
    i = j + 1;
  }
  for (; n < MAX_CIUDADES; n++) AJ.ciudades[n].nombre[0] = 0;
  int a = AJ.txtMarea.indexOf(';');
  AJ.mareaLat = a > 0 ? AJ.txtMarea.substring(0, a).toFloat() : 1.82f;
  AJ.mareaLon = a > 0 ? AJ.txtMarea.substring(a + 1).toFloat() : -78.80f;
  char tmp[MAX_MONEDAS][12];
  AJ.nMonedas = leerLista(AJ.txtMonedas, tmp, MAX_MONEDAS, 4);
  for (int k = 0; k < AJ.nMonedas; k++) snprintf(AJ.monedas[k], 4, "%s", tmp[k]);
  AJ.nAcciones = leerLista(AJ.txtAcciones, AJ.acciones, MAX_ACCIONES, 12);
  // temas: "Nombre|consulta" por línea
  n = 0; i = 0; String t = AJ.txtTemas;
  while (i < (int)t.length() && n < MAX_TEMAS) {
    int j = t.indexOf('\n', i); if (j < 0) j = t.length();
    String l = t.substring(i, j); l.trim();
    int p = l.indexOf('|');
    if (p > 0 && p < (int)l.length() - 1) {
      snprintf(AJ.temas[n].nombre, sizeof(AJ.temas[n].nombre), "%s", l.substring(0, p).c_str());
      snprintf(AJ.temas[n].consulta, sizeof(AJ.temas[n].consulta), "%s", l.substring(p + 1).c_str());
      n++;
    }
    i = j + 1;
  }
  AJ.nTemas = n;
  // equipos: "liga|nombre" por línea
  n = 0; i = 0; String q = AJ.txtEquipos;
  while (i < (int)q.length() && n < MAX_EQUIPOS) {
    int j = q.indexOf('\n', i); if (j < 0) j = q.length();
    String l = q.substring(i, j); l.trim();
    int p = l.indexOf('|');
    if (p > 0 && p < (int)l.length() - 1) {
      String lg = l.substring(0, p); lg.trim(); lg.toLowerCase();
      String nm = l.substring(p + 1); nm.trim();
      snprintf(AJ.equipos[n].liga, sizeof(AJ.equipos[n].liga), "%s", lg.c_str());
      snprintf(AJ.equipos[n].nombre, sizeof(AJ.equipos[n].nombre), "%s", nm.c_str());
      n++;
    }
    i = j + 1;
  }
  AJ.nEquipos = n;
  AJ.f1Equipo.trim(); AJ.f1Equipo.toLowerCase();
  for (int k = 0; k < N_BUSQ; k++) {                 // "NOMBRE|búsqueda"; vacío = apagada
    String b = AJ.txtBusq[k]; b.trim(); int p = b.indexOf('|');
    if (p > 0) { snprintf(AJ.busqNombre[k], sizeof(AJ.busqNombre[k]), "%s", b.substring(0, p).c_str()); AJ.busqConsulta[k] = b.substring(p + 1); AJ.busqConsulta[k].trim(); }
    else { AJ.busqNombre[k][0] = 0; AJ.busqConsulta[k] = ""; }
  }
  if (AJ.dolarUmbral < 0.2f) AJ.dolarUmbral = 0.2f;
  if (!(AJ.parpUmbral >= 0.1f)) AJ.parpUmbral = PARPADEO_UMBRAL_DEF;
  if (AJ.uvAlerta < 1 || AJ.uvAlerta > 15) AJ.uvAlerta = UV_ALERTA_DEF;
  if (AJ.segPantalla < 3) AJ.segPantalla = 3;
  if (AJ.segPantalla > 120) AJ.segPantalla = 120;
  if (AJ.segClima < 3) AJ.segClima = 3;
  if (AJ.segClima > 120) AJ.segClima = 120;
  if (AJ.brillo < 1) AJ.brillo = 1;
  if (AJ.brillo > 255) AJ.brillo = 255;
}

// 1.4: al pasar de una versión anterior se toman los valores nuevos de fábrica de
// lo que cambió en esta revisión (segundos por pantalla, ciudades con Pereira,
// temas de noticias, equipos, noticias encendidas, silencio desde las 9 p. m. y las dos luces a la vez). La red Wi-Fi, las claves y
// lo demás que usted guardó se conservan.
#define AJUSTES_VERSION 25   // 2.0.47: temas de deportes y COLCAP -> Espressif   // las redes de config.h van aparte, por huella (1.9.6)
String cambiarTemaMotoGP(const String& t) {
  const char* viejo = "MotoGP|MotoGP \"David Alonso\" OR Aprilia";
  int a = t.indexOf(viejo);
  if (a < 0) return t;
  int b = a + strlen(viejo);
  if (b < (int)t.length() && t[b] != '\n' && t[b] != '\r') return t;   // no es la línea entera
  return t.substring(0, a) +
         "David Alonso|\"David Alonso\" MotoGP OR Moto2 OR Honda OR LCR when:7d\n"
         "Aprilia|Aprilia MotoGP when:7d" + t.substring(b);
}
// 2.0.1: si él tiene guardada la línea de fábrica de "Audio y streaming", se cambia por la nueva
// (con Apple Music y YouTube Music). Si la editó, se respeta.
String cambiarTemaStreaming(const String& t) {
  const char* vieja = "Audio y streaming|Spotify OR Qobuz OR Tidal OR \"Amazon Music\" OR altavoces OR parlantes when:7d";
  const char* nueva = "Audio y streaming|Spotify OR \"Amazon Music\" OR \"Apple Music\" OR Tidal OR Qobuz OR \"YouTube Music\" OR altavoces OR parlantes when:7d";
  int a = t.indexOf(vieja); if (a < 0) return t;
  return t.substring(0, a) + nueva + t.substring(a + strlen(vieja));
}
// 2.0.1: tema "NASA" después de "Starlink y SpaceX" (si él ya tiene temas guardados)
String agregarTemaNasa(const String& t) {
  if (t.indexOf("NASA|") >= 0) return t;
  const char* linea = "NASA|NASA (misión OR espacial OR Artemis OR telescopio OR astronautas OR Marte OR Luna) when:7d";
  int a = t.indexOf("Starlink y SpaceX|");
  if (a == 0 || (a > 0 && t[a - 1] == '\n')) { int b = t.indexOf('\n', a); if (b < 0) return t + "\n" + linea;
    return t.substring(0, b + 1) + linea + "\n" + t.substring(b + 1); }
  return t + (t.endsWith("\n") ? "" : "\n") + linea;
}
String agregarTemaClaude(const String& t) {
  if (t.indexOf("Anthropic") >= 0) return t;                  // ya lo tiene
  const char* linea = "Claude y Anthropic|Anthropic OR \"Claude AI\" OR \"Claude de Anthropic\" OR \"modelo Claude\" when:7d";
  int a = t.indexOf("IA|");
  if (a == 0 || (a > 0 && t[a - 1] == '\n')) {                   // justo después de la línea de IA
    int b = t.indexOf('\n', a);
    if (b < 0) return t + "\n" + linea;
    return t.substring(0, b + 1) + linea + "\n" + t.substring(b + 1);
  }
  return t + (t.endsWith("\n") ? "" : "\n") + linea;          // si no hay IA, al final
}
// 2.0.47: cambia o agrega líneas de temas. viejas = líneas de fábrica anteriores (se cambian por la nueva
// solo si están igual); si el tema no está, se agrega después de la línea "despues".
static String reemplazarLineaTema(String t, const char* vieja, const char* nueva) {
  int a = t.indexOf(vieja); if (a < 0) return t;
  return t.substring(0, a) + nueva + t.substring(a + strlen(vieja));
}
static String agregarTemaTras(String t, const char* nombre, const char* linea, const char* despues) {
  if (t.startsWith(String(nombre) + "|") || t.indexOf(String("\n") + nombre + "|") >= 0) return t;   // ya está
  int n = 1; for (int i = 0; i < (int)t.length(); i++) if (t[i] == '\n') n++;
  if (n >= MAX_TEMAS) return t;                                                                       // no cabe
  int a = t.startsWith(String(despues) + "|") ? 0 : t.indexOf(String("\n") + despues + "|");
  if (a < 0) return t + (t.endsWith("\n") ? "" : "\n") + linea;
  if (a > 0) a++;
  int f = t.indexOf('\n', a); if (f < 0) return t + "\n" + linea;
  return t.substring(0, f + 1) + linea + "\n" + t.substring(f + 1);
}
String migrarTemasDeportes(String t) {
  t = reemplazarLineaTema(t, "América de Cali|\"América de Cali\" when:3d", "América de Cali|\"América de Cali\" (fútbol OR femenino OR técnico OR fichaje OR partido OR Liga) when:2d");
  t = reemplazarLineaTema(t, "Aprilia|Aprilia MotoGP when:7d", "Aprilia|Aprilia MotoGP OR Bezzecchi OR \"Jorge Martín\" when:7d");
  t = reemplazarLineaTema(t, "Fórmula 1|\"Fórmula 1\" Ferrari when:3d", "Fórmula 1|\"Fórmula 1\" OR \"Gran Premio\" F1 when:3d");
  t = agregarTemaTras(t, "MotoGP", "MotoGP|MotoGP when:3d", "Aprilia");
  t = agregarTemaTras(t, "Ferrari", "Ferrari|Ferrari (\"Fórmula 1\" OR F1 OR Leclerc OR Hamilton) when:3d", "MotoGP");
  t = agregarTemaTras(t, "Fútbol colombiano", "Fútbol colombiano|\"Liga BetPlay\" OR \"fútbol colombiano\" OR \"Liga Femenina\" Colombia when:2d", "Colombianos afuera");
  return t;
}
// 1.9.6: huella (FNV-1a de 32 bits) de las redes y claves escritas en config.h
static inline uint32_t huellaTexto(uint32_t h, const char* s) { while (*s) { h ^= (uint8_t)*s++; h *= 16777619u; } h ^= 0x1F; h *= 16777619u; return h; }
static inline uint32_t huellaRedesConfig() {
  const char* r[8] = {WIFI_SSID_DEF, WIFI_CLAVE_DEF, WIFI_SSID2_DEF, WIFI_CLAVE2_DEF, WIFI_SSID3_DEF, WIFI_CLAVE3_DEF, WIFI_SSID4_DEF, WIFI_CLAVE4_DEF};
  uint32_t h = 2166136261u; for (const char* s : r) h = huellaTexto(h, s);
  return h ? h : 1;                                // 0 queda para "sin huella guardada"
}
static inline bool hayRedEnConfig() { return WIFI_SSID_DEF[0] || WIFI_SSID2_DEF[0] || WIFI_SSID3_DEF[0] || WIFI_SSID4_DEF[0]; }
bool redesDeConfig = false;                         // true si en este arranque se tomaron las redes de config.h
void liberarCopiaVieja();                           // cache.h (2.0.7)
static bool igualDeFabrica(String v, const char* def);   // 2.0.12
void migrarAjustes() {
  liberarCopiaVieja();                              // 2.0.7: primero libera la memoria de ajustes
  Preferences p; p.begin("tablero", false);
  int v = p.getInt("ajver", 0);
  if (v < 14) {
    p.remove("seg"); p.remove("ciudades"); p.remove("temas"); p.remove("equipos"); p.remove("vnot"); p.remove("sild"); p.remove("luz"); p.remove("monedas"); p.remove("brillo");
    // a las acciones guardadas se les suman los índices nuevos (sin borrar las suyas)
    String acc = p.getString("acciones", "");
    if (acc.length()) {
      const char* nuevos[] = {"EC", "CIB", "AVAL", "^GSPC", "^DJI", "^IXIC", "^SOX", "^COLCAP"};
      for (const char* n : nuevos) {                     // que no esté ya como símbolo completo
        String b = String(",") + acc + ","; if (b.indexOf(String(",") + n + ",") < 0) { acc += ","; acc += n; }
      }
      p.putString("acciones", acc);
    }
  }
  // 15 (19-dic-2026): silencio de noche de 22 a 5 (antes 21 a 6). Se borra lo guardado para
  // que la placa tome el horario nuevo; lo demás de Ajustes se conserva.
  if (v < 15) { p.remove("sild"); p.remove("silh"); }
  // 16 (20-dic-2026): el tema MotoGP de fábrica se parte en "David Alonso" y "Aprilia".
  // Solo se cambia si la línea guardada es la de fábrica; si él la editó, se respeta.
  if (v < 16) {
    String t = p.getString("temas", "");
    if (t.length()) {
      String t2 = cambiarTemaMotoGP(t);
      if (t2 != t) p.putString("temas", t2);
    }
  }
  // 17 (20-dic-2026): tema nuevo "Claude y Anthropic", después de IA (si él ya tiene temas guardados)
  if (v < 17) {
    String t = p.getString("temas", "");
    if (t.length()) { String t2 = agregarTemaClaude(t); if (t2 != t) p.putString("temas", t2); }
  }
  // 18 (20-dic-2026): noticias por categorías (deportes primero, mundo, cine, música, audio) y
  // acciones reagrupadas (12 tecnológicas, 4 colombianas con Tecnoglass, 4 índices). Él pidió
  // la lista nueva completa: se borran los temas y las acciones guardados para tomar la de
  // fábrica. Lo demás de Ajustes (redes, claves, equipos, horarios) se conserva.
  if (v < 18) { p.remove("temas"); p.remove("acciones"); p.remove("vsis"); p.remove("vcampo"); }   // y luna y sismos encendidos
  // 19 (21-dic-2026): ciudades nuevas (Medellín y 11 capitales del mundo): se borra la lista guardada
  if (v < 19) p.remove("ciudades");
  if (v < 20) { p.remove("ciudades"); p.remove("temas"); }      // 1.9: Brasil y Sídney; tema "Mercado del cacao"
  // 21 (23-dic-2026, 2.0.1): si la referencia del cacao guardada es la vieja de noviembre
  // (13.904), pasa a la de diciembre; si él escribió otra, se respeta.
  if (v < 21) { String t = p.getString("temas", ""); if (t.length()) { String t2 = agregarTemaNasa(cambiarTemaStreaming(t)); if (t2 != t) p.putString("temas", t2); } }
  if (v < 21) { float c = p.getFloat("cacref", -1); if (c > 13903.5f && c < 13904.5f) { p.remove("cacref"); p.remove("cacreff"); } }
  // 2.0.5 (24-dic, pedido suyo): actualización sola desde GitHub, encendida y con la carpeta del repositorio
  // 2.0.5: si esta placa se cargó por cable con datos_privados.h, sus nombres quedan guardados en
  // la placa; así las versiones que llegan de GitHub (sin nombres) los siguen mostrando.
  // 2.0.16 (falla que él vio): si los nombres se escribieron directo en config.h (sin
  // datos_privados.h), antes NO se copiaban a la placa: vivían solo dentro del programa y se
  // perdían con la primera versión de GitHub. Ahora se copian siempre que sean distintos de los
  // genéricos de fábrica, y se leen de vuelta.
  { struct { const char* k; const char* v; const char* gen; } N[] = {{"casfam", PRIV_FAMILIA, ""}, {"casnin", PRIV_NINO, "el niño"},
      {"casadu", PRIV_ADULTO, "mamá"}, {"casmas", PRIV_MASCOTA, "la mascota"}, {"recnoc", PRIV_RECORDATORIO, ""}};
    for (auto& x : N) {
      bool propio = PRIV_HAY || (x.v[0] && strcmp(x.v, x.gen));
      if (propio && !p.isKey(x.k)) { p.putString(x.k, x.v); if (p.getString(x.k, "-") != x.v) Serial.printf("[Ajustes] NO se pudo guardar %s\n", x.k); }
    } }
  // 2.0.9: si esta placa se cargó por cable con otro nombre en config.h, ese nombre queda
  // guardado en la placa, así no vuelve a «tablero» cuando llega una versión de GitHub.
  if (!p.isKey("hostred") && strcmp(NOMBRE_RED_PLACA, "tablero")) p.putString("hostred", NOMBRE_RED_PLACA);
  if (!p.isKey("apnom") && strcmp(AP_NOMBRE, "Tablero-Config")) p.putString("apnom", AP_NOMBRE);
  // 2.0.5 (pedido suyo): goles del América también en Copa BetPlay, Libertadores y Sudamericana
  if (v < 22 && p.isKey("equipos")) {
    String e = p.getString("equipos", ""); const char* nuevas[3] = {"col.copa|América de Cali", "conmebol.libertadores|América de Cali", "conmebol.sudamericana|América de Cali"};
    int n = 0; for (int i = 0; i < (int)e.length(); i++) if (e[i] == '\n') n++; if (e.length() && !e.endsWith("\n")) n++;
    for (int k = 0; k < 3 && n < MAX_EQUIPOS; k++) if (e.indexOf(nuevas[k]) < 0) { if (e.length() && !e.endsWith("\n")) e += "\n"; e += nuevas[k]; n++; }
    p.putString("equipos", e);
  }
  // 23 (25-dic-2026, 2.0.8): el aviso del dólar guardaba su marca del día en "dolbajo" y
  // "dolalto", las mismas claves de los umbrales de Ajustes (números). Después de un aviso, la
  // clave quedaba como texto y el umbral ya no se podía guardar. Las marcas pasan a otras claves;
  // si la clave quedó como texto, se borra (el umbral vuelve al de fábrica hasta que lo escriba).
  if (v < 23) {
    for (const char* k : {"dolbajo", "dolalto"})
      if (p.isKey(k) && p.getInt(k, -12345) == -12345 && p.getString(k, "").length()) { p.remove(k); Serial.printf("[Ajustes] %s estaba como texto: se borra\n", k); }
  }
  // 24 (25-dic-2026, 2.0.12): se borran las listas guardadas que son iguales a las de fábrica
  if (v < 24) {
    struct { const char* k; const char* d; } L[] = {{"principal", CIUDAD_PRINCIPAL_DEF}, {"ciudades", CIUDADES_DEF}, {"marea", MAREA_DEF},
      {"monedas", MONEDAS_DEF}, {"acciones", ACCIONES_DEF}, {"temas", TEMAS_DEF}, {"busq1", BUSQ1_DEF}, {"busq2", BUSQ2_DEF},
      {"busq3", BUSQ3_DEF}, {"busq4", BUSQ4_DEF}, {"equipos", EQUIPOS_DEF}, {"f1eq", F1_EQUIPO_DEF}, {"fichven", FICHAJES_VENTANAS_DEF}};
    int n = 0;
    for (auto& x : L) if (p.isKey(x.k) && igualDeFabrica(p.getString(x.k, ""), x.d)) { p.remove(x.k); n++; }
    if (n) Serial.printf("[Ajustes] %d listas iguales a las de fábrica: se borran para liberar memoria\n", n);
  }
  if (v < 22) { String g = p.getString("urlgh", ""); if (!g.length() || g.indexOf("SU_USUARIO") >= 0) p.remove("urlgh"); }
  // 25 (28-dic-2026, 2.0.47, pedido suyo): temas de deportes nuevos (Ferrari y MotoGP aparte, fútbol
  // colombiano) y el América con todas sus noticias. Si él tiene temas guardados, las líneas de fábrica
  // viejas se cambian por las nuevas y se agregan las que faltan; las que él editó se respetan.
  // Las acciones guardadas: el COLCAP (sin fuente diaria) pasa a Espressif.
  if (v < 25) {
    String t = p.getString("temas", "");
    if (t.length()) { String t2 = migrarTemasDeportes(t); if (t2 != t) p.putString("temas", t2); }
    String acc = p.getString("acciones", "");
    if (acc.length() && acc.indexOf("^COLCAP") >= 0) { acc.replace("^COLCAP", "688018.SS"); p.putString("acciones", acc); }
  }
  if (v < AJUSTES_VERSION) p.putInt("ajver", AJUSTES_VERSION);
  // 1.9.6 (23-dic-2026): config.h manda cuando cambian SUS redes. La placa guarda una huella
  // de las redes que traía el código. Si se carga un código con redes distintas en config.h,
  // se toman esas (las 4 redes con sus claves) sin borrar la flash ni tocar los demás ajustes.
  // Si las redes de config.h no cambiaron, se respeta lo que se guardó en la página de ajustes.
  // Si config.h no trae ninguna red, nunca se borran las de la página.
  // 2.0.10 (25-dic, falla que él vio): las redes de config.h se escriben en la placa y se leen de
  // vuelta. La huella solo se guarda si todas quedaron; si no, se reintenta en el próximo
  // arranque. Antes la huella se guardaba aunque la escritura fallara (memoria llena): la red
  // vivía solo dentro del programa y se perdía con la primera versión de GitHub. Además, si
  // config.h trae una red y la placa no tiene esa clave guardada, se guarda aunque la huella
  // no haya cambiado. Una red que él borró en Ajustes (clave guardada vacía) no se repone.
  uint32_t h = huellaRedesConfig();
  bool cambio = p.getUInt("whuella", 0) != h;
  if (hayRedEnConfig()) {
    const char* KS[4] = {"ssid", "ssid2", "ssid3", "ssid4"}; const char* KC[4] = {"wclave", "wclave2", "wclave3", "wclave4"};
    const char* VS[4] = {WIFI_SSID_DEF, WIFI_SSID2_DEF, WIFI_SSID3_DEF, WIFI_SSID4_DEF};
    const char* VC[4] = {WIFI_CLAVE_DEF, WIFI_CLAVE2_DEF, WIFI_CLAVE3_DEF, WIFI_CLAVE4_DEF};
    bool todo = true;
    for (int i = 0; i < 4; i++) {
      if (!cambio && (p.isKey(KS[i]) || !VS[i][0])) continue;
      p.putString(KS[i], VS[i]); p.putString(KC[i], VC[i]);
      bool ok = p.getString(KS[i], "-") == VS[i] && p.getString(KC[i], "-") == VC[i];
      if (!ok) { todo = false; Serial.printf("[Wi-Fi] NO se pudo guardar la red %d de config.h en la placa\n", i + 1); }
      redesDeConfig = true;
    }
    if (todo && cambio) p.putUInt("whuella", h);
  } else if (cambio) p.putUInt("whuella", h);
  p.end();
}
void cargarAjustes() {
  migrarAjustes();
  Preferences p; p.begin("tablero", true);
  AJ.wifiSsid  = p.getString("ssid", WIFI_SSID_DEF);
  AJ.wifiClave = p.getString("wclave", WIFI_CLAVE_DEF);
  AJ.wifiSsid2 = p.getString("ssid2", WIFI_SSID2_DEF); AJ.wifiClave2 = p.getString("wclave2", WIFI_CLAVE2_DEF);
  AJ.wifiSsid3 = p.getString("ssid3", WIFI_SSID3_DEF); AJ.wifiClave3 = p.getString("wclave3", WIFI_CLAVE3_DEF);
  AJ.wifiSsid4 = p.getString("ssid4", WIFI_SSID4_DEF); AJ.wifiClave4 = p.getString("wclave4", WIFI_CLAVE4_DEF);
  AJ.webClave  = p.getString("webclave", WEB_CLAVE_DEF);
  AJ.nombrePlaca = p.getString("hostred", ""); AJ.nombreAP = p.getString("apnom", "");   // 2.0.9
  AJ.txtPrincipal = p.getString("principal", CIUDAD_PRINCIPAL_DEF);
  AJ.txtCiudades  = p.getString("ciudades", CIUDADES_DEF);
  AJ.txtMarea     = p.getString("marea", MAREA_DEF);
  AJ.txtMonedas   = p.getString("monedas", MONEDAS_DEF);
  AJ.txtAcciones  = p.getString("acciones", ACCIONES_DEF);
  AJ.txtTemas     = p.getString("temas", TEMAS_DEF);
  AJ.segPantalla  = p.getInt("seg", SEG_PANTALLA_DEF);
  AJ.segClima     = p.getInt("segc", SEG_CLIMA_DEF);
  AJ.segLuz       = constrain(p.getInt("luzseg", SEG_LUZ_DEF), 3, 120);
  AJ.presencia    = p.getBool("pres", false);
  AJ.apagarNoche  = p.getBool("apnoche", false);
  AJ.pruebaHasta  = p.getUInt("prhasta", 0);
  AJ.ahorroMin    = constrain(p.getInt("ahorro", AHORRO_MIN_DEF), 1, 120);
  AJ.wifiPot      = p.getInt("wpot", WIFI_POTENCIA_REDUCIDA ? 85 : 195);   // 1.9.5
  AJ.tsuMin       = constrain(p.getInt("tsumin", TSU_MIN_DEF), 5, 180);
  AJ.sisMagLuz    = p.getFloat("smluz", SIS_MAG_LUZ_DEF);
  AJ.sisHoras     = constrain(p.getInt("shoras", SIS_HORAS_DEF), 0, 24);
  AJ.tsuRep       = constrain(p.getInt("tsurep", TSU_REP_DEF), 0, 60);
  AJ.sisMagLista  = p.getFloat("smag", 4.5f);
  AJ.sisRadioLista= p.getInt("sradio", 800);
  AJ.sisSoloHoy   = p.getBool("shoy", false);   // 1.5: apagado de fábrica
  AJ.sisMagFuerte = p.getFloat("sfmag", 5.0f);
  AJ.sisRadioFuerte = p.getInt("sfradio", 250);
  AJ.alarmaSismo  = p.getBool("alarma", true);
  AJ.tipoLuz      = p.getInt("luz", LUZ_TIPO_DEF);   // de fábrica, el de config.h
  AJ.brillo       = p.getInt("brillo", 255);   // 1.4: brillo pleno de fábrica
  AJ.minLluvia    = p.getInt("lluvia", 5);
  AJ.verSismos    = p.getBool("vsis", true);    // 1.4 (20-dic): encendido de fábrica (categoría Sismos)
  AJ.villancicos  = p.getBool("vill", true);    // 1.5
  AJ.modoNoche    = p.getBool("mnoc", true);    // 1.6: encendido de fábrica
  AJ.nocheMin     = constrain(p.getInt("nmin", 2), 1, 10);
  AJ.segCacao     = constrain(p.getInt("segcac", 10), 3, 60);
  AJ.verFamilia   = p.getBool("vfam", true);
  AJ.transiciones = p.getBool("trans", true);    // 1.9: encendido de fábrica
  AJ.verCampo     = p.getBool("vcampo", true);  // luna, marea, guía (1.4: encendido de fábrica)
  AJ.verNoticias  = p.getBool("vnot", true);    // 1.4: encendidas (ciencia, tecnología, MEN, Congreso...)
  AJ.horaApertura = p.getInt("hab", 6);
  AJ.horaCierre   = p.getInt("hcie", 20);
  AJ.urlGithub    = p.getString("urlgh", URL_GITHUB_DEF);   // 2.0.5: de fábrica, la del repositorio
  AJ.autoGithub   = p.getBool("autogh", AUTO_GITHUB_DEF);   // 2.0.19: apagada de fábrica mientras se revisa por qué las OLED pierden los ajustes
  AJ.casaFamilia  = p.getString("casfam", PRIV_FAMILIA);    // 2.0.5: ver datos_privados.h
  AJ.casaNino     = p.getString("casnin", PRIV_NINO);
  AJ.casaAdulto   = p.getString("casadu", PRIV_ADULTO);
  AJ.casaMascota  = p.getString("casmas", PRIV_MASCOTA);
  AJ.recordatorio = p.getString("recnoc", PRIV_RECORDATORIO);
  AJ.fichajesVentanas = p.getString("fichven", FICHAJES_VENTANAS_DEF);
  AJ.tasaBR       = p.getFloat("tbr", TASA_BR_DEF);
  AJ.tasaBRAnt    = p.getFloat("tbra", TASA_BR_ANT_DEF);
  AJ.inflacion    = p.getFloat("infl", INFLACION_DEF);
  AJ.inflacionAnt = p.getFloat("infla", INFLACION_ANT_DEF);
  AJ.inflacionMes = p.getString("inflm", INFLACION_MES_DEF);
  AJ.desempleo    = p.getFloat("desem", DESEMPLEO_DEF);
  AJ.desempleoAnt = p.getFloat("desema", DESEMPLEO_ANT_DEF);
  AJ.desempleoMes = p.getString("desemm", DESEMPLEO_MES_DEF);
  AJ.cacaoRef     = p.getFloat("cacref", CACAO_REF_DEF);
  AJ.cacaoRefFecha= p.getString("cacreff", CACAO_REF_FECHA_DEF);
  AJ.cacaoSuma    = 0;   // 2.0.35 (pedido suyo): el cacao tal como lo publica Agronet, sin sumar nada (antes "cacsum")
  AJ.usura        = p.getFloat("usura", USURA_DEF);
  AJ.usuraMes     = p.getString("usuram", USURA_MES_DEF);
  AJ.popLibranza  = p.getFloat("poplib", POP_LIBRANZA_DEF);
  AJ.popCdt       = p.getFloat("popcdt", POP_CDT_DEF);
  AJ.alTsunami    = p.getBool("atsu", true);
  AJ.alUltima     = p.getBool("aulti", true);
  AJ.ultimaMax    = p.getInt("ultmax", ULTIMA_MAX_DEF);
  AJ.txtBusq[0] = p.getString("busq1", BUSQ1_DEF); AJ.txtBusq[1] = p.getString("busq2", BUSQ2_DEF); AJ.txtBusq[2] = p.getString("busq3", BUSQ3_DEF);
  AJ.txtBusq[3] = p.getString("busq4", BUSQ4_DEF);
  AJ.dolarBajo    = p.getInt("dolbajo", DOLAR_BAJO_DEF);
  AJ.dolarAlto    = p.getInt("dolalto", DOLAR_ALTO_DEF);
  AJ.alPuja       = p.getBool("apuja", true);
  AJ.alDolar      = p.getBool("adol", true);
  AJ.alGoles      = p.getBool("agol", true);
  AJ.alF1         = p.getBool("af1", true);
  AJ.parpadeo     = p.getBool("parp", true);
  AJ.zumbarAlertas= p.getBool("azum", true);
  AJ.volumen = constrain(p.getInt("vol", VOLUMEN_PCT_DEF), 0, 100);   // 2.0.27
  AJ.siestaDesde = constrain(p.getInt("sied", SIESTA_DESDE_DEF), 0, 1439);   // 2.0.32
  AJ.siestaHasta = constrain(p.getInt("sieh", SIESTA_HASTA_DEF), 0, 1439);
  AJ.alClima      = p.getBool("aclima", true);
  AJ.silDesde     = constrain(p.getInt("sild", SILENCIO_DESDE_DEF), 0, 23);
  AJ.silHasta     = constrain(p.getInt("silh", SILENCIO_HASTA_DEF), 0, 23);
  AJ.tsuRadio     = p.getInt("tsurad", TSUNAMI_RADIO_DEF);
  AJ.pujaUmbral   = p.getFloat("pujam", PUJA_UMBRAL_DEF);
  AJ.dolarUmbral  = p.getFloat("dolp", DOLAR_UMBRAL_DEF);
  AJ.parpUmbral   = p.getFloat("parpu", PARPADEO_UMBRAL_DEF);  // 2.0.42: clave propia (en la 2.0.41 chocaba con «parp», la casilla del parpadeo de alertas)
  AJ.uvAlerta     = p.getInt("uval", UV_ALERTA_DEF);           // 2.0.42
  AJ.txtEquipos   = p.getString("equipos", EQUIPOS_DEF);
  AJ.f1Equipo     = p.getString("f1eq", F1_EQUIPO_DEF);
  p.end();
  interpretarAjustes();
}

// 2.0.7: cada escritura se verifica; si la memoria no la acepta, la página de Ajustes lo dice
// en lugar de reiniciar como si todo hubiera quedado guardado.
// 2.0.9 (25-dic): cada pantalla tiene su nombre de fábrica en la red, para que tres tableros en
// el mismo celular no se llamen igual («tablero»). El nombre que él escriba en Ajustes manda; al
// usarlo como nombre de red se cambian _ espacios y puntos por guion y se quitan tildes y signos
// (un nombre con _ no es válido en la red y algunos celulares lo rechazan). Lo escrito no se toca.
#if defined(PANTALLA_ST7920_128x64)
  #define NOMBRE_PLACA_DEF "tablero-lcd12864"
  #define NOMBRE_AP_DEF    "Tablero-LCD"            // corto: cabe entero en la pantalla
#elif defined(PANTALLA_SH1106_128x64)
  #define NOMBRE_PLACA_DEF "tablero-oled13"
  #define NOMBRE_AP_DEF    "Tablero-OLED13"
#elif defined(PANTALLA_SSD1306_128x64)
  #define NOMBRE_PLACA_DEF "tablero-oled096"
  #define NOMBRE_AP_DEF    "Tablero-OLED096"
#else
  #define NOMBRE_PLACA_DEF NOMBRE_RED_PLACA
  #define NOMBRE_AP_DEF    AP_NOMBRE
#endif
String nombreValidoRed(const String& s) {          // letras a-z, números y guiones; hasta 31
  String r; bool guion = false;
  for (unsigned i = 0; i < s.length() && r.length() < 31; i++) {
    unsigned char c = s[i];
    if (c >= 0xC0) {                                // letra con tilde (UTF-8): la base sin tilde
      unsigned char d = i + 1 < s.length() ? (unsigned char)s[i + 1] : 0; i++;
      char b = 0;
      if (c == 0xC3) { if (d >= 0xA0 && d <= 0xA5) b = 'a'; else if (d >= 0xA8 && d <= 0xAB) b = 'e'; else if (d >= 0xAC && d <= 0xAF) b = 'i';
                       else if (d >= 0xB2 && d <= 0xB6) b = 'o'; else if (d >= 0xB9 && d <= 0xBC) b = 'u'; else if (d == 0xB1) b = 'n';
                       else if (d >= 0x80 && d <= 0x85) b = 'a'; else if (d >= 0x88 && d <= 0x8B) b = 'e'; else if (d >= 0x8C && d <= 0x8F) b = 'i';
                       else if (d >= 0x92 && d <= 0x96) b = 'o'; else if (d >= 0x99 && d <= 0x9C) b = 'u'; else if (d == 0x91) b = 'n'; }
      if (b) { r += b; guion = false; }
      continue;
    }
    if (c >= 'A' && c <= 'Z') c += 32;
    if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) { r += (char)c; guion = false; }
    else if ((c == '-' || c == '_' || c == ' ' || c == '.') && r.length() && !guion) { r += '-'; guion = true; }
  }
  while (r.endsWith("-")) r = r.substring(0, r.length() - 1);
  return r;
}
const char* hostRed() {                            // nombre de la placa en la red (y en .local)
  static String h; String n = nombreValidoRed(AJ.nombrePlaca);
  h = n.length() ? n : String(NOMBRE_PLACA_DEF); return h.c_str();
}
const char* nombreRedPropia() {                    // la red que abre cuando no hay Wi-Fi
  static String a; String n = AJ.nombreAP; n.trim(); if (n.length() > 31) n = n.substring(0, 31);
  a = n.length() ? n : String(NOMBRE_AP_DEF); return a.c_str();
}
// 2.0.10: ¿la red i (0 a 3) está guardada en la memoria de la placa? (si no, solo está dentro del
// programa cargado por cable y una versión de GitHub la borra)
bool redGuardadaEnPlaca(int i, String* nombre = nullptr, bool* conClave = nullptr) {
  const char* KS[4] = {"ssid", "ssid2", "ssid3", "ssid4"}; const char* KC[4] = {"wclave", "wclave2", "wclave3", "wclave4"};
  Preferences p; if (!p.begin("tablero", true)) return false;
  bool hay = p.isKey(KS[i]); String n = hay ? p.getString(KS[i], "") : String();
  if (nombre) *nombre = n; if (conClave) *conClave = p.isKey(KC[i]) && p.getString(KC[i], "").length() > 0;
  p.end(); return hay && n.length();
}
// 2.0.11: marcas e historiales que no son ajustes del usuario (se vuelven a crear solos). Si la
// memoria no acepta lo que se guarda en Ajustes, se borran y se intenta otra vez.
int liberarHistoriales() {
  static const char* const K[] = {"vistos", "bhis0", "bhis1", "bhis2", "bhis3", "bhis7", "bvis0", "bvis1", "bvis2", "bvis3",
    "bdia0", "bdia1", "bdia2", "bdia3", "fichv", "fichu", "dolbajovis", "dolaltovis", "tsuvisto", "pujavisto", "refdia"};
  int n = 0; Preferences p; p.begin("tablero", false);
  for (const char* k : K) if (p.isKey(k)) { p.remove(k); n++; }
  p.end(); liberarCopiaVieja();
  Serial.printf("[Ajustes] memoria llena: se borraron %d historiales\n", n); return n;
}
// 2.0.11: borra toda la partición de ajustes (NVS), incluido lo que dejen el Wi-Fi u otras versiones
void borrarMemoriaAjustes() {
  Serial.println("[Ajustes] se borra toda la memoria de ajustes (pedido desde la página)");
  nvs_flash_erase(); nvs_flash_init();
}
// 2.0.12: las listas largas (temas, ciudades, equipos, búsquedas...) que quedan igual a las de
// fábrica no se guardan: se borra la clave y la placa usa la de fábrica. Solo los temas ocupan
// unos 2,5 KB; guardarlas sin cambios gastaba casi un tercio de la memoria de ajustes.
static bool igualDeFabrica(String v, const char* def) { String d = def; v.replace("\r", ""); d.replace("\r", ""); v.trim(); d.trim(); return v == d; }
void guardarTexto(const char* clave, const String& v);
void guardarTextoODefecto(const char* clave, const String& v, const char* def) {
  if (igualDeFabrica(v, def)) { Preferences p; p.begin("tablero", false); if (p.isKey(clave)) p.remove(clave); p.end(); return; }
  guardarTexto(clave, v);
}
// 2.0.8: si una escritura falla (por ejemplo, la clave quedó guardada con otro tipo de dato por
// una versión anterior), se borra esa clave y se escribe de nuevo una vez. Se anotan las que fallen.
int fallosGuardado = 0; String fallosClaves;
static void anotarFallo(const char* clave) {
  fallosGuardado++; if (fallosClaves.length()) fallosClaves += ", "; fallosClaves += clave;
  Serial.printf("[Ajustes] NO se guardó %s\n", clave);
}
template <typename F> static bool escribirConReintento(const char* clave, F escribir) {
  Preferences p; p.begin("tablero", false);
  bool ok = escribir(p);
  if (!ok) { p.remove(clave); ok = escribir(p); if (ok) Serial.printf("[Ajustes] %s se borró y se escribió de nuevo\n", clave); }
  p.end(); if (!ok) anotarFallo(clave); return ok;
}
// 2.0.17 (falla que él vio: «no aceptó 10 datos» con la memoria al 6 %): si un texto no se puede
// guardar con Preferences, se intenta directo con la NVS del sistema, que además dice el motivo
// exacto (el nombre del error queda en la página «No se guardó todo»).
static bool textoDirectoNvs(const char* clave, const String& v, String& motivo) {
  nvs_handle_t h; esp_err_t e = nvs_open("tablero", NVS_READWRITE, &h);
  if (e == ESP_OK) { e = nvs_set_str(h, clave, v.c_str()); if (e == ESP_ERR_NVS_TYPE_MISMATCH) { nvs_erase_key(h, clave); e = nvs_set_str(h, clave, v.c_str()); }
                     if (e == ESP_OK) e = nvs_commit(h); nvs_close(h); }
  if (e != ESP_OK) motivo = esp_err_to_name(e);
  return e == ESP_OK;
}
String motivoUltimoFallo;
void guardarTexto(const char* clave, const String& v) {
  bool ok = escribirConReintento(clave, [&](Preferences& p) { return p.putString(clave, v) == v.length() && (!v.length() || p.getString(clave, "") == v); });
  if (!ok) {
    String m;
    if (textoDirectoNvs(clave, v, m)) {               // segundo camino: funcionó, se quita de la lista de fallos
      fallosGuardado--;                               // el fallo recién anotado es el último de la lista
      if (fallosClaves.endsWith(clave)) { fallosClaves = fallosClaves.substring(0, fallosClaves.length() - strlen(clave)); while (fallosClaves.endsWith(", ")) fallosClaves = fallosClaves.substring(0, fallosClaves.length() - 2); }
      Serial.printf("[Ajustes] %s se guardó por el segundo camino\n", clave);
    } else { fallosClaves += " («" + m + "»)"; motivoUltimoFallo = m; }
  }
}
void guardarEntero(const char* clave, int v) { escribirConReintento(clave, [&](Preferences& p) { return p.putInt(clave, v) > 0; }); }
void guardarReal(const char* clave, float v) { escribirConReintento(clave, [&](Preferences& p) { return p.putFloat(clave, v) > 0; }); }
// 1.4 (20-dic): modo prueba. Mientras dura (24 h desde que se activa, aunque la placa se
// reinicie) no hay silencio de noche ni horario de mercados: todo suena, alumbra y se pide.
// Se apaga solo al cumplirse el plazo.
void guardarUInt(const char* clave, uint32_t v) { escribirConReintento(clave, [&](Preferences& p) { return p.putUInt(clave, v) > 0; }); }
bool modoPrueba() {
  if (AJ.pruebaHasta == 0) return false;
  time_t a = time(nullptr);
  if (a < 1700000000) return true;                            // aún sin hora: se da por activo
  if (AJ.pruebaHasta == 1) { AJ.pruebaHasta = (uint32_t)a + 86400UL; guardarUInt("prhasta", AJ.pruebaHasta); }   // llegó la hora: empieza a contar
  if ((uint32_t)a >= AJ.pruebaHasta) { AJ.pruebaHasta = 0; guardarUInt("prhasta", 0); Serial.println("[Prueba] terminó el modo prueba de 24 h"); return false; }
  return true;
}
void guardarBool(const char* clave, bool v) { escribirConReintento(clave, [&](Preferences& p) { return p.putBool(clave, v) > 0; }); }
