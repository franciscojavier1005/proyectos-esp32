// =====================================================================
//  web.h — página de ajustes y actualización por Wi-Fi (subir .bin).
//  Todo pide usuario y clave (WEB_USUARIO_DEF / clave de ajustes).
//  Abrir:  http://tablero.local/   o   http://<IP que muestra la pantalla>/
// =====================================================================
#pragma once
#include <WebServer.h>
#include <Update.h>
#include <esp_ota_ops.h>
#include <nvs.h>                 // 2.0.8: cuánto queda en la memoria de ajustes
#include "web_graficas.h"   // 2.0.5: GRAFICAS_JS_GZ (2.0.51: comprimidas) (se genera de web_src/graficas.js)   // 2.0.5: vuelta atrás si la versión nueva no arranca
#include "config.h"
#include "ajustes.h"
#include "avisos.h"
const String& ssidRed(int i);
static String textoJson(const String& t) {         // comillas y barras escapadas para JSON
  String r; for (unsigned i = 0; i < t.length(); i++) { char c = t[i]; if (c == '"' || c == '\\') r += '\\'; if ((uint8_t)c >= 32) r += c; } return r;
}
// 2.0.10: lo que dice debajo de cada red en Ajustes
String estadoRedGuardada(int i) {
  String n; bool c = false; bool g = redGuardadaEnPlaca(i, &n, &c);
  const String& actual = ssidRed(i);
  if (g && n == actual) return c ? "✓ Guardada en la placa, con su clave. No se pierde al actualizar." : "✓ Guardada en la placa (sin clave).";
  if (actual.length()) return "⚠ Esta red solo está en el programa cargado por cable: dé Guardar para que quede en la placa.";
  return "";
}
// 2.0.10: las redes guardadas (sin claves), para el programa de la Mac que configura las placas
String redesJson() {
  String j = "{\"version\":\"" VERSION "\",\"pantalla\":\"" TITULO_TABLERO "\",\"placa\":\"" + String(hostRed()) + "\",\"redes\":[";
  for (int i = 0; i < 4; i++) {
    String n; bool c = false; bool g = redGuardadaEnPlaca(i, &n, &c);
    if (i) j += ",";
    j += "{\"nombre\":\"" + textoJson(n) + "\",\"guardada\":" + (g ? "true" : "false") + ",\"con_clave\":" + (c ? "true" : "false") + "}";
  }
  return j + "]}";
}
// 2.0.11: borrar TODA la memoria de ajustes (también lo que haya dejado el Wi-Fi u otra versión) y
// empezar de cero, sin cable. Se pide marcar una casilla para que no se haga por error.
static const char FORM_BORRAR_MEMORIA[] PROGMEM =
  "<h2 id='s_borrar'>\U0001F5D1\uFE0F Borrar la memoria de ajustes</h2><form method='post' action='/borrar-memoria'>"
  "<p>Borra todos los ajustes guardados en esta placa (redes, nombres, topes, listas) y la reinicia con los de fábrica. "
  "Después abre su red propia: entre otra vez a 192.168.4.1/ajustes y escriba la red de su celular. El programa no se borra.</p>"
  "<label><input type='checkbox' name='seguro' value='1'> Sí, borrar todos los ajustes de esta placa</label><br>"
  "<button>Borrar la memoria y reiniciar</button></form>";
void respaldarAjustes();                           // cache.h (2.0.16)
extern String diagArranque; String diagMemoriaAhora(); String diagLog();   // diag.h (2.0.19)
void respaldarTodo(bool forzar);                    // cache.h (2.0.19)
// 2.0.19: una versión nueva se instala solo si se compiló con el mismo sistema (ESP-IDF) que la que
// corre. Así nunca se mezclan núcleos distintos de Arduino-ESP32 en la misma placa.
#if __has_include(<esp_app_desc.h>)
#include <esp_app_desc.h>
static String idfActual() { return String(esp_app_get_description()->idf_ver); }
#else
static String idfActual() { return String("v5.5.5"); }
#endif
static bool binarioCompatible(const uint8_t* c, size_t n, String& motivo) {
  if (n < 0xB0 || c[0] != 0xE9 || c[0x20] != 0x32 || c[0x21] != 0x54 || c[0x22] != 0xCD || c[0x23] != 0xAB) { motivo = "el archivo no es un programa para esta placa"; return false; }
  char idf[33]; memcpy(idf, c + 0x90, 32); idf[32] = 0;
  if (idfActual() != idf) { motivo = String("se hizo con otro núcleo (") + idf + ") y esta placa usa " + idfActual() + "; no se mezclan"; return false; }
  return true;
}
void borrarRespaldo(); String usoMemoriaAjustes(); bool hayRedEnAJ(); int redesDesdeTexto(const String& txt); String listaRedesAJ(bool json);   // cache.h (2.0.18)
extern bool redesDelRespaldo;
// 2.0.18: prueba de la memoria de ajustes para saber por qué no conserva un dato
String diagnosticoMemoria() {
  String d = "versión " VERSION;
  { Preferences p; bool b = p.begin("tablero", false); d += b ? ", la memoria abre" : ", la memoria NO abre";
    if (b) { size_t w = p.putString("zprueba", "abc123"); String r = p.getString("zprueba", ""); p.remove("zprueba");
             d += ", prueba 1: escribió " + String((int)w) + " y leyó «" + r + "»"; p.end(); } }
  nvs_handle_t h; esp_err_t e = nvs_open("tablero", NVS_READWRITE, &h);
  if (e == ESP_OK) {
    esp_err_t s = nvs_set_str(h, "zprueba2", "abc123"); esp_err_t c = nvs_commit(h);
    char buf[16] = ""; size_t len = sizeof buf; esp_err_t g = nvs_get_str(h, "zprueba2", buf, &len);
    d += ", prueba 2: " + String(esp_err_to_name(s)) + " / " + String(esp_err_to_name(c)) + " / " + String(esp_err_to_name(g)) + " «" + String(buf) + "»";
    nvs_erase_key(h, "zprueba2"); nvs_commit(h); nvs_close(h);
  } else d += ", prueba 2 no abre: " + String(esp_err_to_name(e));
  return d + ", " + usoMemoriaAjustes();
}
// 2.0.12 (pedido suyo: no volver a escribir lo mismo en cada placa): un archivo de texto
// «ajustes_placas.txt» con líneas nombre=valor, el mismo para los tableros y la matriz. Se sube
// desde Ajustes (botón «Cargar ajustes desde archivo») o lo manda el programa de la Mac. Las
// líneas vacías, las que empiezan con # y los valores vacíos no cambian nada.
struct ClaveArchivo { const char* nombre; const char* clave; };
static const ClaveArchivo CLAVES_ARCHIVO[] = {
  {"red1", "ssid"}, {"clave1", "wclave"}, {"red2", "ssid2"}, {"clave2", "wclave2"},
  {"red3", "ssid3"}, {"clave3", "wclave3"}, {"red4", "ssid4"}, {"clave4", "wclave4"},
  {"apellido", "casfam"}, {"hijo", "casnin"}, {"mama", "casadu"}, {"mascota", "casmas"}, {"recordatorio", "recnoc"},
  {"nombre_placa", "hostred"}, {"red_propia", "apnom"}};
// Devuelve cuántos datos guardó; anota los que no (fallosClaves) y los nombres que no conoce.
int cargarAjustesTexto(const String& txt, String& desconocidos) {
  int n = 0; int i = 0;
  while (i < (int)txt.length()) {
    int f = txt.indexOf('\n', i); if (f < 0) f = txt.length();
    String l = txt.substring(i, f); i = f + 1;
    l.replace("\r", ""); l.trim();
    if (!l.length() || l[0] == '#') continue;
    int e = l.indexOf('='); if (e <= 0) continue;
    String k = l.substring(0, e), v = l.substring(e + 1); k.trim(); k.toLowerCase(); v.trim();
    if (!v.length()) continue;                        // vacío: no cambia
    bool conocida = false;
    for (const ClaveArchivo& c : CLAVES_ARCHIVO) if (k == c.nombre) {
      conocida = true; int antes = fallosGuardado; guardarTexto(c.clave, v); if (fallosGuardado == antes) n++;
    }
    if (!conocida && !k.startsWith("matriz_")) { if (desconocidos.length()) desconocidos += ", "; desconocidos += k; }
  }
  return n;
}
// 2.0.12: cuántos datos hay en cada sección de la memoria de ajustes (para ver qué la llena)
String usoPorSeccion() {
  struct S { char ns[16]; int n; } s[8]; int ns = 0;
  nvs_iterator_t it = nullptr;
  esp_err_t r = nvs_entry_find("nvs", nullptr, NVS_TYPE_ANY, &it);
  while (r == ESP_OK && it) {
    nvs_entry_info_t inf; nvs_entry_info(it, &inf);
    int k = 0; while (k < ns && strcmp(s[k].ns, inf.namespace_name)) k++;
    if (k == ns && ns < 8) { snprintf(s[ns].ns, sizeof s[ns].ns, "%s", inf.namespace_name); s[ns].n = 0; ns++; }
    if (k < ns) s[k].n++;
    r = nvs_entry_next(&it);
  }
  if (it) nvs_release_iterator(it);
  String t; for (int k = 0; k < ns; k++) { if (t.length()) t += ", "; t += String(s[k].ns) + ": " + s[k].n; }
  return t.length() ? "Datos por sección: " + t : String();
}
// 2.0.8: uso de la memoria de ajustes (NVS), para verlo en Ajustes
String usoMemoriaAjustes() {
  nvs_stats_t st; if (nvs_get_stats(NULL, &st) != ESP_OK || !st.total_entries) return "Memoria de ajustes: sin dato";
  int pct = (int)(st.used_entries * 100 / st.total_entries);
  return "Memoria de ajustes: " + String(pct) + "% usada (" + String((unsigned)st.free_entries) + " de " + String((unsigned)st.total_entries) + " espacios libres)";
}

WebServer servidor(80);
volatile bool reiniciarPronto = false; uint32_t reiniciarEn = 0;
bool otaNegado = false;
int otaPorcentaje = -1;            // el sketch muestra la barra en pantalla

// ------------------- actualización desde GitHub ----------------------
// 2.0.5 (24-dic, pedido del dueño): actualización sola desde GitHub, sin cable ni IDE.
// En AJ.urlGithub va la carpeta PÚBLICA con los binarios (de fábrica, la del repositorio
// proyectos-esp32, ver URL_GITHUB_DEF en config.h). La tarea automática del repositorio compila
// cada versión nueva y deja allí:
//   version.txt                   solo el número: 2.0.5
//   manifiesto.txt                una línea por pantalla: "SH1106_128x64 1234567 <MD5 de 32 cifras>"
//   tablero_SH1106_128x64.bin     un binario por pantalla (la placa baja el de la suya)
// La placa lee version.txt; si es más nueva que la suya, busca su pantalla en el manifiesto,
// baja su binario a la otra mitad de la memoria, comprueba el tamaño y el MD5 y solo entonces
// reinicia con la nueva. Si algo falla, sigue con la que tiene, sin tocar nada.
// Vuelta atrás: la versión nueva arranca «a prueba». Si se reinicia 3 veces antes de cumplir
// 3 minutos funcionando, la placa vuelve sola a la anterior y no vuelve a instalar esa.
#if defined(PANTALLA_SSD1306_128x64)
  #define PANTALLA_ID "SSD1306_128x64"
#elif defined(PANTALLA_SH1106_128x64)
  #define PANTALLA_ID "SH1106_128x64"
#elif defined(PANTALLA_ST7920_128x64)
  #define PANTALLA_ID "ST7920_128x64"
#elif defined(PANTALLA_ST7735_128x128)
  #define PANTALLA_ID "ST7735_128x128"
#elif defined(PANTALLA_ST7789_240x240)
  #define PANTALLA_ID "ST7789_240x240"
#elif defined(PANTALLA_ST7789_240x280)
  #define PANTALLA_ID "ST7789_240x280"
#elif defined(PANTALLA_ST7789_240x320)
  #define PANTALLA_ID "ST7789_240x320"
#else
  #define PANTALLA_ID "ILI9341_320x240"
