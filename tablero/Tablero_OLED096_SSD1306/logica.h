// =====================================================================
//  logica.h — funciones puras (sin Arduino): se prueban en el PC con g++.
//  Formato de números, fechas, texto UTF-8, RSS, luna, mareas, sismos.
// =====================================================================
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <ctype.h>
#include <strings.h>

#ifndef PI_L
#define PI_L 3.14159265358979323846
#endif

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

// 2.0.51: lee enteros con un patrón sencillo, en lugar de sscanf (que trae al programa unos 15 KB
// de la biblioteca). En el patrón: 'd' = un entero (salta espacios antes, acepta signo), '?' = salta
// un carácter cualquiera, otro carácter = debe estar tal cual. Devuelve cuántos enteros leyó.
#include <stdarg.h>
static inline int escanearEnteros(const char* s, const char* pat, ...) {
  va_list ap; va_start(ap, pat); int n = 0;
  if (!s) { va_end(ap); return 0; }
  for (const char* q = pat; *q; q++) {
    if (*q == 'd') {
      while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') s++;
      bool neg = false; if (*s == '-' || *s == '+') { neg = *s == '-'; s++; }
      if (*s < '0' || *s > '9') break;
      long v = 0; while (*s >= '0' && *s <= '9') { v = v * 10 + (*s - '0'); s++; }
      *va_arg(ap, int*) = (int)(neg ? -v : v); n++;
    } else if (*q == '?') { if (!*s) break; s++; }
    else { if (*s != *q) break; s++; }
  }
  va_end(ap); return n;
}

