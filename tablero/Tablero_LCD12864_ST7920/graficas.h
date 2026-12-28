// graficas.h — 2.0.5 (24-dic-2026, pedido del dueño): las siete gráficas de muestra, ahora
// con los datos reales del tablero. Reemplazan pantallas de texto donde una gráfica se entiende
// mejor; donde hay mucha información (listas de precios, noticias) todo sigue como estaba.
//   Próximas horas  -> curva de temperatura y barras de lluvia de las próximas 12 horas
//   Detalle clima   -> tres pantallas: viento (rosa con flecha), índice UV (escala) y el sol hoy (arco)
//   Cacao           -> se suma «Cacao por semana» (barras de las últimas 8 semanas de Agronet)
//   Sismos          -> el sismo cerca de la costa sale en un mapa del Pacífico, con Tumaco
//   Economía        -> la primera pantalla compara inflación, meta del 3 % y tasa del BanRep
// Va incluido en el .ino justo antes de subpantallas(): usa sus funciones de dibujo.

static int altoFuente(const uint8_t* f) { fuente(f); return u8f.getFontAscent(); }
// "05:54" -> "5:54"
static const char* sinCeroHora(const char* h) { return (h && h[0] == '0' && h[1] && h[1] != ':') ? h + 1 : h; }
// barra redondeada en color, recta en las de un color (allí 1 píxel de curva no se nota)
static void barra(int x, int y, int w, int h, uint16_t c) {
  if (w <= 0 || h <= 0) return;
#if ES_COLOR
  int r = h < 6 || w < 6 ? 1 : 3; dsp.fillRoundRect(x, y, w, h, r, c);
#else
  dsp.fillRect(x, y, w, h, c);
#endif
}
static void gotaLluvia(int x, int y, int r, uint16_t c) {        // gota: punta arriba, panza abajo
  dsp.fillCircle(x, y, r, c); dsp.fillTriangle(x - r, y - 1, x + r, y - 1, x, y - 2 * r - 1, c);
}

