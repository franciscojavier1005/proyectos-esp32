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
#include <nvs.h>
#include "datos.h"

#define CACHE_VERSION 17   // 2.0.32: 24 ciudades
//      (antes 15)   // 1.4 (20-dic): más cripto y materias, 6 días
struct CopiaDatos {
  uint16_t version; uint32_t firma;        // firma = monedas y acciones configuradas (si cambian, no se usa)
  Clima clima; EstadoFuente fClima;
  CiudadDato ciudades[MAX_CIUDADES + N_RESERVA]; EstadoFuente fCiudades;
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
// 2.0.19 (26-dic-2026, pedido suyo: «que no se pierdan los datos de ajustes»): copia COMPLETA de
// los ajustes, es decir, todas las claves de la sección "tablero" menos los historiales, en
// /ajustes_copia.txt. Se hace al arrancar, al guardar y antes de instalar una versión nueva. Si al
// arrancar la memoria de ajustes amaneció vacía, se reponen todos desde aquí antes de leerlos.
static bool esHistorial(const char* k) {
  static const char* const K[] = {"vistos", "bhis0", "bhis1", "bhis2", "bhis3", "bhis7", "bvis0", "bvis1", "bvis2", "bvis3",
    "bdia0", "bdia1", "bdia2", "bdia3", "fichv", "fichu", "dolbajovis", "dolaltovis", "tsuvisto", "pujavisto", "refdia"};
  for (const char* h : K) if (!strcmp(h, k)) return true;
  return false;
}
static String aHex(const uint8_t* d, size_t n) { static const char* H = "0123456789abcdef"; String s; s.reserve(n * 2);
  for (size_t i = 0; i < n; i++) { s += H[d[i] >> 4]; s += H[d[i] & 15]; } return s; }
static size_t deHex(const String& h, uint8_t* out, size_t max) {
  auto v = [](char c) { return c >= 'a' ? c - 'a' + 10 : c >= 'A' ? c - 'A' + 10 : c - '0'; };
  size_t n = 0; for (int i = 0; i + 1 < (int)h.length() && n < max; i += 2) out[n++] = (v(h[i]) << 4) | v(h[i + 1]); return n; }
String textoCopiaCompleta() {
  String t = "# Copia completa de los ajustes del tablero " VERSION "\n"; int n = 0;
  nvs_iterator_t it = nullptr; esp_err_t r = nvs_entry_find("nvs", "tablero", NVS_TYPE_ANY, &it);
  Preferences p; p.begin("tablero", true);
  while (r == ESP_OK && it) {
    nvs_entry_info_t inf; nvs_entry_info(it, &inf); const char* k = inf.key;
    if (!esHistorial(k)) switch (p.getType(k)) {
      case PT_I32: t += "i|" + String(k) + "|" + String(p.getInt(k)) + "\n"; n++; break;
      case PT_U32: t += "u|" + String(k) + "|" + String(p.getUInt(k)) + "\n"; n++; break;
      case PT_U8:  t += "c|" + String(k) + "|" + String((int)p.getUChar(k)) + "\n"; n++; break;
      case PT_STR: { String v = p.getString(k); t += "s|" + String(k) + "|" + aHex((const uint8_t*)v.c_str(), v.length()) + "\n"; n++; break; }
      case PT_BLOB: { size_t L = p.getBytesLength(k); if (L && L <= 256) { uint8_t b[256]; p.getBytes(k, b, L); t += "x|" + String(k) + "|" + aHex(b, L) + "\n"; n++; } break; }
      default: break;
    }
    r = nvs_entry_next(&it);
  }
  if (it) nvs_release_iterator(it);
  p.end();
  return n ? t : String();
}
// forzar = él guardó en Ajustes (la copia pasa a ser lo que hay). Sin forzar, una memoria sin redes
// no reemplaza una copia que sí las tiene (así una memoria borrada no se lleva la copia buena).
void respaldarTodo(bool forzar) {
  if (!archivosListos()) return;
  String t = textoCopiaCompleta(); if (!t.length()) return;
  String viejo; if (LittleFS.exists("/ajustes_copia.txt")) { File f = LittleFS.open("/ajustes_copia.txt", "r"); if (f) { while (f.available()) viejo += (char)f.read(); f.close(); } }
  if (viejo == t) return;
  if (!forzar && viejo.indexOf("s|ssid|") >= 0 && t.indexOf("s|ssid|") < 0) { Serial.println("[Ajustes] la memoria no tiene redes: no se toca la copia completa"); return; }
  if (escribirArchivo("/ajustes_copia.txt", t.c_str(), t.length())) Serial.println("[Ajustes] copia completa de los ajustes al día");
}
bool copiaCompletaRepuesta = false;
// Al arrancar, ANTES de leer los ajustes: si la memoria quedó vacía (o sin redes) y hay copia,
// se repone todo lo que falte. Lo que ya está en la memoria no se toca.
int restaurarCopiaCompleta() {
  { Preferences p; p.begin("tablero", true); bool vacia = !p.isKey("ajver"); bool red = false;
    for (const char* k : {"ssid", "ssid2", "ssid3", "ssid4"}) if (p.isKey(k) && p.getString(k, "").length()) red = true;
    p.end(); if (!vacia && red) return 0; }
  if (!archivosListos() || !LittleFS.exists("/ajustes_copia.txt")) return 0;
  String t; { File f = LittleFS.open("/ajustes_copia.txt", "r"); if (!f) return 0; while (f.available()) t += (char)f.read(); f.close(); }
  Preferences p; p.begin("tablero", false); int n = 0, i = 0;
  while (i < (int)t.length()) {
    int f = t.indexOf('\n', i); if (f < 0) f = t.length();
    String l = t.substring(i, f); i = f + 1;
    if (l.length() < 4 || l[0] == '#' || l[1] != '|') continue;
    int s2 = l.indexOf('|', 2); if (s2 < 0) continue;
    String k = l.substring(2, s2), v = l.substring(s2 + 1);
    if (!k.length() || k.length() > 15 || p.isKey(k.c_str())) continue;
    bool ok = false; char tp = l[0];
    if (tp == 'i') ok = p.putInt(k.c_str(), v.toInt()) > 0;
    else if (tp == 'u') ok = p.putUInt(k.c_str(), (uint32_t)strtoul(v.c_str(), nullptr, 10)) > 0;
    else if (tp == 'c') ok = p.putUChar(k.c_str(), (uint8_t)v.toInt()) > 0;
    else if (tp == 's') { uint8_t b[1024]; size_t L = deHex(v, b, sizeof b - 1); b[L] = 0; ok = p.putString(k.c_str(), String((const char*)b)) == L; }
    else if (tp == 'x') { uint8_t b[256]; size_t L = deHex(v, b, sizeof b); ok = L && p.putBytes(k.c_str(), b, L) == L; }
    if (ok) n++;
  }
  p.end();
  copiaCompletaRepuesta = n > 0;
  if (n) Serial.printf("[Ajustes] la memoria de ajustes amaneció vacía: se repusieron %d ajustes de la copia completa\n", n);
  return n;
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

// 2.0.51 (pedido suyo: que siempre quede memoria para actualizar): un solo búfer para cargar y
// guardar la copia (antes eran dos, 2,5 KB cada uno), y los titulares se leen y escriben uno por
// uno, sin el búfer de 8,5 KB que antes tenían la carga y el guardado (17 KB). El archivo es igual.
static CopiaDatos copiaBuf;
void cargarCopia() {
  CopiaDatos& c = copiaBuf;
  if (leerArchivo("/copia.bin", &c, sizeof(c)) && c.version == CACHE_VERSION && c.firma == firmaAjustes()) {
    clima = c.clima; fClima = c.fClima; fClima.ok = false;
    for (int i = 0; i < MAX_CIUDADES + N_RESERVA; i++) ciudadDato[i] = c.ciudades[i];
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
  if (archivosListos() && LittleFS.exists("/titulares.bin")) {
    File f = LittleFS.open("/titulares.bin", "r"); uint32_t firma = 0;
    if (f && f.size() == sizeof(CopiaTitulares) && f.read((uint8_t*)&firma, 4) == 4 && firma == (uint32_t)AJ.nTemas) {
      CopiaTitular t;
      for (int i = 0; i < MAX_TEMAS && f.read((uint8_t*)&t, sizeof t) == sizeof t; i++)
        if (i < AJ.nTemas && t.texto[0]) {
          memcpy(titulares[i][0].texto, t.texto, sizeof(t.texto)); memcpy(titulares[i][0].fuente, t.fuente, sizeof(t.fuente));
          nTitulares[i] = 1;
        }
    }
    if (f) f.close();
  }
}

void guardarCopia(bool conTitulares) {
  CopiaDatos& c = copiaBuf; memset((void*)&c, 0, sizeof(c));
  c.version = CACHE_VERSION; c.firma = firmaAjustes();
  c.clima = clima; c.fClima = fClima;
  for (int i = 0; i < MAX_CIUDADES + N_RESERVA; i++) c.ciudades[i] = ciudadDato[i];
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
    File f = LittleFS.open("/titulares.bin", "w");
    if (f) {
      uint32_t firma = (uint32_t)AJ.nTemas; f.write((const uint8_t*)&firma, 4);
      for (int i = 0; i < MAX_TEMAS; i++) {
        CopiaTitular t; memset(&t, 0, sizeof t);
        if (i < AJ.nTemas && nTitulares[i] > 0) { memcpy(t.texto, titulares[i][0].texto, sizeof(t.texto)); memcpy(t.fuente, titulares[i][0].fuente, sizeof(t.fuente)); }
        f.write((const uint8_t*)&t, sizeof t);
      }
      f.close();
    }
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
