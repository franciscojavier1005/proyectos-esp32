// =====================================================================
//  villancicos.h — villancicos para el zumbador pasivo (1.7, 21-dic-2026)
//  Solo melodías de dominio público, la frase más conocida de cada una (unos 10 a 25 s).
//  1.9.4: + Los peces en el río y Campana sobre campana. 1.9.5: + Dulce Jesús mío, La marimorena,
//  Ay del Chiquirritín y Arre borriquito (10 en total). Tutaina, Vamos pastores, Niño lindo y
//  Tun tun quedan pendientes: no hallé sus notas en una fuente confiable (no se escriben de memoria).
//  Las notas van en números MIDI (60 = do central) y la duración en ms; cada villancico se sube de
//  octava hasta quedar entre 1,5 y 4,2 kHz, donde un piezo pequeño suena más.
//  Archivo independiente: se puede copiar tal cual al tablero. Solo usa tone(), noTone() y delay().
//
//  Para agregar uno: una lista { {nota, ms}, ... } (0 = silencio) y una línea en VILLANCICOS[].
// =====================================================================
#pragma once
// 2.0.28: la pausa entre notas se puede cambiar (la matriz hace parpadear la hora mientras suena)
#ifndef VILLANCICO_PAUSA
#define VILLANCICO_PAUSA delay
#endif
// 2.0.31: el tono también se puede cambiar (la matriz lo da con su volumen)
#ifndef VILLANCICO_TONO
#define VILLANCICO_TONO tone
#define VILLANCICO_SILENCIO noTone
#endif
#include <math.h>

struct NotaV { uint8_t midi; uint16_t ms; };
#define V_SIL 0

// Noche de paz (Franz Gruber, 1818). En sol: do = 91 (sol6, 1.568 Hz)
#define NP(x) (91 + (x))
static const NotaV V_NOCHE_DE_PAZ[] = {
  {NP(7),330},{NP(9),110},{NP(7),220},{NP(4),660},  {NP(7),330},{NP(9),110},{NP(7),220},{NP(4),660},
  {NP(14),440},{NP(14),220},{NP(11),660},           {NP(12),440},{NP(12),220},{NP(7),660},
  {NP(9),440},{NP(9),220},{NP(12),330},{NP(11),110},{NP(9),220}, {NP(7),330},{NP(9),110},{NP(7),220},{NP(4),660},
  {NP(9),440},{NP(9),220},{NP(12),330},{NP(11),110},{NP(9),220}, {NP(7),330},{NP(9),110},{NP(7),220},{NP(4),660},
  {NP(14),440},{NP(14),220},{NP(17),330},{NP(14),110},{NP(11),220}, {NP(12),660},{NP(16),660},
  {NP(12),330},{NP(7),110},{NP(4),220},{NP(7),330},{NP(5),110},{NP(2),220}, {NP(0),1100}
};
// Navidad, Navidad (Jingle Bells, James Pierpont, 1857). En do: do = 96 (do7, 2.093 Hz)
#define NV(x) (96 + (x))
static const NotaV V_NAVIDAD[] = {
  {NV(4),300},{NV(4),300},{NV(4),600}, {NV(4),300},{NV(4),300},{NV(4),600},
  {NV(4),300},{NV(7),300},{NV(0),450},{NV(2),150},{NV(4),1000},{V_SIL,200},
  {NV(5),300},{NV(5),300},{NV(5),450},{NV(5),150}, {NV(5),300},{NV(4),300},{NV(4),300},{NV(4),150},{NV(4),150},
  {NV(4),300},{NV(2),300},{NV(2),300},{NV(4),300}, {NV(2),600},{NV(7),600},
  {NV(4),300},{NV(4),300},{NV(4),600}, {NV(4),300},{NV(4),300},{NV(4),600},
  {NV(4),300},{NV(7),300},{NV(0),450},{NV(2),150},{NV(4),1000},{V_SIL,200},
  {NV(5),300},{NV(5),300},{NV(5),300},{NV(5),300}, {NV(5),300},{NV(4),300},{NV(4),300},{NV(4),150},{NV(4),150},
  {NV(7),300},{NV(7),300},{NV(5),300},{NV(2),300}, {NV(0),1100}
};
// Te deseamos feliz Navidad (We wish you a merry Christmas, tradicional inglés). En sol: sol = 96
#define TD(x) (96 + (x))
static const NotaV V_TE_DESEAMOS[] = {
  {TD(-5),360},
  {TD(0),360},{TD(0),180},{TD(2),180},{TD(0),180},{TD(-1),180}, {TD(-3),360},{TD(-3),360},{TD(-3),360},
  {TD(2),360},{TD(2),180},{TD(4),180},{TD(2),180},{TD(0),180},  {TD(-1),360},{TD(-5),360},{TD(-5),360},
  {TD(4),360},{TD(4),180},{TD(5),180},{TD(4),180},{TD(2),180},  {TD(0),360},{TD(-3),360},{TD(-5),180},{TD(-5),180},
  {TD(-3),360},{TD(2),360},{TD(-1),360}, {TD(0),1100}
};
// Al mundo paz (Joy to the world, Lowell Mason, 1839). En do: do = 96
#define AM(x) (96 + (x))
static const NotaV V_AL_MUNDO_PAZ[] = {
  {AM(12),560},{AM(11),420},{AM(9),140},{AM(7),840},{AM(5),280},{AM(4),560},{AM(2),560},{AM(0),840},
  {AM(7),280},{AM(9),840},{AM(9),280},{AM(11),840},{AM(11),280},{AM(12),1100},{V_SIL,150},
  {AM(12),280},{AM(12),280},{AM(11),280},{AM(9),280},{AM(7),280},{AM(7),420},{AM(5),140},{AM(4),280},
  {AM(12),280},{AM(12),280},{AM(11),280},{AM(9),280},{AM(7),280},{AM(7),420},{AM(5),140},{AM(4),280},
  {AM(4),280},{AM(4),280},{AM(4),280},{AM(4),280},{AM(4),140},{AM(5),140},{AM(7),840},
  {AM(5),140},{AM(4),140},{AM(2),280},{AM(2),280},{AM(2),140},{AM(4),140},{AM(5),840},
  {AM(4),140},{AM(2),140},{AM(0),280},{AM(12),560},{AM(9),280},{AM(7),420},{AM(5),140},{AM(4),280},{AM(5),280},{AM(4),560},{AM(2),560},{AM(0),1100}
};