// ---------------- 1. Próximas 12 horas ----------------
int paginasHorasGrafica() {
  int ok = 0; for (int i = 0; i < clima.nHoras && i < 12; i++) if (!isnan(clima.horaTemp[i])) ok++;
  return ok >= 4 ? 1 : 0;
}
// 2.0.29 (26-dic, pedido suyo: «¿es de precipitación o temperatura? algo falta allí»): leyenda arriba
// (línea con punto = temperatura, barra hueca = probabilidad de lluvia), curva más delgada en 128x64,
// la máxima y la mínima escritas sobre sus puntos, y las barras de lluvia huecas en blanco y negro
// para que no se confundan con la curva. Las horas siguen cada 3.
static void barraLluvia(int x, int y, int w, int h, uint16_t c) {
#if ES_COLOR
  barra(x, y, w, h, c);
#else
  if (h <= 2) { dsp.drawFastHLine(x, y + h - 1, w, c); return; }
  dsp.drawRect(x, y, w, h + 1, c);                              // hueca: solo el borde
#endif
}
void dibujarHorasGrafica() {
  int top = cabecera(TAM == 0 ? "Próximas 12 h" : "Próximas 12 horas", COL.azul, horaCab ? horaCab : horaTxt);
  int n = clima.nHoras < 12 ? clima.nHoras : 12;
  float mn = 1e9f, mx = -1e9f; int iMax = -1, iMin = -1;
  for (int i = 0; i < n; i++) { float t = clima.horaTemp[i]; if (isnan(t)) continue; if (t < mn) { mn = t; iMin = i; } if (t > mx) { mx = t; iMax = i; } }
  if (iMax < 0 || n < 2) { fuente(F_TXT); texto(2, top + altoLinea, "Sin pronóstico por horas", COL.tenue); return; }
  float lo = floorf(mn) - 1, hi = ceilf(mx) + 1;
  int aC = altoFuente(F_CHICA);
  int yAbajo = H - 2;                            // la barra de tiempo ocupa la última fila
  char b[32];
  // leyenda: en las grandes, arriba; en 128x64 no hay renglón libre, así que va a la derecha de la
  // gráfica: «temp.» a la altura de la curva y «lluvia» a la de las barras
  int yLey = top + aC + 4;
  if (TAM > 0) {
    fuente(F_CHICA); int x = 2, m = yLey - aC / 2 + (TAM == 0 ? 0 : 1);
    int lg = TAM == 0 ? 8 : 14;
    dsp.drawLine(x, m, x + lg, m, COL.ambar); if (TAM > 0) dsp.drawLine(x, m + 1, x + lg, m + 1, COL.ambar);
    dsp.fillCircle(x + lg / 2, m, TAM == 0 ? 1 : 2, COL.ambar); x += lg + 3;
    const char* tT = TAM == 0 ? "temp." : "temperatura"; texto(x, yLey, tT, COL.texto); x += ancho(tT) + (TAM == 0 ? 6 : 12);
    int bw = TAM == 0 ? 5 : 8, bh = TAM == 0 ? 6 : 9;
    barraLluvia(x, yLey - bh, bw, bh - 1, ES_COLOR ? COL.azul : 1); x += bw + 3;
    const char* tL = TAM == 0 ? "lluvia %" : "probabilidad de lluvia"; texto(x, yLey, tL, COL.texto);
  }
  int yT, x0, x1 = W - 4;
  if (TAM == 0) { fuente(F_CHICA); x1 = W - 4 - ancho("lluvia") - 3; }
  if (TAM == 0) { yT = top + aC + 3; x0 = 5; lo = mn; hi = mx; if (hi - lo < 2) { lo = (mn + mx) / 2 - 1; hi = lo + 2; } }   // 128x64: la cifra va junto al punto
  else {
    yT = yLey + aC + 14;
    fuente(F_CHICA); snprintf(b, sizeof b, "%.0f°", hi); x0 = ancho(b) + 22;
    texto(18, yT + aC / 2, b, COL.tenue);
    char hm[10]; horaDe(clima.horaSeg[iMax], hm, sizeof hm); char mxs[8]; fmtNum(mx, 0, mxs, sizeof mxs);
    snprintf(b, sizeof b, "máxima %s° a las %s", mxs, sinCeroHora(hm)); textoDer(W - 2, yLey, b, COL.texto);
  }
  int yLl = yAbajo - aC - (TAM == 0 ? 1 : 6);    // piso de las barras de lluvia
  int hLl = TAM == 0 ? 8 : (H - top) / 6;        // barra de lluvia más alta (100 %)
  int yB = yLl - hLl - (TAM == 0 ? 4 : 8);
  if (TAM > 0) { fuente(F_CHICA); snprintf(b, sizeof b, "%.0f°", lo); texto(18, yB + aC / 2, b, COL.tenue); }
  auto X = [&](int i) { return x0 + (x1 - x0) * i / (n - 1); };
  auto Y = [&](float t) { return yB - (int)((t - lo) / (hi - lo) * (yB - yT) + 0.5f); };
  int paso = (x1 - x0) / (n - 1), w = paso - (TAM == 0 ? 3 : 4); if (w < 2) w = 2;
  float rv = revelado(); int nVer = (int)ceilf(n * rv);   // 2.0.37 (pedido suyo): la gráfica se dibuja sola
  // lluvia: probabilidad (o milímetros si el servicio no da probabilidad)
  for (int i = 0; i < n; i++) {
    int p = clima.horaProb[i];
    if (p < 0 && !isnan(clima.horaMm[i])) p = (int)(clima.horaMm[i] * 20); if (p > 100) p = 100;
    if (p <= 0) continue;
    int h = (int)(p * hLl / 100 * rv); if (h < 1) h = 1;   // 2.0.37: las barras crecen al entrar
    int x = X(i) - w / 2; if (x < x0 - w / 2) x = x0 - w / 2;
    barraLluvia(x, yLl - h, w, h, ES_COLOR ? (p >= 60 ? COL.azul : RGB565(0x5A, 0x7A, 0xB0)) : 1);
  }
  dsp.drawFastHLine(x0 - 2, yLl, x1 - x0 + 4, COL.tenue);
  if (TAM > 0) gotaLluvia(8, yLl - 5, 3, COL.azul);
#if ES_COLOR
  // área bajo la curva en ámbar oscuro: la curva se lee de un vistazo
  for (int i = 0; i + 1 < n; i++) {
    if (isnan(clima.horaTemp[i]) || isnan(clima.horaTemp[i + 1])) continue;
    int xa = X(i), xb = X(i + 1), ya = Y(clima.horaTemp[i]), yb = Y(clima.horaTemp[i + 1]);
    for (int x = xa; x < xb; x++) { int y = ya + (yb - ya) * (x - xa) / (xb - xa); dsp.drawFastVLine(x, y + 2, yB - y - 1, RGB565(0x4A, 0x36, 0x18)); }
  }
#endif
  int px = -1, py = -1;
  for (int i = 0; i < nVer; i++) {
    if (isnan(clima.horaTemp[i])) { px = -1; continue; }
    int x = X(i), y = Y(clima.horaTemp[i]);
    if (px >= 0) { dsp.drawLine(px, py, x, y, COL.ambar); if (TAM > 0) dsp.drawLine(px, py + 1, x, y + 1, COL.ambar); }   // 2.0.29: una sola línea en 128x64 (OLED y LCD)
    px = x; py = y;
  }
  for (int i = 0; i < nVer; i++) if (!isnan(clima.horaTemp[i])) {
    bool marca = (i == iMax || i == iMin);
    int r = marca ? (TAM == 0 ? 2 : 4) : (TAM == 0 ? 1 : 2);
    if (TAM == 0 && !marca) continue;              // 2.0.29: en 128x64 solo la máxima y la mínima llevan punto
    dsp.fillCircle(X(i), Y(clima.horaTemp[i]), r, marca ? COL.texto : COL.ambar);
  }
  if (TAM == 0) {                                // la máxima encima de su punto y la mínima debajo
    fuente(F_CHICA);
    char mxs[8]; fmtNum(mx, 0, mxs, sizeof mxs); snprintf(b, sizeof b, "%s°", mxs);
    int xl = X(iMax) - ancho(b) / 2; if (xl < 0) xl = 0; if (xl + ancho(b) > W) xl = W - ancho(b);
    texto(xl, Y(mx) - 3, b, COL.texto);
    if (iMin != iMax && mx - mn >= 1) {
      // la mínima, donde no la cruce la curva: encima, encima a la derecha, encima a la izquierda o debajo
      char mns[8]; fmtNum(mn, 0, mns, sizeof mns); snprintf(b, sizeof b, "%s°", mns); int wm = ancho(b);
      auto curvaEn = [&](int x) -> int {           // y de la curva en la columna x (-1 si no hay)
        for (int i = 0; i + 1 < n; i++) { if (isnan(clima.horaTemp[i]) || isnan(clima.horaTemp[i + 1])) continue;
          int xa = X(i), xb = X(i + 1); if (x < xa || x > xb) continue;
          int ya = Y(clima.horaTemp[i]), yb = Y(clima.horaTemp[i + 1]); return xb == xa ? ya : ya + (yb - ya) * (x - xa) / (xb - xa); }
        return -1; };
      auto libre = [&](int xl, int base) { if (xl < 0 || xl + wm > x1 + 2 || base - aC < top) return false;
        for (int x = xl - 1; x <= xl + wm; x++) { int y = curvaEn(x); if (y >= base - aC - 1 && y <= base + 1) return false; } return true; };
      int xc = X(iMin) - wm / 2, ym = Y(mn);
      int cand[4][2] = {{xc, ym - 3}, {X(iMin) + 3, ym - 3}, {X(iMin) - 3 - wm, ym - 3}, {xc, ym + aC + 3}};
      int k = 0; while (k < 4 && !libre(cand[k][0], cand[k][1])) k++;
      if (k < 4 && !(k == 3 && cand[3][1] > yLl - 1)) texto(cand[k][0], cand[k][1], b, COL.texto);
    }
  }
  if (TAM == 0) {                                // la leyenda, a la derecha
    fuente(F_CHICA);
    textoDer(W - 1, (yT + yB) / 2 + aC / 2, "temp.", COL.texto);
    textoDer(W - 1, yLl, "lluvia", COL.texto);
  }
  fuente(F_CHICA);                                // horas, cada 3
  for (int i = 0; i < n; i += 3) {
    long long s = ((clima.horaSeg[i] % 86400) + 86400) % 86400; int hl = (int)(s / 3600);
    snprintf(b, sizeof b, TAM == 0 ? "%d" : "%d h", hl); int xl = X(i) - ancho(b) / 2; if (xl < 0) xl = 0; texto(xl, yAbajo, b, COL.tenue);
  }
}