// "2026-12-14T21:30", "2026-12-14T21:30:05.123" o "2026-12-14 21:30" (SGC) -> segundos (sin zona)
static inline long long isoASegundos(const char* s) {
  int y = 0, mo = 0, d = 0, h = 0, mi = 0, se = 0;
  if (!s) return 0;
  int n = escanearEnteros(s, "d-d-d?d:d:d", &y, &mo, &d, &h, &mi, &se);   // la T o un espacio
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
  snprintf(out, n, "%s%s%%", v >= 0 ? "+" : "-", t);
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
// 1.8: como partirLineas, pero si la última línea queda con una sola palabra (una "viuda",
// como "estudiantes" sola abajo), prueba anchos un poco menores hasta que la última línea
// tenga al menos dos palabras, sin usar más líneas. Si no se puede, deja el corte normal.
static inline int partirEquilibrado(const char* texto, int ancho, MedirAncho medir,
                                    char lineas[][96], int maxLineas) {
  int n = partirLineas(texto, ancho, medir, lineas, maxLineas);
  if (n < 2 || strchr(lineas[n - 1], ' ')) return n;
  if (strstr(lineas[n - 1], "...")) return n;              // texto recortado: no se toca
  char tmp[8][96]; if (maxLineas > 8) return n;
  for (int d = 3; d <= ancho / 3; d += 3) {
    int m = partirLineas(texto, ancho - d, medir, tmp, maxLineas);
    if (m != n) break;
    if (strchr(tmp[m - 1], ' ') && !strstr(tmp[m - 1], "...")) { for (int k = 0; k < m; k++) memcpy(lineas[k], tmp[k], 96); return m; }
  }
  return n;
}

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
// 1.4: todas entre 2.000 y 4.000 Hz, donde los zumbadores piezo pequeños suenan fuerte.
// 2.0.46 (pedido suyo: «suaviza las melodías»): una octava más abajo (1.000 a 2.250 Hz), como las de
// la hora y la siesta que a él le gustan: suenan menos chillonas. Las alarmas de peligro (sismo y la
// sirena del tsunami) no cambian. El volumen no cambia.
struct Nota { uint16_t f, ms; };
static const Nota MEL_GOL[]     = {{1046,150},{0,20},{1318,150},{0,20},{1568,150},{0,20},{1976,450}};        // do-mi-sol-si que sube
static const Nota MEL_DOL_SUBE[]= {{1174,200},{0,60},{1397,200},{0,60},{1760,400}};                         // sube
static const Nota MEL_DOL_BAJA[]= {{1760,200},{0,60},{1397,200},{0,60},{1174,400}};                         // al revés
// 1.4: lluvia que imita gotas (pedido del dueño): pitidos muy cortos a destiempo y en tonos
// distintos (2.0.46: 1,5 a 2,25 kHz; antes 3 a 4,5 kHz), que se espesan y luego se apagan, unos 6 s.
// Tormenta: gotas y un trueno más grave.
static const Nota MEL_LLUVIA[]  = {{1976,35},{0,260},{2093,35},{0,260},{1976,30},{0,102},{1661,31},{0,216},{1864,35},{0,108},{2093,33},{0,104},{1760,22},{0,143},{1661,32},{0,154},{2250,33},{0,66},{1976,26},{0,205},{2250,18},{0,92},{2093,30},{0,121},{1760,29},{0,99},{1760,28},{0,117},{1568,25},{0,39},{1661,25},{0,71},{1568,29},{0,117},{1864,31},{0,157},{2093,34},{0,114},{2250,33},{0,159},{1500,23},{0,132},{1568,32},{0,131},{2093,32},{0,123},{2250,21},{0,166},{1976,19},{0,120},{1864,27},{0,132},{2250,26},{0,146},{1500,29},{0,83},{2093,31},{0,198},{2218,21},{0,43},{1864,22},{0,111},{1864,34},{0,134},{1568,25},{0,260},{1976,33},{0,83},{2093,30},{0,230},{2250,28},{0,260}};
static const Nota MEL_TORMENTA[]= {{1976,33},{0,260},{1760,30},{0,233},{2093,33},{0,116},{2218,22},{0,232},{1568,35},{0,52},{2250,22},{0,155},{1976,28},{0,111},{1760,24},{0,81},{2093,23},{0,110},{2218,19},{0,171},{1864,23},{0,92},{2250,30},{0,159},{1500,29},{0,61},{1864,22},{0,43},{2218,27},{0,32},{1760,30},{0,86},{1500,18},{0,125},{2218,25},{0,85},{1976,20},{0,79},{1864,18},{0,58},{1500,28},{0,63},{1864,18},{0,192},{1976,18},{0,178},{1760,18},{0,226},{2218,34},{0,115},{1864,34},{0,254},{1568,29},{0,260},{0,150},{1318,700},{0,80},{1174,1100}};
static const Nota MEL_NOTICIA[] = {{1976,120},{0,80},{1976,120},{0,80},{1318,300}};                         // última hora, tres toques
// 2.0.46 (28-dic, pedido suyo: «suaviza las melodías, sobre todo la de la fase de la luna»): la puja
// (suena también con el mar de leva en Luna y mareas) es la misma de la matriz 2.0.41: un vaivén de mar
// ligado y grave, en escala pentatónica (sol, si, re, mi), que termina tranquilo.
static const Nota MEL_PUJA[]    = {{784,235},{0,25},{988,235},{0,25},{1175,395},{0,25},{988,235},{0,25},{784,435},{0,25},{0,160},{880,235},{0,25},{1047,235},{0,25},{1319,395},{0,25},{1047,235},{0,25},{880,435},{0,25},{0,160},{784,215},{0,25},{988,215},{0,25},{1175,215},{0,25},{1319,275},{0,25},{1175,235},{0,25},{988,235},{0,25},{784,775},{0,25}};
static const Nota MEL_F1[]      = {{1318,100},{0,60},{1318,100},{0,60},{1318,100},{0,60},{1760,500}};       // semáforo de largada
// 1.4 (20-dic): gol del Bayern: un "tadá" grave de dos golpes (sol-do), dos veces. Es distinto
// del gol del América y del tadá agudo que va antes del Himno en los triunfos colombianos.
static const Nota MEL_GOL_BAYERN[] = {{1568,150},{0,50},{2093,600},{0,250},{1568,150},{0,50},{2093,800}};   // ya estaba en el tono de la hora: sin cambio
// 1.4 (20-dic, cambio de la noche): triunfo colombiano. "Tadá" corto y una fanfarria de victoria propia,
// tipo videojuego, corta y subiendo (reemplaza al Himno de la alegría): dos arpegios rápidos que suben,
// tres golpes y un remate con trino arriba. Unos 2,9 s. Para goles de los clubes de los colombianos y
// la alerta "COLOMBIA GANA".
static const Nota MEL_COLOMBIA[] = {{1568,130},{0,40},{2093,550},{0,300},
  {1046,70},{1318,70},{1568,70},{2093,180},{0,60},
  {1174,70},{1397,70},{1760,70},{1976,180},{0,60},
  {1568,100},{1568,100},{1568,100},{2093,40},{1976,40},{2093,40},{1976,40},{2093,40},{1976,40},{2093,450}};
static const Nota MEL_SISMO[]   = {{2093,60},{0,300},{2093,60},{0,300},{2093,60}};                           // 1.4 (20-dic): 3 toques cortos y suaves
// 1.4 (20-dic): escala rápida que sube al encender (comprueba que el zumbador suena)
static const Nota MEL_ARRANQUE[] = {{1046,70},{0,15},{1174,70},{0,15},{1318,70},{0,15},{1568,70},{0,15},{1760,70},{0,15},{2093,200}};
// 1.4 (20-dic): un pitido la primera vez que hay Internet después de encender
static const Nota MEL_WIFI_SI[]  = {{2093,150}};
// 1.4 (20-dic): Cedenar (din-don grave, una vez) y Aguas de Tumaco (din-don agudo, dos veces), como en PruebaZumbador
static const Nota MEL_ENERGIA[] = {{1318,350},{1046,700}};
static const Nota MEL_AGUA[]    = {{1976,250},{1568,400},{0,150},{1976,250},{1568,500}};
// 1.4 (20-dic): Wi-Fi perdido (baja: sol -> re) y cambio a otra de las 4 redes (sube: re -> sol -> do)
static const Nota MEL_WIFI_NO[]  = {{1568,180},{0,60},{1174,350}};
static const Nota MEL_WIFI_OTRA[] = {{1174,90},{0,30},{1568,90},{0,30},{2093,160}};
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


// 2.0.3: igual, para series de otro tamaño (COLCAP ~ 1.000 a 3.000), y con el periodo del último
// valor («2026-11» → mes 11). La serie del BanRep viene en orden de fechas.
static inline bool ultimosSdmxRango(const char* xml, float lo, float hi, float& ult, float& ant, int& mesUlt) {
  ult = ant = NAN; mesUlt = 0; if (!xml) return false;
  const char* p = xml;
  while ((p = strstr(p, "ObsValue")) != NULL) {
    const char* v = strstr(p, "value=\""); const char* fin = strchr(p, '>');
    p += 8;
    if (!v || (fin && v > fin)) continue;
    float x = (float)atof(v + 7);
    if (x > lo && x < hi) { ant = ult; ult = x; }
  }
  const char* q = xml, *ultT = nullptr;
  while ((q = strstr(q, "TIME_PERIOD")) != NULL) { ultT = q; q += 11; }
  if (ultT) { const char* v = strstr(ultT, "value=\""); if (v && strlen(v) >= 14 && v[11] == '-') mesUlt = atoi(v + 12); }
  if (!mesUlt) { const char* o = xml, *u = nullptr; while ((o = strstr(o, "ObsDimension")) != NULL) { u = o; o += 12; }
    if (u) { const char* v = strstr(u, "value=\""); if (v && strlen(v) >= 14 && v[11] == '-') mesUlt = atoi(v + 12); } }
  return ult == ult;
}
// 1.4 (20-dic): ¿este sismo puede afectar a Tumaco? Cercano (dentro del radio de la lista y
// con la magnitud mínima) o lejano y capaz de un tsunami en el Pacífico: magnitud grande,
// poco profundo (100 km o menos) y en la cuenca del Pacífico. El Caribe y el Atlántico no.
static inline bool enCuencaPacifico(float lat, float lon) {
  if (lat > 9.0f && lon > -84.0f && lon < -55.0f) return false;     // Caribe
  return lon >= 100.0f || lon <= -70.0f;                             // Asia-Oceanía o costa del Pacífico de América
}
static inline bool afectaTumaco(const Sismo& s, float magLista, int radioLista, float magLejano) {
  if (s.distKm <= radioLista && s.mag >= magLista) return true;
  return s.mag >= magLejano && s.prof <= 100.0f && enCuencaPacifico(s.lat, s.lon);
}

// =====================================================================
// 1.5 (21-dic-2026): fecha con el día de la semana y festivos de Colombia
// Festivos fijos, los que se pasan al lunes (Ley Emiliani) y los que dependen de la Pascua.
// =====================================================================
static inline long diasCivil(int y, int m, int d) {              // días desde 1970-01-01
  y -= m <= 2; long era = (y >= 0 ? y : y - 399) / 400; unsigned yoe = (unsigned)(y - era * 400);
  unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1; unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + (long)doe - 719468;
}
static inline void civilDeDias(long z, int& y, int& m, int& d) {
  z += 719468; long era = (z >= 0 ? z : z - 146096) / 146097; unsigned doe = (unsigned)(z - era * 146097);
  unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365; long yy = (long)yoe + era * 400;
  unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100); unsigned mp = (5 * doy + 2) / 153;
  d = doy - (153 * mp + 2) / 5 + 1; m = mp < 10 ? mp + 3 : mp - 9; y = (int)(yy + (m <= 2));
}
static inline int diaSemanaCivil(long z) { return (int)((z % 7 + 11) % 7); }   // 0 = domingo
static inline long domingoPascua(int y) {                        // algoritmo anónimo gregoriano
  int a = y % 19, b = y / 100, c = y % 100, d = b / 4, e = b % 4, f = (b + 8) / 25, g = (b - f + 1) / 3;
  int h = (19 * a + b - d - g + 15) % 30, i = c / 4, k = c % 4, l = (32 + 2 * e + 2 * i - h - k) % 7;
  int m = (a + 11 * h + 22 * l) / 451, mes = (h + l - 7 * m + 114) / 31, dia = (h + l - 7 * m + 114) % 31 + 1;
  return diasCivil(y, mes, dia);
}
static inline long alLunes(long z) { int w = diaSemanaCivil(z); return w == 1 ? z : z + ((8 - w) % 7); }
// Nombre del festivo de ese día en Colombia, o nullptr si no es festivo
static inline const char* festivoColombia(int y, int m, int d) {
  long z = diasCivil(y, m, d);
  struct F { int m, d; const char* n; };
  static const F fijos[] = {{1,1,"Año Nuevo"},{5,1,"Día del Trabajo"},{7,20,"Día de la Independencia"},{8,7,"Batalla de Boyacá"},
                            {12,8,"Inmaculada Concepción"},{12,25,"Navidad"}};
  for (auto& f : fijos) if (m == f.m && d == f.d) return f.n;
  static const F emiliani[] = {{1,6,"Reyes Magos"},{3,19,"San José"},{6,29,"San Pedro y San Pablo"},{8,15,"Asunción de la Virgen"},
                               {10,12,"Día de la Raza"},{11,1,"Todos los Santos"},{11,11,"Independencia de Cartagena"}};
  for (auto& f : emiliani) if (alLunes(diasCivil(y, f.m, f.d)) == z) return f.n;
  long p = domingoPascua(y);
  if (z == p - 3) return "Jueves Santo";
  if (z == p - 2) return "Viernes Santo";
  if (z == p + 43) return "Ascensión del Señor";
  if (z == p + 64) return "Corpus Christi";
  if (z == p + 71) return "Sagrado Corazón";
  return nullptr;
}
// 2.0.1 (23-dic, pedido suyo): fechas especiales (además de los festivos), con su saludo.
// Las que cambian de día van por regla: Día de la Madre (2.º domingo de mayo), del Padre
// (3.er domingo de junio), del Niño (último sábado de abril) y Amor y Amistad (3.er sábado de septiembre).
static inline long enesimoDia(int y, int m, int dow, int n) {     // n-ésimo día dow (0 = domingo) del mes
  long z = diasCivil(y, m, 1); int w = diaSemanaCivil(z); z += (dow - w + 7) % 7; return z + 7L * (n - 1);
}
static inline long ultimoDia(int y, int m, int dow) {
  int ms = m == 12 ? 1 : m + 1, ys = m == 12 ? y + 1 : y; long z = diasCivil(ys, ms, 1) - 1;
  int w = diaSemanaCivil(z); return z - (w - dow + 7) % 7;
}
static inline const char* fechaEspecial(int y, int m, int d) {
  long z = diasCivil(y, m, d);
  struct E { int m, d; const char* n; };
  // 2.0.3 (24-dic, pedido suyo): más fechas de Colombia: Día del Hombre (19 de marzo, San José),
  // de la Tierra, del Idioma, del Trabajo, de la Independencia (20 de julio), Batalla de Boyacá,
  // Independencia de Cartagena (11 de noviembre). Ese día salen en Hoy y en el saludo, parpadeando.
  static const E fijas[] = {{1,1,"¡Feliz Año Nuevo!"},{3,8,"Día de la Mujer"},{3,19,"Día del Hombre"},{4,22,"Día de la Tierra"},
                            {4,23,"Día del Idioma"},{5,1,"Día del Trabajo"},{5,15,"Día del Maestro"},{5,21,"Día de la Afrocolombianidad"},
                            {7,20,"Día de la Independencia"},{8,7,"¡Viva la Batalla de Boyacá!"},{10,31,"Día de los Niños"},
                            {11,11,"¡Viva Cartagena independiente!"},{12,7,"Noche de Velitas"},{12,24,"¡Feliz Nochebuena!"},
                            {12,25,"¡Feliz Navidad!"},{12,31,"¡Feliz fin de año!"}};
  for (auto& e : fijas) if (m == e.m && d == e.d) return e.n;
  if (z == enesimoDia(y, 5, 0, 2)) return "Día de la Madre";
  if (z == enesimoDia(y, 6, 0, 3)) return "Día del Padre";
  if (z == ultimoDia(y, 4, 6))     return "Día del Niño";
  if (z == enesimoDia(y, 9, 6, 3)) return "Amor y Amistad";
  if (z == enesimoDia(y, 6, 0, 1)) return "Día del Campesino";      // 2.0.3: primer domingo de junio
  return nullptr;
}
static const char* const DIAS_LARGOS[7] = {"Domingo","Lunes","Martes","Miércoles","Jueves","Viernes","Sábado"};
static const char* const MESES_LARGOS[12] = {"enero","febrero","marzo","abril","mayo","junio","julio","agosto","septiembre","octubre","noviembre","diciembre"};
// Próximo festivo desde el día z (incluido), hasta maxDias adelante: devuelve los días que faltan o -1
static inline int proximoFestivo(long z, int maxDias, const char** nombre, long* zf) {
  for (int k = 0; k <= maxDias; k++) { int y, m, d; civilDeDias(z + k, y, m, d); const char* n = festivoColombia(y, m, d);
    if (n) { if (nombre) *nombre = n; if (zf) *zf = z + k; return k; } }
  return -1;
}
// ¿Época de villancicos? Del 1 de diciembre al 6 de enero
static inline bool epocaNavidad(int m, int d) { return m == 12 || (m == 1 && d <= 6); }

