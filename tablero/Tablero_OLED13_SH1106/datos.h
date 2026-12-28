// =====================================================================
//  datos.h — descarga y lectura en flujo de cada fuente gratuita.
//  HTTPS con setInsecure(): los datos son públicos y de solo lectura,
//  no se envía ninguna clave, y así no hay que renovar certificados
//  raíz de 9 sitios distintos cuando caducan. (Ver GUIA.md.)
// =====================================================================
#pragma once
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "ajustes.h"
#include "logica.h"
#include "clima_met.h"

#define DESFASE_COL (-5 * 3600)          // Colombia: UTC-5 todo el año
static const char* AGENTE = "Mozilla/5.0 (Windows NT 10.0; Win64; x64) Tablero-ESP32C3";

// ----------------------------- almacenes -----------------------------
struct EstadoFuente { bool ok = false; long long cuando = 0; };   // cuándo (hora local) llegó el último dato bueno

Clima clima;  EstadoFuente fClima;

struct CiudadDato { float temp = NAN, max = NAN, min = NAN; int prob = -1, codigo = -1; } ciudadDato[MAX_CIUDADES + N_RESERVA];
// 2.0.32: las de reserva van después de las de la lista (ciudadDato[MAX_CIUDADES + r])
struct CiudadReserva { const char* nombre; float lat, lon; };
static const CiudadReserva RESERVA[N_RESERVA] = CIUDADES_RESERVA_DEF;
EstadoFuente fCiudades;

Extremo mareas[10]; int nMareas = 0;  EstadoFuente fMarea;

float trm = NAN, trmAnterior = NAN; char trmFecha[12] = "";   EstadoFuente fTrm;
#define MAX_TRM 15
float trmSerie[MAX_TRM]; int nTrmSerie = 0;          // TRM de los últimos 15 días hábiles (vieja -> nueva)
// Dólar en el mercado durante el día (Yahoo "COP=X", cada 15 minutos)
#define MAX_PUNTOS 100
struct DolarDia { float precio = NAN, var = NAN, cierreAnt = NAN; float serie[MAX_PUNTOS]; int n = 0; long long desde = 0; } dolar;
EstadoFuente fDolar;
// Referencia del día anterior (monedas y metales) guardada en la memoria de la placa
RefDia ref; bool refSucio = false; uint32_t refGuardado = 0;
#define REF_USD 0
#define REF_MONEDA0 1
#define REF_METAL0 (1 + MAX_MONEDAS)
float usdMercado = NAN; float monedaCop[MAX_MONEDAS]; EstadoFuente fMonedas;

struct Cripto { float usd = NAN, cop = NAN, var = NAN; } btc, eth;  EstadoFuente fCripto;
#define N_ALT 4
// Metales preciosos (gold-api.com): oro, plata, platino en USD por onza troy
const char* METALES_SIMB[3] = {"XAU", "XAG", "XPT"};
float metalUsd[3] = {NAN, NAN, NAN}; EstadoFuente fMetal[3];

struct Cotiz { float precio = NAN, var = NAN; EstadoFuente f; };
// Materias primas en Yahoo: WTI, Brent, café (centavos USD/lb), cacao (USD/t)
#define N_MATERIAS 13
const char* MATERIAS_SIMB[N_MATERIAS] = {"CL=F", "BZ=F", "KC=F", "CC=F", CARBON_SIMBOLO,     // WTI, Brent, café, cacao, carbón
                                         COBRE_SIMBOLO, AZUCAR_SIMBOLO, ARROZ_SIMBOLO, MAIZ_SIMBOLO, PROPANO_SIMBOLO,   // 1.4: cobre, azúcar, arroz, maíz, propano
                                         GAS_SIMBOLO, TRIGO_SIMBOLO, SOYA_SIMBOLO};   // 1.4 (20-dic): gas natural, trigo, soya
Cotiz materia[N_MATERIAS];
Cotiz accion[MAX_ACCIONES];

#define MAX_SISMOS 12   // 1.9: más candidatos para elegir los 5 más fuertes y cercanos de hoy y ayer
Sismo sismos[MAX_SISMOS]; int nSismos = 0;  EstadoFuente fSismos;

struct Titular { char texto[180]; char fuente[32]; };
#define TIT_POR_TEMA 1   // 1.4: solo la noticia más destacada de cada tema (ahorra memoria)
Titular titulares[MAX_TEMAS][TIT_POR_TEMA]; int nTitulares[MAX_TEMAS]; EstadoFuente fTema[MAX_TEMAS];

long long ahoraLocal() { time_t t = time(nullptr); return t > 1700000000 ? (long long)t + DESFASE_COL : 0; }
long long ahoraUTC()   { time_t t = time(nullptr); return t > 1700000000 ? (long long)t : 0; }

// ------------------------- conexión común ----------------------------
// Abre la URL y deja la respuesta lista para leer en flujo.
static bool abrir(HTTPClient& http, WiFiClientSecure& cli, const String& url, const char* cabecera = nullptr, const char* valor = nullptr,
                  const char* agente = nullptr) {
  if (WiFi.status() != WL_CONNECTED) return false;
  cli.setInsecure();
  http.useHTTP10(true);                       // sin "chunked": el JSON llega limpio al lector en flujo
  http.setTimeout(12000);
  http.setConnectTimeout(10000);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  if (!http.begin(cli, url)) return false;
  http.setUserAgent(agente ? agente : AGENTE);
  if (cabecera && valor && valor[0]) http.addHeader(cabecera, valor);
  int code = http.GET();
  if (code != HTTP_CODE_OK && code != 203) {          // 203 = MET Norway avisa que la versión envejece, pero entrega datos
    Serial.printf("[HTTP] %d en %s\n", code, url.c_str());
    http.end();
    return false;
  }
  return true;
}
static bool pedirJson(const String& url, JsonDocument& filtro, JsonDocument& doc, const char* cab = nullptr, const char* val = nullptr,
                      const char* agente = nullptr) {
  WiFiClientSecure cli; HTTPClient http;
  if (!abrir(http, cli, url, cab, val, agente)) return false;
  DeserializationError e = deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filtro));
  http.end();
  if (e) { Serial.printf("[JSON] %s en %s\n", e.c_str(), url.c_str()); return false; }
  return true;
}
static float numero(JsonVariant v) { return v.isNull() ? NAN : v.as<float>(); }
static void marcar(EstadoFuente& f, bool ok) { f.ok = ok; if (ok) f.cuando = ahoraLocal(); }

// ------------------------------ clima --------------------------------
// Primero Open-Meteo (completo: probabilidad de lluvia, UV, sol). Si falla,
// MET Norway (sin clave, otro país, otros servidores). Si fallan los dos,
// la pantalla sigue con el último dato bueno y marca su hora.
static bool bajarClimaOpenMeteo() {
  char url[600];
  snprintf(url, sizeof(url),
    "https://api.open-meteo.com/v1/forecast?latitude=%.3f&longitude=%.3f"
    "&current=temperature_2m,relative_humidity_2m,apparent_temperature,weather_code,pressure_msl,"
    "wind_speed_10m,wind_direction_10m,precipitation,uv_index,is_day"
    "&hourly=temperature_2m,precipitation_probability,weather_code,pressure_msl&past_hours=3&forecast_hours=12"
    "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max,uv_index_max,sunrise,sunset"
    "&forecast_days=6&timezone=America%%2FBogota", AJ.principal.lat, AJ.principal.lon);   // 1.4: 6 días = dos pantallas llenas
  JsonDocument filtro, doc;
  filtro["current"] = true;
  filtro["hourly"] = true;
  filtro["daily"] = true;
  if (!pedirJson(url, filtro, doc)) return false;
  JsonObject c = doc["current"];
  if (c["temperature_2m"].isNull()) return false;
  clima.temp = numero(c["temperature_2m"]); clima.sensacion = numero(c["apparent_temperature"]);
  clima.humedad = numero(c["relative_humidity_2m"]); clima.presion = numero(c["pressure_msl"]);
  clima.viento = numero(c["wind_speed_10m"]); clima.vientoDir = numero(c["wind_direction_10m"]);
  clima.precip = numero(c["precipitation"]); clima.uv = numero(c["uv_index"]);
  clima.codigo = c["weather_code"] | -1; clima.dia = (c["is_day"] | 1) == 1;
  long long ahoraHora = isoASegundos(c["time"] | "") / 3600 * 3600;
  JsonObject h = doc["hourly"]; JsonArray ht = h["time"];
  int n = ht.size(), idxAhora = -1;
  for (int i = 0; i < n; i++) if (isoASegundos(ht[i] | "") == ahoraHora) { idxAhora = i; break; }
  if (idxAhora < 0) idxAhora = n > 3 ? 3 : 0;
  clima.presionHace3h = idxAhora >= 3 ? numero(h["pressure_msl"][idxAhora - 3]) : NAN;
  clima.nHoras = 0;
  for (int i = idxAhora; i < n && clima.nHoras < 12; i++) {
    int k = clima.nHoras++;
    clima.horaSeg[k] = isoASegundos(ht[i] | "");
    clima.horaTemp[k] = numero(h["temperature_2m"][i]);
    clima.horaProb[k] = h["precipitation_probability"][i] | -1;
    clima.horaCod[k] = h["weather_code"][i] | -1;
    clima.horaMm[k] = NAN;
  }
  JsonObject d = doc["daily"]; JsonArray dt = d["time"];
  clima.nDias = 0;
  for (int i = 0; i < (int)dt.size() && i < MAX_DIAS; i++) {
    clima.diaSeg[i] = isoASegundos(dt[i] | "");
    clima.diaMax[i] = numero(d["temperature_2m_max"][i]); clima.diaMin[i] = numero(d["temperature_2m_min"][i]);
    clima.diaProb[i] = d["precipitation_probability_max"][i] | -1; clima.diaCod[i] = d["weather_code"][i] | -1;
    clima.diaUv[i] = numero(d["uv_index_max"][i]);
    clima.diaMm[i] = NAN;
    clima.nDias++;
  }
  const char* sr = d["sunrise"][0] | ""; const char* ss = d["sunset"][0] | "";
  if (strlen(sr) >= 16) snprintf(clima.salida, 6, "%s", sr + 11);
  if (strlen(ss) >= 16) snprintf(clima.puesta, 6, "%s", ss + 11);
  snprintf(clima.fuente, sizeof(clima.fuente), "Open-Meteo");
  return true;
}