// ---------------- 2, 3 y 4. Viento, índice UV y el sol hoy ----------------
static float uvMaxHoy() { return clima.nDias > 0 ? clima.diaUv[0] : NAN; }
static bool hayViento() { return !isnan(clima.viento); }
static bool hayUV() { return !isnan(clima.uv) || !isnan(uvMaxHoy()); }
static bool haySol() { return minutosDeHora(clima.salida) >= 0 && minutosDeHora(clima.puesta) > minutosDeHora(clima.salida); }
int paginasDetalle() { return (hayViento() ? 1 : 0) + (hayUV() ? 1 : 0) + (haySol() ? 1 : 0); }

static void dibujarViento() {
  int top = cabecera(TAM == 0 ? "Viento" : "Viento en Tumaco", COL.azul, horaCab ? horaCab : horaTxt);
  int r = (H - top) / 2 - 3; if (TAM == 0) r = (H - top) / 2 - 4;
  int cx = r + 3, cy = top + (H - top) / 2;
  dsp.drawCircle(cx, cy, r, COL.tenue);
  for (int k = 0; k < 8; k++) {                  // marcas de los 8 rumbos
    float a = k * 3.14159f / 4; int r1 = r - (k % 2 ? 2 : 3);
    dsp.drawLine(cx + (int)(sinf(a) * r1), cy - (int)(cosf(a) * r1), cx + (int)(sinf(a) * r), cy - (int)(cosf(a) * r), COL.tenue);
  }
  fuente(F_CHICA); int aC = altoFuente(F_CHICA);
  textoCentroEn(cx, cy - r + aC + 2, "N", COL.texto);
  if (TAM > 0) { textoCentroEn(cx, cy + r - 3, "S", COL.tenue); texto(cx + r - 4 - ancho("E"), cy + aC / 2, "E", COL.tenue); texto(cx - r + 5, cy + aC / 2, "O", COL.tenue); }
  bool calma = clima.viento < 2 || isnan(clima.vientoDir);
  if (calma) dsp.fillCircle(cx, cy, TAM == 0 ? 2 : 4, COL.ambar);
  else {
    float ang = (clima.vientoDir + 180.0f) * 3.14159f / 180.0f;   // viene de vientoDir: la flecha apunta a donde va
    float dx = sinf(ang), dy = -cosf(ang); int L = r - (TAM == 0 ? 5 : 8), pta = TAM == 0 ? 6 : 12, an = TAM == 0 ? 4 : 7;
    int x1 = cx + (int)(dx * L), y1 = cy + (int)(dy * L), x0 = cx - (int)(dx * L), y0 = cy - (int)(dy * L);
    for (int g = (LINEA_DELGADA ? 0 : -1); g <= (TAM == 0 ? 0 : 1); g++) dsp.drawLine(x0 + g, y0, x1 + g, y1, COL.ambar);   // 2.0.32: una sola línea solo en la LCD 12864
    dsp.fillTriangle(x1, y1, x1 - (int)(dx * pta + dy * an), y1 - (int)(dy * pta - dx * an), x1 - (int)(dx * pta - dy * an), y1 - (int)(dy * pta + dx * an), COL.ambar);
  }
  int xt = cx + r + (TAM == 0 ? 6 : 14); char v[24];
  // 2.0.45 (falla vista en los pantallazos: «brisa suave» quedaba cortada abajo): las líneas se reparten
  // en el alto que queda; la presión sale solo si cabe entera (en 128x64 va en la pantalla de detalle)
  const uint8_t* fN = TAM == 0 ? F_GRANDE : F_ENORME; const uint8_t* fL = TAM == 0 ? F_CHICA : F_TXT;
  int aG = altoFuente(fN), aL = altoFuente(fL);
  int y = top + aG + (TAM == 0 ? 3 : 12);
  num(clima.viento, 0, v, sizeof v); fuente(fN); texto(xt, y, v, COL.texto);
  int xk = xt + ancho(v) + 3; fuente(F_CHICA); texto(xk, y, "km/h", COL.tenue);
  const char* lin[3]; uint16_t col[3]; int nl = 0; char d[24], pr[16];
  if (!calma) { snprintf(d, sizeof d, "del %s", rumboLargo(puntoCardinal(clima.vientoDir))); lin[nl] = d; col[nl++] = COL.texto; }
  lin[nl] = nombreViento(clima.viento); col[nl++] = clima.viento >= 39 ? COL.rojo : (clima.viento >= 20 ? COL.ambar : COL.verde);
  int abajo = H - 3, paso = aL + (TAM == 0 ? 2 : 10);
  if (!isnan(clima.presion) && y + (nl + 1) * paso <= abajo) { num(clima.presion, 0, pr, sizeof pr); strlcat(pr, " hPa", sizeof pr); lin[nl] = pr; col[nl++] = COL.tenue; }
  if (y + nl * paso > abajo) paso = (abajo - y) / nl;               // nunca más abajo del borde
  fuente(fL);
  for (int i = 0; i < nl; i++) { y += paso; texto(xt, y, lin[i], col[i]); }
}