// ======================= 1.9 (22-dic): sismos de hoy y ayer =======================
// Qué tanto puede sentirse en Tumaco: crece con la magnitud y baja con la distancia
// (atenuación aproximada, como en las fórmulas de intensidad: magnitud - 2·log10(distancia)).
// Sirve para ordenar: primero los más fuertes y cercanos.
static inline float puntajeSismo(float mag, float distKm) {
  if (isnan(mag)) return -99.0f;
  if (isnan(distKm) || distKm < 0) distKm = 0;
  return mag - 2.0f * log10f(distKm + 20.0f);
}
// Medianoche de AYER en Colombia, en segundos UTC (o de hoy si soloHoy)
static inline long long inicioVentanaSismos(long long ahoraUTC, int desfase, bool soloHoy) {
  long long loc = ahoraUTC + desfase;
  long long hoy0 = (loc >= 0 ? loc / 86400 : (loc - 86399) / 86400) * 86400 - desfase;
  return soloHoy ? hoy0 : hoy0 - 86400;
}
// Elige hasta max sismos (índices en idx) desde "desde" (UTC), del más fuerte y cercano al
// menos; a igual puntaje, el más reciente primero. Devuelve cuántos.
template <class S>
static inline int elegirSismos(const S* s, int n, long long desde, int* idx, int max) {
  int k = 0;
  for (int j = 0; j < n; j++) {
    if (s[j].segUTC < desde) continue;
    float pj = puntajeSismo(s[j].mag, s[j].distKm);
    int pos = k < max ? k : max;
    while (pos > 0) {
      const S& o = s[idx[pos - 1]]; float po = puntajeSismo(o.mag, o.distKm);
      if (po > pj || (po == pj && o.segUTC >= s[j].segUTC)) break;
      if (pos < max) idx[pos] = idx[pos - 1];
      pos--;
    }
    if (pos < max) { idx[pos] = j; if (k < max) k++; }
  }
  return k;
}