#endif
volatile bool pedirGithub = false;
String estadoGithub = "Sin revisar todavía";
// 2.0.50: la causa de una falla de instalación, en español (errorString viene en inglés)
String causaUpdate() {
  switch (Update.getError()) {
    case 0: return "falta un bloque de memoria seguida libre";
    case 1: return "falló la escritura";
    case 2: return "falló el borrado";
    case 4: case 5: return "no hay espacio suficiente";
    case 6: return "se cortó la descarga";
    case 7: return "el archivo llegó dañado";
    case 8: return "el archivo no es un programa";
    case 10: return "no hay espacio para versiones nuevas";
    default: return "error " + String(Update.getError());
  }
}
// 2.0.50: el programa de ahora, el espacio para versiones nuevas y la memoria RAM, en palabras
String memoriaProgramaTexto() {
  const esp_partition_t* part = esp_ota_get_next_update_partition(NULL);
  uint32_t prog = ESP.getSketchSize(), esp = part ? part->size : 0;
  String t = "Programa: " + String(prog / 1024) + " KB. Espacio para versiones nuevas: " + String(esp / 1024) + " KB";
  if (esp > prog) t += " (quedan " + String((esp - prog) / 1024) + " KB libres)";
  t += ". Memoria RAM libre: " + String(ESP.getFreeHeap() / 1024) + " KB, bloque mayor " + String(ESP.getMaxAllocHeap() / 1024) +
       " KB, la menor desde que encendió " + String(ESP.getMinFreeHeap() / 1024) + " KB.";   // 2.0.51
  return t;
}
static String leerTextoUrl(const String& url, size_t maxLargo = 16) {
  WiFiClientSecure cli; HTTPClient http;
  if (!abrir(http, cli, url)) return String();
  String s = http.getString(); http.end(); s.trim();
  return s.length() > maxLargo ? String() : s;        // version.txt es corto; otra cosa es un error
}
// Al arrancar (lo primero de setup): ¿viene de una actualización que no ha probado estar bien?
void otaArranque() {
  Preferences p; p.begin("ota", false);
  if (p.getBool("prueba", false)) {
    int n = p.getInt("arr", 0) + 1; p.putInt("arr", n);
    Serial.printf("[OTA] versión %s a prueba, arranque %d\n", VERSION, n);
    if (n > 3) {                                     // se reinició 3 veces: vuelve a la anterior
      const esp_partition_t* otra = esp_ota_get_next_update_partition(NULL);
      p.putBool("prueba", false); p.putInt("arr", 0); p.putString("malo", VERSION); p.end();
      if (otra && esp_ota_set_boot_partition(otra) == ESP_OK) { Serial.println("[OTA] vuelvo a la versión anterior"); delay(200); ESP.restart(); }
      return;
    }
  }
  String malo = p.getString("malo", "");
  if (malo.length() && malo != VERSION) estadoGithub = "La " + malo + " se reinició varias veces al arrancar: volvió sola a esta. No se instalará de nuevo.";
  p.end();
}
// En loop: tras 3 minutos funcionando, la versión queda confirmada como buena
void otaConfirmarSiToca() {
  static bool hecho = false; if (hecho || millis() < 180000UL) return; hecho = true;
  Preferences p; p.begin("ota", false);
  if (p.getBool("prueba", false)) { p.putBool("prueba", false); p.putInt("arr", 0); Serial.printf("[OTA] versión %s confirmada\n", VERSION); }
  p.end();
}
void buscarGithub() {
  if (!AJ.urlGithub.length()) { estadoGithub = "Falta la dirección de GitHub en Ajustes."; return; }
  if (!esp_ota_get_next_update_partition(NULL)) { estadoGithub = "El esquema de particiones no deja actualizar por Wi-Fi: cargue una vez por cable con «Minimal SPIFFS (1.9MB APP with OTA)»."; return; }
  String base = AJ.urlGithub; if (!base.endsWith("/")) base += "/";
  String v = leerTextoUrl(base + "version.txt");
  if (!v.length()) { estadoGithub = "No se pudo leer version.txt en GitHub."; return; }
  if (compararVersion(v.c_str(), VERSION) <= 0) { estadoGithub = "Ya tiene la última versión (" + String(VERSION) + ")."; return; }
  { Preferences p; p.begin("ota", true); String malo = p.getString("malo", ""); p.end();
    if (malo == v) { estadoGithub = "La " + v + " no arrancó bien en esta placa; se espera una más nueva."; return; } }
  String man = leerTextoUrl(base + "manifiesto.txt", 2048);
  long tam = 0; char md5[40];
  if (!man.length() || !buscarEnManifiesto(man.c_str(), PANTALLA_ID, &tam, md5, sizeof md5)) { estadoGithub = "La " + v + " no trae binario para esta pantalla (" PANTALLA_ID ")."; return; }
  Serial.printf("[GitHub] versión %s -> %s, %ld bytes\n", VERSION, v.c_str(), tam);
  // 2.0.50 (falla que él vio en la LCD: «no cabe la 2.0.49»): antes, cualquier falla al empezar a escribir
  // decía «no cabe». Ahora: 1) se compara el tamaño con el espacio real para versiones nuevas; 2) se cierra
  // un intento anterior que hubiera quedado abierto; 3) se reserva la escritura ANTES de abrir la descarga
  // (con la conexión segura abierta queda menos memoria); y el mensaje dice la causa con sus cifras.
  const esp_partition_t* part = esp_ota_get_next_update_partition(NULL);
  if (part && (uint32_t)tam > part->size) {
    estadoGithub = "No cabe la " + v + ": pesa " + String(tam / 1024) + " KB y el espacio para versiones nuevas es de " + String(part->size / 1024) +
                   " KB. Cargue una vez por cable con «Minimal SPIFFS (1.9MB APP with OTA)»."; return; }
  respaldarTodo(false);                            // 2.0.19: copia completa de los ajustes antes de instalar
  if (Update.isRunning()) { Serial.println("[GitHub] quedaba una actualización abierta: se cierra"); Update.abort(); }
  if (!Update.begin(tam)) {
    estadoGithub = "No se pudo empezar a instalar la " + v + ": " + causaUpdate() + ". Pesa " + String(tam / 1024) + " KB; espacio " +
                   String(part ? part->size / 1024 : 0) + " KB; memoria libre " + String(ESP.getFreeHeap() / 1024) + " KB, bloque mayor " +
                   String(ESP.getMaxAllocHeap() / 1024) + " KB. Apague y prenda la placa y busque enseguida.";
    return; }
  WiFiClientSecure cli; HTTPClient http;
  if (!abrir(http, cli, base + "tablero_" PANTALLA_ID ".bin")) { Update.abort(); estadoGithub = "No se pudo bajar el binario de la " + v + "."; return; }
  int largo = http.getSize();
  if (largo > 0 && largo != tam) { http.end(); Update.abort(); estadoGithub = "El binario de la " + v + " no tiene el tamaño anunciado; no se instaló."; return; }
  // 2.0.19: revisa el núcleo antes de escribir. 2.0.36 (falla que él vio en la LCD, de señal débil:
  // «el archivo no es un programa para esta placa»): readBytes se rendía al primer segundo sin datos
  // y la cabecera llegaba incompleta. Ahora espera hasta tener los 256 bytes (o 15 s).
  Stream& s = http.getStream(); uint8_t cab[256]; size_t nc = 0; uint32_t tCab = millis();
  while (nc < sizeof cab && millis() - tCab < 15000) {
    int d = s.available(); if (d <= 0) { if (!http.connected() && !s.available()) break; delay(5); continue; }
    nc += s.readBytes(cab + nc, (size_t)d < sizeof cab - nc ? (size_t)d : sizeof cab - nc);
  }
  { String m; if (!binarioCompatible(cab, nc, m)) { http.end(); Update.abort(); estadoGithub = "La " + v + " no se instaló: " + m + "."; return; } }
  Update.setMD5(md5);                              // Update.end() compara el MD5 de lo escrito
  size_t escritos = Update.write(cab, nc); escritos += Update.writeStream(s);
  http.end();
  if ((long)escritos != tam) { Update.abort(); estadoGithub = "Se cortó la descarga de la " + v + "; sigue la " VERSION "."; return; }
  if (!Update.end()) { estadoGithub = "La " + v + " no se instaló (" + causaUpdate() + "); sigue la " VERSION "."; return; }
  { Preferences p; p.begin("ota", false); p.putBool("prueba", true); p.putInt("arr", 0); p.end(); }
  estadoGithub = "Instalada la " + v + ". Reiniciando...";
  Serial.println("[GitHub] instalada y verificada; reinicio");
  delay(500); ESP.restart();
}

// 2.0.5: los datos de las gráficas de la página, en JSON (los arma la placa; el navegador dibuja)
static String datosJson() {
  JsonDocument d; char b[48];
  d["v"] = VERSION; d["ciudad"] = AJ.principal.nombre; d["lat"] = AJ.principal.lat; d["lon"] = AJ.principal.lon;
  auto num = [](JsonDocument& j, const char* k, float v) { if (!isnan(v)) j[k] = roundf(v * 100) / 100; };
  num(d, "temp", clima.temp); num(d, "sens", clima.sensacion); num(d, "hum", clima.humedad);
  if (clima.codigo >= 0) d["cielo"] = textoCielo(clima.codigo);
  JsonArray hs = d["horas"].to<JsonArray>();
  for (int i = 0; i < clima.nHoras && i < 12; i++) if (!isnan(clima.horaTemp[i])) {
    JsonArray f = hs.add<JsonArray>(); f.add((int)((((clima.horaSeg[i] % 86400) + 86400) % 86400) / 3600)); f.add(roundf(clima.horaTemp[i] * 10) / 10);
    f.add(clima.horaProb[i] >= 0 ? clima.horaProb[i] : (isnan(clima.horaMm[i]) ? 0 : (int)fminf(100, clima.horaMm[i] * 20))); }
  num(d, "viento", clima.viento); num(d, "vdir", clima.vientoDir); num(d, "presion", clima.presion);
  if (!isnan(clima.viento)) { d["vnom"] = rumboLargo(puntoCardinal(clima.vientoDir)); d["vfuerza"] = nombreViento(clima.viento); }
  num(d, "uv", clima.uv); if (clima.nDias > 0) num(d, "uvmax", clima.diaUv[0]);
  { float um = clima.nDias > 0 ? clima.diaUv[0] : clima.uv; if (!isnan(um)) d["uvconsejo"] = consejoUV(um); }
  d["salida"] = clima.salida; d["puesta"] = clima.puesta;
  long long a = ahoraLocal(); if (a > 0) { d["ahoraMin"] = (int)(((a % 86400) + 86400) % 86400 / 60); d["ahora"] = a; }
  num(d, "trm", trm);
  { JsonObject o = d["dolar"].to<JsonObject>(); if (!isnan(dolar.precio)) o["p"] = dolar.precio; if (!isnan(dolar.var)) o["var"] = dolar.var;
    JsonArray s = o["serie"].to<JsonArray>(); for (int i = 0; i < dolar.n; i++) s.add(roundf(dolar.serie[i] * 100) / 100); }
  { cargarSemanasCacao(); JsonObject o = d["cacao"].to<JsonObject>(); o["ref"] = AJ.cacaoRef; o["kg"] = AJ.cacaoRef;   // 2.0.35: tal cual Agronet
    JsonArray s = o["sem"].to<JsonArray>();
    for (int i = 0; i < nSemCacao; i++) { int y, m, dd; civilDeDias(semCacao[i].dia, y, m, dd); snprintf(b, sizeof b, "%d/%d", dd, m); JsonArray f = s.add<JsonArray>(); f.add(b); f.add(semCacao[i].valor); } }
  { float tbr = !isnan(tasaBrOf) ? tasaBrOf : AJ.tasaBR; JsonObject e = d["econ"].to<JsonObject>();
    e["inf"] = AJ.inflacion; e["mes"] = AJ.inflacionMes.c_str(); e["tasa"] = tbr; e["meta"] = 3.0;
    e["real"] = roundf(((1.0f + tbr / 100.0f) / (1.0f + AJ.inflacion / 100.0f) - 1.0f) * 10000) / 100; }
  { int mejor = -1; for (int i = 0; i < nSismos; i++) if (enMapaCosta(sismos[i].lat, sismos[i].lon) && ahoraUTC() - sismos[i].segUTC < 172800 && (mejor < 0 || sismos[i].segUTC > sismos[mejor].segUTC)) mejor = i;
    if (mejor >= 0) { const Sismo& q = sismos[mejor]; JsonObject o = d["sismo"].to<JsonObject>();
      o["mag"] = q.mag; o["lat"] = q.lat; o["lon"] = q.lon; o["km"] = q.distKm; o["prof"] = q.prof; o["rumbo"] = rumboLargo(q.rumbo); o["lugar"] = q.lugar;
      haceCuanto(ahoraUTC(), q.segUTC, b, sizeof b); o["hace"] = b; } }
  { JsonArray m = d["mareas"].to<JsonArray>(); for (int i = 0; i < nMareas && i < 6; i++) { JsonArray f = m.add<JsonArray>(); f.add(mareas[i].seg); f.add(mareas[i].altura); f.add(mareas[i].alta ? 1 : 0); } }
  String out; serializeJson(d, out); return out;
}

