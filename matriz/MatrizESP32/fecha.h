// =====================================================================
//  fecha.h — fecha con el día de la semana y festivos de Colombia (1.7, 21-dic-2026)
//  Todo se calcula en la placa, sin internet:
//   - fijos: 1 ene, 1 may, 20 jul, 7 ago, 8 dic, 25 dic
//   - Ley Emiliani (Ley 51 de 1983): pasan al lunes siguiente si no caen en lunes:
//     6 ene, 19 mar, 29 jun, 15 ago, 12 oct, 1 nov, 11 nov
//   - de la Pascua (algoritmo de Meeus/Jones/Butcher): Jueves y Viernes Santo, y el lunes de la
//     Ascensión (+43 días), del Corpus Christi (+64) y del Sagrado Corazón (+71)
//  Archivo independiente: se puede copiar tal cual al tablero (no usa nada de la matriz).
// =====================================================================
#pragma once
#include <stdio.h>

static const char* const FECHA_DIAS[7]   = {"domingo", "lunes", "martes", "miércoles", "jueves", "viernes", "sábado"};
static const char* const FECHA_MESES[12] = {"enero", "febrero", "marzo", "abril", "mayo", "junio", "julio",
                                            "agosto", "septiembre", "octubre", "noviembre", "diciembre"};

// Días contados desde el 1 de enero de 1970 (calendario gregoriano), y su inverso
static inline long fechaDias(int a, int m, int d) {
  a -= m <= 2; long era = (a >= 0 ? a : a - 399) / 400; long ae = a - era * 400;
  long dda = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1; long dde = ae * 365 + ae / 4 - ae / 100 + dda;
  return era * 146097 + dde - 719468;
}
static inline void fechaDeDias(long z, int& a, int& m, int& d) {
  z += 719468; long era = (z >= 0 ? z : z - 146096) / 146097; long dde = z - era * 146097;
  long ae = (dde - dde / 1460 + dde / 36524 - dde / 146096) / 365; long dda = dde - (365 * ae + ae / 4 - ae / 100);
  long mp = (5 * dda + 2) / 153; d = (int)(dda - (153 * mp + 2) / 5 + 1); m = (int)(mp < 10 ? mp + 3 : mp - 9);
  a = (int)(ae + era * 400 + (m <= 2));
}
static inline int fechaDiaSemana(long dias) { long r = (dias + 4) % 7; return (int)(r < 0 ? r + 7 : r); }   // 0 = domingo

// Domingo de Pascua (algoritmo anónimo gregoriano), como días desde 1970
static inline long fechaPascua(int a) {
  int A = a % 19, b = a / 100, c = a % 100, d = b / 4, e = b % 4, f = (b + 8) / 25, g = (b - f + 1) / 3;
  int h = (19 * A + b - d - g + 15) % 30, i = c / 4, k = c % 4, l = (32 + 2 * e + 2 * i - h - k) % 7;
  int m = (A + 11 * h + 22 * l) / 451, mes = (h + l - 7 * m + 114) / 31, dia = (h + l - 7 * m + 114) % 31 + 1;
  return fechaDias(a, mes, dia);
}
// Lunes siguiente (o el mismo día si ya es lunes)
static inline long fechaAlLunes(long dias) { int s = fechaDiaSemana(dias); return dias + (s == 1 ? 0 : (8 - s) % 7); }

