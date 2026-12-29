// 2.0.19 (26-dic-2026): diagnóstico de la memoria al arrancar. Las dos OLED quedaron sin redes ni
// nombres después de actualizarse; la matriz y la LCD no. Esto dice, en el Monitor Serie (115200)
// y en la página /diagnostico, qué había en la memoria de ajustes (NVS) y en el archivo de
// respaldo (LittleFS) en este arranque, desde qué partición corre y cuántas veces ha arrancado.
// Los contadores viven en los dos lugares: si los dos vuelven a 1 después de una actualización,
// se borró la memoria completa; si solo uno, se borró solo ese.
#pragma once
#include <Preferences.h>
#include <LittleFS.h>
#include <nvs.h>
#include <esp_ota_ops.h>
#if __has_include(<sdkconfig.h>)
#include <sdkconfig.h>              // 2.0.22: para decir con qué modo de memoria (QIO o DIO) se compiló
#endif
#if __has_include(<esp_partition.h>)
#include <esp_partition.h>
#include <esp_system.h>
#define DIAG_PARTICIONES 1
#endif
String diagArranque;                               // lo que se vio al arrancar (para la página)

String diagMemoriaAhora() {
  String d;
  nvs_stats_t st; if (nvs_get_stats(NULL, &st) == ESP_OK)
    d += "NVS: " + String((int)st.used_entries) + " usadas, " + String((int)st.free_entries) + " libres, " + String((int)st.total_entries) + " en total, " + String((int)st.namespace_count) + " secciones\n";
  else d += "NVS: no se pudo leer el uso\n";
  { Preferences p; if (p.begin("tablero", true)) {
      d += "tablero: ajver=" + String(p.getInt("ajver", -1)) + ", libres=" + String((int)p.freeEntries());
      int redes = 0; for (const char* k : {"ssid", "ssid2", "ssid3", "ssid4"}) if (p.isKey(k) && p.getString(k, "").length()) redes++;
      d += ", redes=" + String(redes) + ", casfam=" + String(p.isKey("casfam") ? "sí" : "no") + ", casnin=" + String(p.isKey("casnin") ? "sí" : "no") +
           ", urlgh=" + String(p.isKey("urlgh") ? "sí" : "no") + ", autogh=" + String(p.isKey("autogh") ? (p.getBool("autogh") ? "1" : "0") : "-") + "\n";
      p.end(); } else d += "tablero: la sección no existe o no abre\n"; }
  { Preferences p; if (p.begin("ota", true)) { d += "ota: prueba=" + String(p.getBool("prueba", false) ? "1" : "0") + ", arr=" + String(p.getInt("arr", 0)) + ", malo=" + p.getString("malo", "") + "\n"; p.end(); } }
  // 2.0.51 (pedido suyo: que siempre quede memoria para actualizar): la RAM en cada arranque y
  // en cada consulta, así el historial de las 5 actualizaciones muestra cómo va de una versión a otra
  d += "RAM: libre " + String(ESP.getFreeHeap() / 1024) + " KB, bloque mayor " + String(ESP.getMaxAllocHeap() / 1024) +
       " KB, la menor desde que encendió " + String(ESP.getMinFreeHeap() / 1024) + " KB; programa " + String(ESP.getSketchSize() / 1024) + " KB\n";
  bool fs = archivosListos();
  d += "LittleFS: " + String(fs ? "montado" : "NO montado");
  if (fs) { d += ", " + String((int)LittleFS.usedBytes()) + " de " + String((int)LittleFS.totalBytes()) + " bytes, respaldo.txt=";
            if (LittleFS.exists("/respaldo.txt")) { File f = LittleFS.open("/respaldo.txt", "r"); d += String(f ? (int)f.size() : -1) + " bytes"; if (f) f.close(); } else d += "no existe"; }
  return d + "\n";
}