// ---- 1.9.4: tradicionales españoles muy cantados en los hogares de Colombia ----
// Notas tomadas de flauta-dulce.com (versiones para flauta dulce escolar, sin ritmo escrito): el
// ritmo lo puse por sílabas (corcheas y la última nota de cada frase más larga), así que puede
// sonar algo distinto de como se canta. Tono subido para el piezo.
// Los peces en el río (tradicional español), sin la primera vuelta repetida
#define LP(x) (91 + (x))
static const NotaV V_LOS_PECES[] = {
  {LP(12),220},{LP(12),220},{LP(12),220},{LP(12),220},{LP(11),220},{LP(9),220},{LP(11),220},{LP(9),220},{LP(11),220},{LP(8),220},{LP(4),440},{V_SIL,120},
  {LP(14),220},{LP(14),220},{LP(14),220},{LP(14),220},{LP(12),220},{LP(11),220},{LP(12),220},{LP(11),220},{LP(12),220},{LP(11),220},{LP(9),440},{V_SIL,120},
  {LP(9),220},{LP(11),220},{LP(12),220},{LP(12),220},{LP(12),220},{LP(12),220},{LP(12),220},{LP(12),440},{V_SIL,120},
  {LP(12),220},{LP(14),220},{LP(12),220},{LP(14),220},{LP(12),220},{LP(11),220},{LP(11),440},{V_SIL,120},
  {LP(11),220},{LP(12),220},{LP(14),220},{LP(12),220},{LP(14),220},{LP(12),220},{LP(11),220},{LP(11),440},{V_SIL,120},
  {LP(9),220},{LP(8),220},{LP(9),220},{LP(11),220},{LP(12),220},{LP(9),220},{LP(9),440},{V_SIL,120},
  {LP(12),220},{LP(12),220},{LP(12),220},{LP(12),220},{LP(12),220},{LP(12),220},{LP(14),220},{LP(12),220},{LP(14),220},{LP(12),220},{LP(11),440},{V_SIL,120},
  {LP(12),220},{LP(14),220},{LP(12),220},{LP(14),220},{LP(12),220},{LP(11),220},{LP(11),220},{LP(9),220},{LP(8),220},{LP(9),220},{LP(11),220},{LP(12),220},{LP(9),700},{V_SIL,120}
};
// Campana sobre campana (tradicional andaluz)
#define CS(x) (91 + (x))
static const NotaV V_CAMPANA[] = {
  {CS(5),220},{CS(5),220},{CS(5),220},{CS(5),220},{CS(4),220},{CS(5),220},{CS(7),220},{CS(4),220},{CS(0),440},{V_SIL,120},
  {CS(7),220},{CS(7),220},{CS(9),220},{CS(10),220},{CS(9),220},{CS(7),220},{CS(9),220},{CS(7),220},{CS(5),440},{V_SIL,120},
  {CS(9),220},{CS(12),220},{CS(12),220},{CS(14),220},{CS(12),220},{CS(10),220},{CS(14),220},{CS(12),440},{V_SIL,120},
  {CS(12),220},{CS(14),220},{CS(12),220},{CS(14),220},{CS(16),220},{CS(17),220},{CS(9),440},{V_SIL,120},
  {CS(14),220},{CS(12),220},{CS(10),220},{CS(9),220},{CS(7),220},{CS(5),440},{V_SIL,120},
  {CS(9),220},{CS(10),220},{CS(9),220},{CS(7),220},{CS(5),220},{CS(12),220},{CS(14),220},{CS(12),220},{CS(10),220},{CS(9),440},{V_SIL,120},
  {CS(12),220},{CS(12),220},{CS(11),220},{CS(7),220},{CS(12),220},{CS(10),220},{CS(9),220},{CS(7),220},{CS(5),700},{V_SIL,120}
};