// Respaldo: MET Norway, "locationforecast 2.0 compact". La lectura del
// JSON está en clima_met.h (se prueba en el PC con un JSON de ejemplo).
static bool bajarClimaMet() {
  char url[160];
  snprintf(url, sizeof(url), "https://api.met.no/weatherapi/locationforecast/2.0/compact?lat=%.3f&lon=%.3f",
           AJ.principal.lat, AJ.principal.lon);
  // MET pide un nombre de programa propio (no el de un navegador) y, si se quiere, un contacto
  char agente[120];
  snprintf(agente, sizeof(agente), "Tablero-ESP32C3/" VERSION "%s%s", MET_CONTACTO[0] ? " " : "", MET_CONTACTO);
  JsonDocument filtro, doc;
  filtroMet(filtro);
  if (!pedirJson(url, filtro, doc, nullptr, nullptr, agente)) return false;
  return leerClimaMet(doc, ahoraUTC(), AJ.principal.lat, AJ.principal.lon, clima);
}

bool bajarClima() {
  bool ok = bajarClimaOpenMeteo();
  if (!ok) { Serial.println("[Clima] Open-Meteo falló: uso MET Norway"); ok = bajarClimaMet(); }
  marcar(fClima, ok);
  return ok;
}

bool bajarCiudades() {
  String lat, lon; int n = 0;
  for (int i = 0; i < MAX_CIUDADES; i++) if (AJ.ciudades[i].nombre[0]) {
    if (n) { lat += ','; lon += ','; }
    lat += String(AJ.ciudades[i].lat, 3); lon += String(AJ.ciudades[i].lon, 3); n++;
  }
  if (!n) return true;
  for (int r = 0; r < N_RESERVA; r++) { lat += ','; lon += ','; lat += String(RESERVA[r].lat, 3); lon += String(RESERVA[r].lon, 3); }   // 2.0.32
  String url = "https://api.open-meteo.com/v1/forecast?latitude=" + lat + "&longitude=" + lon +
               "&current=temperature_2m,weather_code&daily=temperature_2m_max,temperature_2m_min,precipitation_probability_max"
               "&forecast_days=1&timezone=auto";   // 1.5: cada ciudad con su propio día (Tokio, París...)
  JsonDocument filtro, doc;
  // con varias ciudades Open-Meteo responde un arreglo (el primer filtro vale para todos);
  // con una sola, un objeto
  JsonObject f0 = filtro.add<JsonObject>();         // 2.0.32: con las de reserva siempre son varias (arreglo)
  f0["current"] = true; f0["daily"] = true;
  if (!pedirJson(url, filtro, doc)) { marcar(fCiudades, false); return false; }
  for (int k = 0; k < n + N_RESERVA; k++) {
    JsonVariant r = doc.as<JsonVariant>();
    if (doc.is<JsonArray>()) r = doc[k];
    int i = k < n ? k : MAX_CIUDADES + (k - n);      // 2.0.32: las de reserva, al final
    ciudadDato[i].temp = numero(r["current"]["temperature_2m"]);
    ciudadDato[i].codigo = r["current"]["weather_code"] | -1;
    ciudadDato[i].max = numero(r["daily"]["temperature_2m_max"][0]);
    ciudadDato[i].min = numero(r["daily"]["temperature_2m_min"][0]);
    ciudadDato[i].prob = r["daily"]["precipitation_probability_max"][0] | -1;
  }
  marcar(fCiudades, true);
  return true;
}

// ------------------------------ marea --------------------------------
// Open-Meteo Marine: altura del nivel del mar (modelo, incluye marea).
bool bajarMarea() {
  char url[300];
  snprintf(url, sizeof(url), "https://marine-api.open-meteo.com/v1/marine?latitude=%.3f&longitude=%.3f"
           "&hourly=sea_level_height_msl&forecast_days=3&timezone=America%%2FBogota", AJ.mareaLat, AJ.mareaLon);
  JsonDocument filtro, doc; filtro["hourly"] = true;
  if (!pedirJson(url, filtro, doc)) { marcar(fMarea, false); return false; }
  JsonArray t = doc["hourly"]["time"], v = doc["hourly"]["sea_level_height_msl"];
  static float serie[72]; int n = 0;
  for (JsonVariant x : v) { if (n >= 72) break; serie[n++] = numero(x); }
  if (n < 6) { marcar(fMarea, false); return false; }
  Extremo todos[16];
  int k = buscarExtremos(serie, n, isoASegundos(t[0] | ""), todos, 16);
  long long ahora = ahoraLocal(); nMareas = 0;
  for (int i = 0; i < k && nMareas < 10; i++) if (todos[i].seg >= ahora - 1800) mareas[nMareas++] = todos[i];
  marcar(fMarea, true);
  return true;
}

// --------------------- estado del mar (1.9, 22-dic) ---------------------
// Oleaje y mar de fondo (altura y periodo) del modelo Open-Meteo Marine, en siete puntos de la
// costa de Nariño. Cada punto está un poco mar adentro frente al lugar (en la orilla el modelo
// no siempre tiene dato); se pueden mover en config.h (PUNTOS_MAR). Es un modelo, no un
// boletín oficial: la pantalla lleva "*". La DIMAR no publica un servicio que el tablero
// pueda leer; sus boletines se consultan en su página.
struct PuntoMar { const char* nombre; const char* corto; float lat, lon; float ola = NAN, fondo = NAN, periodo = NAN, olaMax = NAN, fondoMax = NAN; };
PuntoMar mar[] = PUNTOS_MAR;
#define N_PUNTOS_MAR ((int)(sizeof(mar) / sizeof(mar[0])))
EstadoFuente fMar;
bool bajarMar() {
  String lat, lon;
  for (int i = 0; i < N_PUNTOS_MAR; i++) { if (i) { lat += ','; lon += ','; } lat += String(mar[i].lat, 3); lon += String(mar[i].lon, 3); }
  String url = "https://marine-api.open-meteo.com/v1/marine?latitude=" + lat + "&longitude=" + lon +
               "&current=wave_height,swell_wave_height,swell_wave_period"
               "&daily=wave_height_max,swell_wave_height_max&forecast_days=1&timezone=America%2FBogota";
  JsonDocument filtro, doc;
  JsonObject f0 = (N_PUNTOS_MAR > 1) ? filtro.add<JsonObject>() : filtro.to<JsonObject>();
  f0["current"] = true; f0["daily"] = true;
  if (!pedirJson(url, filtro, doc)) { marcar(fMar, false); return false; }
  int buenos = 0;
  for (int i = 0; i < N_PUNTOS_MAR; i++) {
    JsonVariant r = doc.as<JsonVariant>();
    if (doc.is<JsonArray>()) r = doc[i];
    mar[i].ola = numero(r["current"]["wave_height"]);
    mar[i].fondo = numero(r["current"]["swell_wave_height"]);
    mar[i].periodo = numero(r["current"]["swell_wave_period"]);
    mar[i].olaMax = numero(r["daily"]["wave_height_max"][0]);
    mar[i].fondoMax = numero(r["daily"]["swell_wave_height_max"][0]);
    if (!isnan(mar[i].ola)) buenos++;
  }
  marcar(fMar, buenos > 0);
  return buenos > 0;
}
// El peor estado del mar de hoy entre los siete puntos (con el máximo del día)
// 2.0.42 (falla que él vio: la marea decía «Calma» todo el tiempo aunque hubiera olas): el estado de
// ahora se tomaba solo del primer punto (Bocagrande, al abrigo de la bahía en el modelo, con olas
// pequeñas). Ahora se toma el punto de la costa con la ola más alta en este momento.
int puntoMarRep() {
  int k = -1;
  for (int i = 0; i < N_PUNTOS_MAR; i++) if (!isnan(mar[i].ola) && (k < 0 || mar[i].ola > mar[k].ola)) k = i;
  return k;
}
int nivelMarHoy(float* fondoPeor = nullptr) {
  int peor = 0; float fp = NAN;
  for (int i = 0; i < N_PUNTOS_MAR; i++) {
    float o = isnan(mar[i].olaMax) ? mar[i].ola : fmaxf(mar[i].ola, mar[i].olaMax);
    float f = isnan(mar[i].fondoMax) ? mar[i].fondo : fmaxf(mar[i].fondo, mar[i].fondoMax);
    int n = nivelMar(o, f, mar[i].periodo); if (n > peor) peor = n;
    if (!isnan(f) && (isnan(fp) || f > fp)) fp = f;
  }
  if (fondoPeor) *fondoPeor = fp;
  return peor;
}