// 2.0.42: una gorra (copa y visera) que sube y baja un poco; y = base de la visera
static void gorraAnimada(int x, int y, int w, int h, uint16_t c) {
  // una gorra de lado: copa redonda, banda y visera larga hacia la derecha; sube y baja 1 px
  pantallaAnimada = true;
  y += (faseIcono & 1) ? -1 : 0;
  int r = h - 2; if (r < 3) r = 3;                  // radio de la copa
  int cx = x + r, by = y - 2;                       // centro de la copa sobre la banda
  for (int yy = 0; yy <= r; yy++) { int hw = (int)lroundf(sqrtf((float)(r * r - yy * yy))); dsp.drawFastHLine(cx - hw, by - yy, 2 * hw + 1, c); }
  dsp.fillCircle(cx, by - r - 1, TAM == 0 ? 0 : 1, c);            // el botón
  dsp.drawFastHLine(x, by + 1, 2 * r + 1, c);                     // la banda
  int xv = cx + r, lv = w - 2 * r - 1; if (lv < 4) lv = 4;        // la visera, un poco caída en la punta
  dsp.drawFastHLine(xv, by + 1, lv, c); dsp.drawFastHLine(xv + lv / 2, by + 2, lv - lv / 2, c);
}
static void dibujarUV() {
  int top = cabecera(TAM == 0 ? "Radiación UV" : "Índice UV de hoy", COL.ambar, horaCab ? horaCab : horaTxt);
  float uv = !isnan(clima.uv) ? clima.uv : 0, um = uvMaxHoy();
  int aC = altoFuente(F_CHICA), aG = altoFuente(TAM == 0 ? F_GRANDE : F_ENORME);
  int yN = top + aG + (TAM == 0 ? 3 : 10);
  char v[16]; fmtNum(uv, 0, v, sizeof v); uint16_t cu = uv >= 8 ? COL.rojo : (uv >= 6 ? COL.ambar : (uv >= 3 ? COL.ambar : COL.verde));
  fuente(TAM == 0 ? F_GRANDE : F_ENORME); texto(2, yN, v, cu);
  int xn = 2 + ancho(v) + 5; fuente(F_TXT); texto(xn, yN, nivelUV(uv), cu);
  if (!isnan(um)) { char m[20], u2[8]; fmtNum(um, 0, u2, sizeof u2); snprintf(m, sizeof m, "máx hoy %s", u2); fuente(F_CHICA); textoDer(W - 2, top + aC + 3, m, COL.texto); }
  // 2.0.42 (pedido suyo): con el sol peligroso para la piel (índice desde el de Ajustes, 8 de fábrica),
  // una gorra que se mueve junto al nivel y el consejo de abajo titilando
  bool peligro = uv >= AJ.uvAlerta;
  // escala 0 a 13, de verde a morado
  int x0 = 4, x1 = W - 4, h = TAM == 0 ? 7 : (H - top) / 5, y = yN + (TAM == 0 ? 6 : 24) + h;
  const int lim[6] = {0, 3, 6, 8, 11, 13};
  for (int k = 0; k < 5; k++) {
    int a = x0 + (x1 - x0) * lim[k] / 13, b2 = x0 + (x1 - x0) * lim[k + 1] / 13;
#if ES_COLOR
    const uint16_t cs[5] = {COL.verde, RGB565(0xF5, 0xD0, 0x60), RGB565(0xFF, 0xA0, 0x50), COL.rojo, COL.morado};
    dsp.fillRoundRect(a, y - h, b2 - a - 2, h, 4, cs[k]);
#else
    dsp.drawRect(a, y - h, b2 - a - 1, h, 1); for (int xx = a + 2; xx < b2 - 2; xx += (5 - k)) dsp.drawFastVLine(xx, y - h + 2, h - 4, 1);
#endif
  }
  auto XU = [&](float u) { if (u > 13) u = 13; if (u < 0) u = 0; return x0 + (int)((x1 - x0) * u / 13); };
  int xu = XU(uv), t = TAM == 0 ? 4 : 10;
  dsp.fillTriangle(xu, y + 2, xu - t, y + 2 + t + 2, xu + t, y + 2 + t + 2, COL.texto);    // ahora
  if (!isnan(um) && fabsf(um - uv) >= 0.5f) { int xm = XU(um); dsp.fillTriangle(xm, y - h - 2, xm - t + 1, y - h - 2 - t, xm + t - 1, y - h - 2 - t, COL.tenue); }  // máximo del día
  fuente(TAM == 0 ? F_CHICA : F_TXT);
  const char* cs = peligro ? (TAM == 0 ? "Gorra y bloqueador" : "Peligro: gorra, bloqueador y sombra") : consejoUV(!isnan(um) ? um : uv, TAM == 0);
  int yC = H - (TAM == 0 ? 2 : 6);
  if (peligro) {                                   // abajo: la gorra que se mueve y el consejo titilando
    int gw = TAM == 0 ? 17 : 32, gh = TAM == 0 ? 7 : 14, wt = ancho(cs), x = (W - (gw + 4 + wt)) / 2; if (x < 1) x = 1;
    gorraAnimada(x, yC, gw, gh, COL.rojo);
    textoParpadeo(x + gw + 4, yC, cs, COL.rojo);
  } else textoCentro(yC, cs, COL.texto);
}