// ======================= 1.9 (22-dic): estado del mar =======================
// Con el oleaje total (m), la altura del mar de fondo (m) y su periodo (s), del modelo
// Open-Meteo Marine. Umbrales de referencia (no oficiales):
//   2 = mar de leva: mar de fondo de 1,8 m o más con periodo de 13 s o más, u oleaje de 2,5 m o más
//   1 = mar movido:  oleaje de 1,5 m o más, o mar de fondo de 1,2 m o más con periodo de 12 s o más
//   0 = normal
static inline int nivelMar(float ola, float fondo, float periodo) {
  bool f = !isnan(fondo), p = !isnan(periodo), o = !isnan(ola);
  if ((f && p && fondo >= 1.8f && periodo >= 13.0f) || (o && ola >= 2.5f)) return 2;
  if ((o && ola >= 1.5f) || (f && p && fondo >= 1.2f && periodo >= 12.0f)) return 1;
  return 0;
}
static inline const char* textoNivelMar(int n) { return n >= 2 ? "Mar de leva" : (n == 1 ? "Mar movido" : "Mar en calma"); }
// Aviso: mar de leva, o pleamar alta (de puja) con mar de fondo fuerte (1,2 m o más)
static inline bool avisoMar(int nivel, bool pleamarAlta, float fondo) {
  return nivel >= 2 || (pleamarAlta && !isnan(fondo) && fondo >= 1.2f);
}

// ---------- 2.0.1: lector del precio semanal del cacao en la portada de Agronet ----------
// Se le da la página carácter por carácter (sin guardarla entera: la placa tiene poca RAM).
// Quita las etiquetas HTML y busca «Precio Semanal Cacao»; el número «15.928 COP/kg» puede
// estar antes o después del rótulo, y después viene el mes («Diciembre 2026»).
static const char* MESES_AGRONET[12] = {"enero", "febrero", "marzo", "abril", "mayo", "junio", "julio",
                                       "agosto", "septiembre", "octubre", "noviembre", "diciembre"};
// número con puntos de miles justo antes de «cop/kg» en s (el último que haya); NAN si no hay
static float numeroAntesDeCopKg(const char* s) {
  float r = NAN; const char* p = s;
  while ((p = strstr(p, "cop/kg")) != nullptr) {
    const char* q = p; while (q > s && q[-1] == ' ') q--;
    const char* fin = q; while (q > s && ((q[-1] >= '0' && q[-1] <= '9') || q[-1] == '.' || q[-1] == ',')) q--;
    if (fin > q) { long v = 0; bool dig = false;
      for (const char* c = q; c < fin; c++) { if (*c >= '0' && *c <= '9') { v = v * 10 + (*c - '0'); dig = true; } else if (*c == ',') break; }
      if (dig && v >= 2000 && v <= 100000) r = (float)v; }
    p += 6;
  }
  return r;
}
struct LectorAgronet {
  char t[512]; int n = 0; int enEnt = 0; bool enTag = false, espacio = false, hallado = false; int despues = 0, inicioDespues = 0;
  float valor = NAN; int mes = 0, anio = 0, posMes = 0;
  void reiniciar() { posMes = 0; enEnt = 0; n = 0; t[0] = 0; enTag = false; espacio = false; hallado = false; despues = 0; inicioDespues = 0; valor = NAN; mes = 0; anio = 0; }
  void poner(char c) {
    if (n >= (int)sizeof(t) - 1) { int q = n / 2; memmove(t, t + q, n - q); n -= q; inicioDespues -= q; if (inicioDespues < 0) inicioDespues = 0; posMes -= q; if (posMes < 0) posMes = 0; }
    t[n++] = c; t[n] = 0;
  }
  void buscarMes() {
    const char* s = t + inicioDespues;
    for (int m = 0; m < 12 && !mes; m++) { const char* p = strstr(s, MESES_AGRONET[m]);
      if (p) { mes = m + 1; posMes = (int)(p - t) + (int)strlen(MESES_AGRONET[m]); } }
    if (mes && !anio && posMes < n) {                     // el año puede llegar unos caracteres después
      const char* y = t + posMes; while (*y == ' ' || *y == 'd' || *y == 'e') y++;
      if (y[0] >= '1' && y[0] <= '2' && y[1] >= '0' && y[1] <= '9' && y[2] >= '0' && y[2] <= '9' && y[3] >= '0' && y[3] <= '9') anio = atoi(y);
    }
  }
  // devuelve true cuando ya tiene el precio (y el mes, si lo encontró)
  bool alimentar(char c) {
    if (c == '<') { enTag = true; return false; }
    if (enTag) { if (c == '>') { enTag = false; espacio = true; } return false; }
    if (c == '&') { espacio = true; enEnt = 1; return false; }               // &nbsp; y compañía: como espacio
    if (enEnt) { if (c == ';' || ++enEnt > 9) enEnt = 0; return false; }
    if (c == '\n' || c == '\r' || c == '\t' || c == ' ') { espacio = true; return false; }
    if (espacio && n > 0 && t[n - 1] != ' ') poner(' ');
    espacio = false;
    if (c >= 'A' && c <= 'Z') c = c - 'A' + 'a';
    poner(c);
    if (!hallado) {
      if (n >= 20 && strstr(t + (n > 40 ? n - 40 : 0), "precio semanal cacao")) {
        hallado = true; valor = numeroAntesDeCopKg(t); inicioDespues = n; despues = 0;
      }
      return false;
    }
    despues++;
    if (isnan(valor)) valor = numeroAntesDeCopKg(t + inicioDespues);
    buscarMes();
    return (!isnan(valor) && mes && (anio || despues > 60)) || despues > 160;
  }
  bool listo() const { return hallado && !isnan(valor); }
};