#include "contenidos_familia.h"   // elegirEfemerideWiki (compartido con la matriz)
// ------------- efeméride del día, de Wikipedia en español (1.9.2, 23-dic) -------------
// Hechos destacados del día ("selected") del servicio de Wikipedia. No es una fuente oficial:
// la pantalla lleva "*". Si no hay Internet o el servicio no responde, se usa la lista
// guardada en la placa (contenidos_familia.h). Se pide una vez al día.
char efeWiki[176] = ""; long efeWikiDia = -1; EstadoFuente fEfe;
long claveDia(const struct tm& t) { return (long)(t.tm_year + 1900) * 400 + t.tm_yday; }
bool bajarEfemeride() {
  time_t a = time(nullptr); if (a < 1700000000) return false;
  struct tm t; localtime_r(&a, &t);
  // 2.0.35 (pedido suyo: «un día como hoy» salía siempre lo mismo, el James Webb): la descarga
  // fallaba y salía la lista fija. Wikipedia pide que el programa se presente con un nombre propio y
  // una dirección (su norma para robots); con un nombre de navegador puede negar la respuesta. Si los
  // destacados («selected») no llegan, se piden los hechos del día («events»).
  static const char* AGENTE_WIKI = "TableroESP32C3/2.0 (https://github.com/franciscojavier1005/proyectos-esp32)";
  for (const char* tipo : {"selected", "events"}) {
    char url[120]; snprintf(url, sizeof(url), "https://es.wikipedia.org/api/rest_v1/feed/onthisday/%s/%02d/%02d", tipo, t.tm_mon + 1, t.tm_mday);
    JsonDocument filtro, doc; JsonObject f = filtro[tipo].add<JsonObject>(); f["text"] = true; f["year"] = true;
    if (!pedirJson(url, filtro, doc, nullptr, nullptr, AGENTE_WIKI)) continue;
    JsonArray sel = doc[tipo]; int n = sel.size(); if (n <= 0) continue;
    if (n > 40) n = 40;
    const char* txt[40]; int anio[40];
    for (int i = 0; i < n; i++) { txt[i] = sel[i]["text"] | ""; anio[i] = sel[i]["year"] | 0; }
    int k = elegirEfemerideWiki(txt, n, t.tm_yday, 150);
    if (k < 0) continue;
    if (anio[k] > 0) snprintf(efeWiki, sizeof(efeWiki), "%d: %s", anio[k], txt[k]); else snprintf(efeWiki, sizeof(efeWiki), "%s", txt[k]);
    efeWikiDia = claveDia(t);
    marcar(fEfe, true);
    return true;
  }
  marcar(fEfe, false); return false;
}
// ------------- versículo del día, de bible-api.com (1.9.3, 23-dic) -------------
// Reina-Valera 1909 (dominio público), la misma cita que la matriz ese día. Una vez al día.
// Si no responde, o el pasaje no cabe en dos pantallas, sale el versículo guardado en la placa.
char versoRed[176] = ""; long versoRedDia = -1; EstadoFuente fVerso;
bool bajarVersiculo() {
  long d = diaLocalCol(ahoraUTC()); if (!d) return false;
  const RefVerso& r = REFS_VERSOS[refVersoDelDia(d)];
  JsonDocument filtro, doc; filtro["text"] = true;
  if (!pedirJson(String("https://bible-api.com/") + r.consulta + "?translation=rv1909", filtro, doc)) { marcar(fVerso, false); return false; }
  const char* t = doc["text"] | ""; if (strlen(t) < 10) { marcar(fVerso, false); return false; }
  char limpio[400]; size_t k = 0; bool esp = true;              // sin saltos de línea ni espacios dobles
  for (const char* p = t; *p && k < sizeof(limpio) - 1; p++) { char c = (*p == '\n' || *p == '\r' || *p == '\t') ? ' ' : *p;
    if (c == ' ') { if (!esp) limpio[k++] = ' '; esp = true; } else { limpio[k++] = c; esp = false; } }
  while (k > 0 && limpio[k - 1] == ' ') k--; limpio[k] = 0;
  versoRedDia = d;                                              // hoy ya se pidió (aunque no quepa)
  if (strlen(limpio) + strlen(r.cita) + 6 > sizeof(versoRed) - 1) { versoRed[0] = 0; marcar(fVerso, true); return true; }   // largo: el de la placa
  snprintf(versoRed, sizeof(versoRed), "«%s» %s", limpio, r.cita);
  marcar(fVerso, true);
  return true;
}
bool versoRedPedidoHoy() { return versoRedDia == diaLocalCol(ahoraUTC()) && versoRedDia > 0; }
bool versoRedHoy() { return versoRedPedidoHoy() && versoRed[0]; }
// ¿Hay efeméride de Wikipedia para hoy?
bool efeWikiHoy() { time_t a = time(nullptr); if (a < 1700000000 || !efeWiki[0]) return false; struct tm t; localtime_r(&a, &t); return efeWikiDia == claveDia(t); }