// Nombre del festivo de ese día, o nullptr si no es festivo
static inline const char* festivoColombia(int a, int m, int d) {
  long hoy = fechaDias(a, m, d);
  struct Fijo { int m, d; const char* n; };
  static const Fijo FIJOS[] = { {1, 1, "Año Nuevo"}, {5, 1, "Día del Trabajo"}, {7, 20, "Día de la Independencia"},
                                {8, 7, "Batalla de Boyacá"}, {12, 8, "Inmaculada Concepción"}, {12, 25, "Navidad"} };
  for (const Fijo& f : FIJOS) if (f.m == m && f.d == d) return f.n;
  static const Fijo LUNES[] = { {1, 6, "Reyes Magos"}, {3, 19, "San José"}, {6, 29, "San Pedro y San Pablo"},
                                {8, 15, "Asunción de la Virgen"}, {10, 12, "Día de la Raza"}, {11, 1, "Todos los Santos"},
                                {11, 11, "Independencia de Cartagena"} };
  for (const Fijo& f : LUNES) if (fechaAlLunes(fechaDias(a, f.m, f.d)) == hoy) return f.n;
  long p = fechaPascua(a);
  if (hoy == p - 3)  return "Jueves Santo";
  if (hoy == p - 2)  return "Viernes Santo";
  if (hoy == p + 43) return "Ascensión del Señor";
  if (hoy == p + 64) return "Corpus Christi";
  if (hoy == p + 71) return "Sagrado Corazón";
  return nullptr;
}
// 2.0.8 (23-dic-2026): fechas especiales que no son festivo (o que él quiere saludar aunque lo sean).
// Él pidió que el día del evento parpadee, para saber que es una fecha especial. Devuelve el rótulo que
// parpadea ("¡Feliz Navidad!") y, en "nombre", lo que se agrega a la fecha. nullptr si no hay.
// N-ésimo día de la semana (0 = domingo) de un mes; n = -1 para el último
static inline long fechaNesimo(int a, int m, int sem, int n) {
  if (n > 0) { long d = fechaDias(a, m, 1); while (fechaDiaSemana(d) != sem) d++; return d + 7 * (n - 1); }
  long d = fechaDias(m == 12 ? a + 1 : a, m == 12 ? 1 : m + 1, 1) - 1; while (fechaDiaSemana(d) != sem) d--; return d;
}
static inline const char* fechaEspecial(int a, int m, int d, const char** nombre) {
  long hoy = fechaDias(a, m, d);
  struct Esp { int m, d; const char* rot; const char* nom; };
  static const Esp FIJAS[] = {
    {1, 1, "¡Feliz Año Nuevo!", "Año Nuevo"}, {2, 14, "¡Día del Amor!", "San Valentín"}, {3, 8, "¡Día de la Mujer!", "Día Internacional de la Mujer"}, {3, 19, "¡Día del Hombre!", "Día del Hombre"},
    {3, 22, "¡Día del Agua!", "Día Mundial del Agua"}, {4, 22, "¡Día de la Tierra!", "Día de la Tierra"}, {4, 23, "¡Día del Idioma!", "Día del Idioma y del Libro"},
    {5, 15, "¡Día del Maestro!", "Día del Maestro"}, {5, 21, "¡Afrocolombianidad!", "Día de la Afrocolombianidad"},
    {6, 5, "¡Día del Ambiente!", "Día Mundial del Medio Ambiente"}, {10, 31, "¡Día de los Niños!", "Halloween y Día de los Niños"},
    {12, 7, "¡Noche de Velitas!", "Noche de las Velitas"}, {12, 24, "¡Nochebuena!", "Nochebuena"}, {12, 25, "¡Feliz Navidad!", "Navidad"},
    {12, 28, "¡Inocentes!", "Día de los Santos Inocentes"}, {12, 31, "¡Fin de Año!", "último día del año"} };
  for (const Esp& e : FIJAS) if (e.m == m && e.d == d) { if (nombre) *nombre = e.nom; return e.rot; }
  struct Mov { int m, sem, n; const char* rot; const char* nom; };       // fechas que cambian de día cada año (Colombia)
  static const Mov MOV[] = { {4, 6, -1, "¡Día del Niño!", "Día del Niño (último sábado de abril)"},
    {5, 0, 2, "¡Día de la Madre!", "Día de la Madre"}, {6, 0, 3, "¡Día del Padre!", "Día del Padre"},
    {9, 6, 3, "¡Amor y Amistad!", "Día del Amor y la Amistad"} };
  for (const Mov& v : MOV) if (v.m == m && fechaNesimo(a, v.m, v.sem, v.n) == hoy) { if (nombre) *nombre = v.nom; return v.rot; }
  return nullptr;
}
// Lo que se agrega al saludo en la temporada que se acerca: Navidad del 1 al 24 de diciembre,
// Año Nuevo del 26 de diciembre al 6 de enero (el 25 y el 1 ya tienen su fecha especial)
static inline const char* saludoTemporada(int m, int d) {
  if (m == 12 && d <= 25) return "¡Feliz Navidad!";
  if ((m == 12 && d >= 26) || (m == 1 && d <= 6)) return "¡Feliz Año Nuevo!";
  return nullptr;
}
// "Lunes 21 de diciembre" (mayúscula inicial; la matriz dibuja las tildes de las minúsculas)
static inline void textoFecha(int a, int m, int d, char* out, size_t n) {
  const char* dia = FECHA_DIAS[fechaDiaSemana(fechaDias(a, m, d))];
  snprintf(out, n, "%c%s %d de %s", dia[0] - 32, dia + 1, d, FECHA_MESES[(m - 1) % 12]);
}
