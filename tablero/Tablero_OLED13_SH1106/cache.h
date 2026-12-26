// =====================================================================
//  cache.h — 1.4: copia de los últimos datos en la memoria de la placa.
//  Al encender, el tablero muestra enseguida lo último que tenía (con la
//  hora del dato, "*14:05", arriba a la derecha) mientras el Wi-Fi conecta
//  y se renuevan las cifras por detrás. Se guarda cada 30 minutos, y los
//  titulares cada 2 horas, para no gastar la memoria flash.
// =====================================================================
//  2.0.7 (25-dic, falla que él vio): la copia ya NO va en la memoria de ajustes (NVS).
//  Solo los titulares ocupaban 8,5 KB de los ~16 KB útiles de esa memoria y, en las
//  placas donde se llenó, lo que se escribía en Ajustes (nombres, redes) no quedaba
//  guardado. Ahora la copia va en archivos en la partición de archivos (LittleFS,
//  128 KB, la que deja el esquema «Minimal SPIFFS»), y la NVS queda para los ajustes.
// =====================================================================
#pragma once
#include <Preferences.h>
#include <LittleFS.h>
#include "datos.h"

#define CACHE_VERSION 16   // 1.9: 20 ciudades y estado del mar
//      (antes 15)   // 1.4 (20-dic): más cripto y materias, 6 días
struct CopiaDatos {
  uint16_t version; uint32_t firma;        // firma = monedas y acciones configuradas (si cambian, no se usa)
  Clima clima; EstadoFuente fClima;
  CiudadDato ciudades[MAX_CIUDADES]; EstadoFuente fCiudades;
  float trm, trmAnterior; char trmFecha[12]; float trmSerie[MAX_TRM]; int nTrmSerie; EstadoFuente fTrm;
  float usdMercado, monedaCop[MAX_MONEDAS]; EstadoFuente fMonedas;
  Cripto btc, eth, alt[N_ALT]; EstadoFuente fCripto;
  float metalUsd[3]; EstadoFuente fMetal[3];
  Cotiz materia[N_MATERIAS];
  Cotiz accion[MAX_ACCIONES];
  Extremo mareas[10]; int nMareas; EstadoFuente fMarea;
};
struct CopiaTitular { char texto[180]; char fuente[32]; };

static uint32_t firmaAjustes() {
  uint32_t h = 2166136261u;
  String s = AJ.txtMonedas + "|" + AJ.txtAcciones + "|" + AJ.txtCiudades;
  for (unsigned i = 0; i < s.length(); i++) { h ^= (uint8_t)s[i]; h *= 16777619u; }
  return h;
}

struct CopiaTitulares { uint32_t firma; CopiaTitular t[MAX_TEMAS]; };
static bool archivosListos() {                     // monta LittleFS una vez (la primera vez lo formatea)
  static int8_t e = -1;
  if (e < 0) { e = LittleFS.begin(true) ? 1 : 0; if (!e) Serial.println("[Copia] sin partición de archivos: no se guarda copia"); }
  return e == 1;
}
static bool leerArchivo(const char* ruta, void* d, size_t n) {
  if (!archivosListos() || !LittleFS.exists(ruta)) return false;
  File f = LittleFS.open(ruta, "r"); if (!f) return false;
  bool ok = f.size() == n && f.read((uint8_t*)d, n) == n; f.close(); return ok;
}
static bool escribirArchivo(const char* ruta, const void* d, size_t n) {
  if (!archivosListos()) return false;
  File f = LittleFS.open(ruta, "w"); if (!f) return false;
  bool ok = f.write((const uint8_t*)d, n) == n; f.close(); return ok;
}
// La copia vieja en la NVS (de la 1.4 a la 2.0.6) se borra al arrancar: libera el espacio de los ajustes.
void liberarCopiaVieja() {
  Preferences p; if (!p.begin("cache", true)) return;
  bool hay = p.isKey("datos") || p.isKey("titul") || p.isKey("tfirma"); p.end();
  if (!hay || !p.begin("cache", false)) return;
  p.remove("datos"); p.remove("titul"); p.remove("tfirma"); p.end();
  Serial.println("[Copia] se borró la copia vieja de la memoria de ajustes");
}