// ----------------------------- divisas -------------------------------
// TRM oficial (Superfinanciera, publicada en datos.gov.co)
bool bajarTrm() {
  JsonDocument filtro, doc;
  JsonObject f0 = filtro.add<JsonObject>(); f0["valor"] = true; f0["vigenciadesde"] = true;
  if (!pedirJson("https://www.datos.gov.co/resource/32sa-8pi3.json?$limit=15&$order=vigenciadesde%20DESC", filtro, doc)) { marcar(fTrm, false); return false; }
  const char* v = doc[0]["valor"] | "";
  if (!v[0]) { marcar(fTrm, false); return false; }
  trm = atof(v);
  const char* v1 = doc[1]["valor"] | "";
  trmAnterior = v1[0] ? atof(v1) : NAN;
  const char* f = doc[0]["vigenciadesde"] | "";
  if (strlen(f) >= 10) snprintf(trmFecha, sizeof(trmFecha), "%.2s/%.2s", f + 8, f + 5);
  int n = doc.size(); if (n > MAX_TRM) n = MAX_TRM;
  nTrmSerie = 0;
  for (int i = n - 1; i >= 0; i--) { const char* x = doc[i]["valor"] | ""; if (x[0]) trmSerie[nTrmSerie++] = atof(x); }
  marcar(fTrm, true);
  return true;
}
// ------------- tasas oficiales de la Superfinanciera (1.4, 20-dic) -------------
// Todo de datos.gov.co, donde la Superfinanciera publica sus cifras (el mismo sitio de la TRM).
//  - Usura: 1,5 veces el interés bancario corriente de consumo y ordinario (pare-7x5i).
//  - Libranza: promedio de las tasas de libranza del Banco Popular (entidad 2) en la última
//    semana reportada (w9zh-vetq). Si no hay dato del banco, el promedio de todos los bancos.
//  - CDT a 360 días del Banco Popular, semanal (axk9-g2nh, subcuenta 130).
// Si una consulta falla, la pantalla usa el valor de Ajustes, que queda solo de respaldo.
static const char* MESES_CORTOS[12] = {"ene","feb","mar","abr","may","jun","jul","ago","sep","oct","nov","dic"};
float usuraOf = NAN, ibcOf = NAN; char usuraOfMes[6] = "";   // 1.4: también el interés bancario corriente
float libOf = NAN; bool libEsPopular = false; char libFecha[8] = "";
float cdtOf = NAN; char cdtFecha[8] = "";
EstadoFuente fTasasOf;
static void diaMesIso(const char* iso, char* out, size_t n) {          // "2026-12-16..." -> "16/12"
  if (iso && strlen(iso) >= 10) snprintf(out, n, "%.2s/%.2s", iso + 8, iso + 5); else if (n) out[0] = 0;
}
static bool bajarUsuraOficial() {
  JsonDocument filtro, doc;
  JsonObject f0 = filtro.add<JsonObject>(); f0["interes_bancario_corriente"] = true; f0["vigencia_desde"] = true;
  if (!pedirJson("https://www.datos.gov.co/resource/pare-7x5i.json?$where=modalidad%3D%27CONSUMO%20Y%20ORDINARIO%27"
                 "&$order=vigencia_desde%20DESC&$limit=1", filtro, doc)) return false;
  const char* v = doc[0]["interes_bancario_corriente"] | "";         // viene como "18.89%"
  const char* d = doc[0]["vigencia_desde"] | "";
  float ibc = atof(v);
  if (!(ibc > 5 && ibc < 80) || strlen(d) < 7) return false;
  ibcOf = ibc;
  usuraOf = roundf(ibc * 150.0f) / 100.0f;                            // usura = 1,5 x IBC, a dos decimales
  int m = atoi(d + 5); snprintf(usuraOfMes, sizeof(usuraOfMes), "%s", (m >= 1 && m <= 12) ? MESES_CORTOS[m - 1] : "");
  return true;
}
static bool bajarLibranzaOficial() {
  const char* urls[2] = {
    "https://www.datos.gov.co/resource/w9zh-vetq.json?$select=fecha_corte,avg(tasa_efectiva_promedio)"
    "&$where=tipo_entidad%3D%271%27%20AND%20codigo_entidad%3D%272%27%20AND%20producto_de_cr_dito%20like%20%27Libranza%25%27"
    "&$group=fecha_corte&$order=fecha_corte%20DESC&$limit=1",
    "https://www.datos.gov.co/resource/w9zh-vetq.json?$select=fecha_corte,avg(tasa_efectiva_promedio)"
    "&$where=tipo_entidad%3D%271%27%20AND%20producto_de_cr_dito%20like%20%27Libranza%25%27"
    "&$group=fecha_corte&$order=fecha_corte%20DESC&$limit=1" };
  for (int k = 0; k < 2; k++) {
    JsonDocument filtro, doc;
    JsonObject f0 = filtro.add<JsonObject>(); f0["avg_tasa_efectiva_promedio"] = true; f0["fecha_corte"] = true;
    if (!pedirJson(urls[k], filtro, doc)) continue;
    float t = atof(doc[0]["avg_tasa_efectiva_promedio"] | "");
    if (!(t > 3 && t < 60)) continue;
    libOf = t; libEsPopular = (k == 0); diaMesIso(doc[0]["fecha_corte"] | "", libFecha, sizeof(libFecha));
    return true;
  }
  return false;
}
// 2.0.43 (pedido suyo): crédito de vivienda y crédito agropecuario, promedio de los bancos en la
// última semana reportada, del mismo conjunto de la Superfinanciera (w9zh-vetq). Si la consulta
// no trae dato, la fila no sale (nunca un valor fijo).
float vivOf = NAN, agroOf = NAN; char vivFecha[8] = "", agroFecha[8] = "";
static bool bajarPromedioProducto(const char* like, float& out, char* fecha, size_t nf) {
  String url = String("https://www.datos.gov.co/resource/w9zh-vetq.json?$select=fecha_corte,avg(tasa_efectiva_promedio)"
                      "&$where=tipo_entidad%3D%271%27%20AND%20producto_de_cr_dito%20like%20%27") + like +
               "%27&$group=fecha_corte&$order=fecha_corte%20DESC&$limit=1";
  JsonDocument filtro, doc;
  JsonObject f0 = filtro.add<JsonObject>(); f0["avg_tasa_efectiva_promedio"] = true; f0["fecha_corte"] = true;
  if (!pedirJson(url.c_str(), filtro, doc)) return false;
  float t = atof(doc[0]["avg_tasa_efectiva_promedio"] | "");
  if (!(t > 3 && t < 60)) return false;
  out = t; diaMesIso(doc[0]["fecha_corte"] | "", fecha, nf);
  return true;
}
static bool bajarCdtOficial() {
  JsonDocument filtro, doc;
  JsonObject f0 = filtro.add<JsonObject>(); f0["tasa"] = true; f0["fechacorte"] = true;
  if (!pedirJson("https://www.datos.gov.co/resource/axk9-g2nh.json?$where=nombreentidad%3D%27Banco%20Popular%27"
                 "%20AND%20uca%3D%271%27%20AND%20subcuenta%3D%27130%27&$order=fechacorte%20DESC&$limit=1", filtro, doc)) return false;
  float t = atof(doc[0]["tasa"] | "");
  if (!(t > 1 && t < 40)) return false;
  cdtOf = t; diaMesIso(doc[0]["fechacorte"] | "", cdtFecha, sizeof(cdtFecha));
  return true;
}
// 1.4 (20-dic): tasa de política monetaria del Banco de la República, de su servicio web
// SDMX (sin registro; responde XML). Se toma el último valor. Si falla, se usa lo de Ajustes.
float tasaBrOf = NAN, tasaBrOfAnt = NAN;
static bool bajarTasaBanrep() {
  WiFiClientSecure cli; HTTPClient http;
  if (!abrir(http, cli, "https://totoro.banrep.gov.co/nsi-jax-ws/rest/data/ESTAT,DF_CBR_DAILY_LATEST,1.0/all/ALL/?detail=full")) return false;
  String x; x.reserve(4000); Stream& st = http.getStream(); uint32_t t0 = millis();
  while (millis() - t0 < 12000 && x.length() < 60000) {
    int d = st.available(); if (d <= 0) { if (!http.connected()) break; delay(2); continue; }
    while (d-- > 0) x += (char)st.read();
  }
  http.end();
  float ult, ant; if (!ultimosValoresSdmx(x.c_str(), ult, ant)) return false;
  tasaBrOf = ult; tasaBrOfAnt = ant; return true;
}
// 2.0.1 (pedido suyo): el precio semanal del cacao, de la portada de Agronet. Se lee en flujo;
// si sale bien y cambió, se guarda (queda como respaldo). Si falla, se sigue con el último
// guardado y la pantalla del cacao dice «(guardado)».
bool cacaoAgronetLeido = false; EstadoFuente fCacaoAg;
// 2.0.5 (24-dic): historial de las últimas 8 semanas de Agronet, guardado en la placa ("cacsem")
SemanaCacao semCacao[CACAO_SEMANAS]; int nSemCacao = 0; bool semCacaoCargado = false;
void cargarSemanasCacao() {
  if (semCacaoCargado) return; semCacaoCargado = true;
  Preferences p; p.begin("tablero", true); String s = p.getString("cacsem", ""); p.end();
  nSemCacao = leerSemanasCacao(s.c_str(), semCacao, CACAO_SEMANAS);
}
void anotarCacaoSemana(float valor) {
  cargarSemanasCacao(); long long a = ahoraLocal(); if (a <= 0) return;
  if (!anotarSemanaCacao(semCacao, nSemCacao, (long)(a / 86400), valor)) return;
  char b[CACAO_SEMANAS * 24 + 4]; escribirSemanasCacao(semCacao, nSemCacao, b, sizeof(b)); guardarTexto("cacsem", b);
}
bool bajarCacaoAgronet() {
  WiFiClientSecure cli; HTTPClient http;
  if (!abrir(http, cli, CACAO_URL)) { marcar(fCacaoAg, false); cacaoAgronetLeido = false; return false; }
  Stream& st = http.getStream();
  static LectorAgronet L; L.reiniciar();
  bool listo = false; uint32_t t0 = millis(); size_t leidos = 0; uint8_t b[256];
  while (!listo && millis() - t0 < 20000 && leidos < 900000) {
    int disp = st.available();
    if (disp <= 0) { if (!http.connected()) break; delay(2); continue; }
    int n = st.readBytes(b, disp > (int)sizeof(b) ? sizeof(b) : disp); leidos += n;
    for (int j = 0; j < n && !listo; j++) listo = L.alimentar((char)b[j]);
  }
  http.end();
  if (!L.listo()) { Serial.println("[Cacao] Agronet: no encontré el precio"); marcar(fCacaoAg, false); cacaoAgronetLeido = false; return false; }
  static const char* MC[12] = {"ene", "feb", "mar", "abr", "may", "jun", "jul", "ago", "sep", "oct", "nov", "dic"};
  String mes = L.mes ? MC[L.mes - 1] : AJ.cacaoRefFecha;
  if (fabsf(L.valor - AJ.cacaoRef) > 0.5f) guardarReal("cacref", L.valor);
  if (mes != AJ.cacaoRefFecha) guardarTexto("cacreff", mes);
  AJ.cacaoRef = L.valor; AJ.cacaoRefFecha = mes;
  cacaoAgronetLeido = true; marcar(fCacaoAg, true);
  anotarCacaoSemana(L.valor);                     // 2.0.5: para la gráfica «Cacao por semana»
  Serial.printf("[Cacao] Agronet: %.0f COP/kg (%s)\n", L.valor, mes.c_str());
  return true;
}
// 2.0.1 (pedido suyo): la inflación anual, de la portada del Banco de la República (dato del
// DANE). Si el mes cambia, la de antes pasa a «mes anterior» (para la flecha). Si falla, sigue
// la última guardada y la pantalla de Economía la marca «(guardado)».
bool inflacionLeida = false;
bool bajarInflacionBanrep() {
  WiFiClientSecure cli; HTTPClient http;
  if (!abrir(http, cli, INFLACION_URL)) { inflacionLeida = false; return false; }
  Stream& st = http.getStream();
  static LectorInflacion L; L.reiniciar();
  bool listo = false; uint32_t t0 = millis(); size_t leidos = 0; uint8_t b[256];
  while (!listo && millis() - t0 < 20000 && leidos < 900000) {
    int disp = st.available();
    if (disp <= 0) { if (!http.connected()) break; delay(2); continue; }
    int n = st.readBytes(b, disp > (int)sizeof(b) ? sizeof(b) : disp); leidos += n;
    for (int j = 0; j < n && !listo; j++) listo = L.alimentar((char)b[j]);
  }
  http.end();
  if (!L.listo()) { Serial.println("[Inflación] BanRep: no la encontré"); inflacionLeida = false; return false; }
  static const char* MC[12] = {"ene", "feb", "mar", "abr", "may", "jun", "jul", "ago", "sep", "oct", "nov", "dic"};
  String mes = L.mes ? MC[L.mes - 1] : AJ.inflacionMes;
  if (mes != AJ.inflacionMes) { AJ.inflacionAnt = AJ.inflacion; guardarReal("infla", AJ.inflacionAnt); guardarTexto("inflm", mes); AJ.inflacionMes = mes; }
  if (fabsf(L.valor - AJ.inflacion) > 0.001f) { AJ.inflacion = L.valor; guardarReal("infl", L.valor); }
  inflacionLeida = true;
  Serial.printf("[Inflación] BanRep: %.2f %% (%s)\n", L.valor, mes.c_str());
  return true;
}
bool bajarDesempleoBanrep();   // 2.0.48, más abajo
bool bajarTasasOficiales() {
  bajarCacaoAgronet(); bajarInflacionBanrep(); bajarDesempleoBanrep();   // 2.0.48: el desempleo, oficial
  bool a = bajarUsuraOficial(), b = bajarLibranzaOficial(), c = bajarCdtOficial(), br = bajarTasaBanrep();
  bajarPromedioProducto("%25ivienda%25", vivOf, vivFecha, sizeof(vivFecha));        // 2.0.43
  bajarPromedioProducto("%25gropecuari%25", agroOf, agroFecha, sizeof(agroFecha));
  marcar(fTasasOf, a || b || c || br);
  Serial.printf("[Tasas] BanRep %s\n", br ? "ok" : "falló");
  Serial.printf("[Tasas] usura %s, libranza %s, CDT %s\n", a ? "ok" : "falló", b ? "ok" : "falló", c ? "ok" : "falló");
  return a || b || c;
}
// Anota en la referencia diaria; si cambió de día se guarda enseguida
static void anotarRef(int i, float v) {
  long long hoy = ahoraLocal(); if (!hoy || isnan(v)) return;
  if (ref.anotar(i, (int32_t)(hoy / 86400), v)) refGuardado = 0;   // fuerza guardar ya
  refSucio = true;
}
void cargarRef() {
  ref.limpiar();
  Preferences p; p.begin("tablero", true);
  if (p.getBytesLength("refdia") == sizeof(RefDia)) p.getBytes("refdia", &ref, sizeof(RefDia));
  p.end();
}
// Se llama seguido: guarda como mucho cada 30 minutos (cuida la memoria flash)
void guardarRefSiToca() {
  if (!refSucio || (refGuardado && millis() - refGuardado < 1800000UL)) return;
  Preferences p; p.begin("tablero", false); p.putBytes("refdia", &ref, sizeof(RefDia)); p.end();
  refSucio = false; refGuardado = millis() | 1;
}
// Otras monedas (ExchangeRate-API abierta, se actualiza una vez al día)
bool bajarMonedas() {
  JsonDocument filtro, doc;
  filtro["rates"]["COP"] = true;
  for (int i = 0; i < AJ.nMonedas; i++) filtro["rates"][AJ.monedas[i]] = true;
  if (!pedirJson("https://open.er-api.com/v6/latest/USD", filtro, doc)) { marcar(fMonedas, false); return false; }
  float cop = numero(doc["rates"]["COP"]);
  usdMercado = cop; anotarRef(REF_USD, cop);
  for (int i = 0; i < AJ.nMonedas; i++) {
    float r = numero(doc["rates"][AJ.monedas[i]]);
    monedaCop[i] = (r > 0) ? cop / r : NAN;           // pesos por 1 unidad de esa moneda
    anotarRef(REF_MONEDA0 + i, monedaCop[i]);
  }
  marcar(fMonedas, !isnan(cop));
  return !isnan(cop);
}

// ------------------------------ cripto -------------------------------
// 1.4 (20-dic): además de Bitcoin y Ethereum, Solana, XRP, BNB y Cardano (solo en dólares)
const char* const CRIPTO_ID[N_ALT] = {"solana", "ripple", "binancecoin", "cardano"};
const char* const CRIPTO_COD[N_ALT] = {"SOL", "XRP", "BNB", "ADA"};
Cripto alt[N_ALT];
bool bajarCripto() {
  JsonDocument filtro, doc;
  filtro["bitcoin"] = true; filtro["ethereum"] = true;
  for (int i = 0; i < N_ALT; i++) filtro[CRIPTO_ID[i]] = true;
  if (!pedirJson("https://api.coingecko.com/api/v3/simple/price?ids=bitcoin,ethereum,solana,ripple,binancecoin,cardano&vs_currencies=usd,cop&include_24hr_change=true",
                 filtro, doc, "x-cg-demo-api-key", COINGECKO_CLAVE)) { marcar(fCripto, false); return false; }
  btc.usd = numero(doc["bitcoin"]["usd"]); btc.cop = numero(doc["bitcoin"]["cop"]); btc.var = numero(doc["bitcoin"]["usd_24h_change"]);
  eth.usd = numero(doc["ethereum"]["usd"]); eth.cop = numero(doc["ethereum"]["cop"]); eth.var = numero(doc["ethereum"]["usd_24h_change"]);
  for (int i = 0; i < N_ALT; i++) {
    alt[i].usd = numero(doc[CRIPTO_ID[i]]["usd"]); alt[i].cop = numero(doc[CRIPTO_ID[i]]["cop"]); alt[i].var = numero(doc[CRIPTO_ID[i]]["usd_24h_change"]);
  }
  marcar(fCripto, !isnan(btc.usd));
  return !isnan(btc.usd);
}