// ---- 1.9.5: cuatro más que él escogió (21-dic-2026) ----
// La marimorena, Ay del Chiquirritín y Arre borriquito: notas de flauta-dulce.com, ritmo por sílabas.
// Arre borriquito va con la primera frase y el coro (más corto). Dulce Jesús mío (gozos de la novena):
// notas de un blog escolar que no trae octavas ni ritmo; se siguió el contorno de la melodía y el DO
// final va grave, así que el final puede sonar distinto de como se canta.
// Dulce Jesús mío
#define DJ(x) (91 + (x))
static const NotaV V_DULCE_JESUS[] = {
  {DJ(12),220},{DJ(12),220},{DJ(12),220},{DJ(11),220},{DJ(12),220},{DJ(9),220},{DJ(14),220},{DJ(14),220},{DJ(14),220},{DJ(12),220},{DJ(10),220},{DJ(7),440},{V_SIL,120},
  {DJ(12),220},{DJ(12),220},{DJ(12),220},{DJ(11),220},{DJ(12),220},{DJ(9),220},{DJ(14),220},{DJ(14),220},{DJ(14),220},{DJ(12),220},{DJ(10),220},{DJ(7),440},{V_SIL,120},
  {DJ(5),220},{DJ(5),220},{DJ(5),220},{DJ(7),220},{DJ(9),220},{DJ(9),220},{DJ(9),220},{DJ(9),220},{DJ(5),220},{DJ(9),220},{DJ(12),220},{DJ(10),220},{DJ(9),220},{DJ(7),220},{DJ(0),440},{V_SIL,120},
  {DJ(5),220},{DJ(5),220},{DJ(5),220},{DJ(7),220},{DJ(9),220},{DJ(9),220},{DJ(9),220},{DJ(9),220},{DJ(5),220},{DJ(9),220},{DJ(12),220},{DJ(10),220},{DJ(9),220},{DJ(7),220},{DJ(0),700},{V_SIL,120}
};
// La marimorena (tradicional español)
#define MM(x) (91 + (x))
static const NotaV V_MARIMORENA[] = {
  {MM(0),220},{MM(0),220},{MM(0),220},{MM(2),220},{MM(4),220},{MM(4),220},{MM(7),220},{MM(7),220},{MM(7),220},{MM(7),220},{MM(5),220},{MM(2),440},{V_SIL,120},
  {MM(5),220},{MM(5),220},{MM(4),220},{MM(5),220},{MM(7),220},{MM(9),220},{MM(7),220},{MM(5),220},{MM(4),220},{MM(2),220},{MM(2),220},{MM(0),440},{V_SIL,120},
  {MM(7),220},{MM(12),220},{MM(12),220},{MM(12),220},{MM(12),220},{MM(11),220},{MM(14),220},{MM(12),440},{V_SIL,120},
  {MM(9),220},{MM(11),220},{MM(12),220},{MM(14),220},{MM(12),220},{MM(11),220},{MM(9),220},{MM(7),440},{V_SIL,120},
  {MM(7),220},{MM(12),220},{MM(11),220},{MM(9),220},{MM(11),220},{MM(9),220},{MM(7),440},{V_SIL,120},
  {MM(9),220},{MM(7),220},{MM(7),220},{MM(7),220},{MM(7),220},{MM(5),220},{MM(4),220},{MM(2),220},{MM(0),440},{V_SIL,120},
  {MM(0),220},{MM(0),220},{MM(0),220},{MM(2),220},{MM(4),220},{MM(4),220},{MM(7),220},{MM(7),220},{MM(7),220},{MM(7),220},{MM(5),220},{MM(2),440},{V_SIL,120},
  {MM(5),220},{MM(5),220},{MM(4),220},{MM(5),220},{MM(7),220},{MM(9),220},{MM(7),220},{MM(5),220},{MM(4),220},{MM(2),220},{MM(2),220},{MM(0),700},{V_SIL,120}
};
// Ay del Chiquirritín (tradicional español)
#define CQ(x) (91 + (x))
static const NotaV V_CHIQUIRRITIN[] = {
  {CQ(7),220},{CQ(7),220},{CQ(7),220},{CQ(7),220},{CQ(7),220},{CQ(7),220},{CQ(9),220},{CQ(7),220},{CQ(6),220},{CQ(7),220},{CQ(9),440},{V_SIL,120},
  {CQ(7),220},{CQ(7),220},{CQ(7),220},{CQ(6),220},{CQ(7),220},{CQ(9),220},{CQ(6),220},{CQ(2),440},{V_SIL,120},
  {CQ(12),220},{CQ(9),220},{CQ(6),220},{CQ(6),220},{CQ(4),220},{CQ(2),220},{CQ(14),220},{CQ(14),220},{CQ(14),220},{CQ(14),220},{CQ(14),440},{V_SIL,120},
  {CQ(2),220},{CQ(4),220},{CQ(6),220},{CQ(6),220},{CQ(7),220},{CQ(9),220},{CQ(11),220},{CQ(6),220},{CQ(9),220},{CQ(7),440},{V_SIL,120},
  {CQ(11),220},{CQ(11),220},{CQ(12),220},{CQ(11),220},{CQ(12),220},{CQ(14),220},{CQ(11),220},{CQ(7),220},{CQ(14),220},{CQ(11),220},{CQ(7),220},{CQ(9),220},{CQ(6),220},{CQ(2),440},{V_SIL,120},
  {CQ(12),220},{CQ(9),220},{CQ(6),220},{CQ(6),220},{CQ(4),220},{CQ(2),220},{CQ(12),220},{CQ(14),220},{CQ(12),220},{CQ(6),220},{CQ(9),220},{CQ(7),700},{V_SIL,120}
};
// Arre borriquito (tradicional español), estrofa corta y coro
#define AB(x) (91 + (x))
static const NotaV V_ARRE_BORRIQUITO[] = {
  {AB(4),220},{AB(5),220},{AB(7),220},{AB(7),220},{AB(5),220},{AB(4),220},{AB(7),220},{AB(7),440},{V_SIL,120},
  {AB(7),220},{AB(9),220},{AB(7),220},{AB(5),220},{AB(4),220},{AB(2),220},{AB(0),220},{AB(4),440},{V_SIL,120},
  {AB(5),220},{AB(5),220},{AB(5),220},{AB(9),220},{AB(5),220},{AB(5),440},{V_SIL,120},
  {AB(5),220},{AB(7),220},{AB(9),220},{AB(10),220},{AB(12),220},{AB(12),440},{V_SIL,120},
  {AB(14),220},{AB(12),220},{AB(10),220},{AB(9),220},{AB(7),220},{AB(5),440},{V_SIL,120},
  {AB(4),220},{AB(2),220},{AB(0),220},{AB(12),220},{AB(9),220},{AB(9),440},{V_SIL,120},
  {AB(5),220},{AB(5),220},{AB(5),220},{AB(9),220},{AB(5),220},{AB(5),440},{V_SIL,120},
  {AB(5),220},{AB(7),220},{AB(9),220},{AB(10),220},{AB(12),440},{V_SIL,120},
  {AB(14),220},{AB(12),220},{AB(10),220},{AB(9),220},{AB(7),220},{AB(5),440},{V_SIL,120},
  {AB(4),220},{AB(2),220},{AB(0),220},{AB(12),220},{AB(5),700},{V_SIL,120}
};