// 2.0.20: los diagnósticos de los últimos arranques quedan en /diag_log.txt, así la página
// /diagnostico muestra lo que pasó antes y después de una actualización sin el Monitor Serie.
// 2.0.51 (pedido suyo, 28-dic): el historial guarda solo las últimas 5 actualizaciones (primero dijo 3, luego 5). Cada
// versión deja una sola entrada (la de su arranque más reciente); al llegar una versión nueva,
// la más vieja se desecha. Reinicios de la misma versión no suman entradas.
#define HIST_VERSIONES 5
static String versionDeEntrada(const String& e) {
  const char* m = "=== DIAGNÓSTICO "; int a = e.indexOf(m); if (a < 0) return "";
  a += strlen(m); int b = e.indexOf(" ===", a); return b > a ? e.substring(a, b) : "";
}
String recortarHistorial(const String& viejo, const String& nuevo, int maxVers = HIST_VERSIONES) {
  String ent[12]; int n = 0; String t = viejo; String vNueva = versionDeEntrada(nuevo);
  int k = t.indexOf("=== DIAGNÓSTICO");
  while (k >= 0) {
    int sig = t.indexOf("=== DIAGNÓSTICO", k + 1);
    String e = sig > 0 ? t.substring(k, sig) : t.substring(k);
    String v = versionDeEntrada(e);
    if (v.length() && v != vNueva) {                // misma versión: se queda solo la nueva
      for (int i = 0; i < n; i++) if (versionDeEntrada(ent[i]) == v) { for (int j = i; j + 1 < n; j++) ent[j] = ent[j + 1]; n--; break; }
      if (n == 12) { for (int j = 0; j + 1 < n; j++) ent[j] = ent[j + 1]; n--; }
      ent[n++] = e;
    }
    k = sig;
  }
  String r; int desde = n - (maxVers - 1); if (desde < 0) desde = 0;
  for (int i = desde; i < n; i++) r += ent[i];
  return r + nuevo;
}
void diagGuardar(const String& d) {
  if (!archivosListos()) return;
  String t; File f = LittleFS.open("/diag_log.txt", "r"); if (f) { while (f.available()) t += (char)f.read(); f.close(); }
  t = recortarHistorial(t, d);
  f = LittleFS.open("/diag_log.txt", "w"); if (f) { f.print(t); f.close(); }
}
String diagLog() { String t; if (archivosListos()) { File f = LittleFS.open("/diag_log.txt", "r"); if (f) { while (f.available()) t += (char)f.read(); f.close(); } } return t; }
void diagnosticoAlArrancar() {
  uint32_t t0 = millis(); while (!Serial && millis() - t0 < 2500) delay(10);   // da tiempo a abrir el Monitor Serie
  String d = "=== DIAGNÓSTICO " VERSION " ===\n";
#ifdef DIAG_PARTICIONES
  d += "Reinicio por: " + String((int)esp_reset_reason()) + "\n";
  const esp_partition_t* run = esp_ota_get_running_partition(); const esp_partition_t* boot = esp_ota_get_boot_partition();
  if (run) d += "Corre desde: " + String(run->label) + " (0x" + String(run->address, HEX) + ")" + (boot && boot != run ? String(", arranque marcado: ") + boot->label : String("")) + "\n";
  esp_partition_iterator_t it = esp_partition_find(ESP_PARTITION_TYPE_ANY, ESP_PARTITION_SUBTYPE_ANY, NULL);
  d += "Particiones:";
  while (it) { const esp_partition_t* q = esp_partition_get(it); d += " " + String(q->label) + "@0x" + String(q->address, HEX) + "/" + String(q->size / 1024) + "K"; it = esp_partition_next(it); }
  esp_partition_iterator_release(it); d += "\n";
#endif
  // contadores de arranque en los dos lugares
  uint32_t nNvs = 0; { Preferences p; p.begin("diag", false); nNvs = p.getUInt("arr", 0) + 1; p.putUInt("arr", nNvs);
    String hist = p.getString("vers", ""); if (!hist.endsWith(VERSION)) { hist += (hist.length() ? ">" : ""); hist += VERSION; { int c = 0; for (int i = hist.length() - 1; i >= 0; i--) if (hist[i] == '>' && ++c == HIST_VERSIONES) { hist = hist.substring(i + 1); break; } }   // 2.0.51: las últimas 5
      p.putString("vers", hist); }
    d += "Arranques contados en la NVS: " + String(nNvs) + " (versiones: " + hist + ")\n"; p.end(); }
  if (archivosListos()) { uint32_t nFs = 0; File f = LittleFS.open("/diag.txt", "r"); if (f) { nFs = f.parseInt(); f.close(); }
    nFs++; f = LittleFS.open("/diag.txt", "w"); if (f) { f.print(nFs); f.close(); }
    d += "Arranques contados en LittleFS: " + String(nFs) + "\n"; }
#if defined(CONFIG_ESPTOOLPY_FLASHMODE_QIO)
  d += "Modo de memoria del programa: QIO\n";
#elif defined(CONFIG_ESPTOOLPY_FLASHMODE_DIO)
  d += "Modo de memoria del programa: DIO\n";
#elif defined(CONFIG_ESPTOOLPY_FLASHMODE_QOUT) || defined(CONFIG_ESPTOOLPY_FLASHMODE_DOUT)
  d += "Modo de memoria del programa: QOUT/DOUT\n";
#endif
  d += diagMemoriaAhora();
  diagArranque = d;
  Serial.printf("%s=== FIN DEL DIAGNÓSTICO ===\n", d.c_str());
  diagGuardar(d);
}