// ------------------------- oro, plata, platino -----------------------
bool bajarMetal(int i) {
  JsonDocument filtro, doc; filtro["price"] = true;
  if (!pedirJson(String("https://api.gold-api.com/price/") + METALES_SIMB[i], filtro, doc)) { marcar(fMetal[i], false); return false; }
  metalUsd[i] = numero(doc["price"]);
  anotarRef(REF_METAL0 + i, metalUsd[i]);
  marcar(fMetal[i], !isnan(metalUsd[i]));
  return !isnan(metalUsd[i]);
}

// 2.0.3 (24-dic, pedido suyo: «el COLCAP no aparecía»): Yahoo dejó de dar el índice ^COLCAP,
// así que ahora sale del Banco de la República (servicio SDMX, sin registro): el cierre del mes
// más reciente del MSCI COLCAP y su cambio frente al mes anterior. Oficial, pero mensual: no hay
// un servicio oficial diario del COLCAP que la placa pueda leer (la BVC lo muestra en su página).
int colcapMes = 0;
bool bajarColcapBanrep(Cotiz& q) {
  WiFiClientSecure cli; HTTPClient http;
  // 2.0.35 (pedido suyo: el COLCAP salía sin datos): se piden solo las últimas observaciones
  // (lastNObservations), así la respuesta es corta y cabe en la memoria; si el servidor no lo
  // acepta, la consulta de siempre, con más tiempo. Si nada responde, queda el último cierre guardado.
  bool ok = abrir(http, cli, "https://totoro.banrep.gov.co/nsi-jax-ws/rest/data/ESTAT,DF_COLCAP_MONTHLY_LATEST,1.0/all/ALL/?detail=full&lastNObservations=3");
  if (!ok) ok = abrir(http, cli, "https://totoro.banrep.gov.co/nsi-jax-ws/rest/data/ESTAT,DF_COLCAP_MONTHLY_LATEST,1.0/all/ALL/?detail=full");
  if (!ok) { marcar(q.f, false); return false; }
  String x; x.reserve(4000); Stream& st = http.getStream(); uint32_t t0 = millis();
  while (millis() - t0 < 20000 && x.length() < 90000) {
    int d = st.available(); if (d <= 0) { if (!http.connected()) break; delay(2); continue; }
    while (d-- > 0) x += (char)st.read();
  }
  http.end();
  float ult, ant; int mes;
  if (!ultimosSdmxRango(x.c_str(), 100, 20000, ult, ant, mes)) { marcar(q.f, false); return false; }
  q.precio = ult; q.var = (ant == ant && ant > 0) ? (ult / ant - 1.0f) * 100.0f : NAN; colcapMes = mes;
  marcar(q.f, true); return true;
}
// ----------------- Yahoo Finance: materias y acciones -----------------
bool bajarYahoo(const char* simbolo, Cotiz& q) {
  if (!strcmp(simbolo, "^COLCAP")) return bajarColcapBanrep(q);   // 2.0.3
  char s[24]; codificarUrl(simbolo, s, sizeof(s));             // "CL=F" -> "CL%3DF"
  JsonDocument filtro, doc;
  JsonObject m = filtro["chart"]["result"].add<JsonObject>()["meta"].to<JsonObject>();
  m["regularMarketPrice"] = true; m["chartPreviousClose"] = true; m["previousClose"] = true;
  // dos servidores de Yahoo: si query1 no responde, se intenta query2
  bool ok = false;
  for (int srv = 1; srv <= 2 && !ok; srv++) {
    String url = String("https://query") + srv + ".finance.yahoo.com/v8/finance/chart/" + s + "?range=1d&interval=1d";
    ok = pedirJson(url, filtro, doc, "Accept", "application/json");
  }
  if (!ok) { marcar(q.f, false); return false; }
  JsonObject meta = doc["chart"]["result"][0]["meta"];
  float p = numero(meta["regularMarketPrice"]);
  float ant = numero(meta["chartPreviousClose"]); if (isnan(ant)) ant = numero(meta["previousClose"]);
  if (isnan(p)) { marcar(q.f, false); return false; }
  q.precio = p; q.var = (ant > 0) ? (p - ant) / ant * 100.0f : NAN;
  marcar(q.f, true);
  return true;
}

// ------------------------------ sismos -------------------------------
// USGS en formato texto (líneas separadas por |): muy liviano.
// 1.4 (20-dic): sismos del Servicio Geológico Colombiano (fuente oficial). Si falla, USGS
// (de EE. UU., no oficial para Colombia): la pantalla de sismos lo marca con "*".
bool sismosOficial = true;
static bool bajarSismosSgc() {
  JsonDocument filtro, doc;
  JsonObject f = filtro["features"].add<JsonObject>();
  f["id"] = true; f["geometry"]["coordinates"] = true;
  f["properties"]["mag"] = true; f["properties"]["place"] = true; f["properties"]["utcTime"] = true;
  if (!pedirJson("https://archive.sgc.gov.co/feed/v1.0.1/summary/five_days_all.json", filtro, doc)) return false;
  JsonArray fs = doc["features"]; if (fs.isNull()) return false;
  int n = 0;
  for (JsonObject ft : fs) {
    Sismo s;
    if (!leerSismoSgc(ft["id"] | "", numero(ft["geometry"]["coordinates"][0]), numero(ft["geometry"]["coordinates"][1]),
                      numero(ft["geometry"]["coordinates"][2]), numero(ft["properties"]["mag"]),
                      ft["properties"]["place"] | "", ft["properties"]["utcTime"] | "", AJ.principal.lat, AJ.principal.lon, s)) continue;
    if (s.mag < AJ.sisMagLista || s.distKm > AJ.sisRadioLista) continue;
    // se guardan los más recientes primero
    int pos = n < MAX_SISMOS ? n : MAX_SISMOS;
    while (pos > 0 && sismos[pos - 1].segUTC < s.segUTC) { if (pos < MAX_SISMOS) sismos[pos] = sismos[pos - 1]; pos--; }
    if (pos < MAX_SISMOS) { sismos[pos] = s; if (n < MAX_SISMOS) n++; }
  }
  nSismos = n;
  return true;
}
static bool bajarSismosUsgs() {
  char url[300];
  snprintf(url, sizeof(url), "https://earthquake.usgs.gov/fdsnws/event/1/query?format=text&latitude=%.3f&longitude=%.3f"
           "&maxradiuskm=%d&minmagnitude=%.1f&limit=%d&orderby=time",
           AJ.principal.lat, AJ.principal.lon, AJ.sisRadioLista, AJ.sisMagLista, MAX_SISMOS);
  WiFiClientSecure cli; HTTPClient http;
  if (!abrir(http, cli, url)) { marcar(fSismos, false); return false; }
  Stream& st = http.getStream();
  int n = 0; uint32_t t0 = millis();
  while (n < MAX_SISMOS && millis() - t0 < 12000) {
    String l = st.readStringUntil('\n');
    if (!l.length()) { if (!http.connected() && !st.available()) break; continue; }
    char buf[300]; snprintf(buf, sizeof(buf), "%s", l.c_str());
    if (leerLineaSismo(buf, sismos[n], AJ.principal.lat, AJ.principal.lon)) n++;
  }
  http.end();
  nSismos = n;
  marcar(fSismos, true);
  return true;
}
// 1.4 (20-dic): sismos lejanos que pueden afectar a Tumaco: M7+ poco profundos en la cuenca
// del Pacífico (Japón, Chile, Alaska...), de los últimos 3 días, del catálogo mundial del USGS.
// Se suman a la lista de los cercanos. Si falla, quedan solo los cercanos.
static void sumarSismo(const Sismo& s) {
  for (int i = 0; i < nSismos; i++) if (fabsf(sismos[i].lat - s.lat) < 0.3f && fabsf(sismos[i].lon - s.lon) < 0.3f
                                       && llabs(sismos[i].segUTC - s.segUTC) < 120) return;       // ya estaba (otra agencia)
  int pos = nSismos < MAX_SISMOS ? nSismos : MAX_SISMOS;
  while (pos > 0 && sismos[pos - 1].segUTC < s.segUTC) { if (pos < MAX_SISMOS) sismos[pos] = sismos[pos - 1]; pos--; }
  if (pos < MAX_SISMOS) { sismos[pos] = s; if (nSismos < MAX_SISMOS) nSismos++; }
}
static bool bajarSismosLejanos() {
  long long hace = ahoraUTC() - 3LL * 86400; if (hace < 1700000000LL) return false;
  time_t t = (time_t)hace; struct tm g; gmtime_r(&t, &g); char ini[24]; strftime(ini, sizeof(ini), "%Y-%m-%dT%H:%M:%S", &g);
  char url[260];
  snprintf(url, sizeof(url), "https://earthquake.usgs.gov/fdsnws/event/1/query?format=text&minmagnitude=%.1f&starttime=%s&orderby=time&limit=10",
           SISMO_LEJANO_MAG, ini);
  WiFiClientSecure cli; HTTPClient http;
  if (!abrir(http, cli, url)) return false;
  Stream& st = http.getStream(); uint32_t t0 = millis();
  while (millis() - t0 < 10000) {
    String l = st.readStringUntil('\n');
    if (!l.length()) { if (!http.connected() && !st.available()) break; continue; }
    char buf[300]; snprintf(buf, sizeof(buf), "%s", l.c_str()); Sismo s;
    if (leerLineaSismo(buf, s, AJ.principal.lat, AJ.principal.lon) && afectaTumaco(s, AJ.sisMagLista, AJ.sisRadioLista, SISMO_LEJANO_MAG)) sumarSismo(s);
  }
  http.end();
  return true;
}
bool bajarSismos() {
  bool ok;
  if (bajarSismosSgc()) { sismosOficial = true; marcar(fSismos, true); ok = true; }
  else { sismosOficial = false; ok = bajarSismosUsgs(); }
  if (ok) bajarSismosLejanos();
  return ok;
}
// 1.4 (20-dic): después de un sismo fuerte (M6,5+ en las últimas 48 h), el titular más
// reciente sobre su impacto (víctimas, daños, países afectados).
Titular impacto; bool hayImpacto = false; EstadoFuente fImpacto;
bool sismoGrandeReciente() {
  for (int i = 0; i < nSismos; i++) if (sismos[i].mag >= 6.5f && ahoraUTC() - sismos[i].segUTC < 48LL * 3600) return true;
  return false;
}
bool bajarPrimerTitular(const String& url, Titular& t, const char* tema = nullptr);   // más abajo
bool bajarImpacto() {
  if (!sismoGrandeReciente()) { hayImpacto = false; return true; }
  String q = "(terremoto OR sismo OR tsunami) (v%C3%ADctimas OR muertos OR heridos OR da%C3%B1os OR afectados)";
  q.replace(" ", "+"); q.replace("(", "%28"); q.replace(")", "%29");
  hayImpacto = bajarPrimerTitular(String("https://news.google.com/rss/search?q=") + q + "+when:1d&hl=es-419&gl=CO&ceid=CO:es-419", impacto);
  marcar(fImpacto, true);
  return true;
}