struct Villancico { const char* nombre; const NotaV* notas; uint16_t n; };
#define V_N(x) ((uint16_t)(sizeof(x) / sizeof((x)[0])))
static const Villancico VILLANCICOS[] = {
  {"Noche de paz", V_NOCHE_DE_PAZ, V_N(V_NOCHE_DE_PAZ)},
  {"Navidad, Navidad", V_NAVIDAD, V_N(V_NAVIDAD)},
  {"Te deseamos feliz Navidad", V_TE_DESEAMOS, V_N(V_TE_DESEAMOS)},
  {"Al mundo paz", V_AL_MUNDO_PAZ, V_N(V_AL_MUNDO_PAZ)},
  {"Los peces en el río", V_LOS_PECES, V_N(V_LOS_PECES)},              // 1.9.4
  {"Campana sobre campana", V_CAMPANA, V_N(V_CAMPANA)},                 // 1.9.4
  {"Dulce Jesús mío", V_DULCE_JESUS, V_N(V_DULCE_JESUS)},               // 1.9.5
  {"La marimorena", V_MARIMORENA, V_N(V_MARIMORENA)},                   // 1.9.5
  {"Ay del Chiquirritín", V_CHIQUIRRITIN, V_N(V_CHIQUIRRITIN)},         // 1.9.5
  {"Arre borriquito", V_ARRE_BORRIQUITO, V_N(V_ARRE_BORRIQUITO)},       // 1.9.5
};
#define N_VILLANCICOS ((int)(sizeof(VILLANCICOS) / sizeof(VILLANCICOS[0])))