static bool pedirClave() {
  if (servidor.authenticate(WEB_USUARIO_DEF, AJ.webClave.c_str())) return true;
  servidor.requestAuthentication(BASIC_AUTH, "Tablero", "Usuario o clave incorrectos");
  return false;
}
static String esc(const String& s) {      // escapa texto para meterlo en HTML
  String o; o.reserve(s.length() + 8);
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '&') o += F("&amp;"); else if (c == '<') o += F("&lt;"); else if (c == '>') o += F("&gt;");
    else if (c == '"') o += F("&quot;"); else o += c;
  }
  return o;
}
// 2.0.5 (24-dic, pedido suyo): página más vistosa en el celular y el computador: colores vivos,
// degradados, tarjetas con esquinas redondas y gráficas de curvas suaves (graficas.js)
static const char CSS[] PROGMEM =
  "<meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'>"
  "<style>:root{--a:#FFB347;--b:#F15BB5;--c:#4CC9F0;--d:#06D6A0;--t:#F7F9FF;--s:#B9C4E0}"
  "*{box-sizing:border-box}body{font-family:'Segoe UI',Roboto,Helvetica,Arial,sans-serif;color:var(--t);margin:0;padding:14px;"
  "background:radial-gradient(1200px 600px at 10% -10%,#3A1C71 0,transparent 60%),radial-gradient(900px 500px at 110% 10%,#0B6E99 0,transparent 55%),#0D1530;min-height:100vh}"
  ".m{max-width:1180px;margin:auto}h1{font-size:1.9em;margin:.2em 0 .1em;font-weight:800;background:linear-gradient(90deg,var(--a),var(--b),var(--c));"
  "-webkit-background-clip:text;background-clip:text;color:transparent}h2{font-size:1.15em;margin:1.6em 0 .6em;color:var(--t);display:flex;align-items:center;gap:.5em}"
  "h2:before{content:'';width:10px;height:10px;border-radius:50%;background:linear-gradient(135deg,var(--a),var(--b));box-shadow:0 0 12px var(--b)}"
  ".cab{background:linear-gradient(135deg,rgba(255,179,71,.18),rgba(241,91,181,.18),rgba(76,201,240,.18));border:1px solid rgba(255,255,255,.12);"
  "border-radius:22px;padding:14px 18px;box-shadow:0 10px 30px rgba(0,0,0,.35)}.chip{display:inline-block;padding:4px 12px;border-radius:999px;"
  "background:rgba(6,214,160,.18);color:var(--d);font-weight:700;font-size:.9em;margin:3px 6px 3px 0}"
  ".graf{display:grid;grid-template-columns:repeat(auto-fill,minmax(300px,1fr));gap:16px}.tj{width:100%;height:auto;border-radius:24px;"
  "box-shadow:0 12px 28px rgba(0,0,0,.40);transition:transform .25s}.tj:hover{transform:translateY(-4px) scale(1.01)}"
  "label{display:block;margin-top:.8em;color:var(--s)}input,textarea,select{width:100%;background:rgba(255,255,255,.07);color:var(--t);"
  "border:1px solid rgba(255,255,255,.18);border-radius:14px;padding:10px 12px;font-size:1em;outline:none;transition:border .2s,box-shadow .2s}"
  "input:focus,textarea:focus,select:focus{border-color:var(--c);box-shadow:0 0 0 3px rgba(76,201,240,.25)}textarea{height:7em}"
  "button{margin:.9em .4em 0 0;padding:11px 20px;border:0;border-radius:999px;background:linear-gradient(135deg,var(--a),var(--b));"
  "color:#fff;font-weight:800;font-size:1em;box-shadow:0 6px 18px rgba(241,91,181,.35);cursor:pointer}button:hover{filter:brightness(1.1)}"
  "small{color:var(--s)}a{color:var(--c);font-weight:600}.r{background:linear-gradient(135deg,#FF6B6B,#C9184A)}"
  "table{border-collapse:separate;border-spacing:0 6px;width:100%}td,th{padding:8px 10px;text-align:left}"
  "tr td{background:rgba(255,255,255,.05)}tr td:first-child{border-radius:12px 0 0 12px}tr td:last-child{border-radius:0 12px 12px 0}"
  "form{display:inline}canvas{border-radius:18px!important;border:0!important;box-shadow:0 10px 26px rgba(0,0,0,.4)}.hist{margin:1em 0;padding:.7em 1em;border:2px solid var(--a);border-radius:12px;background:rgba(255,179,71,.12)}.hist summary{cursor:pointer;color:var(--a);font-weight:800;font-size:1.05em}.hist pre{white-space:pre-wrap;font-size:.95em;margin:.4em 0;padding:.6em .8em;border-radius:8px}.hult{background:#fff;color:#14182b;font-weight:600}.hant{background:rgba(255,255,255,.06);color:#9aa3b8}.hrot{margin:.6em 0 0;color:var(--a);font-weight:700}.hant2{margin:.6em 0 0}.hant2 summary{cursor:pointer;color:var(--a);font-weight:700;font-size:1em}.revisar{color:var(--a);font-size:1em}input[type=checkbox]{transform:scale(1.8);margin:.4em .9em .4em .4em;vertical-align:middle;accent-color:var(--d)}.nav a.chip{text-decoration:none;color:var(--t);background:rgba(76,201,240,.18)}h2{scroll-margin-top:12px}</style><div class='m'>";
// 2.0.25: título que distingue cada tablero (como su red propia): «Tablero OLED 0,96» y, si
// él le puso nombre en Ajustes, ese nombre al lado. Va en la pestaña del navegador y arriba.
static String tituloTablero() {
  String t = TITULO_TABLERO; String n = AJ.nombrePlaca; n.trim();
  if (n.length()) t += " · " + n;
  return t;
}
static String cabezaPagina() { return String(FPSTR(CSS)) + "<title>" + esc(tituloTablero()) + "</title>"; }
// 2.0.26: historial de arranques para Ajustes. Sale abierto, en un recuadro de color; cada
// (2.0.49: los anteriores, recogidos)
// arranque empieza en «=== DIAGNÓSTICO»; el más reciente va arriba en fondo blanco y letra
// oscura, y los anteriores debajo en gris.
String historialArranquesHtml() {
  String lg = diagLog(); String partes[8]; int n = 0; int i = 0;
  while (lg.length() && n < 8) {
    int c = 0, k = lg.indexOf("=== DIAGNÓSTICO");      // el último «=== DIAGNÓSTICO»
    while (k >= 0) { c = k; k = lg.indexOf("=== DIAGNÓSTICO", k + 1); }
    partes[n++] = lg.substring(c); lg = lg.substring(0, c);
    if (c == 0) break;
  }
  String h = "<details class='hist' open><summary>📋 Historial de las últimas 5 actualizaciones (lo más reciente arriba)</summary>";
  if (!n) h += "<pre class='hult'>Todavía no hay arranques anotados.</pre>";
  // 2.0.49 (pedido suyo): a la vista solo el último arranque; los anteriores quedan recogidos y se
  // despliegan con un toque en «Arranques anteriores»
  bool abierto = false;
  for (i = 0; i < n; i++) {
    String t = partes[i]; t.trim(); if (!t.length()) continue;
    if (i == 0) { h += "<p class='hrot'>Versión actual (último arranque)</p><pre class='hult'>" + esc(t) + "</pre>"; continue; }
    if (!abierto) { h += "<details class='hant2'><summary>Actualizaciones anteriores (" + String(n - 1) + "): toque para verlas</summary>"; abierto = true; }
    h += "<pre class='hant'>" + esc(t) + "</pre>";
  }
  if (abierto) h += "</details>";
  return h + "<p><a href='/diagnostico'>Ver el diagnóstico completo</a></p></details>";
}

// Una fila de la tabla de fuentes: último dato bueno y si la última consulta salió bien
static void filaFuente(String& h, const char* nombre, const EstadoFuente& f) {
  h += F("<tr><td>"); h += nombre; h += F("</td><td>");
  if (f.cuando > 0) {
    long long s = ((f.cuando % 86400) + 86400) % 86400;
    char b[24]; snprintf(b, sizeof(b), "%02d:%02d", (int)(s / 3600), (int)(s % 3600 / 60));
    long long hace = ahoraLocal() - f.cuando;
    h += b; if (hace >= 86400) h += F(" (otro día)");
  } else h += F("todavía no");
  h += F("</td><td>");
  h += f.cuando == 0 && !f.ok ? F("…") : (f.ok ? F("<span style='color:#9BE3B0'>bien</span>") : F("<span style='color:#FF9AA2'>falló, reintenta</span>"));
  h += F("</td></tr>");
}
static void tablaFuentes(String& h) {
  h += F("<h2>Estado de las fuentes</h2><table style='width:100%;border-collapse:collapse'>"
         "<tr><th align='left'>Dato</th><th align='left'>Último bueno</th><th align='left'>Última consulta</th></tr>");
  String c = String("Clima ") + AJ.principal.nombre + (clima.fuente[0] ? String(" (") + clima.fuente + ")" : String());
  filaFuente(h, c.c_str(), fClima);
  filaFuente(h, "Otras ciudades", fCiudades);
  filaFuente(h, "TRM oficial", fTrm);
  filaFuente(h, "Usura, libranza, CDT (Superfinanciera) y tasa BanRep", fTasasOf);
  filaFuente(h, "Otras monedas", fMonedas);
  filaFuente(h, "Bitcoin y Ether", fCripto);
  filaFuente(h, "Oro", fMetal[0]); filaFuente(h, "Plata", fMetal[1]); filaFuente(h, "Platino", fMetal[2]);
  const char* mat[N_MATERIAS] = {"Petróleo WTI", "Petróleo Brent", "Café", "Cacao", CARBON_NOMBRE, "Cobre", "Azúcar", "Arroz", "Maíz", "Propano", "Gas natural", "Trigo", "Soya"};
  for (int i = 0; i < N_MATERIAS; i++) filaFuente(h, mat[i], materia[i].f);
  for (int i = 0; i < AJ.nAcciones; i++) filaFuente(h, AJ.acciones[i], accion[i].f);
  if (AJ.verSismos) filaFuente(h, sismosOficial ? "Sismos (Servicio Geológico Colombiano)" : "Sismos (USGS, respaldo)", fSismos);
  if (AJ.verCampo || AJ.alPuja) filaFuente(h, "Marea", fMarea);
  if (AJ.verCampo || AJ.alPuja) filaFuente(h, "Estado del mar (Open-Meteo Marine, modelo)", fMar);
  filaFuente(h, "Dólar del día (Yahoo)", fDolar);
  if (fichajesActivos()) filaFuente(h, "Fichajes del América (Google Noticias)", fFichaje);
  if (AJ.alTsunami) filaFuente(h, "Tsunami (NOAA, EE. UU.)", fTsunami);
  if (AJ.alUltima) for (int k = 0; k < N_BUSQ; k++) if (AJ.busqConsulta[k].length()) { String n = String("Alerta ") + AJ.busqNombre[k] + " (Google Noticias)"; filaFuente(h, n.c_str(), fBusq[k]); }
  filaFuente(h, lluviaOficial ? "Lluvia de 7 días (IDEAM, Tumaco)" : "Lluvia de 7 días (Open-Meteo, respaldo)", fLluvia7);
  if (AJ.alGoles) for (int k = 0; k < AJ.nEquipos; k++) {
    String n = String("Goles ") + AJ.equipos[k].nombre + " (ESPN)"; filaFuente(h, n.c_str(), fGoles[k]);
  }
  if (AJ.alF1) filaFuente(h, "Fórmula 1 (Jolpica)", fF1);
  h += F("</table><p><small>Si una fuente falla, la pantalla sigue con el último dato bueno y arriba a la derecha "
         "muestra su hora con asterisco (*14:05). Las cotizaciones solo se piden de ");
  h += String(AJ.horaApertura); h += F(" a "); h += String(AJ.horaCierre); h += F(" h.</small></p>");
  h += F("<p><small>Un asterisco (*) al final del título de una pantalla quiere decir que sus datos no vienen de una "
         "fuente oficial (Yahoo, Open-Meteo, ESPN...). Oficiales: TRM, usura, libranza y CDT (Superfinanciera), "
         "tasa del Banco de la República, sismos (Servicio Geológico Colombiano), lluvia medida (IDEAM) y tsunami (NOAA).</small></p>");
}