static void dibujarSol() {
  int top = cabecera(TAM == 0 ? "El sol hoy" : "El sol hoy en Tumaco", COL.ambar, horaCab ? horaCab : horaTxt);
  int sr = minutosDeHora(clima.salida), ss = minutosDeHora(clima.puesta);
  int aC = altoFuente(F_CHICA);
  int cx = W / 2, by = H - aC - (TAM == 0 ? 5 : 10), rx = W / 2 - (TAM == 0 ? 10 : 24), ry = by - top - aC - (TAM == 0 ? 11 : 30);
  for (int a = 0; a <= 180; a += (TAM == 0 ? 5 : 3)) { float t = a * 3.14159f / 180; dsp.fillCircle(cx - (int)(cosf(t) * rx), by - (int)(sinf(t) * ry), TAM == 0 ? 0 : 1, COL.tenue); }
  dsp.drawFastHLine(4, by, W - 8, COL.tenue);
  long long a = ahoraLocal(); int nm = a > 0 ? (int)(((a % 86400) + 86400) % 86400 / 60) : -1;
  char l[40]; int luz = ss - sr; int rs = TAM == 0 ? 4 : 9;
  if (nm >= sr && nm <= ss) {
    float f = (float)(nm - sr) / luz, t = f * 3.14159f; int sx = cx - (int)(cosf(t) * rx), sy = by - (int)(sinf(t) * ry);
#if ES_COLOR
    dsp.fillCircle(sx, sy, rs + 4, RGB565(0x5A, 0x44, 0x10));    // resplandor
#endif
    dsp.fillCircle(sx, sy, rs, COL.ambar);
    for (int k = 0; k < 8; k++) { float g = k * 3.14159f / 4 + (faseIcono & 1) * 0.39f; int r1 = rs + 2, r2 = rs + (TAM == 0 ? 4 : 8);
      dsp.drawLine(sx + (int)(cosf(g) * r1), sy + (int)(sinf(g) * r1), sx + (int)(cosf(g) * r2), sy + (int)(sinf(g) * r2), COL.ambar); }
    pantallaAnimada = true;                        // los rayos giran un poco
    int q = ss - nm; snprintf(l, sizeof l, "quedan %d h %d min de sol", q / 60, q % 60);
  } else {
    int sx = nm >= 0 && nm < sr ? cx - rx : cx + rx;
    dsp.drawCircle(sx, by, rs, COL.ambar);         // el sol bajo el horizonte, hueco
    if (nm >= 0 && nm < sr) { int q = sr - nm; snprintf(l, sizeof l, "sale en %d h %d min", q / 60, q % 60); }
    else snprintf(l, sizeof l, "de noche: sale a las %s", sinCeroHora(clima.salida));
  }
  fuente(TAM == 0 ? F_CHICA : F_TXT); texto(2, top + (TAM == 0 ? aC + 2 : altoLinea + 2), l, COL.tenue);
  if (TAM > 0) { char d[24]; snprintf(d, sizeof d, "%d h %d min de luz", luz / 60, luz % 60); texto(2, top + 2 * altoLinea + 2, d, COL.tenue); }
  char s1[20], s2[20]; snprintf(s1, sizeof s1, "sale %s", sinCeroHora(clima.salida)); snprintf(s2, sizeof s2, "se pone %s", sinCeroHora(clima.puesta));
  fuente(TAM == 0 ? F_CHICA : F_TXT); texto(2, H - (TAM == 0 ? 2 : 4), s1, COL.texto); textoDer(W - 2, H - (TAM == 0 ? 2 : 4), s2, COL.texto);
}
void dibujarDetalleGrafica(int sub) {
  int k = 0;
  if (hayViento()) { if (sub == k) { dibujarViento(); return; } k++; }
  if (hayUV())     { if (sub == k) { dibujarUV(); return; } k++; }
  if (haySol())    { if (sub == k) { dibujarSol(); return; } k++; }
}

// ---------------- 5. Cacao por semana ----------------
bool hayGraficaCacao() { cargarSemanasCacao(); return nSemCacao >= 2; }
void dibujarCacaoSemanas() {
  int top = cabecera(TAM == 0 ? "Cacao: semanas" : "Cacao en Colombia, por semana", COL.ambar, horaCab ? horaCab : horaTxt);
  cargarSemanasCacao(); int n = nSemCacao; if (n < 2) return;
  float mn = 1e9f, mx = 0; for (int i = 0; i < n; i++) { if (semCacao[i].valor < mn) mn = semCacao[i].valor; if (semCacao[i].valor > mx) mx = semCacao[i].valor; }
  float lo = floorf(mn * 0.96f / 500) * 500, hi = mx * 1.01f; if (hi - lo < 1000) hi = lo + 1000;
  int aC = altoFuente(F_CHICA), aT = altoFuente(TAM == 0 ? F_TXT : F_NEG);
  int yV = top + aT + (TAM == 0 ? 2 : 6), yT = yV + (TAM == 0 ? 3 : 8), yB = H - aC - (TAM == 0 ? 4 : 5);
  char v[24]; fmtNum(semCacao[n - 1].valor, 0, v, sizeof v); conPesos(v, sizeof v);   // 2.0.27: $
  fuente(TAM == 0 ? F_TXT : F_NEG); texto(2, yV, v, COL.ambar);
  if (TAM > 0) { int xv = 2 + ancho(v) + 4; fuente(F_CHICA); texto(xv, yV, "$/kg", COL.tenue); }
  float pc = (semCacao[n - 1].valor / semCacao[0].valor - 1) * 100; int sem = (int)((semCacao[n - 1].dia - semCacao[0].dia + 3) / 7); if (sem < 1) sem = 1;
  char d[32], p[12]; fmtNum(fabsf(pc), fabsf(pc) < 10 ? 1 : 0, p, sizeof p);
  snprintf(d, sizeof d, "%s%s %% en %d sem.", pc >= 0 ? "+" : "-", p, sem);
  fuente(F_CHICA); textoDer(W - 2, yV, d, pc >= 0 ? COL.verde : COL.rojo);
  int ranuras = n < 6 ? 6 : n, x0 = 2, x1 = W - 2, paso = (x1 - x0) / ranuras, w = paso - (TAM == 0 ? 3 : 6);
  float rv = revelado();
  for (int i = 0; i < n; i++) {
    int x = x0 + i * paso + (paso - w) / 2, h = (int)((semCacao[i].valor - lo) / (hi - lo) * (yB - yT) * rv); if (h < 2) h = 2;   // 2.0.37: crecen al entrar
    if (i == n - 1) barra(x, yB - h, w, h, COL.ambar);
    else {
#if ES_COLOR
      barra(x, yB - h, w, h, RGB565(0x8A, 0x62, 0x2A));
#else
      dsp.drawRect(x, yB - h, w, h, 1); for (int yy = yB - h + 2; yy < yB; yy += 2) dsp.drawPixel(x + w / 2, yy, 1);
#endif
    }
    if (TAM > 0 || (n - 1 - i) % 2 == 0) {
      int yy, mm, dd; civilDeDias(semCacao[i].dia, yy, mm, dd); char e[8]; snprintf(e, sizeof e, "%d/%d", dd, mm);
      fuente(F_CHICA); textoCentroEn(x + w / 2, H - 2, e, COL.tenue);
    }
  }
  dsp.drawFastHLine(x0, yB, x1 - x0, COL.tenue);
}