// ----------------------------- noticias ------------------------------
// Google Noticias RSS por tema, últimas 48 h (o la ventana when: del tema), en español de Colombia.
// Se lee en flujo y se corta la conexión al tener 3 titulares.
// 2.0.47 (pedido suyo: «saca el COLCAP y pon otro indicador»): Espressif en la bolsa de Shanghái. Si
// Yahoo no da su precio, ese espacio muestra Qualcomm (Nasdaq), así nunca queda vacío.
bool espressifConQcom = false;
bool bajarAccion(int k) {
  if (k < 0 || k >= AJ.nAcciones) return false;
  if (strcmp(AJ.acciones[k], "688018.SS")) return bajarYahoo(AJ.acciones[k], accion[k]);
  // 2.0.48: en dólares, como las demás acciones (y como la matriz): el precio en yuanes de Shanghái
  // dividido por los yuanes que vale un dólar hoy (CNY=X en Yahoo)
  Cotiz q, fx; bool ok = bajarYahoo("688018.SS", q) && !isnan(q.precio) && bajarYahoo("CNY=X", fx) && !isnan(fx.precio) && fx.precio > 1.0f;
  if (ok) { accion[k].precio = q.precio / fx.precio; accion[k].var = q.var; accion[k].f = q.f; espressifConQcom = false; return true; }
  ok = bajarYahoo("QCOM", q) && !isnan(q.precio);
  if (ok) { accion[k].precio = q.precio; accion[k].var = q.var; accion[k].f = q.f; espressifConQcom = true; }
  return ok;
}
// 2.0.48: desempleo nacional del DANE (fuente oficial), de la serie «Tasa de desempleo - total nacional»
// (id 15312) del Banco de la República (suameca). Se piden los últimos 13 meses: el último dato y el
// del mismo mes un año antes (para la flecha). Si no llega, se usa lo escrito en Ajustes.
float desOf = NAN, desAntOf = NAN; char desMesOf[8] = "";
bool bajarDesempleoBanrep() {
  JsonDocument filtro, doc; filtro[0]["data"] = true;
  if (!pedirJson("https://suameca.banrep.gov.co/estadisticas-economicas-back/rest/estadisticaEconomicaRestService/consultaInformacionSerieXTipoDato?idSerie=15312&tipoDato=0&cantDatos=13", filtro, doc, "Accept", "application/json")) return false;
  JsonArray d = doc[0]["data"]; int n = d.size(); if (n < 1) return false;
  double ms = d[n - 1][0].as<double>(); float v = numero(d[n - 1][1]);
  if (isnan(v) || v <= 0 || v > 40 || ms < 1.6e12) return false;
  desOf = v; desAntOf = n >= 13 ? numero(d[n - 13][1]) : NAN;
  long long segLoc = (long long)(ms / 1000.0) - 5 * 3600LL;            // hora de Colombia (la serie marca el último día del mes)
  long dia = (long)(segLoc >= 0 ? segLoc / 86400LL : -1);
  int y, m, dd; civilDeDias(dia, y, m, dd);
  static const char* MC[13] = {"", "ene", "feb", "mar", "abr", "may", "jun", "jul", "ago", "sep", "oct", "nov", "dic"};
  snprintf(desMesOf, sizeof desMesOf, "%s", MC[m >= 1 && m <= 12 ? m : 0]);
  Serial.printf("[Desempleo] %.2f %% (%s), un año antes %.2f %%\n", desOf, desMesOf, desAntOf);
  return true;
}
float desempleoAhora() { return !isnan(desOf) ? desOf : AJ.desempleo; }
float desempleoAntes() { return !isnan(desOf) ? desAntOf : AJ.desempleoAnt; }
const char* desempleoMes() { return !isnan(desOf) ? desMesOf : AJ.desempleoMes.c_str(); }
// 2.0.47 (pedido suyo: «que se esté renovando, que no sea estático»): de cada tema se leen hasta 8
// noticias recientes; se ordenan por fecha, la más nueva primero, y en cada consulta (cada 30 min)
// sale la más nueva que todavía no haya salido; si ya salieron todas, la siguiente en rueda. Las que
// cuentan lo mismo con otras palabras cuentan como una. En los temas exclusivos (América, Ferrari,
// Aprilia, David Alonso) el titular tiene que nombrarlo. Lo visto se recuerda en la memoria de
// trabajo (6 por tema), no en la flash.
#define NOT_LEIDAS 8
#define NOT_VISTAS 6
uint32_t temaVistos[MAX_TEMAS][NOT_VISTAS]; uint8_t temaNVistos[MAX_TEMAS];
static void recordarVista(int i, uint32_t h) {
  uint8_t& n = temaNVistos[i];
  for (int k = 0; k < n; k++) if (temaVistos[i][k] == h) return;
  if (n < NOT_VISTAS) temaVistos[i][n++] = h;
  else { for (int k = 1; k < NOT_VISTAS; k++) temaVistos[i][k - 1] = temaVistos[i][k]; temaVistos[i][NOT_VISTAS - 1] = h; }
}
struct NotLeida { char texto[180]; char fuente[32]; long long seg; uint32_t h; };
bool bajarTema(int i) {
  if (i < 0 || i >= AJ.nTemas) return false;
  char q[300]; codificarUrl(AJ.temas[i].consulta, q, sizeof(q));
  // si el tema trae su propia ventana (p. ej. "when:7d") se respeta; si no, últimas 48 h
  String url = String("https://news.google.com/rss/search?q=") + q + (temaConVentana(AJ.temas[i].consulta) ? "" : "+when:2d") + "&hl=es-419&gl=CO&ceid=CO:es-419";
  WiFiClientSecure cli; HTTPClient http;
  if (!abrir(http, cli, url)) { marcar(fTema[i], false); return false; }
  Stream& st = http.getStream();
  static LectorItemsRSS L; L.reiniciar();
  static NotLeida c[NOT_LEIDAS]; int n = 0; int vistosRss = 0;
  uint32_t t0 = millis(); size_t leidos = 0; uint8_t b[256];
  while (n < NOT_LEIDAS && vistosRss < 25 && millis() - t0 < 15000 && leidos < 400000) {
    int disp = st.available();
    if (disp <= 0) { if (!http.connected()) break; delay(2); continue; }
    int k = st.readBytes(b, disp > (int)sizeof(b) ? sizeof(b) : disp);
    leidos += k;
    for (int j = 0; j < k && n < NOT_LEIDAS; j++) {
      if (!L.alimentar((char)b[j])) continue;
      vistosRss++;
      char tit[400]; snprintf(tit, sizeof(tit), "%s", L.titulo);
      char fu[32]; separarFuente(tit, fu, sizeof(fu));
      if (!titularDelTema(AJ.temas[i].nombre, tit)) continue;          // de otro equipo o de otra cosa
      bool igual = false; for (int q2 = 0; q2 < n; q2++) if (mismaNoticia(tit, c[q2].texto)) igual = true;
      if (igual) continue;                                              // la misma noticia en otro medio
      recortarUtf8(tit, sizeof(c[n].texto) - 1);
      snprintf(c[n].texto, sizeof(c[n].texto), "%s", tit); snprintf(c[n].fuente, sizeof(c[n].fuente), "%s", fu);
      c[n].seg = L.seg(); c[n].h = hashTexto(c[n].texto); n++;
    }
  }
  http.end();
  if (n > 0) {
    for (int a1 = 1; a1 < n; a1++) for (int a2 = a1; a2 > 0 && c[a2].seg > c[a2 - 1].seg; a2--) { NotLeida t = c[a2]; c[a2] = c[a2 - 1]; c[a2 - 1] = t; }
    uint32_t hs[NOT_LEIDAS]; for (int k = 0; k < n; k++) hs[k] = c[k].h;
    uint32_t actual = nTitulares[i] ? hashTexto(titulares[i][0].texto) : 0;
    int e = elegirNoticia(hs, n, temaVistos[i], temaNVistos[i], actual);
    if (e >= 0) {
      snprintf(titulares[i][0].texto, sizeof(titulares[i][0].texto), "%s", c[e].texto);
      snprintf(titulares[i][0].fuente, sizeof(titulares[i][0].fuente), "%s", c[e].fuente);
      nTitulares[i] = 1; recordarVista(i, c[e].h);
    }
  }
  marcar(fTema[i], n > 0);
  return n > 0;
}

// ------------- alertas por búsqueda de noticias (1.4) ---------------------
// Última hora, energía (Cedenar) y agua (Aguas de Tumaco): el titular más reciente.
Titular busq[N_BUSQ]; bool hayBusq[N_BUSQ]; EstadoFuente fBusq[N_BUSQ];
// Lee el primer titular de un RSS de Google Noticias (1.4: común a búsquedas e impacto)
// 2.0.47: con tema, el primero que sea de ese tema (p. ej. un fichaje que nombre al América)
bool bajarPrimerTitular(const String& url, Titular& t, const char* tema) {
  WiFiClientSecure cli; HTTPClient http;
  if (!abrir(http, cli, url)) return false;
  Stream& st = http.getStream();
  static LectorRSS L; L.reiniciar();
  bool listo = false; uint32_t t0 = millis(); size_t leidos = 0; uint8_t b[256];
  while (!listo && millis() - t0 < 15000 && leidos < 200000) {
    int disp = st.available();
    if (disp <= 0) { if (!http.connected()) break; delay(2); continue; }
    int n = st.readBytes(b, disp > (int)sizeof(b) ? sizeof(b) : disp); leidos += n;
    for (int j = 0; j < n && !listo; j++) if (L.alimentar((char)b[j])) {
      char tit[400]; snprintf(tit, sizeof(tit), "%s", L.buf);
      char fu[32]; separarFuente(tit, fu, sizeof(fu));
      if (tema && !titularDelTema(tema, tit)) continue;
      snprintf(t.fuente, sizeof(t.fuente), "%s", fu);
      recortarUtf8(tit, sizeof(t.texto) - 1);
      snprintf(t.texto, sizeof(t.texto), "%s", tit); listo = true;
    }
  }
  http.end();
  return listo;
}
bool bajarBusqueda(int k) {
  if (k < 0 || k >= N_BUSQ || !AJ.busqConsulta[k].length()) return false;
  char q[300]; codificarUrl(AJ.busqConsulta[k].c_str(), q, sizeof(q));
  String url = String("https://news.google.com/rss/search?q=") + q + (k == 0 ? "+when:2h" : "+when:12h") + "&hl=es-419&gl=CO&ceid=CO:es-419";
  bool listo = bajarPrimerTitular(url, busq[k]);
  hayBusq[k] = listo;                 // sin titulares nuevos también es una respuesta buena
  marcar(fBusq[k], true);
  return true;
}