// 2.0.16: copia de respaldo de lo esencial (redes, claves y nombres de la casa) en un archivo
// aparte (LittleFS), con el mismo formato que ajustes_placas.txt. Si algún día la memoria de
// ajustes amanece vacía (la borró el sistema al arrancar porque estaba llena, o una versión
// la dejó sin redes), la placa la recupera sola de aquí. Las actualizaciones no tocan este archivo.
String textoEsencial() {
  String t = "# Copia de respaldo del tablero " VERSION "\n";
  auto lin = [&](const char* k, const String& v) { if (v.length()) { t += k; t += "="; t += v; t += "\n"; } };
  lin("red1", AJ.wifiSsid); lin("clave1", AJ.wifiClave); lin("red2", AJ.wifiSsid2); lin("clave2", AJ.wifiClave2);
  lin("red3", AJ.wifiSsid3); lin("clave3", AJ.wifiClave3); lin("red4", AJ.wifiSsid4); lin("clave4", AJ.wifiClave4);
  lin("apellido", AJ.casaFamilia); if (AJ.casaNino != "el niño") lin("hijo", AJ.casaNino);
  if (AJ.casaAdulto != "mamá") lin("mama", AJ.casaAdulto); if (AJ.casaMascota != "la mascota") lin("mascota", AJ.casaMascota);
  lin("recordatorio", AJ.recordatorio); lin("nombre_placa", AJ.nombrePlaca); lin("red_propia", AJ.nombreAP);
  return t;
}
void respaldarAjustes() {
  if (!AJ.wifiSsid.length() && !AJ.wifiSsid2.length() && !AJ.wifiSsid3.length() && !AJ.wifiSsid4.length()) return;   // nada que valga la pena
  String t = textoEsencial(), viejo;
  if (archivosListos() && LittleFS.exists("/respaldo.txt")) { File f = LittleFS.open("/respaldo.txt", "r"); if (f) { while (f.available()) viejo += (char)f.read(); f.close(); } }
  if (viejo == t) return;
  if (escribirArchivo("/respaldo.txt", t.c_str(), t.length())) Serial.println("[Ajustes] copia de respaldo actualizada");
}
int cargarAjustesTexto(const String& txt, String& desconocidos);   // web.h
bool respaldoRecuperado = false;
// Al arrancar: si la placa no tiene ninguna red guardada en su memoria y hay copia, la recupera
bool restaurarRespaldo() {
  { Preferences p; p.begin("tablero", true); bool hay = false;
    for (const char* k : {"ssid", "ssid2", "ssid3", "ssid4"}) if (p.isKey(k) && p.getString(k, "").length()) hay = true;
    p.end(); if (hay) return false; }
  if (!archivosListos() || !LittleFS.exists("/respaldo.txt")) return false;
  String t; { File f = LittleFS.open("/respaldo.txt", "r"); if (!f) return false; while (f.available()) t += (char)f.read(); f.close(); }
  if (t.indexOf("red") < 0) return false;
  String desc; int n = cargarAjustesTexto(t, desc);
  Serial.printf("[Ajustes] la memoria de ajustes no tenía redes: se recuperaron %d datos de la copia de respaldo\n", n);
  respaldoRecuperado = n > 0; return respaldoRecuperado;
}

