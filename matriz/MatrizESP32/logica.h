// =====================================================================
//  logica.h — funciones puras (sin Arduino): se prueban en el PC con g++.
//  Formato de números, fechas, texto UTF-8, RSS, luna, mareas, sismos.
// =====================================================================
#pragma once
#include <vector>
#include <string>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <ctype.h>

#ifndef PI_L
#define PI_L 3.14159265358979323846
#endif
// 2.0 (22-dic-2026): separación entre indicadores de una misma línea: tres espacios (él lo pidió;
// con dos, "Azúcar" quedaba casi pegado al % del anterior). Un espacio de la letra = 2 columnas + 1.
#define SEP "   "

// ---------------------------------------------------------------------
// Fechas: segundos desde 1970 sin depender de la zona horaria del sistema
// ---------------------------------------------------------------------
static inline long diasDesdeCivil(int y, unsigned m, unsigned d) {   // H. Hinnant
  y -= m <= 2;
  const long era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned)(y - era * 400);
  const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097L + (long)doe - 719468L;
}

// "2026-12-14T21:30", "2026-12-14T21:30:05.123" o "2026-12-14 21:30" (SGC) -> segundos (sin zona)
static inline long long isoASegundos(const char* s) {
  int y = 0, mo = 0, d = 0, h = 0, mi = 0, se = 0;
  if (!s) return 0;
  int n = sscanf(s, "%d-%d-%d%*c%d:%d:%d", &y, &mo, &d, &h, &mi, &se);   // la T o un espacio
  if (n < 3) return 0;
  return (long long)diasDesdeCivil(y, mo, d) * 86400LL + h * 3600LL + mi * 60LL + se;
}

static const char* const DIAS_CORTOS[7] = {"Dom", "Lun", "Mar", "Mié", "Jue", "Vie", "Sáb"};
static inline int diaSemana(long long seg) {          // 0 = domingo
  long dias = (long)((seg >= 0 ? seg : seg - 86399) / 86400);
  int w = (int)((dias + 4) % 7);                       // 1970-01-01 fue jueves
  return w < 0 ? w + 7 : w;
}

// ---------------------------------------------------------------------
// Números con formato colombiano: 3.502,50
// ---------------------------------------------------------------------
static inline void fmtNum(double v, int dec, char* out, size_t n) {
  if (isnan(v)) { snprintf(out, n, "--"); return; }
  char tmp[40];
  snprintf(tmp, sizeof(tmp), "%.*f", dec, fabs(v));
  char* punto = strchr(tmp, '.');
  int lenEnt = punto ? (int)(punto - tmp) : (int)strlen(tmp);
  char res[48]; int k = 0;
  if (v < 0 && fabs(v) >= 0.5 * pow(10.0, -dec)) res[k++] = '-';
  for (int i = 0; i < lenEnt; i++) {
    res[k++] = tmp[i];
    int resto = lenEnt - 1 - i;
    if (resto > 0 && resto % 3 == 0) res[k++] = '.';
  }
  if (punto) { res[k++] = ','; for (char* p = punto + 1; *p && k < 46; p++) res[k++] = *p; }
  res[k] = 0;
  snprintf(out, n, "%s", res);
}

// Variación con signo: "+1,2 %" / "-4,6 %"
static inline void fmtPct(double v, char* out, size_t n) {
  if (isnan(v)) { snprintf(out, n, "--"); return; }
  char t[24]; fmtNum(fabs(v), 1, t, sizeof(t));
  // 1.2: triangulito dibujado a mano: \x1E sube, \x1F baja (ver pantalla.h); "=" si no se movió
  snprintf(out, n, "%s%s%%", fabs(v) < 0.05 ? "=" : (v > 0 ? "\x1E" : "\x1F"), t);
}

// ---------------------------------------------------------------------
// Texto UTF-8: entidades HTML y caracteres que las fuentes no tienen.
// Las fuentes u8g2 "_tf" traen Latin-1 completo (á é í ó ú ñ ü ¿ ¡ °),
// así que las tildes se muestran tal cual; solo se cambia lo que está
// fuera de Latin-1 (comillas tipográficas, rayas, emojis...).
// ---------------------------------------------------------------------
static inline int utf8Codificar(uint32_t cp, char* o) {
  if (cp < 0x80) { o[0] = (char)cp; return 1; }
  if (cp < 0x800) { o[0] = (char)(0xC0 | (cp >> 6)); o[1] = (char)(0x80 | (cp & 0x3F)); return 2; }
  if (cp < 0x10000) { o[0] = (char)(0xE0 | (cp >> 12)); o[1] = (char)(0x80 | ((cp >> 6) & 0x3F)); o[2] = (char)(0x80 | (cp & 0x3F)); return 3; }
  o[0] = (char)(0xF0 | (cp >> 18)); o[1] = (char)(0x80 | ((cp >> 12) & 0x3F)); o[2] = (char)(0x80 | ((cp >> 6) & 0x3F)); o[3] = (char)(0x80 | (cp & 0x3F)); return 4;
}

// Lee un punto de código; avanza *i. Bytes inválidos se toman como Latin-1.
static inline uint32_t utf8Leer(const char* s, size_t* i) {
  const unsigned char* u = (const unsigned char*)s + *i;
  if (u[0] < 0x80) { (*i)++; return u[0]; }
  if ((u[0] & 0xE0) == 0xC0 && (u[1] & 0xC0) == 0x80) { *i += 2; return ((u[0] & 0x1F) << 6) | (u[1] & 0x3F); }
  if ((u[0] & 0xF0) == 0xE0 && (u[1] & 0xC0) == 0x80 && (u[2] & 0xC0) == 0x80) { *i += 3; return ((u[0] & 0x0F) << 12) | ((u[1] & 0x3F) << 6) | (u[2] & 0x3F); }
  if ((u[0] & 0xF8) == 0xF0 && (u[1] & 0xC0) == 0x80 && (u[2] & 0xC0) == 0x80 && (u[3] & 0xC0) == 0x80) {
    *i += 4; return ((uint32_t)(u[0] & 0x07) << 18) | ((u[1] & 0x3F) << 12) | ((u[2] & 0x3F) << 6) | (u[3] & 0x3F);
  }
  (*i)++; return u[0];
}

// Decodifica &amp; &quot; &#39; &#x27; &nbsp; ... (en el mismo búfer)
static inline void decodificarEntidades(char* s) {
  char* r = s; char* w = s;
  while (*r) {
    if (*r == '&') {
      const char* fin = strchr(r, ';');
      if (fin && fin - r <= 9) {
        uint32_t cp = 0; bool ok = true;
        size_t L = fin - r - 1; const char* e = r + 1;
        if (L >= 2 && e[0] == '#') {
          cp = (e[1] == 'x' || e[1] == 'X') ? strtoul(e + 2, NULL, 16) : strtoul(e + 1, NULL, 10);
        } else if (L == 3 && !strncmp(e, "amp", 3)) cp = '&';
        else if (L == 4 && !strncmp(e, "quot", 4)) cp = '"';
        else if (L == 4 && !strncmp(e, "apos", 4)) cp = '\'';
        else if (L == 2 && !strncmp(e, "lt", 2)) cp = '<';
        else if (L == 2 && !strncmp(e, "gt", 2)) cp = '>';
        else if (L == 4 && !strncmp(e, "nbsp", 4)) cp = ' ';
        else if (L == 6 && !strncmp(e + 1, "acute", 5)) {          // &aacute; &Eacute; ...
          const char* v = "aAeEiIoOuU"; const uint32_t c2[] = {0xE1,0xC1,0xE9,0xC9,0xED,0xCD,0xF3,0xD3,0xFA,0xDA};
          const char* x = strchr(v, e[0]); if (x && e[0]) cp = c2[x - v]; else ok = false;
        }
        else if (L == 6 && !strncmp(e + 1, "tilde", 5) && (e[0] == 'n' || e[0] == 'N')) cp = e[0] == 'n' ? 0xF1 : 0xD1;
        else ok = false;
        if (ok && cp) { char t[4]; int n = utf8Codificar(cp, t); memcpy(w, t, n); w += n; r = (char*)fin + 1; continue; }
      }
    }
    *w++ = *r++;
  }
  *w = 0;
}

// Deja solo lo que las fuentes pueden dibujar y quita espacios dobles.
static inline void sanearTexto(char* s) {
  char out[512]; size_t i = 0, k = 0, L = strlen(s);
  bool espAnt = true;
  while (i < L && k < sizeof(out) - 5) {
    uint32_t cp = utf8Leer(s, &i);
    const char* rep = NULL;
    switch (cp) {
      case 0x2018: case 0x2019: case 0x201A: case 0x2032: rep = "'"; break;
      case 0x201C: case 0x201D: case 0x201E: case 0x00AB: case 0x00BB: rep = "\""; break;
      case 0x2013: case 0x2014: case 0x2212: rep = "-"; break;
      case 0x2026: rep = "..."; break;
      case 0x20AC: rep = "EUR"; break;
      case 0x2022: case 0x00B7: rep = "-"; break;
      case 0x00A0: case '\t': case '\r': case '\n': rep = " "; break;
      default: break;
    }
    if (rep) {
      for (const char* p = rep; *p && k < sizeof(out) - 2; p++) {
        if (*p == ' ' && espAnt) continue;
        out[k++] = *p; espAnt = (*p == ' ');
      }
      continue;
    }
    if (cp < 0x20 || (cp >= 0x7F && cp < 0xA0) || cp > 0xFF) continue;   // emojis y demás: fuera
    if (cp == ' ' && espAnt) continue;
    k += utf8Codificar(cp, out + k);
    espAnt = (cp == ' ');
  }
  while (k > 0 && out[k - 1] == ' ') k--;
  out[k] = 0;
  strcpy(s, out);
}

// Recorta a un máximo de bytes sin partir un carácter UTF-8.
static inline void recortarUtf8(char* s, size_t maxBytes) {
  size_t L = strlen(s);
  if (L <= maxBytes) return;
  size_t c = maxBytes;
  while (c > 0 && ((unsigned char)s[c] & 0xC0) == 0x80) c--;
  s[c] = 0;
}

// "Titular largo - El Tiempo"  ->  titulo="Titular largo", fuente="El Tiempo"
static inline void separarFuente(char* titulo, char* fuente, size_t nf) {
  fuente[0] = 0;
  char* p = NULL; char* q = titulo;
  while ((q = strstr(q, " - ")) != NULL) { p = q; q += 3; }
  if (p && strlen(p + 3) <= 40) { snprintf(fuente, nf, "%s", p + 3); *p = 0; }
}

// Codifica una consulta para URL (UTF-8 -> %XX, espacio -> +)
// 1.4 (20-dic): qué sonido lleva un gol, según el equipo del título "¡GOL de X!".
// 0 = gol del América (o cualquier otro que no sea de colombianos), 1 = Bayern, 2 = triunfo colombiano.
// La placa no sabe quién anotó (ESPN solo da el marcador): los clubes de colombianos suenan como triunfo.
static inline int sonidoDeGol(const char* titulo) {
  if (!titulo) return 0;
  if (strstr(titulo, "Bayern")) return 1;
  if (strstr(titulo, "América") || strstr(titulo, "America")) return 0;
  return 2;
}

// 1.4: un tema puede traer su propia ventana de tiempo de Google Noticias (when:7d, when:1d...)
static inline bool temaConVentana(const char* q) { return q && strstr(q, "when:") != nullptr; }