// ---------------- 6. Sismo cerca de la costa, en el mapa ----------------
// Costa del Pacífico de Jurado (Chocó) a Cabo Pasado (Ecuador), de norte a sur (aproximada)
static const float COSTA[][2] = {{7.6f, -77.9f}, {7.1f, -77.8f}, {6.6f, -77.45f}, {6.2f, -77.4f}, {5.7f, -77.3f}, {5.5f, -77.55f},
  {4.95f, -77.37f}, {4.3f, -77.4f}, {3.9f, -77.1f}, {3.3f, -77.35f}, {2.9f, -77.6f}, {2.6f, -77.9f}, {2.3f, -78.3f}, {1.9f, -78.7f},
  {1.6f, -79.0f}, {1.25f, -79.2f}, {0.97f, -79.65f}, {0.6f, -80.03f}, {0.1f, -80.05f}, {-0.6f, -80.5f}};
static const int N_COSTA = sizeof(COSTA) / sizeof(COSTA[0]);
static float lonCostaEn(float lat) {
  if (lat >= COSTA[0][0]) return COSTA[0][1];
  for (int i = 0; i + 1 < N_COSTA; i++) if (lat <= COSTA[i][0] && lat >= COSTA[i + 1][0]) {
    float f = (COSTA[i][0] - lat) / (COSTA[i][0] - COSTA[i + 1][0]); return COSTA[i][1] + f * (COSTA[i + 1][1] - COSTA[i][1]);
  }
  return COSTA[N_COSTA - 1][1];
}
bool sismoEnMapa(const Sismo& s) { return enMapaCosta(s.lat, s.lon); }
void dibujarSismoMapa(const Sismo& s) {
  int top = cabecera(TAM == 0 ? "Sismo cerca" : "Sismo cerca de la costa", COL.rojo, horaCab ? horaCab : horaTxt);
  int mapW = TAM == 0 ? 64 : W * 55 / 100, yA = top + 1, yZ = H - 1;
  auto X = [&](float lo) { return 1 + (int)((lo - MAPA_LON0) / (MAPA_LON1 - MAPA_LON0) * (mapW - 2)); };
  auto Y = [&](float la) { return yZ - (int)((la - MAPA_LAT0) / (MAPA_LAT1 - MAPA_LAT0) * (yZ - yA)); };
  // tierra a la derecha de la costa: en color, verde oscuro; en las de un color, puntos
  for (int y = yA; y <= yZ; y++) {
    float la = MAPA_LAT0 + (float)(yZ - y) / (yZ - yA) * (MAPA_LAT1 - MAPA_LAT0); int xc = X(lonCostaEn(la));
#if ES_COLOR
    dsp.drawFastHLine(0, y, xc, RGB565(0x14, 0x2E, 0x4A)); dsp.drawFastHLine(xc + 1, y, mapW - xc - 1, RGB565(0x24, 0x40, 0x2C));
#else
    if ((y - yA) % 4 == 2) for (int x = xc + 3; x < mapW - 1; x += 4) dsp.drawPixel(x, y, 1);
#endif
  }
  for (int i = 1; i < N_COSTA; i++) dsp.drawLine(X(COSTA[i - 1][1]), Y(COSTA[i - 1][0]), X(COSTA[i][1]), Y(COSTA[i][0]), COL.texto);
  dsp.drawFastVLine(mapW, yA, yZ - yA + 1, COL.tenue);
  // la ciudad principal (Tumaco) y su nombre
  int tx = X(AJ.principal.lon), ty = Y(AJ.principal.lat);
  dsp.fillRect(tx - 1, ty - 1, 3, 3, COL.verde); if (TAM > 0) dsp.drawRect(tx - 3, ty - 3, 7, 7, COL.verde);
  int aC = altoFuente(F_CHICA); int xn = tx + 4; if (xn + ancho(AJ.principal.nombre) > mapW - 1) xn = mapW - 1 - ancho(AJ.principal.nombre);
  int yn = ty + aC + 3; if (yn > yZ - 1) yn = ty - 4;
  dsp.fillRect(xn - 1, yn - aC - 1, ancho(AJ.principal.nombre) + 2, aC + 3, COL.fondo);   // el nombre sobre fondo limpio
  texto(xn, yn, AJ.principal.nombre, COL.verde);
#if ES_COLOR
  fuente(F_CHICA); texto(4, top + aC + 4, "Océano Pacífico", RGB565(0x7A, 0xA6, 0xD6));
#endif
  // el sismo: punto y ondas que crecen (se anima cada medio segundo)
  int sx = X(s.lon), sy = Y(s.lat), r = (TAM == 0 ? 3 : 6) + (faseIcono & 1) * (TAM == 0 ? 2 : 4);
  uint16_t cm = s.mag >= AJ.sisMagFuerte ? COL.rojo : COL.ambar;
  dsp.fillCircle(sx, sy, TAM == 0 ? 2 : 4, cm); dsp.drawCircle(sx, sy, r, cm); if (faseIcono & 1) dsp.drawCircle(sx, sy, r + (TAM == 0 ? 3 : 6), cm);
  pantallaAnimada = true;
  // a la derecha: magnitud, distancia, rumbo y hace cuánto
  dsp.fillRect(mapW + 1, top + 1, W - mapW - 1, H - top - 1, COL.fondo);
  int xt = mapW + (TAM == 0 ? 4 : 10); char m[12], l[40];
  fmtNum(s.mag, 1, m, sizeof m); snprintf(l, sizeof l, "M%s", m);
  int aG = altoFuente(TAM == 0 ? F_GRANDE : F_ENORME), y = top + aG + (TAM == 0 ? 2 : 10);
  texto(xt, y, l, cm);
  int paso = aC + (TAM == 0 ? 2 : 12); fuente(TAM == 0 ? F_CHICA : F_TXT);
  int dk = (int)(s.distKm + 0.5f);
  if (dk >= 1000) snprintf(l, sizeof l, "a %d.%03d km", dk / 1000, dk % 1000); else snprintf(l, sizeof l, "a %d km", dk);
  y += paso; texto(xt, y, l, s.distKm <= AJ.sisRadioFuerte ? COL.rojo : COL.texto);
  snprintf(l, sizeof l, "al %s", rumboLargo(s.rumbo)); y += paso; texto(xt, y, l, COL.texto);
  if (TAM > 0) { snprintf(l, sizeof l, "prof. %.0f km", s.prof); y += paso; texto(xt, y, l, COL.tenue); }
  char hace[20]; haceCuanto(ahoraUTC(), s.segUTC, hace, sizeof hace); y += paso; fuente(F_CHICA); texto(xt, y, hace, COL.tenue);
}