// 2.0.18: las redes también viven en el archivo de respaldo (LittleFS), que no se toca al
// actualizar. Si la memoria de ajustes no las conserva, el tablero las toma del archivo.
void borrarRespaldo() { if (archivosListos() && LittleFS.exists("/respaldo.txt")) LittleFS.remove("/respaldo.txt"); }
bool hayRedEnAJ() { return AJ.wifiSsid.length() || AJ.wifiSsid2.length() || AJ.wifiSsid3.length() || AJ.wifiSsid4.length(); }
bool redesDelRespaldo = false;                    // el tablero usa redes que solo están en el archivo
// Pone en AJ las redes del texto (red1=…, clave1=…) donde AJ no tiene esa red. Devuelve cuántas.
int redesDesdeTexto(const String& txt) {
  String* S[4] = {&AJ.wifiSsid, &AJ.wifiSsid2, &AJ.wifiSsid3, &AJ.wifiSsid4};
  String* C[4] = {&AJ.wifiClave, &AJ.wifiClave2, &AJ.wifiClave3, &AJ.wifiClave4};
  String red[4], cla[4]; int i = 0;
  while (i < (int)txt.length()) {
    int f = txt.indexOf('\n', i); if (f < 0) f = txt.length();
    String l = txt.substring(i, f); i = f + 1; l.replace("\r", ""); l.trim();
    int e = l.indexOf('='); if (e <= 0 || l[0] == '#') continue;
    String k = l.substring(0, e), v = l.substring(e + 1); k.trim(); k.toLowerCase(); v.trim();
    for (int j = 0; j < 4; j++) { if (k == "red" + String(j + 1)) red[j] = v; if (k == "clave" + String(j + 1)) cla[j] = v; }
  }
  int n = 0;
  for (int j = 0; j < 4; j++) if (red[j].length() && !S[j]->length()) { *S[j] = red[j]; *C[j] = cla[j]; n++; }
  return n;
}
bool aplicarRespaldoRedes() {
  if (hayRedEnAJ() || !archivosListos() || !LittleFS.exists("/respaldo.txt")) return false;
  String t; { File f = LittleFS.open("/respaldo.txt", "r"); if (!f) return false; while (f.available()) t += (char)f.read(); f.close(); }
  int n = redesDesdeTexto(t); redesDelRespaldo = n > 0;
  if (n) Serial.printf("[Ajustes] la memoria de ajustes no tiene redes: se usan %d del archivo de respaldo\n", n);
  return n > 0;
}
// Lista de redes que el tablero va a usar (para las páginas), leídas de AJ
String listaRedesAJ(bool json) {
  const String* S[4] = {&AJ.wifiSsid, &AJ.wifiSsid2, &AJ.wifiSsid3, &AJ.wifiSsid4};
  const String* C[4] = {&AJ.wifiClave, &AJ.wifiClave2, &AJ.wifiClave3, &AJ.wifiClave4};
  String r;
  for (int j = 0; j < 4; j++) if (S[j]->length()) {
    if (json) { if (r.length()) r += ","; r += "\"" + textoJson(*S[j]) + "\""; }
    else r += "<li>" + esc(*S[j]) + (C[j]->length() ? " (con clave)" : " (sin clave)") + "</li>";
  }
  return r;
}

void cargarCopia() {
  static CopiaDatos c;                     // estática: no gasta pila
  if (leerArchivo("/copia.bin", &c, sizeof(c)) && c.version == CACHE_VERSION && c.firma == firmaAjustes()) {
    clima = c.clima; fClima = c.fClima; fClima.ok = false;
    for (int i = 0; i < MAX_CIUDADES; i++) ciudadDato[i] = c.ciudades[i];
    fCiudades = c.fCiudades; fCiudades.ok = false;
    trm = c.trm; trmAnterior = c.trmAnterior; memcpy(trmFecha, c.trmFecha, sizeof(trmFecha));
    memcpy(trmSerie, c.trmSerie, sizeof(trmSerie)); nTrmSerie = c.nTrmSerie; fTrm = c.fTrm; fTrm.ok = false;
    usdMercado = c.usdMercado; memcpy(monedaCop, c.monedaCop, sizeof(monedaCop)); fMonedas = c.fMonedas; fMonedas.ok = false;
    btc = c.btc; eth = c.eth; for (int i = 0; i < N_ALT; i++) alt[i] = c.alt[i]; fCripto = c.fCripto; fCripto.ok = false;
    for (int i = 0; i < 3; i++) { metalUsd[i] = c.metalUsd[i]; fMetal[i] = c.fMetal[i]; fMetal[i].ok = false; }
    for (int i = 0; i < N_MATERIAS; i++) { materia[i] = c.materia[i]; materia[i].f.ok = false; }
    for (int i = 0; i < MAX_ACCIONES; i++) { accion[i] = c.accion[i]; accion[i].f.ok = false; }
    memcpy(mareas, c.mareas, sizeof(mareas)); nMareas = c.nMareas; fMarea = c.fMarea; fMarea.ok = false;
    Serial.println("[Copia] datos anteriores cargados");
  }
  static CopiaTitulares ct; CopiaTitular* t = ct.t;
  if (leerArchivo("/titulares.bin", &ct, sizeof(ct)) && ct.firma == (uint32_t)AJ.nTemas) {
    for (int i = 0; i < AJ.nTemas; i++) if (t[i].texto[0]) {
      memcpy(titulares[i][0].texto, t[i].texto, sizeof(t[i].texto)); memcpy(titulares[i][0].fuente, t[i].fuente, sizeof(t[i].fuente));
      nTitulares[i] = 1;
    }
  }
}