// 2.0.1: estado del mar para la curva de «Marea ahora» (escala de Douglas, simplificada):
// -1 sin dato; 0 calma (< 0,5 m); 1 picado (0,5 a 1,25 m); 2 oleaje (1,25 m o más);
// 3 mar de leva (cuando el nivel del mar ya lo marca así, nivelLeva >= 2).
static inline int estadoMarOnda(float ola, int nivelLeva) {
  if (ola != ola) return -1;
  if (nivelLeva >= 2) return 3;
  if (ola >= 1.25f) return 2;
  if (ola >= 0.5f) return 1;
  return 0;
}

// 2.0.1 (pedido suyo, 23-dic): kilo de cacao en Tumaco = Agronet + lo que se suma, redondeado
// HACIA ARRIBA al siguiente múltiplo de 500 COP (16.000, 16.500, 17.000…). 16.428 → 16.500.
static inline float kiloCacaoTumaco(float agronet, float suma) {
  if (agronet != agronet || agronet <= 0) return agronet;
  float v = agronet + (suma > 0 ? suma : 0);
  long k = (long)ceilf(v / 500.0f - 1e-4f);
  return (float)(k * 500L);
}

// 2.0.1 (pedido suyo: nada de datos fijos): la inflación anual que el Banco de la República
// publica en su portada («Inflación anual … Fuente: DANE … 6,62% … Noviembre»). Se lee en
// flujo, sin etiquetas, como el cacao de Agronet.
struct LectorInflacion {
  char t[400]; int n = 0, enEnt = 0, despues = 0, ini = 0; bool enTag = false, espacio = false, hallado = false;
  float valor = NAN; int mes = 0;
  void reiniciar() { n = 0; t[0] = 0; enEnt = 0; despues = 0; ini = 0; enTag = espacio = hallado = false; valor = NAN; mes = 0; }
  void poner(char c) {
    if (n >= (int)sizeof(t) - 1) { int q = n / 2; memmove(t, t + q, n - q); n -= q; ini -= q; if (ini < 0) ini = 0; }
    t[n++] = c; t[n] = 0;
  }
  bool alimentar(char c) {
    if (c == '<') { enTag = true; return false; }
    if (enTag) { if (c == '>') { enTag = false; espacio = true; } return false; }
    if (c == '&') { espacio = true; enEnt = 1; return false; }
    if (enEnt) { if (c == ';' || ++enEnt > 9) enEnt = 0; return false; }
    if (c == '\n' || c == '\r' || c == '\t' || c == ' ') { espacio = true; return false; }
    if (espacio && n > 0 && t[n - 1] != ' ') poner(' ');
    espacio = false;
    if (c >= 'A' && c <= 'Z') c = c - 'A' + 'a';
    poner(c);
    if (!hallado) {
      if (n >= 16 && strstr(t + (n > 30 ? n - 30 : 0), "inflaci\xC3\xB3n anual")) { hallado = true; ini = n; despues = 0; }
      return false;
    }
    despues++;
    const char* s = t + ini;
    if (valor != valor) {                                // primer «N,NN%» después del rótulo
      const char* p = strchr(s, '%');
      if (p) { const char* q = p; while (q > s && q[-1] == ' ') q--; const char* fin = q;
        while (q > s && ((q[-1] >= '0' && q[-1] <= '9') || q[-1] == ',' || q[-1] == '.')) q--;
        if (fin > q) { char b[12]; int k = 0; for (const char* c2 = q; c2 < fin && k < 11; c2++) b[k++] = *c2 == ',' ? '.' : *c2; b[k] = 0;
                       float v = (float)atof(b); if (v > -5 && v < 60) valor = v; } }
    }
    if (valor == valor && !mes) for (int m = 0; m < 12 && !mes; m++) if (strstr(s, MESES_AGRONET[m])) mes = m + 1;
    return (valor == valor && mes) || despues > 200;
  }
  bool listo() const { return hallado && valor == valor; }
};

// 2.0.4 (24-dic, pedido suyo: «Colombia gana» felicitaba al campeón todos los días): ¿dos titulares
// hablan de lo mismo? Se comparan las palabras de 5 letras o más (sin tildes ni mayúsculas): si
// comparten al menos 2 y son la mitad o más de las del titular más corto, es la misma noticia.
static inline int palabrasLargas(const char* s, uint32_t* h, int maxN) {
  int n = 0; char w[32]; int k = 0;
  for (const char* p = s; ; p++) {
    unsigned char c = (unsigned char)*p;
    bool letra = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c >= 0x80;
    if (letra && k < 31) { if (c >= 'A' && c <= 'Z') c = c - 'A' + 'a'; if (c == 0xC3) continue;   // quita el primer byte de á, é, í, ó, ú, ñ
      if (c >= 0x80) { switch (c) { case 0xA1: case 0x81: c = 'a'; break; case 0xA9: case 0x89: c = 'e'; break; case 0xAD: case 0x8D: c = 'i'; break;
                                    case 0xB3: case 0x93: c = 'o'; break; case 0xBA: case 0x9A: case 0xBC: c = 'u'; break; case 0xB1: case 0x91: c = 'n'; break; default: c = '_'; } }
      w[k++] = (char)c; }
    else {
      if (k >= 5 && n < maxN) { uint32_t x = 2166136261u; for (int i = 0; i < k; i++) { x ^= (uint8_t)w[i]; x *= 16777619u; }
        bool ya = false; for (int i = 0; i < n; i++) if (h[i] == x) ya = true; if (!ya) h[n++] = x; }
      k = 0; if (!c) break;
    }
  }
  return n;
}
static inline bool mismaNoticia(const char* a, const char* b) {
  if (!a || !b || !a[0] || !b[0]) return false;
  uint32_t ha[40], hb[40]; int na = palabrasLargas(a, ha, 40), nb = palabrasLargas(b, hb, 40);
  if (!na || !nb) return !strcmp(a, b);
  int com = 0; for (int i = 0; i < na; i++) for (int j = 0; j < nb; j++) if (ha[i] == hb[j]) { com++; break; }
  int menor = na < nb ? na : nb;
  return com >= 2 && com * 2 >= menor;
}