static void paginaInicio() {
  if (!pedirClave()) return;
  String h = cabezaPagina();
  h += "<div class='cab'><h1>" + esc(tituloTablero()) + "</h1><p><span class='chip'>" + esc(String(NOMBRE_PANTALLA)) + "</span><span class='chip'>Versión " VERSION "</span>";
  h += WiFi.isConnected() ? ("<span class='chip'>Wi-Fi " + esc(WiFi.SSID()) + "</span><span class='chip'>" + WiFi.localIP().toString() + "</span><span class='chip'>señal " + String(WiFi.RSSI()) + " dBm</span>")
                          : (String(F("<span class='chip'>Sin Wi-Fi: red propia ")) + esc(nombreRedPropia()) + "</span>");
  h += F("</p><p><a href='/ajustes'>Ajustes</a> · <a href='/actualizar'>Actualizar programa (.bin)</a></p>");
  h += F("<p><small>GitHub: ");
  h += esc(estadoGithub);
  h += F("</small></p><form method='post' action='/github'><button>Buscar versión nueva en GitHub</button></form></div>");
  // 2.0.5: las gráficas, con los datos de ahora (se arman en el navegador con /datos.json)
  h += F("<h2>Hoy en el tablero</h2><div id='graf' class='graf'><p><small>Cargando gráficas...</small></p></div><script src='/graficas.js'></script>");
  // 1.4: vista espejo: lo mismo que la pantalla, cada 3 segundos
  h += F("<h2>La pantalla ahora</h2><canvas id='esp' style='width:100%;image-rendering:pixelated;"
         "border:1px solid #445;border-radius:6px;background:#05090F'></canvas><p><small id='espi'>Cargando...</small></p>"
         "<script>const c=document.getElementById('esp'),t=document.getElementById('espi');"
         "async function f(){try{const r=await fetch('/espejo.bin',{cache:'no-store'});if(!r.ok){t.textContent='Sin vista';return;}"
         "const b=new Uint8Array(await r.arrayBuffer());const fm=b[0],ro=b[1],w=b[2]|b[3]<<8,h=b[4]|b[5]<<8;"
         "c.width=w;c.height=h;const x2=c.getContext('2d'),im=x2.createImageData(w,h),d=im.data,bw=(w+7)>>3;"
         "for(let y=0;y<h;y++)for(let x=0;x<w;x++){const on=fm==0?(b[6+x+(y>>3)*w]>>(y&7))&1:(b[6+y*bw+(x>>3)]>>(7-(x&7)))&1;"
         "let X=x,Y=y;if(fm==0&&ro==2){X=w-1-x;Y=h-1-y;}const k=(Y*w+X)*4;"
         "d[k]=on?120:5;d[k+1]=on?220:9;d[k+2]=on?255:15;d[k+3]=255;}"
         "x2.putImageData(im,0,0);t.textContent=(b[6+(fm==0?w*h/8:bw*h)]?'Pantalla apagada (ahorro). ':'')+'Se actualiza cada 3 s.'+(fm==1?' En color la pantalla se ve distinta: aquí va en blanco y negro.':'');}"
         "catch(e){t.textContent='Sin conexión con el tablero';}}f();setInterval(f,3000);</script>");
  h += F("<form method='post' action='/probar-alarma'><button class='r'>Probar alarma de sismo</button></form>");
  h += F("<form method='post' action='/probar-gol'><button>Probar alerta de gol</button></form>");
  h += F("<form method='post' action='/silenciar'><button>Silenciar alarma</button></form>");
  tablaFuentes(h);
  h += F("<p><small>Memoria libre: ");
  h += String(ESP.getFreeHeap() / 1024); h += F(" KB · encendido hace ");
  h += String(millis() / 60000); h += F(" min</small></p>");
  servidor.send(200, "text/html", h);
}

static String campo(const char* nombre, const char* etiqueta, const String& valor, const char* tipo = "text", const char* ayuda = nullptr) {
  // 1.4: las claves llevan un botón con un ojo para verlas en claro mientras se escriben
  if (!strcmp(tipo, "password")) {
    String h = String("<label>") + etiqueta + "</label><div style='display:flex;gap:6px'><input type='password' id='c_" + nombre
             + "' name='" + nombre + "' value='" + esc(valor) + "' autocomplete='off' autocapitalize='off' spellcheck='false'>"
             + "<button type='button' style='margin:0;padding:6px 12px;width:auto' title='Ver u ocultar' onclick=\"var e=document.getElementById('c_"
             + nombre + "');e.type=e.type=='password'?'text':'password';this.textContent=e.type=='password'?'\U0001F441 Ver':'Ocultar'\">\U0001F441 Ver</button></div>";
    if (ayuda) h += String("<small>") + ayuda + "</small>";
    return h;
  }
  String h = String("<label>") + etiqueta + "</label><input type='" + tipo + "' name='" + nombre + "' value='" + esc(valor) + "'"
           + (!strcmp(nombre, "ssid") || !strncmp(nombre, "ssid", 4) ? " autocapitalize='off' autocorrect='off' spellcheck='false'" : "") + ">";
  if (ayuda) h += String("<small>") + ayuda + "</small>";
  return h;
}
static String opcion(int v, int actual, const char* texto) {
  return String("<option value='") + v + "'" + (v == actual ? " selected" : "") + ">" + texto + "</option>";
}