// ---------------- 7. Inflación, meta y tasa del BanRep ----------------
void filasQuitarPrimeras(int k) {
  if (k >= nFilas) { nFilas = 0; return; }
  for (int i = k; i < nFilas; i++) filas[i - k] = filas[i];
  nFilas -= k;
}
void dibujarEconomiaGrafica() {
  int top = cabecera(TAM == 0 ? "Inflación y tasa" : "Inflación y meta del BanRep", COL.morado, horaCab ? horaCab : horaTxt);
  float tbr = !isnan(tasaBrOf) ? tasaBrOf : AJ.tasaBR, inf = AJ.inflacion, meta = 3.0f;
  float maxV = escalaPar(tbr, inf);
  int x0 = 3, x1 = W - 5;
  float rv = revelado();                            // 2.0.37: las barras crecen al entrar
  auto X = [&](float v) { if (isnan(v) || v < 0) v = 0; return x0 + (int)(v / maxV * (x1 - x0)); };
  auto XB = [&](float v) { return x0 + (int)((X(v) - x0) * rv); };
  int h = TAM == 0 ? 6 : (H - top) / 5, sep = TAM == 0 ? 3 : h / 2;
  char v[16], l[48];
  fuente(TAM == 0 ? F_CHICA : F_TXT); int aE = u8f.getFontAscent();
  int y1 = top + aE + (TAM == 0 ? 3 : 10);
  fmtNum(inf, 2, v, sizeof v);
  snprintf(l, sizeof l, TAM == 0 ? "Inflación %s%s: %s %%" : "Inflación %s%s (DANE): %s %%", AJ.inflacionMes.c_str(), inflacionLeida ? "" : "*", v);
  texto(x0, y1, l, COL.texto);
  int b1 = y1 + 2; barra(x0, b1, XB(inf) - x0, h, inf > meta + 1 ? COL.rojo : (inf > meta ? COL.ambar : COL.verde));
  int y2 = b1 + h + sep + aE;
  fmtNum(tbr, 2, v, sizeof v); snprintf(l, sizeof l, "Tasa BanRep: %s %%", v); texto(x0, y2, l, COL.texto);
  int b2 = y2 + 2; barra(x0, b2, XB(tbr) - x0, h, COL.azul);
  // meta del 3 %: línea punteada que cruza las dos barras
  int xm = X(meta);                              // solo sobre las barras: no tapa los textos
  for (int r = 0; r < 2; r++) { int ya = (r ? b2 : b1) - 2, yz = (r ? b2 : b1) + h + 2;
    int xFin = r ? XB(tbr) : XB(inf); int y0b = r ? b2 : b1;
    for (int yy = ya; yy < yz; yy++) {           // en las de un color, la línea se «apaga» dentro de la barra llena
      bool dentro = xm < xFin && yy >= y0b && yy < y0b + h;
      uint16_t c = ES_COLOR ? COL.verde : (dentro ? 0 : 1);
      if (dentro || (yy & 1) == 0) { dsp.drawPixel(xm, yy, c); if (TAM > 0) dsp.drawPixel(xm + 1, yy, c); }
    } }
  fuente(F_CHICA); texto(xm - 2, H - 2, "meta 3 %", COL.verde);
  float real = ((1.0f + tbr / 100.0f) / (1.0f + inf / 100.0f) - 1.0f) * 100.0f;
  fmtNum(real, TAM == 0 ? 1 : 2, v, sizeof v); snprintf(l, sizeof l, "real %s %%", v);
  textoDer(W - 2, H - 2, l, real >= 0 ? COL.verde : COL.rojo);
}
static void llenarTasas();
int paginasEconomia() { llenarTasas(); return 1 + (nFilas ? subpantallasFilas() : 0) + (isnan(desempleoAhora()) ? 0 : 1); }
// 2.0.43 (pedido suyo): primero la inflación con su meta, y después las tasas
static void filasQuitarEt(const char* a, const char* b) {
  int j = 0; for (int i = 0; i < nFilas; i++) if (strcmp(filas[i].et, a) && strcmp(filas[i].et, b)) filas[j++] = filas[i];
  nFilas = j;
}
static void llenarTasas() { llenarEconomia(); filasQuitarEt(TAM == 0 ? "Inflación" : "Inflación año", "Tasa real"); filasQuitarEt("Desempleo", "");
  if (TAM == 0) for (int i = 0; i < nFilas; i++) if (!strcmp(filas[i].et, "Tasa BanRep")) strlcpy(filas[i].et, "BanRep", sizeof(filas[i].et)); }   // que no se corte