// ---------------------------------------------------------------------------------------------
// 2.0.5 (24-dic, pedido del dueño): apoyo de las gráficas y de la actualización por GitHub
// ---------------------------------------------------------------------------------------------
// Historial del precio semanal del cacao (Agronet). Se guarda como "dia:valor;dia:valor" (día =
// días desde 1970, hora de Colombia). La placa lo arma sola, semana a semana, desde que lee Agronet.
#define CACAO_SEMANAS 8
struct SemanaCacao { long dia; float valor; };
static inline int leerSemanasCacao(const char* s, SemanaCacao* v, int max) {
  int n = 0; if (!s) return 0;
  while (*s && n < max) {
    char* f; long d = strtol(s, &f, 10); if (f == s || *f != ':') break;
    float x = strtof(f + 1, &f); if (d > 0 && x > 0) { v[n].dia = d; v[n].valor = x; n++; }
    while (*f && *f != ';') f++; if (*f == ';') f++; s = f;
  }
  return n;
}
static inline void escribirSemanasCacao(const SemanaCacao* v, int n, char* out, size_t tam) {
  size_t k = 0; out[0] = 0;
  for (int i = 0; i < n && k + 24 < tam; i++) k += snprintf(out + k, tam - k, "%s%ld:%.0f", i ? ";" : "", v[i].dia, v[i].valor);
}
// Anota el precio leído hoy. Si es igual al último, nada. Si el último es de hace menos de 5 días,
// se corrige ese (es la misma semana). Si no, se agrega y se bota el más viejo. true = cambió.
static inline bool anotarSemanaCacao(SemanaCacao* v, int& n, long dia, float valor) {
  if (!(valor > 0)) return false;
  if (n > 0 && fabsf(v[n - 1].valor - valor) < 0.5f) return false;
  if (n > 0 && dia - v[n - 1].dia < 5) { v[n - 1].valor = valor; return true; }
  if (n >= CACAO_SEMANAS) { for (int i = 1; i < n; i++) v[i - 1] = v[i]; n--; }
  v[n].dia = dia; v[n].valor = valor; n++; return true;
}
// "05:54" -> minutos del día (-1 si no se entiende)
static inline int minutosDeHora(const char* s) {
  int h, m; if (!s || escanearEnteros(s, "d:d", &h, &m) != 2 || h < 0 || h > 23 || m < 0 || m > 59) return -1;
  return h * 60 + m;
}
// Rumbo completo para la gráfica del viento ("SO" -> "suroeste")
static inline const char* rumboLargo(const char* p) {
  static const char* const C[8] = {"N", "NE", "E", "SE", "S", "SO", "O", "NO"};
  static const char* const L[8] = {"norte", "noreste", "este", "sureste", "sur", "suroeste", "oeste", "noroeste"};
  for (int i = 0; i < 8; i++) if (p && !strcmp(p, C[i])) return L[i];
  return "";
}
// Nombre del viento según su fuerza (escala de Beaufort, en palabras sencillas)
static inline const char* nombreViento(float kmh) {
  if (isnan(kmh)) return "";
  if (kmh < 2) return "calma"; if (kmh < 12) return "brisa suave"; if (kmh < 20) return "brisa media";
  if (kmh < 29) return "brisa fresca"; if (kmh < 50) return "viento fuerte"; if (kmh < 62) return "muy fuerte";
  return "temporal";
}
// Consejo del índice UV, según el máximo del día (como lo dice la OMS, en tono de sugerencia)
static inline const char* consejoUV(float uvMax, bool corto = false) {
  if (isnan(uvMax)) return "";
  if (uvMax >= 8) return corto ? "Sombra de 10 a 3" : "Mejor a la sombra de 10 a 3";
  if (uvMax >= 6) return corto ? "Gorra de 10 a 3" : "Gorra y sombra de 10 a 3";
  if (uvMax >= 3) return corto ? "Gorra y bloqueador" : "Gorra y bloqueador al salir";
  return "Sol suave hoy";
}
// ¿Cae el sismo dentro del mapa de la costa Pacífica (Chocó a Esmeraldas)?
#define MAPA_LAT0 -0.6f
#define MAPA_LAT1 7.6f
#define MAPA_LON0 -81.6f
#define MAPA_LON1 -75.8f
static inline bool enMapaCosta(float lat, float lon) { return lat >= MAPA_LAT0 && lat <= MAPA_LAT1 && lon >= MAPA_LON0 && lon <= MAPA_LON1; }
// 2.0.5: "2027-01-23" -> días desde 1970 (0 si no se entiende). Para el aviso de fichajes.
static inline long diasDeFecha(const char* s) {
  int y, m, d; if (!s || escanearEnteros(s, "d-d-d", &y, &m, &d) != 3 || m < 1 || m > 12 || d < 1 || d > 31) return 0;
  y -= m <= 2; long era = (y >= 0 ? y : y - 399) / 400; unsigned yoe = (unsigned)(y - era * 400);
  unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1, doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + (long)doe - 719468;
}
// 2.0.5: ¿cae el día (mes, día) en alguna de las ventanas "01-12 al 23-01, 10-06 al 12-07"? Cada
// ventana va de un día-mes a otro, ambos incluidos, y puede pasar de un año al siguiente.
static inline bool enVentanas(const char* txt, int mes, int dia) {
  int v[16], n = 0; const char* p = txt;
  while (p && *p && n < 16) {
    if (*p >= '0' && *p <= '9') { int d = 0, m = 0; if (escanearEnteros(p, "d-d", &d, &m) == 2 && d >= 1 && d <= 31 && m >= 1 && m <= 12) { v[n++] = m * 100 + d; }
      while (*p && *p != ' ' && *p != ',') p++; } else p++;
  }
  int hoy = mes * 100 + dia;
  for (int i = 0; i + 1 < n; i += 2) {
    int a = v[i], b = v[i + 1];
    if (a <= b ? (hoy >= a && hoy <= b) : (hoy >= a || hoy <= b)) return true;
  }
  return false;
}
// Escala "redonda" para las barras de Economía: el mayor valor + 15 %, a número par, mínimo 8
static inline float escalaPar(float a, float b) {
  float m = (a > b ? a : b); if (isnan(m)) m = 8; m *= 1.15f;
  int e = (int)ceilf(m); if (e & 1) e++; return e < 8 ? 8.0f : (float)e;
}
// Comparar versiones "2.0.10" con "2.0.9" por partes (la 2.0.4 comparaba como número y 2.0.5
// salía igual a 2.0.4). Devuelve >0 si a es más nueva, 0 si iguales, <0 si más vieja.
static inline int compararVersion(const char* a, const char* b) {
  for (int k = 0; k < 4; k++) {
    long x = 0, y = 0;
    if (a && *a) { x = strtol(a, (char**)&a, 10); if (*a == '.') a++; }
    if (b && *b) { y = strtol(b, (char**)&b, 10); if (*b == '.') b++; }
    if (x != y) return x > y ? 1 : -1;
  }
  return 0;
}
// Una línea del manifiesto publicado en GitHub: "SH1106_128x64 1234567 0123abcd...(32)". Busca la
// de esta pantalla y devuelve su tamaño y su MD5 (para verificar la descarga antes de instalarla).
static inline bool buscarEnManifiesto(const char* man, const char* pantalla, long* tam, char* md5, size_t nmd5) {
  size_t lp = strlen(pantalla);
  for (const char* l = man; l && *l; ) {
    while (*l == '\n' || *l == '\r' || *l == ' ') l++;
    if (!strncmp(l, pantalla, lp) && l[lp] == ' ') {
      const char* p = l + lp; char* f; long t = strtol(p, &f, 10);
      while (*f == ' ') f++;
      size_t k = 0; while (k + 1 < nmd5 && isxdigit((unsigned char)f[k])) { md5[k] = (char)tolower((unsigned char)f[k]); k++; }
      md5[k] = 0;
      if (t > 0 && k == 32) { *tam = t; return true; }
      return false;
    }
    l = strchr(l, '\n');
  }
  return false;
}