// 2.0.28: índice de Ajustes con íconos, fijo en la memoria del programa (la 2.0.27 lo armaba
// copiando la página entera, y en la 0,96 se quedaba sin memoria: Ajustes no abría)
static const char NAV_AJUSTES[] PROGMEM = "<p class='nav'><a class='chip' href='#s_archivo'>\U0001F4C2 Cargar ajustes desde archivo</a><a class='chip' href='#s_wifi'>\U0001F4F6 Wi-Fi</a><a class='chip' href='#s_lugares'>\U0001F4CD Lugares</a><a class='chip' href='#s_mercados'>\U0001F4B9 Mercados</a><a class='chip' href='#s_economia'>\U0001F3E6 Economía (datos manuales)</a><a class='chip' href='#s_noticias'>\U0001F4F0 Noticias</a><a class='chip' href='#s_pantalla'>\U0001F5A5\uFE0F Pantalla y horario</a><a class='chip' href='#s_fases'>\u23F1\uFE0F Partes que se encienden por fases</a><a class='chip' href='#s_casa'>\U0001F3E0 La casa</a><a class='chip' href='#s_github'>\U0001F504 Actualización desde GitHub</a><a class='chip' href='#s_avisos'>\U0001F514 Avisos</a><a class='chip' href='#s_energia'>\U0001F50B Ahorro de energía</a><a class='chip' href='#s_prueba'>\U0001F9EA Modo prueba (24 horas)</a><a class='chip' href='#s_alertas'>\U0001F6A8 Alertas que interrumpen la pantalla</a><a class='chip' href='#s_fabrica'>\u21A9\uFE0F Volver a lo de config.h</a><a class='chip' href='#s_borrar'>\U0001F5D1\uFE0F Borrar la memoria de ajustes</a></p>";
// 2.0.32 (falla que él vio en la OLED 1,3: Ajustes solo mostraba el índice y se cortaba): la página
// ya no se arma entera en la memoria (unos 30 KB seguidos, que a veces no hay); se manda por partes,
// una por sección, y cada parte se suelta apenas sale.
static void vaciar(String& h) { if (h.length()) { servidor.sendContent(h); h = ""; } }
static void paginaAjustes() {
  if (!pedirClave()) return;
  servidor.setContentLength(CONTENT_LENGTH_UNKNOWN); servidor.send(200, "text/html", "");
  String h; h.reserve(4096);
  h += cabezaPagina();
  h += "<h1>Ajustes · " + esc(tituloTablero()) + "</h1>";
  h += "<div class='cab'><p><span class='chip'><b>Pantalla: " + esc(String(NOMBRE_PANTALLA)) + "</b></span><span class='chip'>Placa: " + esc(String(hostRed())) + "</span><span class='chip'>Versión " VERSION "</span>" +
       (WiFi.isConnected() ? "<span class='chip'>" + WiFi.localIP().toString() + "</span>" : String("")) + "</p></div>";   // 2.0.25
  h += FPSTR(NAV_AJUSTES);
  h += "<p><small>" + usoMemoriaAjustes() + " · <a href='#memoria'>borrar la memoria</a></small></p>";   // 2.0.8
  { String u = usoPorSeccion(); if (u.length()) h += "<p><small>" + esc(u) + "</small></p>"; }   // 2.0.12
  vaciar(h); h += F("<h2 id='s_archivo'>\U0001F4C2 Cargar ajustes desde archivo</h2><p>Elija su <b>ajustes_placas.txt</b> (por ejemplo, de Descargas): se guardan sus redes y nombres de una vez y la placa se reinicia.</p>"
         "<form method='post' action='/cargar-ajustes' id='fa'><input type='file' accept='.txt' id='fa_f'><input type='hidden' name='archivo' id='fa_t'><input type='hidden' name='reiniciar' value='1'>"
         "<button type='button' onclick=\"var f=document.getElementById('fa_f').files[0];if(!f){alert('Elija el archivo');return;}if(!/\\.txt$/i.test(f.name)){alert('Elija un archivo .txt (por ejemplo ajustes_placas.txt)');return;}var r=new FileReader();r.onload=function(){document.getElementById('fa_t').value=r.result;document.getElementById('fa').submit();};r.readAsText(f);\">Cargar ajustes desde archivo</button></form>");
  h += F("<form method='post' action='/guardar'>");
  vaciar(h); h += F("<h2 id='s_wifi'>\U0001F4F6 Wi-Fi</h2>");
  h += campo("ssid", "Nombre de la red (SSID)", AJ.wifiSsid, "text", estadoRedGuardada(0).c_str());
  h += campo("wclave", "Clave del Wi-Fi", "", "password", "Déjela vacía para no cambiarla.");
  h += campo("ssid2", "Red de respaldo 2 (si la primera no conecta)", AJ.wifiSsid2, "text", estadoRedGuardada(1).c_str());
  h += campo("wclave2", "Clave de la red 2", "", "password", "Déjela vacía para no cambiarla.");
  h += campo("ssid3", "Red de respaldo 3", AJ.wifiSsid3, "text", estadoRedGuardada(2).c_str());
  h += campo("wclave3", "Clave de la red 3", "", "password", "Déjela vacía para no cambiarla.");
  h += campo("ssid4", "Red de respaldo 4", AJ.wifiSsid4, "text", estadoRedGuardada(3).c_str());
  h += campo("wclave4", "Clave de la red 4", "", "password", "Déjela vacía para no cambiarla.");
  { String a1 = String("Vacío: ") + NOMBRE_PLACA_DEF + ". Se abre como http://" + hostRed() + ".local/ (_ y espacios pasan a guion).";   // 2.0.9
    String a2 = String("Vacío: ") + NOMBRE_AP_DEF + ". Clave: " AP_CLAVE;
    h += campo("hostred", "Nombre de esta placa en la red", AJ.nombrePlaca, "text", a1.c_str());
    h += campo("apnom", "Nombre de su red propia (cuando no hay Wi-Fi)", AJ.nombreAP, "text", a2.c_str()); }
  h += campo("webclave", "Nueva clave de esta página y de la actualización", "", "password", "Mínimo 8 caracteres. Vacía = no cambia. Usuario: " WEB_USUARIO_DEF);
  vaciar(h); h += F("<h2 id='s_lugares'>\U0001F4CD Lugares</h2>");
  h += campo("principal", "Ciudad principal (nombre;latitud;longitud)", AJ.txtPrincipal);
  h += F("<label>Ciudades del pronóstico (nombre;latitud;longitud, una por línea, máximo 24; en la OLED salen abreviadas: BOG, CAL, MEX, NY...)</label><textarea name='ciudades'>");
  h += esc(AJ.txtCiudades); h += F("</textarea>");
  h += campo("marea", "Punto de mar para la marea (latitud;longitud)", AJ.txtMarea);
  vaciar(h); h += F("<h2 id='s_mercados'>\U0001F4B9 Mercados</h2>");
  h += campo("monedas", "Monedas frente al peso (códigos ISO, máximo 10; se agrupan solas en Europa y otras, Asia y Latinoamérica)", AJ.txtMonedas);
  h += campo("acciones", "Acciones e índices (símbolos de Yahoo, máximo 20; los que empiezan con ^ salen en Índices)", AJ.txtAcciones, "text", "Índices: ^GSPC (S&amp;P 500), ^DJI (Dow Jones), ^IXIC (Nasdaq), ^SOX (semiconductores). 688018.SS (Espressif) sale con los índices. Anthropic y OpenAI no cotizan en bolsa.");
  vaciar(h); h += F("<h2 id='s_economia'>\U0001F3E6 Economía (respaldo)</h2><p><small>No hace falta escribir nada aquí: la tasa del Banco de la República, "
         "la inflación, la usura, las tasas del Banco Popular y el cacao de Agronet se bajan solos y estas casillas solo se usan si la descarga falla. "
         "El desempleo todavía se escribe a mano (el DANE lo publica en PDF y Excel).</small></p>");   // 2.0.35
  h += campo("tbr", "Tasa de política del Banco de la República (%)", String(AJ.tasaBR, 2));
  h += campo("tbra", "Tasa anterior (%) para la flecha", String(AJ.tasaBRAnt, 2));
  h += campo("infl", "Inflación anual (%)", String(AJ.inflacion, 2));
  h += campo("infla", "Inflación del mes anterior (%) para la flecha", String(AJ.inflacionAnt, 2));
  h += campo("inflm", "Mes del dato de inflación (corto, ej. nov)", AJ.inflacionMes);
  h += campo("desem", "Desempleo nacional (%) del DANE, solo si no llega el dato oficial", String(AJ.desempleo, 1));
  h += campo("desema", "Desempleo un año antes (%) para la flecha", String(AJ.desempleoAnt, 1));
  h += campo("desemm", "Mes del dato de desempleo (corto, ej. oct)", AJ.desempleoMes);
  h += campo("cacref", "Cacao seco: último precio semanal de Agronet (COP por kg; la placa lo lee sola, esto es el respaldo)", String(AJ.cacaoRef, 0));
  h += campo("cacreff", "Mes de ese precio (corto, ej. dic)", AJ.cacaoRefFecha);
  h += campo("usura", "Tasa de usura (respaldo: el tablero la trae sola de la Superfinanciera)", String(AJ.usura, 2));
  h += campo("usuram", "Mes de la tasa de usura (corto, ej. dic)", AJ.usuraMes);
  h += campo("poplib", "Banco Popular, libranza (respaldo: se trae sola de la Superfinanciera)", String(AJ.popLibranza, 2));
  h += campo("popcdt", "Banco Popular, CDT (respaldo: se trae sola de la Superfinanciera)", String(AJ.popCdt, 2));
  vaciar(h); h += F("<h2 id='s_noticias'>\U0001F4F0 Noticias</h2><label>Temas: Nombre|búsqueda, uno por línea (máximo 36)</label><textarea name='temas' style='height:14em'>");
  h += esc(AJ.txtTemas); h += F("</textarea><small>La búsqueda admite OR y comillas, como en Google Noticias.</small>");
  vaciar(h); h += F("<h2 id='s_pantalla'>\U0001F5A5\uFE0F Pantalla y horario</h2>");
  h += campo("seg", "Segundos por pantalla, desde que aparece (10 de fábrica; 3 a 120)", String(AJ.segPantalla), "number");
  h += campo("segc", "Segundos de las pantallas del clima (15 de fábrica)", String(AJ.segClima), "number");
  h += campo("segcac", "Segundos del kilo de cacao en Colombia, quieto y parpadeando (10 de fábrica; 3 a 60)", String(AJ.segCacao), "number");
  h += String(F("<label><input type='checkbox' name='mnoc' value='1' style='width:auto'")) + (AJ.modoNoche ? " checked" : "") + F("> Modo noche en las horas de silencio: la hora fija, con brillo bajo, y cada tantos minutos el clima de Tumaco, la luna y los titulares más importantes</label>");
  h += campo("nmin", "Modo noche: cada cuántos minutos pasan el clima, la luna y los titulares (2 de fábrica; 1 a 10)", String(AJ.nocheMin), "number");
  h += campo("luzseg", "Segundos que la luz de un aviso queda parpadeando (15 de fábrica, de 3 a 120)", String(AJ.segLuz), "number");
  h += campo("tsumin", "Tsunami: minutos que dura la alerta (60 de fábrica)", String(AJ.tsuMin), "number");
  h += campo("smluz", "Sismo: luz de recuerdo desde esta magnitud (4,5 de fábrica)", String(AJ.sisMagLuz, 1));
  h += campo("shoras", "Sismo: horas que la luz de recuerdo se repite, cada 5 minutos (8 de fábrica; 0 = no)", String(AJ.sisHoras), "number");
  h += campo("tsurep", "Tsunami: repetir cada tantos minutos mientras el boletín siga vigente (10 de fábrica; 0 = no repetir)", String(AJ.tsuRep), "number");
  h += campo("hab", "Mostrar cotizaciones desde la hora (0-23)", String(AJ.horaApertura), "number");
  h += campo("hcie", "Hasta la hora (0-23). Después solo clima", String(AJ.horaCierre), "number");
  vaciar(h); h += F("<h2 id='s_fases'>\u23F1\uFE0F Partes que se encienden por fases</h2>");
  h += String(F("<label><input type='checkbox' name='vsis' value='1' style='width:auto'")) + (AJ.verSismos ? " checked" : "") + F("> Sismos cercanos (lista y alarma)</label>");
  h += String(F("<label><input type='checkbox' name='vcampo' value='1' style='width:auto'")) + (AJ.verCampo ? " checked" : "") + F("> Luna, marea, estado del mar y cacao</label>");
  h += String(F("<label><input type='checkbox' name='vfam' value='1' style='width:auto'")) + (AJ.verFamilia ? " checked" : "") + F("> Para la familia: versículo, dato curioso, frases, consejos de la casa y reto del día</label>");
  h += String(F("<label><input type='checkbox' name='trans' value='1' style='width:auto'")) + (AJ.transiciones ? " checked" : "") + F("> Transiciones suaves entre pantallas (OLED y LCD)</label>");
  h += String(F("<label><input type='checkbox' name='vill' value='1' style='width:auto'")) + (AJ.villancicos ? " checked" : "") + F("> Villancicos a la hora en punto (del 1 de diciembre al 6 de enero, nunca de noche)</label>");
  h += String(F("<label><input type='checkbox' name='vnot' value='1' style='width:auto'")) + (AJ.verNoticias ? " checked" : "") + F("> Noticias por tema</label>");
  // 2.0.5: los nombres de la casa viven solo en la placa (el código está en un repositorio público)
  vaciar(h); h += F("<h2 id='s_casa'>\U0001F3E0 La casa</h2><p><small>Los nombres que salen en el saludo, los retos y los consejos. Se guardan solo en esta placa.</small></p>");
  h += campo("casfam", "Apellido de la familia (saludo)", AJ.casaFamilia, "text", "Ejemplo: Pérez Gómez. Vacío: «¡Buenos días, familia!»");
  h += campo("casnin", "Nombre del niño (retos)", AJ.casaNino);
  h += campo("casadu", "Quien cocina en los retos", AJ.casaAdulto);
  h += campo("casmas", "Nombre de la mascota", AJ.casaMascota);
  h += campo("recnoc", "Recordatorio de la noche", AJ.recordatorio, "text", "Vacío: el de fábrica. {M} pone el nombre de la mascota.");
  h += campo("fichven", "Fichajes del América: pretemporadas (día-mes al día-mes)", AJ.fichajesVentanas, "text", "Se repite cada año. De fábrica: 01-12 al 23-01 (Liga I) y 10-06 al 12-07 (Liga II, aproximada). Vacío: apagado.");
  vaciar(h); h += F("<h2 id='s_github'>\U0001F504 Actualización desde GitHub</h2>");
  h += campo("urlgh", "Carpeta pública de GitHub con las versiones", AJ.urlGithub, "text", "De fábrica, la del repositorio proyectos-esp32 (carpeta tablero/binarios). Déjela así salvo que cambie de repositorio.");
  h += String(F("<label><input type='checkbox' name='autogh' value='1' style='width:auto'")) + (AJ.autoGithub ? " checked" : "") + F("> Buscar e instalar versión nueva sola (3 minutos después de encender y luego cada 6 horas). Apagada de fábrica; antes de instalar, la placa copia todos los ajustes y solo acepta versiones hechas con su mismo núcleo.</label>");
  h += "<p><small>" + esc(memoriaProgramaTexto()) + "</small></p>";   // 2.0.50: cuánto cabe para versiones nuevas
  h += historialArranquesHtml();   // 2.0.26: abierto, lo más reciente arriba y resaltado
  vaciar(h); h += F("<h2 id='s_avisos'>\U0001F514 Avisos</h2>");
  h += campo("smag", "Sismos: magnitud mínima para listar", String(AJ.sisMagLista, 1), "number");
  h += campo("sradio", "Sismos: radio para listar (km)", String(AJ.sisRadioLista), "number");
  h += String(F("<label><input type='checkbox' name='shoy' value='1' style='width:auto'")) + (AJ.sisSoloHoy ? " checked" : "") + F("> Mostrar solo los sismos de hoy (desde la medianoche); las alarmas siguen igual</label>");
  h += campo("sfmag", "Advertencia fuerte: magnitud mínima", String(AJ.sisMagFuerte, 1), "number");
  h += campo("sfradio", "Advertencia fuerte: a menos de (km)", String(AJ.sisRadioFuerte), "number");
  h += String(F("<label><input type='checkbox' name='alarma' value='1' style='width:auto'")) + (AJ.alarmaSismo ? " checked" : "") + F("> Avisos de sismo (pantalla de alerta, luz y zumbador)</label>");
  h += F("<label>Luz de aviso</label><select name='luz'>");
  String txtNeo = "NeoPixel WS2812 (GPIO " + String(PIN_NEOPIXEL) + ")";
  h += opcion(0, AJ.tipoLuz, "Ninguna") + opcion(1, AJ.tipoLuz, txtNeo.c_str()) + opcion(2, AJ.tipoLuz, "LED RGB cátodo común")
     + opcion(3, AJ.tipoLuz, "LED RGB ánodo común") + opcion(4, AJ.tipoLuz, "LED rojo simple")
     + opcion(5, AJ.tipoLuz, "NeoPixel y LED RGB a la vez (el que esté conectado)");
  h += F("</select>");
  h += campo("brillo", "Brillo de la luz (1 a 255)", String(AJ.brillo), "number");
  h += F("<label>Luz ámbar que respira mientras llueve en la ciudad principal</label><select name='lluvia'>");
  h += opcion(0, AJ.minLluvia, "Apagado") + opcion(2, AJ.minLluvia, "Cada 2 minutos") + opcion(5, AJ.minLluvia, "Cada 5 minutos")
     + opcion(10, AJ.minLluvia, "Cada 10 minutos");
  h += F("</select>");
  auto caja = [&](const char* n, bool v, const char* t) {
    h += String(F("<label><input type='checkbox' name='")) + n + F("' value='1' style='width:auto'") + (v ? " checked" : "") + "> " + t + F("</label>");
  };
  vaciar(h); h += F("<h2 id='s_energia'>\U0001F50B Ahorro de energía</h2>");
  caja("pres", AJ.presencia, PIN_PRESENCIA >= 0 ? "Hay un sensor de presencia (PIR) en el GPIO 3: la pantalla se apaga cuando no hay nadie"
                                                : "Sensor de presencia (con esta pantalla no queda pin libre)");
  h += campo("ahorro", "Minutos sin nadie delante para apagar la pantalla (5 de fábrica)", String(AJ.ahorroMin), "number");
  h += campo("wpot", "Potencia del Wi-Fi en dBm: 8.5, 11, 13, 15, 17 o 19.5 (8.5 de fábrica; en muchas C3 Super Mini más potencia conecta peor)", String(AJ.wifiPot / 10.0f, 1), "text");
  caja("apnoche", AJ.apagarNoche, "Apagar la pantalla en las horas de silencio de noche");
  h += F("<p><small>Con la pantalla apagada siguen avisando el zumbador y las luces; con un aviso, la pantalla se prende sola.</small></p>");
  vaciar(h); h += F("<h2 id='s_prueba'>\U0001F9EA Modo prueba (24 horas)</h2>");
  { bool act = modoPrueba(); String txt = "Modo prueba: todas las alarmas, sonidos, luces y cotizaciones funcionan también de noche";
    if (act) { time_t a = time(nullptr);
      if (a > 1700000000 && AJ.pruebaHasta > (uint32_t)a) { txt += " (quedan "; txt += String((AJ.pruebaHasta - (uint32_t)a + 1799) / 3600); txt += " h)"; }
      else txt += " (activo)"; }
    caja("mprueba", act, txt.c_str()); }
  h += F("<p><small>Se apaga solo a las 24 horas de activarlo, aunque la placa se reinicie. Para quitarlo antes, desmarque y guarde.</small></p>");
  vaciar(h); h += F("<h2 id='s_alertas'>\U0001F6A8 Alertas que interrumpen la pantalla</h2>");
  caja("parp", AJ.parpadeo, "La pantalla parpadea durante una alerta");
  caja("azum", AJ.zumbarAlertas, "Sonar en las alertas (tsunami: zumbador activo y sirena en el pasivo; melodías en el pasivo)");
  h += "<label>🔊 Volumen de melodías y avisos: <b id='volv'>" + String(AJ.volumen) + " %</b></label>"   // 2.0.27
       "<div style='display:flex;gap:10px;align-items:center'><input type='range' name='vol' id='vol' min='0' max='100' step='1' value='" + String(AJ.volumen) +
       "' oninput=\"document.getElementById('volv').textContent=this.value+' %'\" style='flex:1'>"
       "<button type='button' style='width:auto;margin:0' onclick=\"fetch('/probar-sonido?vol='+document.getElementById('vol').value)\">🎵 Probar</button></div>"
       "<p><small>De fábrica 38 %. «Probar» suena con lo que marque, sin guardar; para dejarlo, toque Guardar. El sismo fuerte y el tsunami suenan siempre a todo volumen.</small></p>";
  // 2.0.32 (pedido suyo): escuchar en el zumbador cada melodía de la hora en punto
  h += F("<label>🕐 Melodías de la hora en punto (fuera de Navidad rotan las tres; en la siesta, las dos suaves, bajito)</label>"
         "<div style='display:flex;flex-wrap:wrap;gap:6px'>");
  { const char* N[] = {"Westminster", "Arpegio", "Ding-dong", "Siesta: Brahms", "Siesta: Satie"};   // 2.0.39: siesta más elegante
    for (int k = 0; k < 5; k++) { h += "<button type='button' style='width:auto;margin:0' onclick=\"fetch('/probar-melodia?m=" + String(k) + "&vol='+document.getElementById('vol').value)\">🎵 "; h += N[k]; h += "</button>"; } }
  h += F("</div>");
  { char d[8], t[8]; snprintf(d, sizeof d, "%02d:%02d", AJ.siestaDesde / 60, AJ.siestaDesde % 60); snprintf(t, sizeof t, "%02d:%02d", AJ.siestaHasta / 60, AJ.siestaHasta % 60);
    h += campo("sied", "Siesta: desde (1:30 p. m. de fábrica)", d, "time");
    h += campo("sieh", "Siesta: hasta (4:00 p. m. de fábrica). En la siesta, la hora en punto suena bajito y relajante", t, "time",
               "La misma hora en las dos = sin siesta."); }   // 2.0.32
  h += campo("sild", "Silencio de noche: desde la hora (0-23; 22 de fábrica)", String(AJ.silDesde), "number");
  h += campo("silh", "Hasta la hora (0-23; 5 de fábrica). De noche solo suenan y alumbran el tsunami y los sismos", String(AJ.silHasta), "number",
             "Mismo número en las dos = sin silencio de noche.");
  caja("aclima", AJ.alClima, "Lluvia o tormenta: aviso cuando el pronóstico la anuncia (ámbar que respira y sonido grave)");
  caja("atsu", AJ.alTsunami, "Boletines de tsunami del Pacífico (NOAA, EE. UU.; no es la alerta oficial de Colombia)");
  h += campo("tsurad", "Tsunami: avisar si el sismo de origen está a menos de (km)", String(AJ.tsuRadio), "number");
  caja("apuja", AJ.alPuja, "Puja muy alta: pleamar en las próximas 6 horas por encima del umbral");
  h += campo("pujam", "Puja: altura de pleamar que avisa (m, dato del modelo de marea)", String(AJ.pujaUmbral, 2), "text",
             "Valor de partida. Ajústelo mirando las pleamares de la pantalla de marea en los días de aguaje.");
  caja("adol", AJ.alDolar, "Dólar: movimiento fuerte en el día");
  h += campo("dolp", "Dólar: avisar si se mueve más de (%)", String(AJ.dolarUmbral, 1), "text");
  h += campo("parpu", "Divisas: el dólar y la TRM titilan si cambian en el día más de (%)", String(AJ.parpUmbral, 1), "text");   // 2.0.41
  h += campo("uval", "Índice UV: aviso animado (gorra y bloqueador) desde", String(AJ.uvAlerta), "number");   // 2.0.42
  caja("aulti", AJ.alUltima, "Alertas por noticias: última hora, energía (Cedenar) y agua (Aguas de Tumaco). La placa no sabe qué es grave de verdad");
  h += campo("ultmax", "Avisos por día como máximo, en cada búsqueda", String(AJ.ultimaMax), "number");
  h += campo("busq1", "Búsqueda 1 (NOMBRE|búsqueda; vacía = apagada)", AJ.txtBusq[0]);
  h += campo("busq2", "Búsqueda 2", AJ.txtBusq[1]);
  h += campo("busq3", "Búsqueda 3", AJ.txtBusq[2]);
  h += campo("busq4", "Búsqueda 4: triunfo colombiano (suena el tadá y el Himno, luz amarilla)", AJ.txtBusq[3]);
  h += campo("dolbajo", "Aviso si el dólar baja de (COP; 0 = sin aviso)", String(AJ.dolarBajo), "number");
  h += campo("dolalto", "Aviso si el dólar sube de (COP; 0 = sin aviso)", String(AJ.dolarAlto), "number");
  caja("agol", AJ.alGoles, "Goles de mis equipos (ESPN, no oficial)");
  h += F("<label>Equipos: liga|nombre, uno por línea (máximo 14). Ligas de ESPN: col.1 Colombia, ger.1 Alemania, "
         "uefa.champions, esp.1 España, eng.1 Inglaterra, ita.1 Italia, por.1 Portugal, tur.1 Turquía, bra.1 Brasil</label><textarea name='equipos' style='height:14em'>");
  h += esc(AJ.txtEquipos); h += F("</textarea>");
  caja("af1", AJ.alF1, "Fórmula 1: pole, podio o top 10 de la escudería (Jolpica, no oficial)");
  h += campo("f1eq", "Escudería (como la nombra Jolpica: ferrari, mclaren, red_bull, mercedes...)", AJ.f1Equipo);
  h += F("<p><small>MotoGP (David Alonso con Pro Honda LCR desde 2027, y Aprilia) sale en Noticias, con titulares de la última semana; no hay alerta porque no hay una fuente gratis y confiable de resultados.</small></p>");
  h += F("<button>Guardar y reiniciar</button></form>");
  h += "<div id='memoria'>" + String(FPSTR(FORM_BORRAR_MEMORIA)) + "</div>";   // 2.0.11
  vaciar(h); h += F("<h2 id='s_fabrica'>\u21A9\uFE0F Volver a lo de config.h</h2><p><small>Borra solo los lugares, monedas y acciones guardados aquí; "
         "el tablero vuelve a usar los de config.h (ciudad principal, marea, ciudades, monedas, acciones). "
         "El Wi-Fi y las claves no se tocan.</small></p>"
         "<form method='post' action='/lugares-fabrica'><button class='r'>Usar los de config.h y reiniciar</button></form>"
         "<p><a href='/'>Volver</a></p>");
  vaciar(h); servidor.sendContent("");             // 2.0.32: fin de la página por partes
}