static inline void codificarUrl(const char* in, char* out, size_t n) {
  static const char* hx = "0123456789ABCDEF";
  size_t k = 0;
  for (const unsigned char* p = (const unsigned char*)in; *p && k + 4 < n; p++) {
    unsigned char c = *p;
    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~' || c == ':') out[k++] = (char)c;
    else if (c == ' ') out[k++] = '+';
    else { out[k++] = '%'; out[k++] = hx[c >> 4]; out[k++] = hx[c & 15]; }
  }
  out[k] = 0;
}

// ---------------------------------------------------------------------
// Lector de RSS en flujo: recibe carácter por carácter y guarda los
// <title> de cada <item>. No necesita el archivo completo en RAM.
// ---------------------------------------------------------------------
struct LectorRSS {
  char ventana[12]; int nv;
  bool enItem, enTitulo;
  char buf[400]; int nb;
  int encontrados;
  void reiniciar() { nv = 0; enItem = enTitulo = false; nb = 0; encontrados = 0; memset(ventana, 0, sizeof(ventana)); }
  bool termina(const char* t) const {
    int L = (int)strlen(t); if (nv < L) return false;
    return memcmp(ventana + nv - L, t, L) == 0;
  }
  // Devuelve true cuando terminó un título; queda en buf (ya limpio).
  bool alimentar(char c) {
    if (nv == (int)sizeof(ventana) - 1) { memmove(ventana, ventana + 1, nv - 1); nv--; }
    ventana[nv++] = c; ventana[nv] = 0;
    if (enTitulo) {
      if (nb < (int)sizeof(buf) - 1) buf[nb++] = c;
      if (termina("</title>")) {
        nb -= 8; if (nb < 0) nb = 0; buf[nb] = 0;
        enTitulo = false;
        char* t = buf;                               // quitar CDATA si viene
        if (!strncmp(t, "<![CDATA[", 9)) { t += 9; char* f = strstr(t, "]]>"); if (f) *f = 0; memmove(buf, t, strlen(t) + 1); }
        decodificarEntidades(buf);
        sanearTexto(buf);
        encontrados++;
        return buf[0] != 0;
      }
      return false;
    }
    if (termina("<item>")) enItem = true;
    else if (termina("</item>")) enItem = false;
    else if (enItem && termina("<title>")) { enTitulo = true; nb = 0; }
    return false;
  }
};

// 2.0.46 (29-dic, pedido suyo por llamada: las últimas actualizaciones, 5 en config.h): del historial de
// arranques ("#n vX.Y.Z núcleo ..." una por línea, la más vieja arriba) quedan solo las líneas donde cambió la
// versión (cada actualización), las últimas "cuantas", y además el arranque más reciente.
static inline std::string versionDeLinea(const std::string& l) {
  size_t a = l.find(" v"); if (a == std::string::npos) return ""; size_t b = l.find(' ', a + 2);
  return l.substr(a + 2, b == std::string::npos ? std::string::npos : b - a - 2);
}
static inline std::string recortarHistorial(const std::string& t, int cuantas) {
  std::vector<std::string> lin; size_t i = 0;
  while (i < t.size()) { size_t f = t.find('\n', i); if (f == std::string::npos) f = t.size(); if (f > i) lin.push_back(t.substr(i, f - i)); i = f + 1; }
  std::vector<int> act; std::string prev;
  for (int k = 0; k < (int)lin.size(); k++) { std::string v = versionDeLinea(lin[k]); if (k == 0 || v != prev) act.push_back(k); prev = v; }
  std::string o; int desde = (int)act.size() > cuantas ? (int)act.size() - cuantas : 0;
  for (int j = desde; j < (int)act.size(); j++) o += lin[act[j]] + "\n";
  if (!lin.empty() && (act.empty() || act.back() != (int)lin.size() - 1)) o += lin.back() + "\n";
  return o;
}