// 2.0.5 (24-dic, pedido suyo): fichajes del América de Cali, hasta que arranque la temporada
Titular fichaje; bool hayFichaje = false; EstadoFuente fFichaje;
bool fichajesActivos() {                           // en la pretemporada de cada semestre, todos los años
  long long a = ahoraLocal(); if (a <= 0 || !AJ.fichajesVentanas.length()) return false;
  int y, m, d; civilDeDias((long)(a / 86400), y, m, d);
  return enVentanas(AJ.fichajesVentanas.c_str(), m, d);
}
bool bajarFichaje() {
  char q[300]; codificarUrl(FICHAJES_BUSQ, q, sizeof(q));
  String url = String("https://news.google.com/rss/search?q=") + q + "+when:24h&hl=es-419&gl=CO&ceid=CO:es-419";
  hayFichaje = bajarPrimerTitular(url, fichaje, "América de Cali");   // 2.0.47: solo los del América
  marcar(fFichaje, true);
  return true;
}

// 2.0.44 (28-dic-2026, pedido suyo): las vías Pasto–Tumaco y Cali–Popayán–Pasto.
// 1) La tabla oficial "Estado de las vías" de la Policía Nacional, completa (las 4 primeras páginas, las
//    más recientes). Quedan las filas de Nariño, Cauca y Valle de esas vías que siguen vigentes.
// 2) Google Noticias, últimas 24 h, para lo que la tabla todavía no trae (sale con asterisco).
// Lo visto se recuerda en la memoria de trabajo (no en la flash, que está casi llena): tras un corte de
// luz, la primera lectura solo memoriza, así no se repiten avisos viejos.
#define MAX_VIAS 4
struct NovedadVia { Titular t; bool grave; uint32_t h; };
NovedadVia vias[MAX_VIAS]; int nVias = 0; bool viasLeidas = false; EstadoFuente fVias;
uint32_t viasAvisadas[8]; int nViasAvisadas = 0;
Titular viaNoticia; bool hayViaNoticia = false, viaNotLeida = false; uint32_t viaNotHash = 0; EstadoFuente fViaNot;
bool bajarViasPolicia() {
  static LectorTabla L; NovedadVia nuevas[MAX_VIAS]; int n = 0; bool leyo = false;
  long long a = ahoraLocal(); long hoy = a > 0 ? (long)(a / 86400) : 0;
  int iVia = 0, iDep = 1, iSec = 2, iCond = 4, iMot = 5, iIni = 7, iFin = 8, iIndef = 9;   // orden de la página; la cabecera lo confirma
  for (int pag = 0; pag < 4 && n < MAX_VIAS; pag++) {
    WiFiClientSecure cli; HTTPClient http;
    String url = String(URL_VIAS_POLICIA) + (pag ? "?page=" + String(pag) : String(""));
    if (!abrir(http, cli, url)) { if (!pag) { marcar(fVias, false); return false; } break; }
    Stream& st = http.getStream(); L.reiniciar(); uint32_t t0 = millis(); size_t leidos = 0; uint8_t b[256]; int filas = 0;
    while (millis() - t0 < 20000 && leidos < 600000 && n < MAX_VIAS) {
      int d = st.available(); if (d <= 0) { if (!http.connected()) break; delay(2); continue; }
      int k = st.readBytes(b, d > 256 ? 256 : d); leidos += k;
      for (int j = 0; j < k && n < MAX_VIAS; j++) if (L.alimentar((char)b[j])) {
        if (L.filaCab) {                               // la cabecera dice en qué columna va cada cosa
          for (int c = 0; c < L.nc; c++) { const char* h = L.celdas[c];
            if (!strcmp(h, "Vía") || !strcmp(h, "Via")) iVia = c; else if (strstr(h, "Departamento")) iDep = c; else if (strstr(h, "Sector")) iSec = c;
            else if (strstr(h, "Condici")) iCond = c; else if (strstr(h, "Motivo")) iMot = c; else if (strstr(h, "Inicio")) iIni = c;
            else if (strstr(h, "Fin ")) iFin = c; else if (strstr(h, "indefinido")) iIndef = c; }
          continue;
        }
        filas++;
        int mx = iVia; for (int q : {iDep, iSec, iCond, iMot, iIni}) if (q > mx) mx = q; if (L.nc <= mx) continue;
        char lugar[240]; snprintf(lugar, sizeof lugar, "%s %s", L.celdas[iVia], L.celdas[iSec]);
        if (!esViaSuya(L.celdas[iDep], lugar)) continue;
        long fin = iFin < L.nc ? diaDeFechaVia(L.celdas[iFin]) : -1, ini = diaDeFechaVia(L.celdas[iIni]);
        bool indef = iIndef < L.nc && contieneSinMayus(L.celdas[iIndef], "s");
        if (hoy > 0 && fin >= 0 && fin < hoy) continue;                            // ya terminó
        if (hoy > 0 && fin < 0 && !indef && ini >= 0 && hoy - ini > 30) continue;   // vieja y sin fecha de fin
        NovedadVia& v = nuevas[n];
        textoVia(L.celdas[iCond], L.celdas[iVia], L.celdas[iSec], L.celdas[iMot], v.t.texto, sizeof v.t.texto);
        snprintf(v.t.fuente, sizeof v.t.fuente, "Policía");
        v.grave = viaGrave(L.celdas[iCond], L.celdas[iMot]); v.h = hashTexto(v.t.texto);
        bool rep = false; for (int q = 0; q < n; q++) if (nuevas[q].h == v.h) rep = true;
        if (!rep) n++;
      }
    }
    http.end(); leyo = leyo || filas > 0;
    if (!filas) break;                                 // página vacía: no hay más
  }
  if (!leyo) { marcar(fVias, false); return false; }
  nVias = n; for (int i = 0; i < n; i++) vias[i] = nuevas[i];
  marcar(fVias, true);
  Serial.printf("[Vías] %d novedades en sus vías\n", n);
  return true;
}
bool bajarViaNoticia() {
  char q[800]; codificarUrl(BUSQ_VIAS, q, sizeof(q));
  String url = String("https://news.google.com/rss/search?q=") + q + "+when:24h&hl=es-419&gl=CO&ceid=CO:es-419";
  Titular t; t.texto[0] = 0; t.fuente[0] = 0;
  hayViaNoticia = bajarPrimerTitular(url, t) && t.texto[0];
  if (hayViaNoticia) { viaNoticia = t; size_t k = strlen(viaNoticia.fuente); if (k + 1 < sizeof viaNoticia.fuente) { viaNoticia.fuente[k] = '*'; viaNoticia.fuente[k + 1] = 0; } }
  marcar(fViaNot, true);
  return true;
}

// ----------- lluvia acumulada de los últimos 7 días en la ciudad (1.4) -----------
float lluvia7 = NAN; EstadoFuente fLluvia7;
// 1.4: lluvia de cada uno de los últimos días (el último es ayer)
float lluviaDia[7]; int nLluviaDias = 0;
float lluviaHoy = NAN;   // 2.0: la de hoy (modelo: lo que va más lo que se espera)
// 1.4 (20-dic): lluvia de los últimos días medida por el IDEAM (fuente oficial) en su estación
// automática de Tumaco (datos.gov.co, cada 10 minutos; aquí, la suma de cada día). Si falla,
// Open-Meteo (modelo, no oficial): la pantalla lo marca con "*".
bool lluviaOficial = true;
static bool bajarLluviaIdeam() {
  long long hoy = ahoraLocal(); if (!hoy) return false;
  long long desde = (hoy / 86400 - 7) * 86400, hasta = (hoy / 86400) * 86400;   // 7 días, sin hoy
  char d1[12], d2[12]; time_t t1 = (time_t)desde, t2 = (time_t)hasta; struct tm g;
  gmtime_r(&t1, &g); strftime(d1, sizeof(d1), "%Y-%m-%d", &g); gmtime_r(&t2, &g); strftime(d2, sizeof(d2), "%Y-%m-%d", &g);
  char url[420];
  snprintf(url, sizeof(url), "https://www.datos.gov.co/resource/s54a-sgyg.json?$select=date_trunc_ymd(fechaobservacion)%%20as%%20dia,"
           "sum(valorobservado)%%20as%%20mm&$where=codigoestacion%%3D%%27%s%%27%%20AND%%20fechaobservacion%%3E%%3D%%27%s%%27"
           "%%20AND%%20fechaobservacion%%3C%%27%s%%27&$group=dia&$order=dia", IDEAM_ESTACION, d1, d2);
  JsonDocument filtro, doc; JsonObject f0 = filtro.add<JsonObject>(); f0["dia"] = true; f0["mm"] = true;
  if (!pedirJson(url, filtro, doc)) return false;
  int n = doc.size(); if (n < 2) return false;
  float suma = 0; nLluviaDias = 0;
  for (int i = 0; i < n && nLluviaDias < 7; i++) {
    const char* v = doc[i]["mm"] | ""; float x = v[0] ? atof(v) : NAN;
    if (!isnan(x)) suma += x; lluviaDia[nLluviaDias++] = x;
  }
  lluvia7 = suma; return true;
}
static bool bajarLluviaModelo() {
  char url[240];
  snprintf(url, sizeof(url), "https://api.open-meteo.com/v1/forecast?latitude=%.3f&longitude=%.3f"
           "&daily=precipitation_sum&past_days=7&forecast_days=1&timezone=America%%2FBogota", AJ.principal.lat, AJ.principal.lon);
  JsonDocument filtro, doc; filtro["daily"]["precipitation_sum"] = true;
  if (!pedirJson(url, filtro, doc)) { marcar(fLluvia7, false); return false; }
  JsonArray a = doc["daily"]["precipitation_sum"];
  int n = a.size(); if (n < 2) { marcar(fLluvia7, false); return false; }
  float suma = 0; int k = 0;
  nLluviaDias = 0;
  for (int i = 0; i < n - 1 && k < 7; i++, k++) {                 // los 7 días pasados (sin hoy)
    float v = numeroJ(a[i]); if (!isnan(v)) suma += v; lluviaDia[nLluviaDias++] = v;
  }
  lluvia7 = suma; marcar(fLluvia7, true);
  lluviaHoy = numeroJ(a[n - 1]);                                   // 2.0: el último es hoy
  return true;
}
// 2.0: solo la de hoy (cuando los días pasados vinieron del IDEAM)
static bool bajarLluviaHoy() {
  char url[220];
  snprintf(url, sizeof(url), "https://api.open-meteo.com/v1/forecast?latitude=%.3f&longitude=%.3f"
           "&daily=precipitation_sum&forecast_days=1&timezone=America%%2FBogota", AJ.principal.lat, AJ.principal.lon);
  JsonDocument filtro, doc; filtro["daily"]["precipitation_sum"] = true;
  if (!pedirJson(url, filtro, doc)) return false;
  JsonArray a = doc["daily"]["precipitation_sum"]; if (a.size() < 1) return false;
  lluviaHoy = numeroJ(a[0]); return true;
}
bool bajarLluvia7() {
  if (bajarLluviaIdeam()) { lluviaOficial = true; marcar(fLluvia7, true); bajarLluviaHoy(); return true; }
  lluviaOficial = false;
  return bajarLluviaModelo();
}