// 2.0.11: escribe lo que llegó del formulario de Ajustes (las redes primero)
static void escribirFormulario() {
  auto a = [](const char* n) { return servidor.hasArg(n) ? servidor.arg(n) : String(); };
  String ssid = a("ssid"); ssid.trim();
  guardarTexto("ssid", ssid);
  if (a("wclave").length()) guardarTexto("wclave", a("wclave"));
  { String s2 = a("ssid2"); s2.trim(); guardarTexto("ssid2", s2); if (a("wclave2").length()) guardarTexto("wclave2", a("wclave2"));
    String s3 = a("ssid3"); s3.trim(); guardarTexto("ssid3", s3); if (a("wclave3").length()) guardarTexto("wclave3", a("wclave3"));
    String s4 = a("ssid4"); s4.trim(); guardarTexto("ssid4", s4); if (a("wclave4").length()) guardarTexto("wclave4", a("wclave4")); }
  if (a("webclave").length() >= 8) guardarTexto("webclave", a("webclave"));
  if (servidor.hasArg("hostred")) { String v = a("hostred"); v.trim(); guardarTexto("hostred", v); }   // 2.0.9
  if (servidor.hasArg("apnom")) { String v = a("apnom"); v.trim(); guardarTexto("apnom", v); }
  String t = a("ciudades"); t.replace("\r", "");
  guardarTextoODefecto("principal", a("principal"), CIUDAD_PRINCIPAL_DEF); guardarTextoODefecto("ciudades", t, CIUDADES_DEF); guardarTextoODefecto("marea", a("marea"), MAREA_DEF);
  guardarTextoODefecto("monedas", a("monedas"), MONEDAS_DEF); guardarTextoODefecto("acciones", a("acciones"), ACCIONES_DEF);
  t = a("temas"); t.replace("\r", ""); guardarTextoODefecto("temas", t, TEMAS_DEF);
  guardarEntero("seg", a("seg").toInt());
  if (a("segc").length()) guardarEntero("segc", a("segc").toInt());
  if (a("segcac").length()) guardarEntero("segcac", constrain(a("segcac").toInt(), 3, 60));
  if (a("nmin").length()) guardarEntero("nmin", constrain(a("nmin").toInt(), 1, 10));
  guardarBool("mnoc", servidor.hasArg("mnoc"));
  if (a("luzseg").length()) guardarEntero("luzseg", a("luzseg").toInt());
  { bool quiere = servidor.hasArg("mprueba"), act = modoPrueba();   // 1.4: modo prueba 24 h
    if (quiere && !act) { time_t a = time(nullptr); guardarUInt("prhasta", a > 1700000000 ? (uint32_t)a + 86400UL : 1); }
    else if (!quiere) guardarUInt("prhasta", 0); }
  guardarBool("pres", servidor.hasArg("pres")); guardarBool("apnoche", servidor.hasArg("apnoche"));
  if (a("ahorro").length()) guardarEntero("ahorro", a("ahorro").toInt());
  if (a("wpot").length()) {                         // 1.9.5: al valor permitido más cercano
    String v = a("wpot"); v.replace(",", "."); int d = (int)(v.toFloat() * 10 + 0.5f);
    static const int P[6] = {85, 110, 130, 150, 170, 195}; int m = 85;
    for (int x : P) if (abs(x - d) < abs(m - d)) m = x;
    guardarEntero("wpot", m);
  }
  if (a("tsumin").length()) guardarEntero("tsumin", a("tsumin").toInt());
  if (a("smluz").length()) { String m = a("smluz"); m.replace(",", "."); guardarReal("smluz", m.toFloat()); }
  if (a("shoras").length()) guardarEntero("shoras", a("shoras").toInt());
  if (a("tsurep").length()) guardarEntero("tsurep", a("tsurep").toInt());
  guardarReal("smag", a("smag").toFloat()); guardarEntero("sradio", a("sradio").toInt()); guardarBool("shoy", servidor.hasArg("shoy"));
  guardarReal("sfmag", a("sfmag").toFloat()); guardarEntero("sfradio", a("sfradio").toInt());
  guardarBool("alarma", servidor.hasArg("alarma"));
  guardarEntero("hab", a("hab").toInt()); guardarEntero("hcie", a("hcie").toInt());
  guardarBool("vsis", servidor.hasArg("vsis")); guardarBool("vcampo", servidor.hasArg("vcampo")); guardarBool("vfam", servidor.hasArg("vfam")); guardarBool("trans", servidor.hasArg("trans")); guardarBool("vill", servidor.hasArg("vill")); guardarBool("vnot", servidor.hasArg("vnot"));
  String gh = a("urlgh"); gh.trim(); guardarTexto("urlgh", gh); guardarBool("autogh", servidor.hasArg("autogh"));
  { const char* K[5] = {"casfam", "casnin", "casadu", "casmas", "recnoc"};   // 2.0.5
    for (int i = 0; i < 5; i++) if (servidor.hasArg(K[i])) { String v = a(K[i]); v.trim(); guardarTexto(K[i], v); }
    if (servidor.hasArg("fichven")) { String v = a("fichven"); v.trim(); guardarTextoODefecto("fichven", v, FICHAJES_VENTANAS_DEF); } }
  auto real = [&](const char* n) { String v = a(n); v.replace(",", "."); v.trim(); return v.toFloat(); };
  if (a("tbr").length()) guardarReal("tbr", real("tbr"));
  if (a("tbra").length()) guardarReal("tbra", real("tbra"));
  if (a("infl").length()) guardarReal("infl", real("infl"));
  if (a("infla").length()) guardarReal("infla", real("infla"));
  String m = a("inflm"); m.trim(); if (m.length()) guardarTexto("inflm", m);
  if (a("desem").length()) guardarReal("desem", real("desem"));
  if (a("desema").length()) guardarReal("desema", real("desema"));
  { String d = a("desemm"); d.trim(); if (d.length()) guardarTexto("desemm", d); }
  if (a("cacref").length()) guardarReal("cacref", real("cacref"));
  { String d = a("cacreff"); d.trim(); if (d.length()) guardarTexto("cacreff", d); }
  // 2.0.35: ya no hay suma de Tumaco al cacao (cacsum)
  if (a("usura").length()) guardarReal("usura", real("usura"));
  String um = a("usuram"); um.trim(); if (um.length()) guardarTexto("usuram", um);
  if (a("poplib").length()) guardarReal("poplib", real("poplib"));
  if (a("popcdt").length()) guardarReal("popcdt", real("popcdt"));
  guardarBool("parp", servidor.hasArg("parp")); guardarBool("azum", servidor.hasArg("azum"));
  if (servidor.hasArg("vol")) guardarEntero("vol", constrain(a("vol").toInt(), 0, 100));   // 2.0.27
  guardarBool("aclima", servidor.hasArg("aclima"));
  for (const char* k : {"sied", "sieh"}) { String v = a(k); int c = v.indexOf(':');   // 2.0.32: "13:30" -> 810
    if (c > 0) guardarEntero(k, constrain(v.substring(0, c).toInt(), 0, 23) * 60 + constrain(v.substring(c + 1).toInt(), 0, 59)); }
  if (a("sild").length()) guardarEntero("sild", constrain(a("sild").toInt(), 0, 23));
  if (a("silh").length()) guardarEntero("silh", constrain(a("silh").toInt(), 0, 23));
  guardarBool("atsu", servidor.hasArg("atsu"));
  guardarBool("aulti", servidor.hasArg("aulti"));
  if (a("ultmax").length()) guardarEntero("ultmax", constrain(a("ultmax").toInt(), 0, 20));
  { String b1 = a("busq1"); b1.trim(); guardarTextoODefecto("busq1", b1, BUSQ1_DEF); String b2 = a("busq2"); b2.trim(); guardarTextoODefecto("busq2", b2, BUSQ2_DEF);
    String b3 = a("busq3"); b3.trim(); guardarTextoODefecto("busq3", b3, BUSQ3_DEF);
    String b4 = a("busq4"); b4.trim(); guardarTextoODefecto("busq4", b4, BUSQ4_DEF); }
  if (a("dolbajo").length()) guardarEntero("dolbajo", a("dolbajo").toInt());
  if (a("dolalto").length()) guardarEntero("dolalto", a("dolalto").toInt()); guardarBool("apuja", servidor.hasArg("apuja"));
  guardarBool("adol", servidor.hasArg("adol")); guardarBool("agol", servidor.hasArg("agol")); guardarBool("af1", servidor.hasArg("af1"));
  if (a("tsurad").length()) guardarEntero("tsurad", a("tsurad").toInt());
  if (a("pujam").length()) guardarReal("pujam", real("pujam"));
  if (a("dolp").length()) guardarReal("dolp", real("dolp"));
  if (a("parpu").length()) guardarReal("parpu", real("parpu"));   // 2.0.42: clave propia
  if (a("uval").length()) { int u = a("uval").toInt(); if (u >= 1 && u <= 15) guardarEntero("uval", u); }   // 2.0.42
  t = a("equipos"); t.replace("\r", ""); guardarTextoODefecto("equipos", t, EQUIPOS_DEF);
  String eq = a("f1eq"); eq.trim(); guardarTextoODefecto("f1eq", eq, F1_EQUIPO_DEF);
  guardarEntero("luz", a("luz").toInt()); guardarEntero("brillo", a("brillo").toInt()); guardarEntero("lluvia", a("lluvia").toInt());
}
static void guardar() {
  if (!pedirClave()) return;
  fallosGuardado = 0; fallosClaves = "";            // 2.0.7: se cuentan las escrituras que fallen
  escribirFormulario();
  int liberadas = 0;
  if (fallosGuardado) {                             // 2.0.11: memoria llena: borra historiales y marcas (no ajustes) y reintenta
    liberadas = liberarHistoriales();
    fallosGuardado = 0; fallosClaves = ""; escribirFormulario();
  }
  auto a = [](const char* n) { return servidor.hasArg(n) ? servidor.arg(n) : String(); };
  String h = cabezaPagina();
  bool escribioRed = a("ssid").length() + a("ssid2").length() + a("ssid3").length() + a("ssid4").length();
  // 2.0.18: las redes escritas pasan siempre al archivo de respaldo, aunque la memoria de ajustes no las acepte
  String textoRedes = "red1=" + a("ssid") + "\nclave1=" + a("wclave") + "\nred2=" + a("ssid2") + "\nclave2=" + a("wclave2") +
                      "\nred3=" + a("ssid3") + "\nclave3=" + a("wclave3") + "\nred4=" + a("ssid4") + "\nclave4=" + a("wclave4") + "\n";
  if (fallosGuardado) {                             // 2.0.7: no reinicia como si todo hubiera quedado
    cargarAjustes(); bool redesEnArchivo = false;
    if (escribioRed) { redesDesdeTexto(textoRedes); if (hayRedEnAJ()) { respaldarAjustes(); redesEnArchivo = true; } }
    h += "<h1>No se guardó todo</h1><p>La memoria de ajustes de la placa no aceptó " + String(fallosGuardado) +
         " dato(s): " + fallosClaves + ". " + usoMemoriaAjustes() + ". Ya se borraron los historiales (" + String(liberadas) + ") y se intentó otra vez.</p>";
    if (redesEnArchivo) {
      h += "<p><b>Las redes sí quedaron</b> en el archivo de respaldo de la placa y el tablero las usa igual:</p><ul>" + listaRedesAJ(false) +
           "</ul><p>El tablero se reinicia en 2 segundos para conectarse.</p><p class='revisar'><b>Para revisar la memoria:</b> " + esc(diagnosticoMemoria()) + ".</p>";
      servidor.send(200, "text/html", h); reiniciarPronto = true; reiniciarEn = millis() + 2000; return;
    }
    h += "<p>El tablero NO se reinicia.</p><p class='revisar'><b>Para revisar la memoria:</b> " + esc(diagnosticoMemoria()) + ".</p>" + String(FPSTR(FORM_BORRAR_MEMORIA));
    servidor.send(200, "text/html", h); return;
  }
  h += F("<h1>Guardado</h1><p>El tablero se reinicia en 2 segundos. Si cambió la red Wi-Fi, búsquelo con la nueva IP que muestra la pantalla.</p>");
  String l; for (int i = 0; i < 4; i++) { String n; bool c = false; if (redGuardadaEnPlaca(i, &n, &c)) l += "<li>" + esc(n) + (c ? " (con clave)" : " (sin clave)") + "</li>"; }   // 2.0.10: leídas de la memoria
  cargarAjustes();
  // 2.0.18: si la memoria no conservó las redes escritas, el tablero las usa igual desde el archivo de respaldo
  if (!l.length() && escribioRed) redesDesdeTexto(textoRedes);
  if (!escribioRed && !l.length()) borrarRespaldo();   // él dejó las redes vacías a propósito
  respaldarAjustes();                              // 2.0.16: la copia de respaldo queda al día
  respaldarTodo(true);                             // 2.0.19: y la copia completa de todos los ajustes
  if (l.length()) h += "<p>Redes guardadas en la placa (leídas de la memoria):</p><ul>" + l + "</ul>";
  else if (escribioRed && hayRedEnAJ())
    h += "<p>Redes guardadas en el archivo de respaldo de la placa (la memoria de ajustes no las conservó, pero el tablero las usa igual):</p><ul>" + listaRedesAJ(false) +
         "</ul><p class='revisar'><b>Para revisar la memoria:</b> " + esc(diagnosticoMemoria()) + ".</p>";
  else if (escribioRed)
    h += "<p><b>Ojo:</b> escribiste una red, pero la placa no la pudo guardar en ningún lado. Copia este mensaje y envíalo para revisarlo: " + esc(diagnosticoMemoria()) + ".</p>";
  else h += F("<p><b>Ojo:</b> la placa no tiene ninguna red guardada porque los campos de red iban vacíos (después de borrar la memoria o de cargar con Erase quedan en blanco). "
              "Escribe al menos una red con su clave y guarda otra vez, o usa <b>Cargar ajustes desde archivo</b> con tu ajustes_placas.txt.</p>");
  if (a("webclave").length() && a("webclave").length() < 8) h += F("<p>La clave nueva tenía menos de 8 caracteres y NO se cambió.</p>");
  servidor.send(200, "text/html", h);
  reiniciarPronto = true; reiniciarEn = millis() + 2000;
}