// =====================================================================
// 2.0.44 (28-dic-2026, pedido suyo): vías Pasto–Tumaco y Cali–Popayán–Pasto
// Tabla "Estado de las vías" de la Policía Nacional (policia.gov.co, oficial), la misma de la matriz 2.0.40.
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
      if (c == ' ' || c == '\n' || c == '\t' || c == '\r') { if (nt) tagFin = true; return false; }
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
static inline long diaDeFechaVia(const char* t) {
  for (const char* p = t; *p; p++) {
    if (isdigit((unsigned char)p[0]) && isdigit((unsigned char)p[1]) && p[2] == '/' && isdigit((unsigned char)p[3]) && isdigit((unsigned char)p[4]) && p[5] == '/') {
      int d = atoi(p), m = atoi(p + 3), a = atoi(p + 6);
      if (d >= 1 && d <= 31 && m >= 1 && m <= 12 && a >= 2000 && a < 2100) return diasCivil(a, m, d);
    }
  }
  return -1;
}
static inline bool contieneSinMayus(const char* t, const char* q) {
  size_t L = strlen(q);
  for (const char* p = t; *p; p++) { size_t i = 0; while (i < L && p[i] && tolower((unsigned char)p[i]) == tolower((unsigned char)q[i])) i++; if (i == L) return true; }
  return false;
}
// ¿Es de las vías Pasto–Tumaco (Ruta 10) o Cali–Popayán–Pasto (Panamericana, Ruta 25)? Por sus lugares.
static inline bool esViaSuya(const char* departamento, const char* texto) {
  if (!contieneSinMayus(departamento, "nari") && !contieneSinMayus(departamento, "cauca") && !contieneSinMayus(departamento, "valle")) return false;
  static const char* LUGARES[] = {"Tumaco", "Junín", "Junin", "Ricaurte", "Altaquer", "Llorente", "Espriella", "Pedregal", "Túquerres", "Tuquerres",
    "Mallama", "Diviso", "Chucunés", "Chucunes", "Popayán", "Popayan", "Mojarras", "Rosas", "El Bordo", "Patía", "Patia", "Remolino", "Chachagüí", "Chachagui", "Daza",
    "Panamericana", "Santander de Quilichao", "Piendamó", "Piendamo", "Jamundí", "Jamundi", "Ruta 25", "Ruta 10", "2501", "2502", "2503", "1001", "1002"};
  for (const char* l : LUGARES) if (contieneSinMayus(texto, l)) return true;
  return false;
}
// Grave = cierre total, o derrumbe, explosión, ataque, bloqueo... (sale como aviso que interrumpe)
static inline bool viaGrave(const char* cond, const char* motivo) {
  if (contieneSinMayus(cond, "total")) return true;
  static const char* GRAVES[] = {"derrumbe", "desliz", "explos", "atent", "ataque", "orden p", "bloqueo", "manifest", "paro armado", "paro camp", "paro nac", "paro de ", "accidente", "remoci", "hundim", "pérdida de banca", "perdida de banca"};
  for (const char* k : GRAVES)
    if (contieneSinMayus(motivo, k) || contieneSinMayus(cond, k)) return true;
  return false;
}
// Un texto todo en mayúsculas (la tabla viene así a veces) pasa a "Así se lee": con titulo = true, cada
// palabra con mayúscula inicial (lugares); si no, solo la primera (condición y motivo). Incluye Á É Í Ó Ú Ñ.
static inline void suavizarMayus(char* s, bool titulo) {
  bool hayMin = false; for (char* p = s; *p; p++) if (*p >= 'a' && *p <= 'z') hayMin = true;
  if (hayMin) return;
  bool ini = true, primera = true;
  for (char* p = s; *p; p++) {
    unsigned char c = (unsigned char)*p;
    bool mayus = !(ini && (titulo || primera));
    if (c >= 'A' && c <= 'Z') { if (mayus) *p = (char)(c + 32); ini = false; primera = false; }
    else if (c == 0xC3 && p[1]) { unsigned char d = (unsigned char)p[1]; if (mayus && d >= 0x80 && d <= 0x9E) p[1] = (char)(d + 0x20); p++; ini = false; primera = false; }
    else if (c >= '0' && c <= '9') { ini = false; primera = false; }
    else if (c & 0x80) { ini = false; primera = false; }
    else ini = true;
  }
}
// Texto corto de una novedad: "Cierre total: Pasto - Tumaco, El Pedregal. Derrumbe". Si pasa de
// maxLen, primero sale el nombre de la vía y luego se corta el sector en su primera coma, para que
// nunca quede cortado en la pantalla.
static inline void textoVia(const char* cond, const char* via, const char* sector, const char* motivo, char* out, size_t n, size_t maxLen = 130) {
  char c[110], v[110], s[110], m[110];
  snprintf(c, sizeof c, "%s", cond); snprintf(v, sizeof v, "%s", via); snprintf(s, sizeof s, "%s", sector); snprintf(m, sizeof m, "%s", motivo);
  suavizarMayus(c, false); suavizarMayus(v, true); suavizarMayus(s, true); suavizarMayus(m, false);
  for (int intento = 0; intento < 4; intento++) {
    if (intento == 2) { char* k = strchr(s, ','); if (k) *k = 0; }
    if (intento == 3) { char* k = strchr(m, ','); if (k) *k = 0; if (strlen(s) > 40) { s[40] = 0; char* e = strrchr(s, ' '); if (e) *e = 0; } }
    const char* vv = intento >= 1 ? "" : v;
    snprintf(out, n, "%s%s%s%s%s%s%s", c[0] ? c : "Novedad", (vv[0] || s[0]) ? ": " : "", vv, (vv[0] && s[0]) ? ", " : "", s, m[0] ? ". " : "", m);
    if (strlen(out) <= maxLen) return;
  }
  if (strlen(out) > maxLen) { out[maxLen] = 0; char* e = strrchr(out, ' '); if (e) *e = 0; size_t k = strlen(out); if (k + 4 <= n) memcpy(out + k, "...", 4); }
}

