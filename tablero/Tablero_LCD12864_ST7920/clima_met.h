// =====================================================================
//  clima_met.h — lectura del pronóstico de MET Norway (respaldo del clima).
//  Sin Arduino: solo ArduinoJson y logica.h, para probarlo en el PC.
// =====================================================================
#pragma once
#include <ArduinoJson.h>
#include "logica.h"

#ifndef DESFASE_COL
#define DESFASE_COL (-5 * 3600)          // Colombia: UTC-5 todo el año
#endif

#ifndef MAX_DIAS
#define MAX_DIAS 6               // 1.4 (20-dic): hoy y 5 días más = dos pantallas de 3, sin huecos
#endif

struct Clima {
  float temp = NAN, sensacion = NAN, humedad = NAN, presion = NAN, viento = NAN, vientoDir = NAN, precip = NAN, uv = NAN;
  int codigo = -1; bool dia = true;
  float presionHace3h = NAN;
  int nHoras = 0; long long horaSeg[12]; float horaTemp[12]; int horaProb[12]; int horaCod[12]; float horaMm[12];
  int nDias = 0; long long diaSeg[MAX_DIAS]; float diaMax[MAX_DIAS], diaMin[MAX_DIAS], diaUv[MAX_DIAS], diaMm[MAX_DIAS]; int diaProb[MAX_DIAS], diaCod[MAX_DIAS];
  char salida[6] = "--:--", puesta[6] = "--:--";
  char fuente[12] = "";        // "Open-Meteo" o "MET Norway" (respaldo)
};

static inline float numeroJ(JsonVariantConst v) { return v.isNull() ? NAN : v.as<float>(); }

// Solo los campos que se usan: el documento queda en unos 20 KB
static void filtroMet(JsonDocument& filtro) {
  JsonObject f = filtro["properties"]["timeseries"].add<JsonObject>();
  f["time"] = true;
  JsonObject det = f["data"]["instant"]["details"].to<JsonObject>();
  det["air_temperature"] = true; det["relative_humidity"] = true; det["air_pressure_at_sea_level"] = true;
  det["wind_speed"] = true; det["wind_from_direction"] = true;
  f["data"]["next_1_hours"]["summary"]["symbol_code"] = true;
  f["data"]["next_1_hours"]["details"]["precipitation_amount"] = true;
  f["data"]["next_6_hours"]["summary"]["symbol_code"] = true;
  f["data"]["next_6_hours"]["details"]["precipitation_amount"] = true;
}

// Llena c solo si el JSON trae datos; si no, c queda como estaba (último dato bueno).
// Horas de MET en UTC; ahoraU en segundos UTC.
static bool leerClimaMet(JsonDocument& doc, long long ahoraU, double lat, double lon, Clima& c) {
  JsonArray ts = doc["properties"]["timeseries"];
  if (ts.size() < 2) return false;
  // la primera entrada que no sea del pasado (la hora en curso)
  long long horaU = ahoraU / 3600 * 3600;
  int i0 = -1;
  for (int i = 0; i < (int)ts.size(); i++) { if (isoASegundos(ts[i]["time"] | "") >= horaU) { i0 = i; break; } }
  if (i0 < 0) return false;                       // todo el pronóstico es del pasado: no sirve
  JsonObject a = ts[i0]["data"];
  JsonObject ad = a["instant"]["details"];
  float t = numeroJ(ad["air_temperature"]);
  if (isnan(t)) return false;
  const char* sim = a["next_1_hours"]["summary"]["symbol_code"] | (const char*)(a["next_6_hours"]["summary"]["symbol_code"] | "");
  float vMs = numeroJ(ad["wind_speed"]);
  c.temp = t; c.humedad = numeroJ(ad["relative_humidity"]); c.presion = numeroJ(ad["air_pressure_at_sea_level"]);
  c.viento = isnan(vMs) ? NAN : vMs * 3.6f; c.vientoDir = numeroJ(ad["wind_from_direction"]);
  c.sensacion = sensacionTermica(t, c.humedad, vMs);
  c.precip = numeroJ(a["next_1_hours"]["details"]["precipitation_amount"]);
  c.uv = NAN; c.presionHace3h = NAN;
  c.codigo = codigoMet(sim);
  long long loc0 = isoASegundos(ts[i0]["time"] | "") + DESFASE_COL;
  // salida y puesta del sol calculadas (MET no las trae en este servicio)
  double sal, pue; solMinutosUTC(diaDelAnio(loc0), lat, lon, &sal, &pue);
  sal += DESFASE_COL / 60; pue += DESFASE_COL / 60;
  minutosAHora(sal, c.salida, sizeof(c.salida)); minutosAHora(pue, c.puesta, sizeof(c.puesta));
  int dn = esDiaMet(sim);
  if (dn >= 0) c.dia = dn == 1;
  else { double m = (double)(((loc0 % 86400) + 86400) % 86400) / 60.0; c.dia = m >= sal && m < pue; }
  c.nHoras = 0;
  AcumDias ac; ac.reiniciar(loc0);
  for (int i = i0; i < (int)ts.size(); i++) {
    JsonObject d = ts[i]["data"];
    long long loc = isoASegundos(ts[i]["time"] | "") + DESFASE_COL;
    float tt = numeroJ(d["instant"]["details"]["air_temperature"]);
    bool hay1 = !d["next_1_hours"].isNull();
    const char* s1 = hay1 ? (d["next_1_hours"]["summary"]["symbol_code"] | "") : (d["next_6_hours"]["summary"]["symbol_code"] | "");
    float mm = hay1 ? numeroJ(d["next_1_hours"]["details"]["precipitation_amount"])
                    : numeroJ(d["next_6_hours"]["details"]["precipitation_amount"]);
    if (hay1 && c.nHoras < 12) {
      int k = c.nHoras++;
      c.horaSeg[k] = loc; c.horaTemp[k] = tt; c.horaProb[k] = -1;
      c.horaCod[k] = codigoMet(s1); c.horaMm[k] = mm;
    }
    ac.agregar(loc, tt, mm, codigoMet(s1));
  }
  c.nDias = ac.n;
  for (int k = 0; k < ac.n; k++) {
    c.diaSeg[k] = ac.dia[k]; c.diaMax[k] = ac.maxima(k); c.diaMin[k] = ac.minima(k);
    c.diaMm[k] = ac.mm[k]; c.diaCod[k] = ac.cod[k]; c.diaProb[k] = -1; c.diaUv[k] = NAN;
  }
  snprintf(c.fuente, sizeof(c.fuente), "MET Norway");
  return true;
}