static void paginaActualizar() {
  if (!pedirClave()) return;
  String h = cabezaPagina();
  h += F("<h1>Actualizar programa</h1><p>En el Arduino IDE: <b>Programa &gt; Exportar binario compilado</b>. "
         "Suba aquí el archivo <b>TableroESP32C3.ino.bin</b> (no el que dice bootloader ni merged).</p>"
         "<form method='post' action='/actualizar' enctype='multipart/form-data'>"
         "<input type='file' name='bin' accept='.bin'><button>Subir y reiniciar</button></form><p><a href='/'>Volver</a></p>");
  servidor.send(200, "text/html", h);
}
static String motivoOta;                           // 2.0.14: por qué falló la subida por la página
static void finActualizar() {
  if (otaNegado) { servidor.requestAuthentication(BASIC_AUTH, "Tablero"); otaNegado = false; return; }
  bool ok = !Update.hasError() && !motivoOta.length();
  String h = cabezaPagina();
  h += ok ? String(F("<h1>Listo</h1><p>Programa nuevo cargado. Reiniciando…</p>"))
          : String(F("<h1>Falló</h1><p>No se cargó. El programa anterior sigue funcionando.</p>")) +
            "<p>Motivo: " + esc(motivoOta.length() ? motivoOta : causaUpdate()) + "</p>";   // 2.0.14: dice por qué
  servidor.send(200, "text/html", h);
  otaPorcentaje = -1;
  if (ok) { reiniciarPronto = true; reiniciarEn = millis() + 1500; }
}
static bool otaPrimerTrozo = false;               // 2.0.19
static void subiendo() {
  HTTPUpload& u = servidor.upload();
  if (u.status == UPLOAD_FILE_START) {
    otaNegado = !servidor.authenticate(WEB_USUARIO_DEF, AJ.webClave.c_str());   // sin clave no se escribe nada
    if (otaNegado) return;
    Serial.printf("[OTA web] %s\n", u.filename.c_str());
    motivoOta = "";
    if (!u.filename.endsWith(".bin")) motivoOta = "el archivo no es un .bin";
    else if (!esp_ota_get_next_update_partition(NULL)) motivoOta = "esta placa se cargó sin espacio para actualizar por Wi-Fi: cárguela una vez por cable con «Minimal SPIFFS (1.9MB APP with OTA)»";
    else { respaldarTodo(false); if (Update.isRunning()) Update.abort();   // 2.0.50: cierra un intento viejo
      if (!Update.begin(UPDATE_SIZE_UNKNOWN)) { motivoOta = "no se pudo empezar: " + causaUpdate() + " (memoria libre " + String(ESP.getFreeHeap() / 1024) + " KB, bloque mayor " + String(ESP.getMaxAllocHeap() / 1024) + " KB)"; Update.printError(Serial); } }   // 2.0.19: copia antes
    otaPorcentaje = 0; otaPrimerTrozo = true;
  } else if (otaNegado) {
    return;
  } else if (u.status == UPLOAD_FILE_WRITE) {
    if (motivoOta.length()) return;
    if (otaPrimerTrozo) { otaPrimerTrozo = false; String m; if (!binarioCompatible(u.buf, u.currentSize, m)) { motivoOta = m; return; } }   // 2.0.19
    if (Update.write(u.buf, u.currentSize) != u.currentSize) { if (!motivoOta.length()) motivoOta = "falló al escribir: " + causaUpdate(); Update.printError(Serial); }
    otaPorcentaje = (int)(u.totalSize / 10240) % 100;     // avance aproximado (tamaño final desconocido)
  } else if (u.status == UPLOAD_FILE_END) {
    if (motivoOta.length()) { Update.abort(); return; }
    if (Update.end(true)) Serial.printf("[OTA web] %u bytes\n", u.totalSize); else { motivoOta = "el archivo llegó incompleto o dañado: " + causaUpdate(); Update.printError(Serial); }
  } else if (u.status == UPLOAD_FILE_ABORTED) {
    motivoOta = "la subida se cortó (¿se perdió la conexión con la red de la placa?)"; Update.abort();
  }
}