// =====================================================================
// 2.0.47 (28-dic-2026, pedido suyo): noticias que se renuevan y temas exclusivos
// =====================================================================
static inline uint32_t hashTexto(const char* s) { uint32_t h = 2166136261u; for (const char* p = s; *p; p++) { h ^= (uint8_t)*p; h *= 16777619u; } return h; }
// Lector de RSS por noticia: al cerrar cada <item> deja su título (limpio) y su fecha (<pubDate>,
// en segundos UTC; 0 si no trae). Así se pueden ordenar las más nuevas primero.
static inline long long segDeFechaRss(const char* s) {     // "Sun, 28 Dec 2026 15:04:00 GMT"
  static const char* M[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
  const char* p = strchr(s, ','); p = p ? p + 1 : s; while (*p == ' ') p++;
  int d = atoi(p); while (*p && *p != ' ') p++; while (*p == ' ') p++;
  int m = -1; for (int i = 0; i < 12; i++) if (!strncmp(p, M[i], 3)) m = i + 1;
  while (*p && *p != ' ') p++; while (*p == ' ') p++;
  int a = atoi(p); while (*p && *p != ' ') p++; while (*p == ' ') p++;
  int hh = 0, mm = 0, ss = 0; if (escanearEnteros(p, "d:d:d", &hh, &mm, &ss) < 2) return 0;
  if (d < 1 || m < 1 || a < 2000) return 0;
  return (long long)diasCivil(a, m, d) * 86400LL + hh * 3600 + mm * 60 + ss;
}
struct LectorItemsRSS {
  char ventana[12]; int nv; bool enItem, enTitulo, enFecha;
  char titulo[400]; int nt; char fecha[40]; int nf;
  void reiniciar() { nv = 0; enItem = enTitulo = enFecha = false; nt = nf = 0; titulo[0] = fecha[0] = 0; memset(ventana, 0, sizeof(ventana)); }
  bool termina(const char* t) const { int L = (int)strlen(t); return nv >= L && memcmp(ventana + nv - L, t, L) == 0; }
  long long seg() const { return segDeFechaRss(fecha); }
  // true al cerrar un </item> con título: quedan titulo y fecha
  bool alimentar(char c) {
    if (nv == (int)sizeof(ventana) - 1) { memmove(ventana, ventana + 1, nv - 1); nv--; }
    ventana[nv++] = c; ventana[nv] = 0;
    if (enTitulo) {
      if (nt < (int)sizeof(titulo) - 1) titulo[nt++] = c;
      if (termina("</title>")) {
        nt -= 8; if (nt < 0) nt = 0; titulo[nt] = 0; enTitulo = false;
        char* t = titulo; if (!strncmp(t, "<![CDATA[", 9)) { t += 9; char* f = strstr(t, "]]>"); if (f) *f = 0; memmove(titulo, t, strlen(t) + 1); }
        decodificarEntidades(titulo); sanearTexto(titulo);
      }
      return false;
    }
    if (enFecha) {
      if (nf < (int)sizeof(fecha) - 1) fecha[nf++] = c;
      if (termina("</pubDate>")) { nf -= 10; if (nf < 0) nf = 0; fecha[nf] = 0; enFecha = false; }
      return false;
    }
    if (termina("<item>")) { enItem = true; titulo[0] = fecha[0] = 0; nt = nf = 0; }
    else if (termina("</item>")) { enItem = false; return titulo[0] != 0; }
    else if (enItem && termina("<title>")) { enTitulo = true; nt = 0; }
    else if (enItem && termina("<pubDate>")) { enFecha = true; nf = 0; }
    return false;
  }
};
// Temas exclusivos: el titular tiene que nombrarlo (si no, es de otro equipo o de otra cosa)
static inline bool titularDelTema(const char* tema, const char* tit) {
  struct Ex { const char* tema; const char* claves[4]; };
  static const Ex EX[] = {{"América de Cali", {"América", "America", "Escarlata", nullptr}},
                          {"Ferrari", {"Ferrari", "Leclerc", "Hamilton", nullptr}},
                          {"Aprilia", {"Aprilia", nullptr, nullptr, nullptr}},
                          {"David Alonso", {"David Alonso", nullptr, nullptr, nullptr}}};
  for (const Ex& e : EX) if (!strcmp(tema, e.tema)) {
    bool ok = false; for (const char* k : e.claves) if (k && contieneSinMayus(tit, k)) ok = true;
    if (!ok) return false;
    if (!strcmp(tema, "América de Cali")) {
      // un fichaje o una contratación de otro club (Junior, Cúcuta, Tolima...) que solo menciona al
      // América no es del América: «Junior ficha a exjugador del América» no sale; «América ficha a...» sí
      static const char* OTROS[] = {"Junior", "Cúcuta", "Tolima", "Millonarios", "Nacional", "Santa Fe", "Medellín", "Deportivo Cali",
                                    "Once Caldas", "Pereira", "Bucaramanga", "Pasto", "Equidad", "Envigado", "Llaneros", "Fortaleza", "Boyacá", "Unión Magdalena", "Alianza"};
      static const char* FICH[] = {"fich", "refuerzo", "contrat", "llega", "firm", "traspaso", "préstamo", "prestamo", "nuevo técnico", "nuevo jugador", "se va"};
      const char* pa = nullptr; for (const char* k : e.claves) if (k) { for (const char* p = tit; *p; p++) if (!strncasecmp(p, k, strlen(k))) { if (!pa || p < pa) pa = p; break; } }
      bool fichaje = false; for (const char* f : FICH) if (contieneSinMayus(tit, f)) fichaje = true;
      if (fichaje && pa) for (const char* o : OTROS) { const char* po = strstr(tit, o); if (po && po < pa) return false; }
    }
    return true;
  }
  return true;
}
// Elige cuál de las noticias recientes (ya ordenadas, la más nueva primero) se muestra ahora:
// la más nueva que no se haya mostrado; si todas ya salieron, la siguiente a la que está, en
// rueda. vistos = huellas de las últimas que salieron (rueda de nv). Devuelve el índice o -1.
static inline int elegirNoticia(const uint32_t* huellas, int n, const uint32_t* vistos, int nvis, uint32_t actual) {
  if (n <= 0) return -1;
  for (int i = 0; i < n; i++) { bool v = huellas[i] == actual; for (int k = 0; k < nvis; k++) if (vistos[k] == huellas[i]) v = true; if (!v) return i; }
  for (int i = 0; i < n; i++) if (huellas[i] == actual) return (i + 1) % n;
  return 0;
}