#ifndef VILLANCICO_TRANSPONER
#define VILLANCICO_TRANSPONER 0   // semitonos; la matriz 2.0.42 usa -12 (una octava más abajo, más suave)
#endif
static inline uint16_t hzMidi(uint8_t m) { return m ? (uint16_t)(440.0 * pow(2.0, (m - 69 + VILLANCICO_TRANSPONER) / 12.0) + 0.5) : 0; }
// ¿Época de villancicos? Del 1 de diciembre al 6 de enero (Reyes)
static inline bool epocaVillancicos(int mes, int dia) { return mes == 12 || (mes == 1 && dia <= 6); }
// Toca uno entero (bloquea: unos 10 a 20 s). pin < 0 = sin zumbador
static void tocarVillancico(int i, int pin) {
  if (pin < 0 || N_VILLANCICOS == 0) return;
  const Villancico& v = VILLANCICOS[((i % N_VILLANCICOS) + N_VILLANCICOS) % N_VILLANCICOS];
#ifdef VILLANCICO_CORTAR
  VILLANCICO_CORTAR = false;                       // 2.0.38: en la matriz, el botón BOOT lo puede silenciar
#endif
  for (uint16_t k = 0; k < v.n; k++) {
    uint32_t d = v.notas[k].ms; uint16_t f = hzMidi(v.notas[k].midi);
    if (f) VILLANCICO_TONO(pin, f); else VILLANCICO_SILENCIO(pin);
    VILLANCICO_PAUSA(d * 9 / 10); VILLANCICO_SILENCIO(pin); VILLANCICO_PAUSA(d - d * 9 / 10);
  }
  VILLANCICO_SILENCIO(pin);
}