void webIniciar() {
  servidor.on("/", HTTP_GET, paginaInicio);
  servidor.on("/ajustes", HTTP_GET, paginaAjustes);
  servidor.on("/guardar", HTTP_POST, guardar);
  servidor.on("/lugares-fabrica", HTTP_POST, [] {
    if (!pedirClave()) return;
    Preferences p; p.begin("tablero", false);
    const char* claves[] = {"principal", "ciudades", "marea", "monedas", "acciones"};
    for (const char* k : claves) p.remove(k);
    p.end();
    String h = cabezaPagina();
    h += F("<h1>Listo</h1><p>Se usarán la ciudad y los indicadores de config.h. Reiniciando…</p>");
    servidor.send(200, "text/html", h);
    reiniciarPronto = true; reiniciarEn = millis() + 2000;
  });
  servidor.on("/actualizar", HTTP_GET, paginaActualizar);
  servidor.on("/actualizar", HTTP_POST, finActualizar, subiendo);
  servidor.on("/probar-alarma", HTTP_POST, [] { if (!pedirClave()) return; probarAlarma(); servidor.sendHeader("Location", "/"); servidor.send(303); });
  servidor.on("/probar-sonido", HTTP_GET, [] {    // 2.0.27: prueba el volumen desde Ajustes
    if (!pedirClave()) return;
    probarVolumen(servidor.hasArg("vol") ? servidor.arg("vol").toInt() : AJ.volumen);
    servidor.send(200, "text/plain; charset=utf-8", "ok");
  });
  servidor.on("/probar-melodia", HTTP_GET, [] {   // 2.0.32: escuchar las melodías de la hora en punto
    if (!pedirClave()) return;
    probarMelodiaHora(servidor.arg("m").toInt(), servidor.hasArg("vol") ? servidor.arg("vol").toInt() : AJ.volumen);
    servidor.send(200, "text/plain; charset=utf-8", "ok");
  });
  servidor.on("/diagnostico", HTTP_GET, [] {      // 2.0.19: qué había en la memoria al arrancar y qué hay ahora
    if (!pedirClave()) return;
    servidor.send(200, "text/plain; charset=utf-8", "=== ARRANQUES ANTERIORES (el último al final) ===\n" + diagLog() + "\n=== AHORA ===\n" + diagMemoriaAhora());
  });
  servidor.on("/github", HTTP_POST, [] { if (!pedirClave()) return; pedirGithub = true; estadoGithub = "Buscando..."; servidor.sendHeader("Location", "/"); servidor.send(303); });
  servidor.on("/probar-gol", HTTP_POST, [] { if (!pedirClave()) return; probarAlertaGol(); servidor.sendHeader("Location", "/"); servidor.send(303); });
  servidor.on("/silenciar", HTTP_POST, [] { if (!pedirClave()) return; silenciar(); silenciarAlerta(); servidor.sendHeader("Location", "/"); servidor.send(303); });
  // 1.4: imagen de la pantalla para el espejo (6 bytes de cabecera, la imagen y 1 byte de "apagada")
  servidor.on("/graficas.js", HTTP_GET, [] {     // 2.0.5: las gráficas de la página (curvas suaves)
    servidor.sendHeader("Cache-Control", "max-age=86400"); servidor.sendHeader("Content-Encoding", "gzip");   // 2.0.51: comprimidas
    servidor.send_P(200, "application/javascript", (const char*)GRAFICAS_JS_GZ, sizeof GRAFICAS_JS_GZ); });
  servidor.on("/cargar-ajustes", HTTP_POST, [] {   // 2.0.12: el archivo ajustes_placas.txt
    if (!pedirClave()) return;
    String txt = servidor.arg("archivo"), desc;
    fallosGuardado = 0; fallosClaves = "";
    int n = cargarAjustesTexto(txt, desc); int liberadas = 0;
    if (fallosGuardado) { liberadas = liberarHistoriales(); fallosGuardado = 0; fallosClaves = ""; desc = ""; n = cargarAjustesTexto(txt, desc); }
    bool json = servidor.hasArg("json");
    cargarAjustes(); redesDesdeTexto(txt);           // 2.0.18: las redes del archivo quedan en uso aunque la memoria no las conserve
    if (hayRedEnAJ()) respaldarAjustes();
    String redes; for (int i = 0; i < 4; i++) { String nm; bool c = false; if (redGuardadaEnPlaca(i, &nm, &c)) { if (redes.length()) redes += json ? "," : ""; redes += json ? ("\"" + textoJson(nm) + "\"") : ("<li>" + esc(nm) + (c ? " (con clave)" : " (sin clave)") + "</li>"); } }
    bool soloArchivo = !redes.length() && hayRedEnAJ();   // 2.0.18
    if (soloArchivo) redes = listaRedesAJ(json);
    bool reiniciar = servidor.hasArg("reiniciar") && (!fallosGuardado || soloArchivo) && (n > 0 || soloArchivo);
    if (json) {
      servidor.send(200, "application/json", "{\"version\":\"" VERSION "\",\"guardados\":" + String(n) + ",\"fallos\":" + String(fallosGuardado) +
        ",\"no_guardados\":\"" + textoJson(fallosClaves) + "\",\"desconocidos\":\"" + textoJson(desc) + "\",\"redes\":[" + redes + "],\"reinicia\":" + (reiniciar ? "true" : "false") + "}");
    } else {
      String h = cabezaPagina();
      if (fallosGuardado) h += "<h1>No se guardó todo</h1><p>No se guardaron: " + esc(fallosClaves) + ". " + usoMemoriaAjustes() + ".</p>" + String(FPSTR(FORM_BORRAR_MEMORIA));
      else if (!n) h += F("<h1>No había nada que guardar</h1><p>El archivo no trae datos (¿quedaron vacíos?). <a href='/ajustes'>Volver</a></p>");
      else h += "<h1>Ajustes cargados</h1><p>Se guardaron " + String(n) + " datos" + (liberadas ? " (se borraron historiales para hacer espacio)" : "") + ". La placa se reinicia en 2 segundos.</p>";
      if (redes.length()) h += String(soloArchivo ? "<p>Redes guardadas en el archivo de respaldo de la placa (la memoria de ajustes no las conservó, pero el tablero las usa igual):</p><ul>"
                                                  : "<p>Redes guardadas en la placa (leídas de la memoria):</p><ul>") + redes + "</ul>";
      if (soloArchivo) h += "<p class='revisar'><b>Para revisar la memoria:</b> " + esc(diagnosticoMemoria()) + ".</p>";
      if (desc.length()) h += "<p><small>Nombres que esta placa no usa: " + esc(desc) + ".</small></p>";
      servidor.send(200, "text/html", h);
    }
    if (n > 0 && !fallosGuardado) { cargarAjustes(); redesDesdeTexto(txt); respaldarAjustes(); respaldarTodo(true); }   // 2.0.16, 2.0.19
    if (reiniciar) { reiniciarPronto = true; reiniciarEn = millis() + 2000; }
  });
  servidor.on("/borrar-memoria", HTTP_POST, [] {   // 2.0.11
    if (!pedirClave()) return;
    if (!servidor.hasArg("seguro")) { servidor.send(200, "text/html", cabezaPagina() + "<h1>No se borró nada</h1><p>Falta marcar la casilla. <a href='/ajustes'>Volver</a></p>"); return; }
    servidor.send(200, "text/html", cabezaPagina() + "<h1>Memoria borrada</h1><p>El tablero se reinicia con los ajustes de fábrica. En unos 2 minutos abre su red propia: "
                  "conéctese a ella, abra 192.168.4.1/ajustes y escriba la red de su celular (usuario y clave de la página: los de fábrica).</p>");
    borrarMemoriaAjustes(); reiniciarPronto = true; reiniciarEn = millis() + 2000;
  });
  servidor.on("/redes.json", HTTP_GET, [] { if (!pedirClave()) return; servidor.sendHeader("Cache-Control", "no-store"); servidor.send(200, "application/json", redesJson()); });   // 2.0.10
  servidor.on("/datos.json", HTTP_GET, [] { if (!pedirClave()) return; servidor.sendHeader("Cache-Control", "no-store"); servidor.send(200, "application/json", datosJson()); });
  servidor.on("/espejo.bin", HTTP_GET, [] {
    if (!pedirClave()) return;
    const uint8_t* d; size_t n; uint8_t fm; uint16_t w, h;
    if (!espejoDatos(d, n, fm, w, h)) { servidor.send(503, "text/plain", "Sin memoria para la vista"); return; }
    uint8_t cab[6] = { fm, (uint8_t)ROTACION_PANTALLA, (uint8_t)(w & 255), (uint8_t)(w >> 8), (uint8_t)(h & 255), (uint8_t)(h >> 8) };
    uint8_t apagada = pantallaPrendida ? 0 : 1;
    servidor.setContentLength(sizeof(cab) + n + 1);
    servidor.send(200, "application/octet-stream", "");
    servidor.sendContent((const char*)cab, sizeof(cab));
    servidor.sendContent((const char*)d, n);
    servidor.sendContent((const char*)&apagada, 1);
  });
  servidor.onNotFound([] { servidor.send(404, "text/plain", "No existe"); });
  servidor.begin();
}
void webAtender() {
  servidor.handleClient();
  if (reiniciarPronto && (int32_t)(millis() - reiniciarEn) > 0) ESP.restart();
}