// 2.0.43 (28-dic, pedido suyo: las noticias parecían fijas): lee cada noticia del RSS con su fecha
// (pubDate), para escoger la más nueva que todavía no ha salido. alimentar() da true al cerrar cada <item>.
static inline long long segRss(const char* f) {          // "Sun, 28 Dec 2026 14:05:00 GMT" -> segundos UTC
  static const char* const M[12] = {"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
  const char* c = strchr(f, ','); c = c ? c + 1 : f; char mes[4] = ""; int d = 0, a = 0, h = 0, mi = 0, s = 0;
  if (sscanf(c, "%d %3s %d %d:%d:%d", &d, mes, &a, &h, &mi, &s) < 3) return 0;
  int m = 0; for (int i = 0; i < 12; i++) if (!strcmp(mes, M[i])) m = i + 1;
  if (!m || a < 2000) return 0;
  int y = a - (m <= 2); long era = y / 400; long yoe = y - era * 400; long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy; long dias = era * 146097 + doe - 719468;
  return (long long)dias * 86400 + h * 3600 + mi * 60 + s;
}
struct LectorItems {
  char ventana[12]; int nv; bool enItem; uint8_t campo;   // campo: 0 nada, 1 título, 2 fecha
  char tit[400]; int nt; char fecha[40]; int nf; long long seg;
  void reiniciar() { nv = 0; enItem = false; campo = 0; nt = nf = 0; tit[0] = fecha[0] = 0; seg = 0; memset(ventana, 0, sizeof(ventana)); }
  bool termina(const char* t) const { int L = (int)strlen(t); return nv >= L && memcmp(ventana + nv - L, t, L) == 0; }
  bool alimentar(char c) {
    if (nv == (int)sizeof(ventana) - 1) { memmove(ventana, ventana + 1, nv - 1); nv--; }
    ventana[nv++] = c; ventana[nv] = 0;
    if (campo == 1) {
      if (nt < (int)sizeof(tit) - 1) tit[nt++] = c;
      if (termina("</title>")) { nt -= 8; if (nt < 0) nt = 0; tit[nt] = 0; campo = 0;
        char* t = tit; if (!strncmp(t, "<![CDATA[", 9)) { t += 9; char* f = strstr(t, "]]>"); if (f) *f = 0; memmove(tit, t, strlen(t) + 1); }
        decodificarEntidades(tit); sanearTexto(tit); }
      return false;
    }
    if (campo == 2) {
      if (nf < (int)sizeof(fecha) - 1) fecha[nf++] = c;
      if (termina("</pubDate>")) { nf -= 10; if (nf < 0) nf = 0; fecha[nf] = 0; campo = 0; seg = segRss(fecha); }
      return false;
    }
    if (termina("<item>")) { enItem = true; tit[0] = fecha[0] = 0; nt = nf = 0; seg = 0; }
    else if (enItem && termina("</item>")) { enItem = false; return tit[0] != 0; }
    else if (enItem && termina("<title>")) { campo = 1; nt = 0; }
    else if (enItem && termina("<pubDate>")) { campo = 2; nf = 0; }
    return false;
  }
};
// ¿El titular es del América de Cali? (para su tema y sus fichajes: nada de otros equipos)
static inline bool esDelAmerica(const char* t) {
  return strstr(t, "América") || strstr(t, "AMÉRICA") || strstr(t, "America de Cali") || strstr(t, "Escarlata") || strstr(t, "escarlata");
}

// ---------------------------------------------------------------------
// Partición de texto en líneas (ancho medido por una función externa)
// ---------------------------------------------------------------------
typedef int (*MedirAncho)(const char*);
// Rellena hasta maxLineas líneas de 'texto' que quepan en 'ancho'.
// Si sobra texto, la última línea termina en "...". Devuelve nº de líneas.
static inline int partirLineas(const char* texto, int ancho, MedirAncho medir,
                               char lineas[][96], int maxLineas) {
  int n = 0; const char* p = texto;
  while (*p && n < maxLineas) {
    while (*p == ' ') p++;
    char linea[96] = ""; int L = 0; const char* ultimoCorte = NULL; int Lcorte = 0;
    const char* q = p;
    while (*q) {
      // avanzar un carácter UTF-8
      size_t i = 0; utf8Leer(q, &i);
      if (L + (int)i >= 95) break;
      char prueba[96]; memcpy(prueba, linea, L); memcpy(prueba + L, q, i); prueba[L + i] = 0;
      if (medir(prueba) > ancho) break;
      memcpy(linea + L, q, i); L += (int)i; linea[L] = 0;
      q += i;
      if (*q == ' ' || *q == 0) { ultimoCorte = q; Lcorte = L; }
    }
    if (*q && ultimoCorte && ultimoCorte > p) { q = ultimoCorte; L = Lcorte; linea[L] = 0; }
    if (q == p) break;                             // no cabe ni un carácter
    bool ultima = (n == maxLineas - 1);
    if (ultima && *q) {                            // queda texto: poner "..."
      while (L > 0) {
        char prueba[100]; snprintf(prueba, sizeof(prueba), "%.*s...", L, linea);
        if (medir(prueba) <= ancho) { snprintf(linea, sizeof(linea), "%.95s", prueba); break; }
        L--; while (L > 0 && ((unsigned char)linea[L] & 0xC0) == 0x80) L--;
      }
    }
    snprintf(lineas[n++], 96, "%s", linea);
    p = q;
  }
  return n;
}

// 1.8 (en logica.h desde la 1.9.1): un indicador de un grupo (nombre, precio, variación y valor)
// 2.0: pct = variación del día en % (NAN si no hay); interes = de los que siempre se detienen y parpadean
struct ItemInd { char nom[48], val[24], var[16]; float num; float pct = NAN; bool interes = false; };
// 2.0: los indicadores que no son de su interés salen solo si cambian más del umbral (5 % de fábrica)
static inline bool cambioBrusco(float pct, float umbral) { return !isnan(pct) && fabs(pct) > umbral; }

// ---------------------------------------------------------------------
// Tiempo (códigos WMO de Open-Meteo)
// ---------------------------------------------------------------------
enum TipoCielo { CIELO_DESPEJADO, CIELO_PARCIAL, CIELO_NUBLADO, CIELO_NIEBLA, CIELO_LLOVIZNA, CIELO_LLUVIA, CIELO_TORMENTA, CIELO_OTRO };
static inline TipoCielo tipoCielo(int c) {
  if (c == 0 || c == 1) return CIELO_DESPEJADO;
  if (c == 2) return CIELO_PARCIAL;
  if (c == 3) return CIELO_NUBLADO;
  if (c == 45 || c == 48) return CIELO_NIEBLA;
  if (c >= 51 && c <= 57) return CIELO_LLOVIZNA;
  if ((c >= 61 && c <= 67) || (c >= 80 && c <= 82)) return CIELO_LLUVIA;
  if (c >= 95 && c <= 99) return CIELO_TORMENTA;
  return CIELO_OTRO;
}
static inline const char* textoCielo(int c) {
  switch (c) {
    case 0: return "Despejado";
    case 1: return "Casi despejado";
    case 2: return "Parcial nublado";
    case 3: return "Nublado";
    case 45: case 48: return "Niebla";
    case 51: return "Llovizna débil";
    case 53: return "Llovizna";
    case 55: return "Llovizna fuerte";
    case 56: case 57: return "Llovizna helada";
    case 61: return "Lluvia débil";
    case 63: return "Lluvia";
    case 65: return "Lluvia fuerte";
    case 66: case 67: return "Lluvia helada";
    case 71: case 73: case 75: case 77: return "Nieve";
    case 80: return "Chubascos";
    case 81: return "Chubascos fuertes";
    case 82: return "Aguacero";
    case 85: case 86: return "Chubasco de nieve";
    case 95: return "Tormenta eléctrica";
    case 96: case 99: return "Tormenta y granizo";
    default: return "--";
  }
}
static inline const char* puntoCardinal(double grados) {
  static const char* const P[8] = {"N", "NE", "E", "SE", "S", "SO", "O", "NO"};
  if (isnan(grados)) return "--";
  int i = (int)floor(fmod(grados + 22.5 + 360.0, 360.0) / 45.0);
  return P[i & 7];
}
static inline const char* nivelUV(double uv) {
  if (isnan(uv)) return "--";
  if (uv < 3) return "Bajo";
  if (uv < 6) return "Moderado";
  if (uv < 8) return "Alto";
  if (uv < 11) return "Muy alto";
  return "Extremo";
}
// Tendencia de presión en 3 h (hPa): criterio de barómetro de mano
static inline const char* tendenciaPresion(double delta3h) {
  if (isnan(delta3h)) return "--";
  if (delta3h <= -1.0) return "baja";
  if (delta3h >= 1.0) return "sube";
  return "estable";
}

// ---------------------------------------------------------------------
// Luna: edad media sobre la luna nueva del 6-ene-2000 18:14 UTC.
// Error típico menor de medio día: suficiente para el calendario de campo.
// ---------------------------------------------------------------------
#define MES_SINODICO 29.530588853
static inline double edadLuna(long long segUTC) {
  double jd = segUTC / 86400.0 + 2440587.5;
  double e = fmod(jd - 2451550.09765, MES_SINODICO);
  if (e < 0) e += MES_SINODICO;
  return e;                                    // días: 0 = nueva, 14,77 = llena
}
static inline double iluminacionLuna(double edad) { return (1.0 - cos(2.0 * PI_L * edad / MES_SINODICO)) / 2.0; }
// 0 nueva, 1 creciente, 2 cuarto creciente, 3 gibosa creciente, 4 llena, 5 gibosa menguante, 6 cuarto menguante, 7 menguante
static inline int faseLuna(double edad) { return (int)floor(edad / MES_SINODICO * 8.0 + 0.5) & 7; }
static inline const char* nombreFase(int f) {
  static const char* const N[8] = {"Luna nueva", "Luna creciente", "Cuarto creciente", "Gibosa creciente",
                                   "Luna llena", "Gibosa menguante", "Cuarto menguante", "Luna menguante"};
  return N[f & 7];
}
static inline double diasHasta(double edad, double objetivo) {
  double d = objetivo - edad; if (d <= 0.05) d += MES_SINODICO; return d;
}
// Periodo grande: creciente (nueva -> llena) o menguante (llena -> nueva)
static inline bool lunaCrece(double edad) { return edad < MES_SINODICO / 2.0; }
// Puja (mareas vivas, cerca de nueva y llena) o quiebra (mareas muertas, cuartos)
static inline const char* pujaOQuiebra(double edad) {
  double d = fmod(edad, MES_SINODICO / 2.0);          // 0..14,77 desde nueva o llena
  if (d <= 3.0 || d >= MES_SINODICO / 2.0 - 2.0) return "Puja (aguaje)";
  if (fabs(d - MES_SINODICO / 4.0) <= 2.5) return "Quiebra";
  return "Entre puja y quiebra";
}

// Guía de campo según el saber tradicional campesino y de pescadores
// del Pacífico. NO es un dato científico; se muestra como tradición.
struct GuiaCampo { const char* sembrar; const char* podar; const char* cosechar; const char* pescar; const char* cacao; };
static inline GuiaCampo guiaTradicional(double edad) {
  GuiaCampo g;
  int f = faseLuna(edad);
  if (f == 0) {
    g.sembrar = "Descanso: preparar tierra y abonar";
    g.podar = "Limpiar maleza, no podar";
    g.cosechar = "No es buen momento";
    g.cacao = "Abonar y desyerbar; no cosechar";
  } else if (f <= 3) {
    g.sembrar = "Lo que da fruto arriba: maíz, fríjol, hojas";
    g.podar = "Evitar: la savia sube";
    g.cosechar = "Hojas y hierbas frescas";
    g.cacao = "Injertar y sembrar plántulas; no podar";
  } else if (f == 4) {
    g.sembrar = "Frutales; trasplantes";
    g.podar = "No podar: el árbol sangra";
    g.cosechar = "Frutas para comer ya";
    g.cacao = "Cosechar mazorcas maduras";
  } else {
    g.sembrar = "Raíces: yuca, papa china, ñame";
    g.podar = "Buen momento: cacao y frutales";
    g.cosechar = "Granos y madera para guardar";
    g.cacao = "Podar, quitar chupones y desyerbar";
  }
  double d = fmod(edad, MES_SINODICO / 2.0);
  g.pescar = (d <= 3.0 || d >= MES_SINODICO / 2.0 - 2.0) ? "Puja: más movimiento, buena pesca"
                                                          : "Quiebra: agua quieta, pesca floja";
  return g;
}

// ---------------------------------------------------------------------
// Mareas: busca pleamar y bajamar en la serie horaria de nivel del mar
// e interpola con una parábola para afinar hora y altura.
// ---------------------------------------------------------------------
struct Extremo { long long seg; float altura; bool alta; };
static inline int buscarExtremos(const float* h, int n, long long segInicio,
                                 Extremo* out, int maxOut) {
  int k = 0;
  for (int i = 1; i < n - 1 && k < maxOut; i++) {
    if (isnan(h[i - 1]) || isnan(h[i]) || isnan(h[i + 1])) continue;
    bool maximo = h[i] >= h[i - 1] && h[i] > h[i + 1];
    bool minimo = h[i] <= h[i - 1] && h[i] < h[i + 1];
    if (!maximo && !minimo) continue;
    double a = h[i - 1], b = h[i], c = h[i + 1];
    double den = a - 2 * b + c;
    double dx = (fabs(den) > 1e-9) ? 0.5 * (a - c) / den : 0.0;   // en horas, -0,5..0,5
    if (dx > 0.5) dx = 0.5;
    if (dx < -0.5) dx = -0.5;
    double y = b - 0.25 * (a - c) * dx;
    out[k].seg = segInicio + (long long)((i + dx) * 3600.0);
    out[k].altura = (float)y;
    out[k].alta = maximo;
    k++;
  }
  return k;
}

// ---------------------------------------------------------------------
// Sismos (USGS formato texto):
// EventID|Time|Lat|Lon|Depth/km|Author|Catalog|Contributor|ContribID|MagType|Mag|MagAuthor|Lugar
// ---------------------------------------------------------------------
struct Sismo {
  char id[24]; long long segUTC; float lat, lon, prof, mag; char lugar[64];
  float distKm; const char* rumbo;
};
static inline double distanciaKm(double la1, double lo1, double la2, double lo2) {
  const double R = 6371.0, k = PI_L / 180.0;
  double dla = (la2 - la1) * k, dlo = (lo2 - lo1) * k;
  double a = sin(dla / 2) * sin(dla / 2) + cos(la1 * k) * cos(la2 * k) * sin(dlo / 2) * sin(dlo / 2);
  return 2 * R * atan2(sqrt(a), sqrt(1 - a));
}
static inline double rumboGrados(double la1, double lo1, double la2, double lo2) {
  const double k = PI_L / 180.0;
  double y = sin((lo2 - lo1) * k) * cos(la2 * k);
  double x = cos(la1 * k) * sin(la2 * k) - sin(la1 * k) * cos(la2 * k) * cos((lo2 - lo1) * k);
  return fmod(atan2(y, x) / k + 360.0, 360.0);
}
// "60 km W of Pizarro, Colombia" -> "Pizarro, Colombia"
static inline void lugarEnEspanol(const char* en, char* out, size_t n) {
  const char* p = strstr(en, " of ");
  const char* base = p ? p + 4 : en;
  snprintf(out, n, "%.63s", base);
  // traducciones frecuentes de la región
  const char* pares[][2] = {{"near the coast of ", "costa de "}, {"off the coast of ", "frente a "},
                            {"Ecuador", "Ecuador"}, {"Peru", "Perú"}, {"Panama", "Panamá"}};
  for (auto& pr : pares) {
    char* q = strstr(out, pr[0]);
    if (q) { char tmp[96]; snprintf(tmp, sizeof(tmp), "%.*s%s%s", (int)(q - out), out, pr[1], q + strlen(pr[0])); snprintf(out, n, "%s", tmp); }
  }
}
static inline bool leerLineaSismo(char* linea, Sismo& s, double latRef, double lonRef) {
  if (linea[0] == '#' || !linea[0]) return false;
  char* campos[13]; int nc = 0; char* p = linea;
  campos[nc++] = p;
  while (*p && nc < 13) { if (*p == '|') { *p = 0; campos[nc++] = p + 1; } p++; }
  if (nc < 13) return false;
  snprintf(s.id, sizeof(s.id), "%s", campos[0]);
  s.segUTC = isoASegundos(campos[1]);
  s.lat = (float)atof(campos[2]); s.lon = (float)atof(campos[3]);
  s.prof = (float)atof(campos[4]); s.mag = (float)atof(campos[10]);
  char lugar[96]; snprintf(lugar, sizeof(lugar), "%s", campos[12]);
  char* fin = lugar + strlen(lugar); while (fin > lugar && (fin[-1] == '\r' || fin[-1] == '\n' || fin[-1] == ' ')) *--fin = 0;
  lugarEnEspanol(lugar, s.lugar, sizeof(s.lugar));
  sanearTexto(s.lugar);
  s.distKm = (float)distanciaKm(latRef, lonRef, s.lat, s.lon);
  s.rumbo = puntoCardinal(rumboGrados(latRef, lonRef, s.lat, s.lon));
  return true;
}
// 2.0: para ordenar los sismos por cuánto se pudieron sentir en Tumaco: los más fuertes y cercanos
// primero. Forma de una atenuación de intensidad (Mercalli aproximada) con la distancia al foco
// R = raíz(distancia² + profundidad²). Solo sirve para ordenar: no es la intensidad real.
static inline double pesoSismo(double mag, double distKm, double profKm) {
  double r = sqrt(distKm * distKm + profKm * profKm); if (r < 10) r = 10;
  return 1.5 * mag - 3.0 * log10(r);
}
// 2.0: ¿el sismo es de hoy o de ayer? (días de Colombia, UTC-5)
static inline bool deHoyOAyer(long long ahoraUTC, long long segUTC) {
  long long d1 = (ahoraUTC - 5 * 3600) / 86400, d2 = (segUTC - 5 * 3600) / 86400;
  return d2 == d1 || d2 == d1 - 1;
}
// 2.0: mete un sismo en la lista de los 5 más fuertes y cercanos (sin repetir el mismo id)
static inline void meterSismo(Sismo* lista, int& n, int maxN, const Sismo& s) {
  for (int i = 0; i < n; i++) if (!strcmp(lista[i].id, s.id)) return;
  double p = pesoSismo(s.mag, s.distKm, s.prof);
  int pos = n; while (pos > 0 && pesoSismo(lista[pos - 1].mag, lista[pos - 1].distKm, lista[pos - 1].prof) < p) pos--;
  if (pos >= maxN) return;
  int fin = n < maxN ? n : maxN - 1;
  for (int i = fin; i > pos; i--) lista[i] = lista[i - 1];
  lista[pos] = s; if (n < maxN) n++;
}
// "hace 5 min", "hace 3 h", "hace 2 d"
static inline void haceCuanto(long long ahora, long long antes, char* out, size_t n) {
  long long d = ahora - antes; if (d < 0) d = 0;
  if (d < 3600) snprintf(out, n, "hace %d min", (int)(d / 60));
  else if (d < 86400) snprintf(out, n, "hace %d h", (int)(d / 3600));
  else snprintf(out, n, "hace %d d", (int)(d / 86400));
}

// ---------------------------------------------------------------------
// Respaldo del clima (MET Norway): símbolo -> código WMO como Open-Meteo
// "partlycloudy_day" -> 2 ; "heavyrainshowersandthunder_night" -> 95
// ---------------------------------------------------------------------
static inline int codigoMet(const char* sim) {
  if (!sim || !sim[0]) return -1;
  char b[48]; snprintf(b, sizeof(b), "%s", sim);
  char* u = strchr(b, '_'); if (u) *u = 0;               // quita _day, _night, _polartwilight
  if (strstr(b, "thunder")) return 95;
  struct Par { const char* s; int c; };
  static const Par T[] = {
    {"clearsky", 0}, {"fair", 1}, {"partlycloudy", 2}, {"cloudy", 3}, {"fog", 45},
    {"lightrainshowers", 80}, {"rainshowers", 81}, {"heavyrainshowers", 82},
    {"lightrain", 61}, {"rain", 63}, {"heavyrain", 65},
    {"lightsleetshowers", 80}, {"sleetshowers", 81}, {"heavysleetshowers", 82},
    {"lightsleet", 66}, {"sleet", 66}, {"heavysleet", 67},
    {"lightsnowshowers", 85}, {"snowshowers", 85}, {"heavysnowshowers", 86},
    {"lightsnow", 71}, {"snow", 73}, {"heavysnow", 75},
  };
  for (const Par& p : T) if (!strcmp(b, p.s)) return p.c;
  return -1;
}
// -1 = el símbolo no lo dice (nubes y lluvia no traen _day/_night)
static inline int esDiaMet(const char* sim) {
  if (!sim) return -1;
  if (strstr(sim, "_night")) return 0;
  if (strstr(sim, "_day")) return 1;
  return -1;
}
// Sensación térmica de Steadman (la misma idea que usa Open-Meteo):
// T en °C, humedad en %, viento en m/s
static inline float sensacionTermica(float t, float hum, float vientoMs) {
  if (isnan(t) || isnan(hum)) return t;
  if (isnan(vientoMs)) vientoMs = 0;
  double e = hum / 100.0 * 6.105 * exp(17.27 * t / (237.7 + t));     // presión de vapor, hPa
  return (float)(t + 0.33 * e - 0.70 * vientoMs - 4.00);
}
// Salida y puesta del sol (fórmulas de la NOAA), en minutos desde la
// medianoche UTC del día. Sirve cuando el respaldo no trae esos datos.
static inline void solMinutosUTC(int diaDelAnio, double lat, double lon, double* salida, double* puesta) {
  double g = 2.0 * PI_L / 365.0 * (diaDelAnio - 1);
  double eq = 229.18 * (0.000075 + 0.001868 * cos(g) - 0.032077 * sin(g) - 0.014615 * cos(2 * g) - 0.040849 * sin(2 * g));
  double dec = 0.006918 - 0.399912 * cos(g) + 0.070257 * sin(g) - 0.006758 * cos(2 * g) + 0.000907 * sin(2 * g)
             - 0.002697 * cos(3 * g) + 0.00148 * sin(3 * g);
  double la = lat * PI_L / 180.0;
  double x = cos(90.833 * PI_L / 180.0) / (cos(la) * cos(dec)) - tan(la) * tan(dec);
  if (x > 1) x = 1;
  if (x < -1) x = -1;
  double ha = acos(x) * 180.0 / PI_L;
  *salida = 720.0 - 4.0 * (lon + ha) - eq;
  *puesta = 720.0 - 4.0 * (lon - ha) - eq;
}
static inline int diaDelAnio(long long seg) {            // 1..366
  long dias = (long)(seg >= 0 ? seg / 86400 : (seg - 86399) / 86400);
  long z = dias + 719468; long era = (z >= 0 ? z : z - 146096) / 146097;
  unsigned doe = (unsigned)(z - era * 146097);
  unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  long y = (long)yoe + era * 400;
  unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  unsigned mp = (5 * doy + 2) / 153, m = mp < 10 ? mp + 3 : mp - 9;
  if (m <= 2) y++;
  return (int)(dias - diasDesdeCivil((int)y, 1, 1) + 1);
}
static inline void minutosAHora(double minLocal, char* out, size_t n) {
  int m = (int)floor(minLocal + 0.5); m = ((m % 1440) + 1440) % 1440;
  snprintf(out, n, "%02d:%02d", m / 60, m % 60);
}

// Resumen por día a partir de una serie de horas (para el respaldo):
// máxima, mínima, lluvia sumada y el cielo de la hora más cercana al mediodía.
struct AcumDias {
  int n = 0; long long dia[5]; float max[5], min[5], mm[5]; int cod[5], dist[5];
  long long hoy = 0;
  void reiniciar(long long hoyLocal) { n = 0; hoy = hoyLocal / 86400 * 86400; }
  void agregar(long long segLocal, float temp, float lluviaMm, int codigo) {
    long long d = (segLocal >= 0 ? segLocal / 86400 : (segLocal - 86399) / 86400) * 86400;
    if (d < hoy) return;
    int k = -1;
    for (int i = 0; i < n; i++) if (dia[i] == d) { k = i; break; }
    if (k < 0) {
      if (n >= 5) return;
      k = n++; dia[k] = d; max[k] = -1000; min[k] = 1000; mm[k] = 0; cod[k] = -1; dist[k] = 99;
    }
    if (!isnan(temp)) { if (temp > max[k]) max[k] = temp; if (temp < min[k]) min[k] = temp; }
    if (!isnan(lluviaMm) && lluviaMm > 0) mm[k] += lluviaMm;
    int h = (int)((segLocal - d) / 3600), dd = h > 12 ? h - 12 : 12 - h;
    if (codigo >= 0 && dd < dist[k]) { dist[k] = dd; cod[k] = codigo; }
  }
  float maxima(int k) const { return max[k] < -999 ? NAN : max[k]; }
  float minima(int k) const { return min[k] > 999 ? NAN : min[k]; }
};

// ¿El dato de una fuente ya está viejo? (para marcar la hora en pantalla)
static inline bool datoViejo(long long ahora, long long cuando, int maxMin) {
  return ahora > 0 && cuando > 0 && ahora - cuando > (long long)maxMin * 60;
}

// =====================================================================
//  Versión 1.3: tendencias, gráfico, alertas (todo puro, se prueba en el PC)
// =====================================================================

// ---------- Tendencia: flecha que sube o baja ----------
#define TEND_NADA 2                        // sin dato para comparar: no se dibuja nada
static inline int tendencia(double actual, double previo, double umbralPct = 0.05) {
  if (isnan(actual) || isnan(previo) || previo == 0) return TEND_NADA;
  double p = (actual - previo) / fabs(previo) * 100.0;
  return p > umbralPct ? 1 : (p < -umbralPct ? -1 : 0);
}
static inline int tendenciaVar(double varPct, double umbralPct = 0.05) {
  if (isnan(varPct)) return TEND_NADA;
  return varPct > umbralPct ? 1 : (varPct < -umbralPct ? -1 : 0);
}

// ---------- Referencia del día anterior ----------
// Para lo que la fuente no trae "cierre anterior" (monedas, oro, plata,
// platino), el tablero recuerda el último valor visto de cada día. Al
// cambiar de día ese valor pasa a ser "ayer". Se guarda en la memoria de
// la placa para que la flecha funcione después de un corte de luz.
#define REF_N 16
struct RefDia {
  int32_t dia[REF_N]; float hoy[REF_N]; float ayer[REF_N];
  void limpiar() { for (int i = 0; i < REF_N; i++) { dia[i] = -1; hoy[i] = NAN; ayer[i] = NAN; } }
  // d = número de día local (segundos locales / 86400). Devuelve true si cambió de día.
  bool anotar(int i, int32_t d, float v) {
    if (i < 0 || i >= REF_N || isnan(v) || d < 0) return false;
    bool nuevo = false;
    if (dia[i] != d) {
      if (dia[i] >= 0 && dia[i] < d && !isnan(hoy[i])) ayer[i] = hoy[i];
      dia[i] = d; nuevo = true;
    }
    hoy[i] = v;
    return nuevo;
  }
  int tend(int i, float actual) const { return (i < 0 || i >= REF_N) ? TEND_NADA : tendencia(actual, ayer[i]); }
};

// ---------- Escala de un gráfico de línea ----------
struct Escala { float mn, mx; };
// Busca mínimo y máximo (ignorando NaN), incluye 'extra' (p. ej. el cierre
// anterior) y deja un margen. Devuelve false si hay menos de 2 puntos.
static inline bool escalaSerie(const float* v, int n, float extra, Escala& e) {
  int k = 0; float mn = 1e30f, mx = -1e30f;
  for (int i = 0; i < n; i++) if (!isnan(v[i])) { k++; if (v[i] < mn) mn = v[i]; if (v[i] > mx) mx = v[i]; }
  if (k < 2) return false;
  if (!isnan(extra)) { if (extra < mn) mn = extra; if (extra > mx) mx = extra; }
  float r = mx - mn, c = (mx + mn) / 2;
  if (r < fabs(c) * 0.001f) r = fabs(c) * 0.001f;      // línea casi plana: rango mínimo de 0,1 %
  if (r <= 0) r = 1;
  e.mn = c - r * 0.55f; e.mx = c + r * 0.55f;
  return true;
}
static inline int yEnEscala(float v, const Escala& e, int yArriba, int yAbajo) {
  float f = (v - e.mn) / (e.mx - e.mn);
  if (f < 0) f = 0;
  if (f > 1) f = 1;
  return yAbajo - (int)lroundf(f * (yAbajo - yArriba));
}

// ---------- Marea de puja muy alta ----------
// Índice de la pleamar más alta entre ahora y 'horas' después que supere
// el umbral (metros sobre el nivel medio del modelo), o -1.
static inline int pleamarAlta(const Extremo* m, int n, long long ahora, int horas, float umbral) {
  int mejor = -1;
  for (int i = 0; i < n; i++) {
    if (!m[i].alta || m[i].seg < ahora - 1800 || m[i].seg > ahora + (long long)horas * 3600) continue;
    if (m[i].altura >= umbral && (mejor < 0 || m[i].altura > m[mejor].altura)) mejor = i;
  }
  return mejor;
}

// ---------- Nombres sin tildes ni mayúsculas (para buscar equipos) ----------
static inline void minusculasSinTildes(const char* in, char* out, size_t n) {
  size_t i = 0, k = 0;
  while (in[i] && k + 1 < n) {
    uint32_t cp = utf8Leer(in, &i);
    char c;
    if (cp < 128) c = (char)tolower((int)cp);
    else switch (cp) {
      case 0xE1: case 0xC1: case 0xE0: case 0xC0: case 0xE4: case 0xC4: case 0xE2: case 0xC2: c = 'a'; break;
      case 0xE9: case 0xC9: case 0xE8: case 0xC8: case 0xEB: case 0xCB: case 0xEA: case 0xCA: c = 'e'; break;
      case 0xED: case 0xCD: case 0xEC: case 0xCC: case 0xEF: case 0xCF: c = 'i'; break;
      case 0xF3: case 0xD3: case 0xF2: case 0xD2: case 0xF6: case 0xD6: case 0xF4: case 0xD4: c = 'o'; break;
      case 0xFA: case 0xDA: case 0xF9: case 0xD9: case 0xFC: case 0xDC: case 0xFB: case 0xDB: c = 'u'; break;
      case 0xF1: case 0xD1: c = 'n'; break;
      default: c = '?'; break;
    }
    out[k++] = c;
  }
  out[k] = 0;
}
static inline bool contieneNombre(const char* texto, const char* buscado) {
  char a[96], b[64];
  minusculasSinTildes(texto, a, sizeof(a)); minusculasSinTildes(buscado, b, sizeof(b));
  return b[0] && strstr(a, b) != nullptr;
}

// ---------- Goles: recuerda el marcador de cada partido seguido ----------
#define MAX_SEGUIDOS 6
struct Seguido { char id[16]; int goles; };
struct TablaGoles {
  Seguido s[MAX_SEGUIDOS]; int n = 0, prox = 0;
  // Devuelve cuántos goles nuevos hizo el equipo desde la última lectura.
  // La primera vez que ve un partido solo lo anota (no avisa goles viejos).
  int nuevos(const char* id, int goles) {
    if (goles < 0) return 0;
    for (int i = 0; i < n; i++) if (!strcmp(s[i].id, id)) {
      int d = goles - s[i].goles; s[i].goles = goles; return d > 0 ? d : 0;
    }
    int k = n < MAX_SEGUIDOS ? n++ : (prox++ % MAX_SEGUIDOS);
    snprintf(s[k].id, sizeof(s[k].id), "%s", id); s[k].goles = goles;
    return 0;
  }
};

// ---------- Fórmula 1: ¿qué logró la escudería? ----------
// sesion: 'Q' clasificación, 'S' sprint, 'R' carrera. Devuelve 3 pole,
// 2 podio, 1 entre los 10 primeros, 0 nada que avisar.
static inline int logroF1(char sesion, int pos) {
  if (pos <= 0) return 0;
  if (sesion == 'Q') return pos == 1 ? 3 : 0;
  if (pos <= 3) return 2;
  return pos <= 10 ? 1 : 0;
}

// ---------- Boletines de tsunami (NOAA, PTWC, formato Atom) ----------
struct BoletinTsunami { long long segUTC; float lat, lon; char region[48]; char categoria[16]; };
static inline const char* entreEtiquetas(const char* desde, const char* hasta, const char* abre, const char* cierra,
                                         char* out, size_t n) {
  const char* a = strstr(desde, abre);
  if (!a || (hasta && a >= hasta)) { if (n) out[0] = 0; return nullptr; }
  a += strlen(abre);
  const char* b = strstr(a, cierra);
  if (!b || (hasta && b > hasta)) { if (n) out[0] = 0; return nullptr; }
  size_t L = (size_t)(b - a); if (L >= n) L = n - 1;
  memcpy(out, a, L); out[L] = 0;
  return b;
}
// Lee hasta maxOut entradas. La categoría viene dentro del resumen,
// como "Category: Information" (con o sin etiquetas HTML en medio).
static inline int leerAtomTsunami(const char* xml, BoletinTsunami* out, int maxOut) {
  int k = 0; const char* p = xml;
  while (k < maxOut) {
    const char* e = strstr(p, "<entry");
    if (!e) break;
    const char* f = strstr(e, "</entry>");
    if (!f) break;
    BoletinTsunami& b = out[k];
    char t[64];
    entreEtiquetas(e, f, "<title>", "</title>", b.region, sizeof(b.region));
    for (char* q = b.region; *q; q++) if (q[0] == ' ' && q[1] == ' ') memmove(q, q + 1, strlen(q));   // espacios dobles
    entreEtiquetas(e, f, "<updated>", "</updated>", t, sizeof(t)); b.segUTC = isoASegundos(t);
    entreEtiquetas(e, f, "<geo:lat>", "</geo:lat>", t, sizeof(t)); b.lat = t[0] ? (float)atof(t) : NAN;
    entreEtiquetas(e, f, "<geo:long>", "</geo:long>", t, sizeof(t)); b.lon = t[0] ? (float)atof(t) : NAN;
    b.categoria[0] = 0;
    const char* c = strstr(e, "Category");
    if (c && c < f) {
      c += 8;
      while (c < f && (*c == ':' || *c == ' ' || *c == '<' || *c == '\n' || *c == '\r' || *c == '\t')) {
        if (*c == '<') { const char* g = strchr(c, '>'); if (!g || g > f) break; c = g + 1; } else c++;
      }
      size_t L = 0;
      while (c < f && isalpha((unsigned char)*c) && L + 1 < sizeof(b.categoria)) b.categoria[L++] = *c++;
      b.categoria[L] = 0;
    }
    k++; p = f + 8;
  }
  return k;
}
// 2 = amenaza o alerta (Threat/Warning), 1 = vigilancia o advertencia
// (Watch/Advisory), 0 = solo información o cancelación.
static inline int nivelTsunami(const char* categoria) {
  char c[20]; minusculasSinTildes(categoria, c, sizeof(c));
  if (strstr(c, "warning") || strstr(c, "threat")) return 2;
  if (strstr(c, "watch") || strstr(c, "advisory")) return 1;
  return 0;
}


// ===================== versión 1.3: luz, sonido y noche =====================
// ¿Está la hora (0-23) dentro del silencio de noche? desde=22, hasta=6 -> 22:00 a 5:59.
// desde == hasta = sin silencio.
static inline bool enSilencio(int hora, int desde, int hasta) {
  if (desde == hasta || hora < 0) return false;
  if (desde < hasta) return hora >= desde && hora < hasta;
  return hora >= desde || hora < hasta;                 // cruza la medianoche
}
// Brillo de "respiración" (0..255): sube y baja suave, sin apagarse del todo.
static inline uint8_t brilloRespira(uint32_t ms, uint32_t periodoMs) {
  if (periodoMs == 0) return 255;
  double f = (double)(ms % periodoMs) / periodoMs;       // 0..1
  double s = 0.5 - 0.5 * cos(2.0 * M_PI * f);            // 0..1..0
  return (uint8_t)(20 + 235 * s * s);                    // curva cuadrática: el ojo la ve pareja
}
// Melodías cortas para el zumbador pasivo (frecuencia en Hz, 0 = silencio; duración en ms)
// 1.4: todas entre 2.000 y 4.000 Hz, donde los zumbadores piezo pequeños suenan fuerte
// (su resonancia está cerca de 2.700 a 4.000 Hz); por debajo de 1.000 Hz casi no se oyen.
struct Nota { uint16_t f, ms; };
static const Nota MEL_GOL[]     = {{2093,150},{0,20},{2637,150},{0,20},{3136,150},{0,20},{3951,450}};        // do-mi-sol-si que sube
static const Nota MEL_DOL_SUBE[]= {{2349,200},{0,60},{2794,200},{0,60},{3520,400}};                         // sube
static const Nota MEL_DOL_BAJA[]= {{3520,200},{0,60},{2794,200},{0,60},{2349,400}};                         // al revés
// 1.4: lluvia que imita gotas (pedido de Francisco): pitidos muy cortos a destiempo y en tonos
// agudos distintos (3 a 4,5 kHz), que se espesan y luego se apagan, unos 6 s. Tormenta: gotas y un
// trueno más grave (2,3 a 2,6 kHz, lo más grave que el piezo da con fuerza).
static const Nota MEL_LLUVIA[]  = {{3951,35},{0,260},{4186,35},{0,260},{3951,30},{0,102},{3322,31},{0,216},{3729,35},{0,108},{4186,33},{0,104},{3520,22},{0,143},{3322,32},{0,154},{4500,33},{0,66},{3951,26},{0,205},{4500,18},{0,92},{4186,30},{0,121},{3520,29},{0,99},{3520,28},{0,117},{3136,25},{0,39},{3322,25},{0,71},{3136,29},{0,117},{3729,31},{0,157},{4186,34},{0,114},{4500,33},{0,159},{3000,23},{0,132},{3136,32},{0,131},{4186,32},{0,123},{4500,21},{0,166},{3951,19},{0,120},{3729,27},{0,132},{4500,26},{0,146},{3000,29},{0,83},{4186,31},{0,198},{4435,21},{0,43},{3729,22},{0,111},{3729,34},{0,134},{3136,25},{0,260},{3951,33},{0,83},{4186,30},{0,230},{4500,28},{0,260}};
static const Nota MEL_TORMENTA[]= {{3951,33},{0,260},{3520,30},{0,233},{4186,33},{0,116},{4435,22},{0,232},{3136,35},{0,52},{4500,22},{0,155},{3951,28},{0,111},{3520,24},{0,81},{4186,23},{0,110},{4435,19},{0,171},{3729,23},{0,92},{4500,30},{0,159},{3000,29},{0,61},{3729,22},{0,43},{4435,27},{0,32},{3520,30},{0,86},{3000,18},{0,125},{4435,25},{0,85},{3951,20},{0,79},{3729,18},{0,58},{3000,28},{0,63},{3729,18},{0,192},{3951,18},{0,178},{3520,18},{0,226},{4435,34},{0,115},{3729,34},{0,254},{3136,29},{0,260},{0,150},{2637,700},{0,80},{2349,1100}};
static const Nota MEL_NOTICIA[] = {{3951,120},{0,80},{3951,120},{0,80},{2637,300}};                         // última hora, tres toques
static const Nota MEL_PUJA[]    = {{2637,250},{2349,250},{2637,250},{2349,250}};                            // vaivén de ola
static const Nota MEL_F1[]      = {{2637,100},{0,60},{2637,100},{0,60},{2637,100},{0,60},{3520,500}};       // semáforo de largada
// 1.4 (20-dic): gol del Bayern: un "tadá" grave de dos golpes (sol-do), dos veces. Es distinto
// del gol del América y del tadá agudo que va antes del Himno en los triunfos colombianos.
static const Nota MEL_GOL_BAYERN[] = {{1568,150},{0,50},{2093,600},{0,250},{1568,150},{0,50},{2093,800}};
// 1.4 (20-dic): triunfo colombiano. "Tadá" corto y la primera frase del Himno de la alegría
// (Beethoven, dominio público). Para goles de los clubes de los colombianos y la alerta "COLOMBIA GANA".
static const Nota MEL_COLOMBIA[] = {{3136,120},{0,40},{4186,550},{0,300},
  {2637,360},{0,40},{2637,360},{0,40},{2794,360},{0,40},{3136,360},{0,40},{3136,360},{0,40},{2794,360},{0,40},{2637,360},{0,40},{2349,360},{0,40},
  {2093,360},{0,40},{2093,360},{0,40},{2349,360},{0,40},{2637,360},{0,40},{2637,560},{0,40},{2349,180},{0,20},{2349,800}};
static const Nota MEL_SISMO[]   = {{2093,60},{0,300},{2093,60},{0,300},{2093,60}};                           // 1.4 (20-dic): 3 toques cortos y suaves
// 1.4 (20-dic): escala rápida que sube al encender (comprueba que el zumbador suena)
static const Nota MEL_ARRANQUE[] = {{2093,70},{0,15},{2349,70},{0,15},{2637,70},{0,15},{3136,70},{0,15},{3520,70},{0,15},{4186,200}};
// 1.4 (20-dic): pitido agudo la primera vez que hay Internet después de encender
static const Nota MEL_WIFI_SI[]  = {{4186,150}};
#define N_MEL(m) ((int)(sizeof(m) / sizeof((m)[0])))
static inline uint32_t duracionMelodia(const Nota* m, int n) { uint32_t t = 0; for (int i = 0; i < n; i++) t += m[i].ms; return t; }

// Nivel de alerta de clima según el pronóstico que ya baja el tablero:
// 2 = tormenta eléctrica ahora o en las próximas 3 horas; 1 = lluvia (no llovizna) ahora o en las próximas 2 horas; 0 = nada.
static inline int nivelClimaAlerta(int codAhora, const int* codHoras, int n) {
  if (tipoCielo(codAhora) == CIELO_TORMENTA) return 2;
  for (int i = 0; i < n && i < 3; i++) if (tipoCielo(codHoras[i]) == CIELO_TORMENTA) return 2;
  if (tipoCielo(codAhora) == CIELO_LLUVIA) return 1;
  for (int i = 0; i < n && i < 2; i++) if (tipoCielo(codHoras[i]) == CIELO_LLUVIA) return 1;
  return 0;
}

// 1.4 (20-dic): un sismo del feed del SGC. Sus coordenadas vienen [latitud, longitud, profundidad]
// y la hora UTC como "2026-12-18 10:08". "place" ya viene en español.
static inline bool leerSismoSgc(const char* id, double lat, double lon, double prof, double mag, const char* lugar,
                                const char* utc, double latRef, double lonRef, Sismo& s) {
  if (!id || !id[0] || isnan(lat) || isnan(lon) || isnan(mag)) return false;
  if (fabs(lat) > 90 || fabs(lon) > 180) return false;
  snprintf(s.id, sizeof(s.id), "%s", id);
  s.lat = (float)lat; s.lon = (float)lon; s.prof = isnan(prof) ? 0 : (float)prof; s.mag = (float)mag;
  s.segUTC = isoASegundos(utc); if (!s.segUTC) return false;
  snprintf(s.lugar, sizeof(s.lugar), "%s", lugar ? lugar : ""); sanearTexto(s.lugar);
  s.distKm = (float)distanciaKm(latRef, lonRef, s.lat, s.lon);
  s.rumbo = puntoCardinal(rumboGrados(latRef, lonRef, s.lat, s.lon));
  return true;
}
// 1.4 (20-dic): último y penúltimo valor de una respuesta SDMX-ML del Banco de la República
// (<generic:ObsValue value="9.25"/>; con o sin el prefijo "generic:").
static inline bool ultimosValoresSdmx(const char* xml, float& ult, float& ant) {
  ult = ant = NAN; if (!xml) return false;
  const char* p = xml;
  while ((p = strstr(p, "ObsValue")) != NULL) {
    const char* v = strstr(p, "value=\""); const char* fin = strchr(p, '>');
    p += 8;
    if (!v || (fin && v > fin)) continue;
    float x = (float)atof(v + 7);
    if (x > 0 && x < 100) { ant = ult; ult = x; }
  }
  return !isnan(ult);
}


// =====================================================================
// 1.3 (20-dic-2026): lo que se trajo del tablero
// =====================================================================
// ¿El mercado está quieto? (fin de semana, festivo o antes de abrir): la última cotización tiene
// más de 20 horas. Entonces no se dibuja triangulito, solo "=". La cripto nunca se queda quieta.
static inline bool mercadoQuieto(long long ahora, long long tUlt) {
  return tUlt > 0 && ahora > 1700000000LL && ahora - tUlt > 20LL * 3600;
}
// Variación compuesta de dos cambios en % (p. ej. cacao en dólares y el dólar en pesos)
static inline float varCompuesta(float a, float b) {
  if (isnan(a)) return b;
  if (isnan(b)) return a;
  return ((1.0f + a / 100.0f) * (1.0f + b / 100.0f) - 1.0f) * 100.0f;
}
// Triangulito de un dato escrito a mano (inflación, desempleo): el actual frente al anterior
static inline const char* flecha(float act, float ant) {
  if (isnan(act) || isnan(ant)) return "";
  return act > ant + 0.005f ? "\x1E" : (act < ant - 0.005f ? "\x1F" : "=");
}
// Pesos por una unidad de otra moneda con dos cotizaciones frente al dólar:
// COP por dólar ("COP=X") dividido por esa moneda por dólar ("EUR=X", "MXN=X"...).
static inline float cruceCop(float copPorUsd, float monedaPorUsd) {
  return (copPorUsd > 0 && monedaPorUsd > 0) ? copPorUsd / monedaPorUsd : NAN;
}
// Hora corta de un pronóstico: "6pm" o "18h"
static inline void horaPron(int h, bool h12, char* out, size_t n) {
  if (h < 0) { if (n) out[0] = 0; return; }
  if (h12) snprintf(out, n, "%d%s", h % 12 ? h % 12 : 12, h < 12 ? "am" : "pm");
  else snprintf(out, n, "%dh", h);
}

// =====================================================================
// 2.0 (22-dic-2026): estado del mar en la costa de Nariño (Open-Meteo Marine, no oficial)
// =====================================================================
// Mar de leva: el mar de fondo (olas largas que vienen de lejos) llega alto aunque no haya puja.
// nivelMar: 0 normal, 1 oleaje fuerte, 2 mar de leva.
static inline int nivelMar(float ola, float fondo, float periodo, float olaFuerte, float levaM, float levaFondo, float levaPeriodo) {
  if (!isnan(fondo) && (fondo >= levaM || (!isnan(periodo) && periodo >= levaPeriodo && fondo >= levaFondo))) return 2;
  if (!isnan(ola) && ola >= olaFuerte) return 1;
  return 0;
}

// =====================================================================
// 2.0.8 (23-dic-2026): precio semanal del cacao en la portada de Agronet (MinAgricultura, oficial)
// =====================================================================
// Agronet no tiene un servicio de datos para la placa, pero su portada trae el recuadro
// "15.928 COP/kg Precio Semanal Cacao Diciembre 2026". Este lector recibe la página letra por
// letra, quita las etiquetas HTML y busca un número seguido de "COP/kg" con la palabra "cacao"
// cerca (antes o hasta 80 letras después). También toma el mes que viene después.
// Si Agronet cambia su portada y no lo encuentra, se usa el último precio guardado.
struct LectorCacaoAgronet {
  char ven[400]; int n = 0; bool enTag = false, espacio = false;
  float candidato = NAN; int falta = 0;              // letras que faltan por mirar después de "COP/kg"
  bool listo = false; float precio = NAN; char mes[4] = ""; int buscandoMes = 0; char trasMes[96]; int nt = 0;
  static char minus(char c) { return (c >= 'A' && c <= 'Z') ? c + 32 : c; }
  bool terminaEn(const char* s) const { int k = strlen(s); if (n < k) return false; for (int i = 0; i < k; i++) if (minus(ven[n - k + i]) != minus(s[i])) return false; return true; }
  bool contiene(const char* s, int desde) const {
    int k = strlen(s); for (int i = desde < 0 ? 0 : desde; i + k <= n; i++) { int j = 0; while (j < k && minus(ven[i + j]) == minus(s[j])) j++; if (j == k) return true; } return false; }
  float numeroAntes(int fin) const {                 // número (con puntos de miles) justo antes de ven[fin]
    int i = fin - 1; while (i >= 0 && (ven[i] == ' ' || ven[i] == '$')) i--;
    if (i >= 2 && minus(ven[i]) == 'p' && minus(ven[i - 1]) == 'o' && minus(ven[i - 2]) == 'c') { i -= 3; while (i >= 0 && ven[i] == ' ') i--; }
    { int j = i; while (j >= 0 && ven[j] >= '0' && ven[j] <= '9') j--;   // centavos con coma ("15.928,50"): se saltan
      if (j > 0 && j < i && ven[j] == ',' && ven[j - 1] >= '0' && ven[j - 1] <= '9') i = j - 1; }
    long v = 0, mult = 1; int dig = 0;
    for (; i >= 0 && ((ven[i] >= '0' && ven[i] <= '9') || ven[i] == '.'); i--) if (ven[i] != '.') { v += (ven[i] - '0') * mult; mult *= 10; dig++; }
    return (dig >= 4 && dig <= 6 && v >= 3000 && v <= 200000) ? (float)v : NAN;
  }
  void meter(char c) {
    if (n >= (int)sizeof(ven) - 1) { memmove(ven, ven + 200, n - 200); n -= 200; }
    ven[n++] = c; ven[n] = 0;
    if (buscandoMes) {
      if (nt < (int)sizeof(trasMes) - 1) { trasMes[nt++] = minus(c); trasMes[nt] = 0; }
      static const char* const M[12] = {"enero","febrero","marzo","abril","mayo","junio","julio","agosto","septiembre","octubre","noviembre","diciembre"};
      static const char* const C[12] = {"ene","feb","mar","abr","may","jun","jul","ago","sep","oct","nov","dic"};
      for (int k = 0; k < 12; k++) if (strstr(trasMes, M[k])) { strcpy(mes, C[k]); buscandoMes = 0; listo = true; return; }
      if (--buscandoMes == 0) listo = true;
      return;
    }
    if (falta > 0) {
      if (terminaEn("cacao")) { precio = candidato; buscandoMes = 80; nt = 0; trasMes[0] = 0; falta = 0; return; }
      if (--falta == 0) candidato = NAN;
    }
    if (terminaEn("cop/kg") || terminaEn("/kg") || terminaEn("/ kg")) {
      int fin = n - (terminaEn("/ kg") ? 4 : 3);
      while (fin > 0 && ven[fin - 1] == ' ') fin--;
      float v = numeroAntes(fin);
      if (!isnan(v)) {
        if (contiene("cacao", n - 160)) { precio = v; buscandoMes = 80; nt = 0; trasMes[0] = 0; }
        else { candidato = v; falta = 80; }
      }
    }
  }
  void letra(char c) {                               // una letra de la página
    if (listo) return;
    if (c == '<') { enTag = true; return; }
    if (enTag) { if (c == '>') { enTag = false; espacio = true; } return; }
    if (c == '\r' || c == '\n' || c == '\t' || c == ' ') { espacio = true; return; }
    if (espacio && n && ven[n - 1] != ' ') meter(' ');
    espacio = false; meter(c);
  }
  bool hallado() const { return !isnan(precio); }
};

// 2.0.9: sube al siguiente múltiplo de "paso" (16.428 con paso 500 -> 16.500; un múltiplo exacto queda igual)
static inline float redondearArriba(float v, float paso) {
  if (!(paso > 0) || isnan(v)) return v;
  return ceilf(v / paso - 0.0001f) * paso;
}

// =====================================================================
// 2.0.10 (23-dic-2026): hora local de otras ciudades (para las ciudades del mundo y las monedas)
// =====================================================================
// Cada ciudad lleva su diferencia con la hora universal (en minutos) y su regla de horario de verano.
// Se calcula en la placa, sin internet. Reglas vigentes a dic-2026: Europa (último domingo de marzo a
// último domingo de octubre, a la 1:00 UTC), Estados Unidos (2.º domingo de marzo a 1.er domingo de
// noviembre, a las 2:00 locales), Cuba (como EE. UU., a las 0:00 y 1:00 locales; en 2026-2027 sigue la
// tabla mundial de husos tzdata 2026f, que no atrasa el reloj en nov-2026), Chile (1.er domingo
// de septiembre a 1.er domingo de abril). México, Brasil, Argentina, Perú, Asia: sin horario de verano.
enum ReglaVerano : uint8_t { RV_NINGUNO, RV_EUROPA, RV_EEUU, RV_CUBA, RV_CHILE, RV_AUSTRALIA, RV_ISRAEL, RV_EGIPTO };   // 2.0.33: Sídney, Tel Aviv y El Cairo
static inline long long diasCivil(int a, int m, int d) {          // días desde 1970-01-01
  a -= m <= 2; long long era = (a >= 0 ? a : a - 399) / 400; long long ae = a - era * 400;
  long long dda = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1; long long dde = ae * 365 + ae / 4 - ae / 100 + dda;
  return era * 146097 + dde - 719468;
}
static inline int diaSemanaCivil(long long dias) { long long r = (dias + 4) % 7; return (int)(r < 0 ? r + 7 : r); }   // 0 = domingo
static inline long long domingoN(int a, int m, int n) {          // n-ésimo domingo (n = -1: el último), en días
  if (n > 0) { long long d = diasCivil(a, m, 1); while (diaSemanaCivil(d)) d++; return d + 7 * (n - 1); }
  long long d = diasCivil(m == 12 ? a + 1 : a, m == 12 ? 1 : m % 12 + 1, 1) - 1; while (diaSemanaCivil(d)) d--; return d;
}
static inline int anioDe(long long utc) { long long z = utc / 86400; int a = 1970 + (int)(z / 365.2425); while (diasCivil(a, 1, 1) > z) a--; while (diasCivil(a + 1, 1, 1) <= z) a++; return a; }
// Diferencia con la hora universal, en minutos, para ese instante
static inline int desfaseZona(long long utc, int baseMin, uint8_t regla) {
  int a = anioDe(utc + baseMin * 60LL); bool ver = false;
  switch (regla) {
    case RV_EUROPA: { long long i = domingoN(a, 3, -1) * 86400 + 3600, f = domingoN(a, 10, -1) * 86400 + 3600; ver = utc >= i && utc < f; break; }
    case RV_EEUU:   { long long i = domingoN(a, 3, 2) * 86400 + 7200 - baseMin * 60LL, f = domingoN(a, 11, 1) * 86400 + 7200 - (baseMin + 60) * 60LL; ver = utc >= i && utc < f; break; }
    case RV_CUBA:   { long long i = domingoN(a, 3, 2) * 86400 - baseMin * 60LL, f = domingoN(a, 11, 1) * 86400 + 3600 - (baseMin + 60) * 60LL; ver = utc >= i && utc < f;
                      // tzdata 2026f: Cuba no atrasa el reloj en noviembre de 2026; sigue en verano hasta noviembre de 2027
                      if ((a == 2026 && utc >= i) || (a == 2027 && utc < f)) ver = true; break; }
    case RV_CHILE:  { long long f = domingoN(a, 4, 1) * 86400 + 3 * 3600, i = domingoN(a, 9, 1) * 86400 + 4 * 3600; ver = utc < f || utc >= i; break; }   // hemisferio sur
    // 2.0.33: Sídney (de 2:00 del 1er domingo de octubre a 3:00 del 1er domingo de abril), Israel (viernes antes
    // del último domingo de marzo a las 2:00, hasta el último domingo de octubre a las 2:00) y Egipto (último
    // viernes de abril a las 0:00, hasta el último jueves de octubre a las 24:00). Revisadas con tzdata.
    case RV_AUSTRALIA: { long long f = domingoN(a, 4, 1) * 86400 + 3 * 3600 - (baseMin + 60) * 60LL, i = domingoN(a, 10, 1) * 86400 + 2 * 3600 - baseMin * 60LL; ver = utc < f || utc >= i; break; }
    case RV_ISRAEL:    { long long i = (domingoN(a, 3, -1) - 2) * 86400 + 2 * 3600 - baseMin * 60LL, f = domingoN(a, 10, -1) * 86400 + 2 * 3600 - (baseMin + 60) * 60LL; ver = utc >= i && utc < f; break; }
    case RV_EGIPTO:    { long long vi = diasCivil(a, 5, 1) - 1; while (diaSemanaCivil(vi) != 5) vi--;     // último viernes de abril
                         long long ju = diasCivil(a, 11, 1) - 1; while (diaSemanaCivil(ju) != 4) ju--;     // último jueves de octubre
                         long long i = vi * 86400 - baseMin * 60LL, f = (ju + 1) * 86400 - (baseMin + 60) * 60LL; ver = utc >= i && utc < f; break; }
    default: break;
  }
  return baseMin + (ver ? 60 : 0);
}
// "9:45pm" (12 horas, am/pm pegado) o "21:45" (24 horas) en esa ciudad
static inline void horaEnZona(long long utc, int baseMin, uint8_t regla, bool h12, char* out, size_t n) {
  long long s = utc + desfaseZona(utc, baseMin, regla) * 60LL; s = ((s % 86400) + 86400) % 86400;
  int h = (int)(s / 3600), m = (int)(s % 3600 / 60);
  if (h12) snprintf(out, n, "%d:%02d%s", h % 12 ? h % 12 : 12, m, h < 12 ? "am" : "pm");
  else snprintf(out, n, "%d:%02d", h, m);
}

// =====================================================================
// 2.0.40 (28-dic-2026): tabla "Estado de las vías" de la Policía Nacional (policia.gov.co, oficial)
// =====================================================================
// Lee el HTML letra por letra: cada <tr> es una fila y cada <td>/<th> una celda; deja el texto de
// cada celda sin etiquetas, con los espacios juntos y las entidades básicas (&nbsp; &amp;) cambiadas.
struct LectorTabla {
  char celdas[12][110]; uint8_t nc; uint8_t lc; bool enCelda, enTag, enEnt, cabecera, filaCab;
  char tag[12]; uint8_t nt; bool tagFin; char ent[10]; uint8_t ne;
  void reiniciar() { nc = 0; lc = 0; enCelda = enTag = enEnt = cabecera = filaCab = tagFin = false; nt = ne = 0; }
  void letra(char c) {
    if (!enCelda || nc >= 12) return;
    char* b = celdas[nc];
    if (c == '\n' || c == '\r' || c == '\t') c = ' ';
    if (c == ' ' && (lc == 0 || b[lc - 1] == ' ')) return;
    if (lc < sizeof(celdas[0]) - 1) { b[lc++] = c; b[lc] = 0; }
  }
  void cerrarCelda() { if (!enCelda) return; enCelda = false; if (nc < 12) { while (lc && celdas[nc][lc - 1] == ' ') celdas[nc][--lc] = 0; nc++; } lc = 0; }
  // Devuelve true al terminar una fila (</tr>): sus celdas quedan en celdas[0..nc-1]; filaCab = era de <th>
  bool alimentar(char c) {
    if (enTag) {
      if (c == '>') {
        enTag = false; tag[nt] = 0;
        for (uint8_t i = 0; i < nt; i++) if (tag[i] >= 'A' && tag[i] <= 'Z') tag[i] += 32;
        if (!strcmp(tag, "tr")) { nc = 0; lc = 0; enCelda = false; cabecera = false; }
        else if (!strcmp(tag, "td") || !strcmp(tag, "th")) { cerrarCelda(); if (nc < 12) { enCelda = true; lc = 0; celdas[nc][0] = 0; if (tag[1] == 'h') cabecera = true; } }
        else if (!strcmp(tag, "/td") || !strcmp(tag, "/th")) cerrarCelda();
        else if (!strcmp(tag, "br") || !strcmp(tag, "br/") || !strcmp(tag, "/p") || !strcmp(tag, "/div")) letra(' ');
        else if (!strcmp(tag, "/tr")) { cerrarCelda(); filaCab = cabecera; return nc > 0; }
        return false;
      }
      if (nt == 0 && c == ' ') return false;
      if (c == ' ' || c == '\n' || c == '\t' || c == '\r') { if (nt) tagFin = true; return false; }   // solo el nombre de la etiqueta
      if (!tagFin && nt < sizeof(tag) - 1) tag[nt++] = c;
      return false;
    }
    if (enEnt) {
      if (c == ';' || ne >= sizeof(ent) - 1) {
        enEnt = false; ent[ne] = 0;
        if (!strcmp(ent, "nbsp")) letra(' '); else if (!strcmp(ent, "amp")) letra('&'); else if (!strcmp(ent, "quot")) letra('"');
        else if (!strcmp(ent, "#039") || !strcmp(ent, "#39")) letra('\'');
        else if (!strcmp(ent, "ndash") || !strcmp(ent, "mdash") || !strcmp(ent, "#8211")) letra('-');
        return false;
      }
      ent[ne++] = c; return false;
    }
    if (c == '<') { enTag = true; nt = 0; tagFin = false; return false; }
    if (c == '&') { enEnt = true; ne = 0; return false; }
    letra(c); return false;
  }
};
// "Mon, 06/04/2026 - 12:00" -> días desde 1970 (o -1 si no trae fecha)
static inline long long diaDeFechaVia(const char* t) {
  for (const char* p = t; *p; p++) {
    if (isdigit((unsigned char)p[0]) && isdigit((unsigned char)p[1]) && p[2] == '/' && isdigit((unsigned char)p[3]) && isdigit((unsigned char)p[4]) && p[5] == '/') {
      int d = atoi(p), m = atoi(p + 3), a = atoi(p + 6);
      if (d >= 1 && d <= 31 && m >= 1 && m <= 12 && a >= 2000 && a < 2100) return diasCivil(a, m, d);
    }
  }
  return -1;
}
// ¿Es de las vías Pasto–Tumaco (Ruta 10) o Cali–Popayán–Pasto (Panamericana, Ruta 25)? Por sus lugares.
static inline bool esViaSuya(const char* departamento, const char* texto) {
  if (!strstr(departamento, "Nari") && !strstr(departamento, "Cauca")) return false;
  static const char* LUGARES[] = {"Tumaco", "TUMACO", "Junín", "Junin", "Ricaurte", "Altaquer", "Llorente", "Espriella", "Pedregal", "Túquerres", "Tuquerres",
    "Mallama", "Diviso", "Chucunés", "Popayán", "Popayan", "Mojarras", "Rosas", "El Bordo", "Patía", "Patia", "Remolino", "Chachagüí", "Chachagui", "Daza",
    "Panamericana", "Santander de Quilichao", "Piendamó", "Piendamo", "Jamundí", "Jamundi", "Ruta 25", "Ruta 10", "2501", "2502", "2503", "1001", "1002"};
  for (const char* l : LUGARES) if (strstr(texto, l)) return true;
  return false;
}

// =====================================================================
// 2.0.11 (23-dic-2026): la noticia más reciente de NASA Ciencia (ciencia.nasa.gov, oficial, en español)
// =====================================================================
// Lee el canal RSS letra por letra y se queda con el título y la fecha del primer artículo (<item>).
// Quita CDATA y convierte las entidades HTML (&amp;, &#8217;...) a letras normales (UTF-8).
static inline size_t utf8De(unsigned long cp, char* o) {
  if (cp < 0x80) { o[0] = (char)cp; return 1; }
  if (cp < 0x800) { o[0] = (char)(0xC0 | (cp >> 6)); o[1] = (char)(0x80 | (cp & 0x3F)); return 2; }
  if (cp < 0x10000) { o[0] = (char)(0xE0 | (cp >> 12)); o[1] = (char)(0x80 | ((cp >> 6) & 0x3F)); o[2] = (char)(0x80 | (cp & 0x3F)); return 3; }
  return 0;
}
static inline void limpiarTextoRss(const char* in, char* out, size_t n) {
  size_t k = 0; const char* p = in;
  if (!strncmp(p, "<![CDATA[", 9)) p += 9;
  while (*p && k + 4 < n) {
    if (!strncmp(p, "]]>", 3)) { p += 3; continue; }
    if (*p == '<') { while (*p && *p != '>') p++; if (*p) p++; continue; }       // etiquetas dentro del título
    if (*p == '&') {
      const char* f = strchr(p, ';');
      if (f && f - p < 10) {
        char e[12]; size_t L = f - p - 1; memcpy(e, p + 1, L); e[L] = 0; unsigned long cp = 0;
        if (e[0] == '#') cp = (e[1] == 'x' || e[1] == 'X') ? strtoul(e + 2, nullptr, 16) : strtoul(e + 1, nullptr, 10);
        else if (!strcmp(e, "amp")) cp = '&'; else if (!strcmp(e, "lt")) cp = '<'; else if (!strcmp(e, "gt")) cp = '>';
        else if (!strcmp(e, "quot")) cp = '"'; else if (!strcmp(e, "apos")) cp = '\'';
        else if (!strcmp(e, "nbsp")) cp = ' ';
        else {                                                                   // letras del español con nombre
          static const char* const NOM[] = {"aacute","eacute","iacute","oacute","uacute","ntilde","uuml","Aacute","Eacute","Iacute","Oacute","Uacute","Ntilde","iexcl","iquest","deg"};
          static const unsigned short CP[] = {0xE1,0xE9,0xED,0xF3,0xFA,0xF1,0xFC,0xC1,0xC9,0xCD,0xD3,0xDA,0xD1,0xA1,0xBF,0xB0};
          for (size_t q = 0; q < sizeof(CP) / sizeof(CP[0]); q++) if (!strcmp(e, NOM[q])) { cp = CP[q]; break; }
        }
        if (cp == 0x2018 || cp == 0x2019) cp = '\''; else if (cp == 0x201C || cp == 0x201D || cp == 0xAB || cp == 0xBB) cp = '"';
        else if (cp == 0x2013 || cp == 0x2014) cp = '-'; else if (cp == 0x2026) { if (k + 3 < n) { out[k++] = '.'; out[k++] = '.'; out[k++] = '.'; } p = f + 1; continue; }
        if (cp) { k += utf8De(cp, out + k); p = f + 1; continue; }
      }
    }
    out[k++] = *p++;
  }
  out[k] = 0;
  while (k && out[k - 1] == ' ') out[--k] = 0;                                 // sin espacios al final
}
struct LectorRssPrimero {
  enum { BUSCA_ITEM, BUSCA_CAMPO, EN_TITULO, EN_FECHA, LISTO } est = BUSCA_ITEM;
  char ven[12] = ""; char tit[240] = ""; char fecha[48] = ""; size_t nt = 0, nf = 0;
  bool listo() const { return est == LISTO; }
  void letra(char c) {
    if (est == LISTO) return;
    memmove(ven, ven + 1, sizeof(ven) - 2); ven[sizeof(ven) - 2] = c; ven[sizeof(ven) - 1] = 0;
    auto termina = [&](const char* s) { size_t k = strlen(s); return !strncmp(ven + sizeof(ven) - 1 - k, s, k); };
    switch (est) {
      case BUSCA_ITEM: if (termina("<item>") || termina("<item ")) est = BUSCA_CAMPO; break;
      case BUSCA_CAMPO:
        if (!tit[0] && termina("<title>")) { est = EN_TITULO; nt = 0; }
        else if (!fecha[0] && termina("<pubDate>")) { est = EN_FECHA; nf = 0; }
        else if (termina("</item>")) est = LISTO;
        break;
      case EN_TITULO:
        if (nt + 1 < sizeof(tit)) tit[nt++] = c; tit[nt] = 0;
        if (termina("</title>")) { tit[nt >= 8 ? nt - 8 : 0] = 0; est = (fecha[0] ? LISTO : BUSCA_CAMPO); }
        break;
      case EN_FECHA:
        if (nf + 1 < sizeof(fecha)) fecha[nf++] = c; fecha[nf] = 0;
        if (termina("</pubDate>")) { fecha[nf >= 10 ? nf - 10 : 0] = 0; est = (tit[0] ? LISTO : BUSCA_CAMPO); }
        break;
      default: break;
    }
  }
};
// "Fri, 18 Dec 2026 13:21:33 +0000" -> día, mes (1-12) y año; false si no se entiende
static inline bool fechaRss(const char* f, int& d, int& m, int& a) {
  static const char* const M[12] = {"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
  const char* c = strchr(f, ','); c = c ? c + 1 : f; char mes[4] = "";
  if (sscanf(c, "%d %3s %d", &d, mes, &a) != 3) return false;
  for (int i = 0; i < 12; i++) if (!strcmp(mes, M[i])) { m = i + 1; return true; }
  return false;
}

// 2.0.13: dos titulares hablan de lo mismo si comparten al menos 2 palabras de 5 letras o más que no sean
// de las que trae toda búsqueda (Colombia, campeón...). Sirve para no avisar la misma noticia muchas veces.
static inline int palabrasComunes(const char* a, const char* b) {
  static const char* const COMUNES[] = {"colombia", "colombiano", "colombiana", "colombianos", "colombianas", "selección",
                                        "campeón", "campeona", "campeones", "medalla", "victoria", "ganó", "sobre", "contra",
                                        "después", "durante", "entre", "tras", "hasta", "desde", "donde", "cuando", "título"};
  auto palabras = [](const char* t, char out[][24], int maxp) {
    int n = 0; char w[24]; int k = 0;
    for (const char* q = t; ; q++) {
      unsigned char c = (unsigned char)*q;
      bool letra = c >= 128 || isalnum(c);
      if (letra && k < 23) w[k++] = (char)tolower(c);
      else if (!letra) {
        w[k] = 0;
        if (k >= 5 && n < maxp) {
          bool comun = false; for (const char* z : COMUNES) if (!strcmp(w, z)) comun = true;
          bool ya = false; for (int i = 0; i < n; i++) if (!strcmp(out[i], w)) ya = true;
          if (!comun && !ya) strcpy(out[n++], w);
        }
        k = 0; if (!c) break;
      }
    }
    return n;
  };
  char pa[40][24], pb[40][24]; int na = palabras(a, pa, 40), nb = palabras(b, pb, 40), comunes = 0;
  for (int i = 0; i < na; i++) for (int j = 0; j < nb; j++) if (!strcmp(pa[i], pb[j])) { comunes++; break; }
  return comunes;
}
// lista: líneas "día|titular" (la más nueva primero). ¿Hay uno parecido de los últimos "dias" días?
static inline bool titularRepetido(const char* lista, const char* tit, long hoy, int dias) {
  const char* q = lista;
  while (q && *q) {
    const char* fin = strchr(q, '\n'); size_t n = fin ? (size_t)(fin - q) : strlen(q);
    char linea[300]; if (n > sizeof(linea) - 1) n = sizeof(linea) - 1; memcpy(linea, q, n); linea[n] = 0;
    char* bar = strchr(linea, '|');
    if (bar) { *bar = 0; long d = atol(linea); if (hoy - d <= dias && palabrasComunes(tit, bar + 1) >= 2) return true; }
    q = fin ? fin + 1 : nullptr;
  }
  return false;
}

// 2.0.14: versiones "2.0.13" -> números. versionValida: solo dígitos y puntos, 1 a 4 partes.
static inline bool versionValida(const char* v) {
  if (!v || !*v || strlen(v) > 15) return false; int partes = 1;
  for (const char* p = v; *p; p++) { if (*p == '.') { if (p == v || !p[1] || p[1] == '.') return false; partes++; } else if (*p < '0' || *p > '9') return false; }
  return partes <= 4;
}
// -1 si a es anterior a b, 0 si iguales, 1 si a es más nueva ("2.0.13" > "2.0.4", aunque "2.0.4" sume más como decimal)
static inline int compararVersion(const char* a, const char* b) {
  for (;;) {
    long x = strtol(a, (char**)&a, 10), y = strtol(b, (char**)&b, 10);
    if (x != y) return x < y ? -1 : 1;
    if (*a == '.') a++; if (*b == '.') b++;
    if (!*a && !*b) return 0;
  }
}

// 2.0.16: cambia cada "marca" de t por "valor" (sin pasarse de n). Si mayus, la primera letra va en mayúscula.
static inline void cambiarMarca(char* t, size_t n, const char* marca, const char* valor, bool mayus) {
  size_t lm = strlen(marca), lv = strlen(valor);
  for (char* p = strstr(t, marca); p; p = strstr(p, marca)) {
    size_t resto = strlen(p + lm);
    if ((size_t)(p - t) + lv + resto + 1 > n) break;
    memmove(p + lv, p + lm, resto + 1); memcpy(p, valor, lv);
    if (mayus && lv && p[0] >= 'a' && p[0] <= 'z') p[0] = (char)(p[0] - 32);
    p += lv;
  }
}
// 2.0.16: ¿estamos en la pretemporada de alguna liga? Desde "dias" días antes del arranque (MM-DD) hasta
// el día anterior, cada año. Sirve para la Liga I (enero) y la Liga II (julio).
static inline bool enPretemporada(int a, int m, int d, const char* liga1, const char* liga2, int dias) {
  long long hoy = diasCivil(a, m, d);
  const char* L[2] = {liga1, liga2};
  for (int k = 0; k < 2; k++) {
    int mm = 0, dd = 0; if (!L[k] || sscanf(L[k], "%d-%d", &mm, &dd) != 2 || mm < 1 || mm > 12 || dd < 1 || dd > 31) continue;
    for (int y = a; y <= a + 1; y++) { long long falta = diasCivil(y, mm, dd) - hoy; if (falta > 0 && falta <= dias) return true; }
  }
  return false;
}
// 2.0.17: una línea del manifiesto publicado en GitHub: "MAX7219_8x32 1234567 0123abcd...(32)". Busca la
// de esta placa y devuelve su tamaño y su MD5 (para verificar la descarga antes de instalarla). Igual que el tablero.
// 2.0.23: la línea puede traer al final el núcleo con que se compiló ("MAX7219_8x32 tamaño md5 3.3.12"): va en nucleo
static inline bool buscarEnManifiesto(const char* man, const char* id, long* tam, char* md5, size_t nmd5, char* nucleo = nullptr, size_t nnuc = 0) {
  size_t lp = strlen(id);
  for (const char* l = man; l && *l; ) {
    while (*l == '\n' || *l == '\r' || *l == ' ') l++;
    if (!strncmp(l, id, lp) && l[lp] == ' ') {
      const char* p = l + lp; char* f; long t = strtol(p, &f, 10);
      while (*f == ' ') f++;
      size_t k = 0; while (k + 1 < nmd5 && isxdigit((unsigned char)f[k])) { md5[k] = (char)tolower((unsigned char)f[k]); k++; }
      md5[k] = 0;
      if (nucleo && nnuc) { const char* q = f + k; while (*q == ' ') q++; size_t j = 0;
        while (j + 1 < nnuc && q[j] && q[j] != '\n' && q[j] != '\r' && q[j] != ' ') { nucleo[j] = q[j]; j++; } nucleo[j] = 0; }
      if (t > 0 && k == 32) { *tam = t; return true; }
      return false;
    }
    l = strchr(l, '\n');
  }
  return false;
}