// Pantalla 1, «Inflación»: el último dato del DANE en grande con su flecha; debajo, una regla de
// 0 a 8 % con la franja de la meta del Banco de la República (3 %, entre 2 y 4 %) y un triángulo
// donde está la inflación (dentro o fuera de la franja); al pie, el desempleo del DANE con su mes.
static void dibujarInflacion() {
  int top = cabecera("Inflación", COL.morado, horaCab ? horaCab : horaTxt);
  float inf = AJ.inflacion;
  char v[16], l[40], m[16];
  snprintf(m, sizeof m, inflacionLeida ? "%s" : "%s*", AJ.inflacionMes.c_str());
  fmtNum(inf, 2, v, sizeof v); strlcat(v, " %", sizeof v);
  int t = tendencia(AJ.inflacion, AJ.inflacionAnt, 0.01f);
  fuente(F_TXT); int yV = top + (TAM == 0 ? 15 : 28);
  snprintf(l, sizeof l, TAM == 0 ? "Año a %s" : "Inflación año, a %s", m); texto(2, yV, l, COL.tenue);
  fuente(TAM == 0 ? F_GRANDE : F_ENORME);
  bool fuera = !isnan(inf) && (inf > 4.0f || inf < 2.0f);
  uint16_t cI = fuera ? COL.rojo : COL.verde;
  int wv = ancho(v); texto(W - 2 - wv, yV, v, ES_COLOR ? cI : COL.texto);
  fuente(F_TXT); flecha(W - 2 - wv - anchoFlecha() - 2, yV, t, COL.rojo, COL.verde);   // subir es malo
  // la regla, grande: la franja de la meta (2 a 4 %), la marca del 3 % con «meta 3 %» debajo y
  // una flecha encima que señala dónde va la inflación (pedido suyo)
  float mx = 8; if (!isnan(inf) && inf + 1 > mx) mx = ceilf(inf + 1);
  int tt = TAM == 0 ? 3 : 7, h = TAM == 0 ? 8 : 18, yR = yV + (TAM == 0 ? 3 : 14) + tt + 2;
  int x0 = 3, x1 = W - 4;
  auto X = [&](float p) { if (p < 0) p = 0; if (p > mx) p = mx; return x0 + (int)((x1 - x0) * p / mx); };
  dsp.drawRect(x0, yR, x1 - x0 + 1, h, COL.tenue);
  int a = X(2), b = X(4);
#if ES_COLOR
  dsp.fillRect(a, yR + 1, b - a, h - 2, RGB565(0x2E, 0x7D, 0x32));
#else
  for (int x = a; x <= b; x += 2) dsp.drawFastVLine(x, yR + 1, h - 2, 1);
#endif
  int xm = X(3); dsp.drawFastVLine(xm, yR - 1, h + 2, COL.texto); dsp.drawFastVLine(xm + 1, yR - 1, h + 2, COL.texto);
  if (!isnan(inf)) { int xi = X(inf);
    dsp.fillTriangle(xi, yR - 1, xi - tt, yR - 1 - tt, xi + tt, yR - 1 - tt, cI);
    dsp.drawFastVLine(xi, yR, h, cI); }
  fuente(F_CHICA); const char* mt = "meta 3 %"; int yE = yR + h + (TAM == 0 ? 9 : 18);
  int xl = xm + 1 - ancho(mt) / 2; if (xl < 1) xl = 1; if (xl + ancho(mt) > W - 1) xl = W - 1 - ancho(mt);
  texto(xl, yE, mt, COL.tenue);
  // al pie, la tasa real
  { float tbr = !isnan(tasaBrOf) ? tasaBrOf : AJ.tasaBR;
    float real = ((1.0f + tbr / 100.0f) / (1.0f + inf / 100.0f) - 1.0f) * 100.0f;
    char r[16]; fmtNum(real, 2, r, sizeof r); strlcat(r, " %", sizeof r);
    fuente(F_TXT); int yT = H - (TAM == 0 ? 2 : 6);
    texto(2, yT, "Tasa real", COL.texto); textoDer(W - 2, yT, r, real >= 0 ? COL.verde : COL.rojo); }
}
// Última pantalla, «Desempleo»: el dato del DANE en grande, con su mes, la flecha y la fuente
static void dibujarDesempleo() {
  int top = cabecera("Desempleo", COL.morado, horaCab ? horaCab : horaTxt);
  char v[16], l[40]; num(desempleoAhora(), 1, v, sizeof v); strlcat(v, " %", sizeof v);
  int t = tendencia(desempleoAhora(), desempleoAntes(), 0.05f);
  fuente(TAM == 0 ? F_ENORME : F_ENORME); int aV = u8f.getFontAscent(), wv = ancho(v);
  int yV = top + aV + (TAM == 0 ? 3 : 14);
  textoCentro(yV, v, COL.texto);
  fuente(F_TXT); flecha((W - wv) / 2 - anchoFlecha() - 3, yV, t, COL.rojo, COL.verde);   // subir es malo
  snprintf(l, sizeof l, TAM == 0 ? "%s, fuente DANE" : "Nacional, %s. Fuente: DANE", desempleoMes());
  textoCentro(H - (TAM == 0 ? 4 : 8), l, COL.tenue);
}
void dibujarEconomia(int sub) {
  if (sub == 0) { dibujarInflacion(); return; }
  llenarTasas(); int nt = nFilas ? subpantallasFilas() : 0;
  if (sub > nt) { dibujarDesempleo(); return; }   // la última: el desempleo
  dibujarFilas("Tasas", COL.morado, sub - 1);
}