// ------------------------- dólar durante el día -------------------------
// Yahoo "COP=X": precio cada 15 minutos de hoy y cierre de ayer.
bool bajarDolar() {
  JsonDocument filtro, doc;
  JsonObject r = filtro["chart"]["result"].add<JsonObject>();
  JsonObject m = r["meta"].to<JsonObject>();
  m["regularMarketPrice"] = true; m["chartPreviousClose"] = true; m["previousClose"] = true;
  r["timestamp"] = true;
  r["indicators"]["quote"].add<JsonObject>()["close"] = true;
  bool ok = false;
  for (int srv = 1; srv <= 2 && !ok; srv++) {
    String url = String("https://query") + srv + ".finance.yahoo.com/v8/finance/chart/COP%3DX?range=1d&interval=15m";
    ok = pedirJson(url, filtro, doc, "Accept", "application/json");
  }
  if (!ok) { marcar(fDolar, false); return false; }
  JsonObject res = doc["chart"]["result"][0];
  float p = numero(res["meta"]["regularMarketPrice"]);
  float ant = numero(res["meta"]["chartPreviousClose"]); if (isnan(ant)) ant = numero(res["meta"]["previousClose"]);
  if (isnan(p)) { marcar(fDolar, false); return false; }
  JsonArray c = res["indicators"]["quote"][0]["close"];
  int n = 0, total = c.size(), salto = total > MAX_PUNTOS ? total - MAX_PUNTOS : 0;
  for (int i = salto; i < total && n < MAX_PUNTOS; i++) dolar.serie[n++] = numero(c[i]);
  dolar.n = n;
  dolar.desde = res["timestamp"][salto] | 0LL;
  dolar.precio = p; dolar.cierreAnt = ant;
  dolar.var = (ant > 0) ? (p - ant) / ant * 100.0f : NAN;
  marcar(fDolar, true);
  return true;
}

// ---------------------------- tsunami ----------------------------------
// NOAA, Centro de Alerta de Tsunamis del Pacífico (PTWC): boletines en Atom.
// El archivo es pequeño (unos pocos KB): se lee entero.
#define MAX_BOLETINES 6
BoletinTsunami boletines[MAX_BOLETINES]; int nBoletines = 0; EstadoFuente fTsunami;
bool bajarTsunami() {
  WiFiClientSecure cli; HTTPClient http;
  if (!abrir(http, cli, "https://www.tsunami.gov/events/xml/PHEBAtom.xml")) { marcar(fTsunami, false); return false; }
  String x; x.reserve(8000);
  Stream& st = http.getStream(); uint32_t t0 = millis();
  while (millis() - t0 < 12000 && x.length() < 30000) {
    int d = st.available();
    if (d <= 0) { if (!http.connected()) break; delay(2); continue; }
    while (d-- > 0) x += (char)st.read();
  }
  http.end();
  if (x.indexOf("<feed") < 0) { marcar(fTsunami, false); return false; }
  nBoletines = leerAtomTsunami(x.c_str(), boletines, MAX_BOLETINES);
  marcar(fTsunami, true);
  return true;
}

// ------------------------------ goles -----------------------------------
// ESPN (marcadores públicos, sin clave; no es un servicio oficial de la
// Dimayor ni de la Bundesliga). Solo los partidos de hoy de esa liga.
struct PartidoVivo { char rival[28]; int goles = -1, golesRival = -1; char estado[6] = ""; long long inicioUTC = 0; char id[16]; };
PartidoVivo partido[MAX_EQUIPOS]; EstadoFuente fGoles[MAX_EQUIPOS];
TablaGoles tablaGoles;
int golesNuevos[MAX_EQUIPOS];                     // lo que encontró la última descarga (avisos.h lo usa)
bool bajarGoles(int k) {
  if (k < 0 || k >= AJ.nEquipos) return false;
  golesNuevos[k] = 0;
  char fecha[12] = "";
  long long hoy = ahoraLocal();
  if (hoy) { time_t t = (time_t)hoy; struct tm g; gmtime_r(&t, &g); strftime(fecha, sizeof(fecha), "%Y%m%d", &g); }
  String url = String("https://site.api.espn.com/apis/site/v2/sports/soccer/") + AJ.equipos[k].liga + "/scoreboard";
  if (fecha[0]) url += String("?dates=") + fecha;
  JsonDocument filtro, doc;
  JsonObject e = filtro["events"].add<JsonObject>();
  e["id"] = true; e["date"] = true; e["status"]["type"]["state"] = true;
  JsonObject cp = e["competitions"].add<JsonObject>()["competitors"].add<JsonObject>();
  cp["score"] = true; cp["team"]["displayName"] = true;
  if (!pedirJson(url, filtro, doc)) { marcar(fGoles[k], false); return false; }
  PartidoVivo& P = partido[k]; P.goles = -1; P.estado[0] = 0; P.inicioUTC = 0;
  for (JsonObject ev : doc["events"].as<JsonArray>()) {
    JsonArray cs = ev["competitions"][0]["competitors"];
    int mio = -1;
    for (int i = 0; i < (int)cs.size(); i++) if (contieneNombre(cs[i]["team"]["displayName"] | "", AJ.equipos[k].nombre)) { mio = i; break; }
    if (mio < 0 || cs.size() < 2) continue;
    int otro = mio == 0 ? 1 : 0;
    const char* est = ev["status"]["type"]["state"] | "";
    snprintf(P.id, sizeof(P.id), "%s", (const char*)(ev["id"] | ""));
    snprintf(P.estado, sizeof(P.estado), "%s", est);
    snprintf(P.rival, sizeof(P.rival), "%s", (const char*)(cs[otro]["team"]["displayName"] | ""));
    P.goles = atoi(cs[mio]["score"] | "0"); P.golesRival = atoi(cs[otro]["score"] | "0");
    P.inicioUTC = isoASegundos(ev["date"] | "");
    if (!strcmp(est, "in") || !strcmp(est, "post")) golesNuevos[k] = tablaGoles.nuevos(P.id, P.goles);
    if (!strcmp(est, "in")) break;                 // el partido en juego manda
  }
  marcar(fGoles[k], true);
  return true;
}
// ¿Conviene mirar cada minuto? (partido en juego o a punto de empezar)
bool partidoCerca(int k) {
  const PartidoVivo& P = partido[k];
  if (!strcmp(P.estado, "in")) return true;
  long long a = ahoraUTC();
  return !strcmp(P.estado, "pre") && a && P.inicioUTC && P.inicioUTC - a < 900 && a - P.inicioUTC < 4 * 3600;
}

// --------------------------- Fórmula 1 ----------------------------------
// Jolpica (sucesor gratuito de Ergast): último resultado de la escudería.
// Se turnan clasificación, sprint y carrera.
struct LogroF1 { char clave[20]; char texto[64]; int nivel; } f1;   // nivel: 3 pole, 2 podio, 1 top 10
EstadoFuente fF1; int f1Turno = 0;
bool bajarF1() {
  const char* ses[3] = {"qualifying", "sprint", "results"};
  const char* lista[3] = {"QualifyingResults", "SprintResults", "Results"};
  const char letra[3] = {'Q', 'S', 'R'};
  int t = f1Turno++ % 3;
  String url = String("https://api.jolpi.ca/ergast/f1/current/last/constructors/") + AJ.f1Equipo + "/" + ses[t] + ".json";
  JsonDocument filtro, doc;
  JsonObject r = filtro["MRData"]["RaceTable"]["Races"].add<JsonObject>();
  r["season"] = true; r["round"] = true; r["raceName"] = true; r["date"] = true;
  JsonObject x = r[lista[t]].add<JsonObject>();
  x["position"] = true; x["Driver"]["familyName"] = true;
  if (!pedirJson(url, filtro, doc, nullptr, nullptr, "Tablero-ESP32C3/" VERSION)) { marcar(fF1, false); return false; }
  marcar(fF1, true);
  JsonObject carrera = doc["MRData"]["RaceTable"]["Races"][0];
  if (carrera.isNull()) return true;                // sin datos de esa sesión todavía
  long long fecha = isoASegundos(carrera["date"] | "");
  long long a = ahoraUTC();
  if (!fecha || !a || a - fecha > 3 * 86400LL) return true;   // ya es viejo: no avisa
  int mejor = 99; const char* quien = "";
  for (JsonObject res : carrera[lista[t]].as<JsonArray>()) {
    int p = atoi(res["position"] | "0");
    if (p > 0 && p < mejor) { mejor = p; quien = res["Driver"]["familyName"] | ""; }
  }
  int nivel = logroF1(letra[t], mejor);
  if (nivel == 0) return true;
  snprintf(f1.clave, sizeof(f1.clave), "%s-%s-%c", (const char*)(carrera["season"] | ""), (const char*)(carrera["round"] | ""), letra[t]);
  const char* que = nivel == 3 ? "pole" : (nivel == 2 ? "podio" : "top 10");
  snprintf(f1.texto, sizeof(f1.texto), "%s P%d (%s) %s", quien, mejor, letra[t] == 'S' ? "sprint" : (letra[t] == 'Q' ? "clasif." : "carrera"), que);
  f1.nivel = nivel;
  return true;
}