void guardarCopia(bool conTitulares) {
  static CopiaDatos c; memset((void*)&c, 0, sizeof(c));
  c.version = CACHE_VERSION; c.firma = firmaAjustes();
  c.clima = clima; c.fClima = fClima;
  for (int i = 0; i < MAX_CIUDADES; i++) c.ciudades[i] = ciudadDato[i];
  c.fCiudades = fCiudades;
  c.trm = trm; c.trmAnterior = trmAnterior; memcpy(c.trmFecha, trmFecha, sizeof(trmFecha));
  memcpy(c.trmSerie, trmSerie, sizeof(trmSerie)); c.nTrmSerie = nTrmSerie; c.fTrm = fTrm;
  c.usdMercado = usdMercado; memcpy(c.monedaCop, monedaCop, sizeof(monedaCop)); c.fMonedas = fMonedas;
  c.btc = btc; c.eth = eth; for (int i = 0; i < N_ALT; i++) c.alt[i] = alt[i]; c.fCripto = fCripto;
  for (int i = 0; i < 3; i++) { c.metalUsd[i] = metalUsd[i]; c.fMetal[i] = fMetal[i]; }
  for (int i = 0; i < N_MATERIAS; i++) c.materia[i] = materia[i];
  for (int i = 0; i < MAX_ACCIONES; i++) c.accion[i] = accion[i];
  memcpy(c.mareas, mareas, sizeof(mareas)); c.nMareas = nMareas; c.fMarea = fMarea;
  if (!escribirArchivo("/copia.bin", &c, sizeof(c))) return;
  if (conTitulares) {
    static CopiaTitulares ct; memset((void*)&ct, 0, sizeof(ct)); CopiaTitular* t = ct.t; ct.firma = (uint32_t)AJ.nTemas;
    for (int i = 0; i < AJ.nTemas; i++) if (nTitulares[i] > 0) {
      memcpy(t[i].texto, titulares[i][0].texto, sizeof(t[i].texto)); memcpy(t[i].fuente, titulares[i][0].fuente, sizeof(t[i].fuente));
    }
    escribirArchivo("/titulares.bin", &ct, sizeof(ct));
  }
  Serial.printf("[Copia] guardada (%u bytes%s)\n", (unsigned)sizeof(c), conTitulares ? " + titulares" : "");
}

// Llamar en el loop: guarda a los 5 minutos de encendido (ya hay datos frescos)
// y luego cada 30 minutos; los titulares, cada 2 horas.
void copiaSiToca() {
  static uint32_t ultima = 0, ultimaTit = 0; static bool primera = true;
  uint32_t ahora = millis();
  if (primera ? ahora < 300000UL : ahora - ultima < 1800000UL) return;
  bool hayAlgo = fClima.ok || fTrm.ok || fCripto.ok || fMonedas.ok;
  if (!hayAlgo) { ultima = ahora; primera = false; return; }
  bool tit = primera || ahora - ultimaTit >= 7200000UL;
  guardarCopia(tit);
  ultima = ahora; primera = false; if (tit) ultimaTit = ahora;
}
