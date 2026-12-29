// =====================================================================
//  MatrizESP32.ino — matriz LED MAX7219 de 8x32 con un ESP32-C3 Super Mini.
//  Francisco, Tumaco, 20-dic-2026. Versión 1.0, aparte del tablero ESP32-C3.
//
//  Muestra lo más importante, como texto que corre:
//   - la hora (quieta unos segundos entre mensaje y mensaje),
//   - divisas con siglas de bolsa: TRM oficial, USD/COP y EUR/COP,
//   - petróleo BRENT y WTI, cacao (USD por tonelada) y tecnología (MCHP, MSFT, GOOGL, AMZN),
//   - Tumaco: temperatura, probabilidad de lluvia y presión; una frase de cómo van estos
//     días (lluvia medida por el IDEAM y lo que viene); luna y próxima pleamar; último sismo,
//   - otras ciudades: BOG, CAL, PAS y PER con su temperatura,
//   - resultados puntuales de las últimas 24 h: Ferrari en la F1, David Alonso, Aprilia
//     y deportistas colombianos,
//   - el marcador de sus equipos, solo los días que juegan,
//   - y los avisos solo cuando ocurren: gol de sus equipos, sismo cercano,
//     tsunami, cortes de luz (Cedenar) y bombeo o cortes de agua (Aguas de Tumaco,
//     sector Proyecto Ciudadela).
//  De noche (22 a 5, editable): brillo bajo y solo la hora; sismo y tsunami sí pasan.
//
//  Fuentes (las mismas del tablero). Oficiales: TRM (Superfinanciera, datos.gov.co),
//  sismos (Servicio Geológico Colombiano; si falla, USGS), tsunami (NOAA)
//  y lluvia medida (IDEAM). No oficiales, marcadas con "*": dólar del mercado, petróleo,
//  cacao y acciones (Yahoo), euro (ExchangeRate-API), clima y marea (Open-Meteo), partidos (ESPN), Ferrari (Jolpica) y
//  resultados deportivos (titulares de Google Noticias). Cortes: Google Noticias.
//
//  Animaciones: cada nombre y cada valor entran y salen con un efecto distinto al
//  azar (caer, subir, abrir, persiana, disolver...); lo largo pasa corriendo. La
//  hora cae desde arriba y, si cambia el minuto, entra la nueva.
//
//  Librerías (Gestor de bibliotecas de Arduino): MD_Parola y MD_MAX72XX (de
//  majicDesigns) y ArduinoJson 7. Placa: "ESP32C3 Dev Module" (núcleo esp32 3.x),
//  con "USB CDC On Boot: Enabled" para ver los mensajes en el monitor serie.
//
//  Ajustes: http://matriz.local o la IP que sale en la matriz al conectarse.
//  1.3 (20-dic-2026): lo mismo del tablero, en líneas cortas: divisas de Europa, Latinoamérica
//  y Asia con su triangulito, índices (Dow, S&P 500, Nasdaq), tecnológicas (con Espressif) y colombianas
//  en Nueva York, energía, metales, agro y granos en pesos por kilo, cacao también en COP/kg,
//  cripto, economía de Colombia (BanRep, inflación, desempleo, usura, libranza y CDT), próximas
//  horas de Tumaco, noticias por temas (deportes primero, mundo, Colombia, medio ambiente...) y
//  la hora que alterna 12 y 24 horas.
//  1.4 (20-dic-2026): copia de los últimos datos en la memoria de la placa, como el tablero.
//  Al encender muestra enseguida lo último que tenía mientras conecta y renueva; si se cae el
//  Wi-Fi sigue rotando con lo que tiene. Lo que viene de la copia o lleva mucho sin renovarse
//  sale con "(dato de las 2:05 pm)". Se guarda cada 10 minutos y los titulares cada 30.
//  Las descargas corren en una tarea aparte: la matriz no se detiene a esperar datos.
//  Bienvenida nueva al encender: saludo, "Tablero informativo Tumaco" y la fanfarria.
//  1.5 (21-dic-2026): todos los textos en minúscula llevan su tilde (próxima, días, economía...).
//  Las mayúsculas siguen sin tilde.
//  1.6 (21-dic-2026): titulares completos, corriendo como en la OLED (sin "..."); avisos largos sin
//  cortar; la copia de los titulares va en la memoria de archivos (LittleFS); temas de lanzamientos
//  (Intel, Apple, Microchip, ESP32, Raspberry Pi), Claude, OpenAI y Google; el cacao en pesos
//  por kilo quieto y parpadeando; el sismo de la rueda solo si fue hoy.
//  1.7 (21-dic-2026): ciudades con el nombre completo (y Medellín), con ícono, temperatura,
//  máxima/mínima y lluvia; y ciudades del mundo por turnos. La fecha con el día de la semana
//  junto a la hora; si es festivo en Colombia, "¡Festivo!" parpadea y sale su nombre (fecha.h,
//  calculado en la placa). Villancicos en la hora en punto, del 1 de diciembre al 6 de enero
//  (villancicos.h), nunca de noche; se apagan en Ajustes.
//  1.8 (21-dic-2026): todo indicador que cambió (dólar, TRM, divisas, índices, acciones,
//  materias primas, cripto, cacao) se detiene: el precio y su variación con el triangulito
//  quedan quietos y parpadean (3 s y 2 s; el dólar y el cacao, 5 s y 3 s). Lo que no se movió
//  ("=") pasa corriendo en una sola línea, sin detenerse.
//  1.9 (21-dic-2026): además del ícono, el estado del tiempo en palabras ("parcialmente nublado",
//  "lluvia ligera"...) antes de la lluvia: en Tumaco, junto a la hora y en las ciudades.
//  1.9.1 (21-dic-2026): corrige dos errores al compilar en el IDE de Arduino: ItemInd pasa a logica.h
//  y el ?: de las ciudades usa JsonVariant en sus tres lados.
//  1.9.2 (21-dic-2026): de noche (10 pm a 5 am) ya no sale solo la hora: cada 2 minutos (editable
//  en Ajustes) pasan, con pocos detalles, la temperatura con su ícono, el estado del tiempo, la
//  humedad y la fase de la luna de Tumaco, y un titular completo de lo más relevante (deportes,
//  mundo, Colombia, geopolítica, guerras, pandemias, medio ambiente, Claude); entre medias, la
//  hora. Sin sonido y con brillo de noche. Sismo y tsunami siguen pasando.
//  El precio del cacao en Colombia (Agronet) sale primero, quieto y parpadeando, más que el de Nueva York (5 s).
//  1.9.3 (21-dic-2026): el cacao de Colombia parpadea 10 s de fábrica (editable en Ajustes, 3 a 30).
//  1.9.4 (21-dic-2026): dos villancicos más en villancicos.h: Los peces en el río y Campana sobre campana.
//  1.9.5 (21-dic-2026): cuatro más: Dulce Jesús mío, La marimorena, Ay del Chiquirritín y Arre borriquito (10).
//  Al encender, después del saludo, sale la versión del programa ("v1.9.5").
//  2.0 (22-dic-2026, pedidos por llamada):
//   - Nada queda pegado: lo que parpadea sale con un efecto y la matriz se borra antes de cada texto;
//     entre indicadores de una misma línea van tres espacios.
//   - Siempre se detienen y parpadean: dólar (TRM y USD/COP), euro, bitcoin, Brent, cacao de
//     Colombia, tasa del Banco de la República, inflación y café. Los demás indicadores salen solo si
//     cambian más de 5 % en el día (editable); los títulos pasan con un efecto, sin quedarse quietos.
//   - Sismos y tsunami primero: la alerta de tsunami va antes que todo; en la rueda, los 5 sismos más
//     fuertes y cercanos de hoy y de ayer (nada más viejo).
//   - Estado del mar en la costa de Nariño (Bocagrande y Cabo Manglares en Tumaco, Salahonda, Mosquera,
//     La Tola, El Charco e Iscuandé): olas y mar de fondo; aviso de mar de leva y de marea alta con
//     oleaje fuerte.
//   - Clima: São Paulo y Río de Janeiro. Noticias del mercado del cacao (bolsa, clima en África,
//     norma europea antideforestación) después de los precios del cacao.
//   - Saludo para la familia (va en la sala) y mensajes del día (contenidos.h): dato curioso, reto de
//     matemáticas, efeméride, frases, historia de Tumaco, versículo, plantas medicinales, consejos de
//     la casa, el perro, valores, tiempo libre, STEAM, lectura y música; recordatorio de la noche.
//  2.0.1 (23-dic-2026): el versículo se baja cada día de bible-api.com (Reina-Valera 1909) y la
//  efeméride de Wikipedia en español ("Un día como hoy", solo ciencia y tecnología); lo guardado en
//  contenidos.h queda de respaldo sin internet. El reto de matemáticas cambia cada 3 horas y trae la
//  respuesta del anterior.
//  2.0.2 (23-dic-2026): al encender, primero el Wi-Fi: reloj de arena mientras prueba cada red
//  guardada (3 intentos por red, con su nombre y "1/3", "2/3"...); al conectar, "Conectada a...",
//  la hora de internet, la bienvenida y los datos recién bajados (lo guardado no sale los primeros
//  3 minutos). Si no conecta a ninguna, la bienvenida y lo guardado con la hora del dato, y sigue
//  intentando por detrás. Sin hora de internet dice "Sin hora" (antes "--:--"). En 12 horas, el
//  am/pm va pegado a la hora ("9:45am").
//  2.0.3 (23-dic-2026): Wi-Fi para encontrar y sostener mejor la red: radio sin ahorro de energía,
//  búsqueda en todos los canales y el punto de acceso de mejor señal, canales de Colombia y potencia
//  en Ajustes (8,5 dBm de fábrica, lo que mejor le va a la antena de la Super Mini). Al conectar, el
//  nombre completo de la red pasa en cada intento y al final "¡Conexión lista!" con la señal.
//  2.0.4 (23-dic-2026): las redes de config.h mandan cuando se cambian (sin borrar la flash); al
//  encender primero busca ("Buscando redes") y prueba las guardadas que ve, de la mejor señal a la peor;
//  no busca mientras alguien esté en Matriz-Config; hora con dos puntos angostos si llega al borde;
//  am/pm a una columna; saludo con el apellido de la familia.
//  2.0.5 (23-dic-2026): corregido el texto que corría ilegible en la 2.0.4 ("mmmmh"): medir el ancho
//  de la hora en plena animación pisaba la letra que MD_Parola estaba dibujando. Ahora el ancho se
//  calcula aparte (pantalla.h, anchoTexto) sin tocar el búfer de MD_Parola.
//  2.0.6 (23-dic-2026): el Wi-Fi se busca por detrás, sin mostrar el proceso ni insistir; solo avisa al
//  conectar. Avisos de puja y marea con un rótulo
//  que parpadea antes de pasar. Retos de matemáticas: 24 clases.
//  2.0.8 (23-dic-2026): cacao de Colombia leído de la portada de Agronet (último precio semanal, oficial)
//  más 500 COP por kilo (Ajustes); el guardado queda solo de respaldo. Fechas especiales (Navidad,
//  Nochebuena, Año Nuevo, Día de la Madre...) parpadean el día del evento, como los festivos. Saludo según
//  la hora con "¡Feliz Navidad!" o "¡Feliz Año Nuevo!" en temporada. Versión al encender más discreta.
//  Alarmas de puja, mar de leva y oleaje: el zumbador suena en cada pasada.
//  2.0.9 (23-dic-2026): el kilo de cacao (Agronet + 500) se subía al siguiente múltiplo de 500.
//  2.0.34 (27-dic-2026): ya no; el cacao en Colombia sale con el precio de Agronet sin sumarle nada,
//  redondeado a la centena más cercana, como él pidió.
//  2.0.35 (27-dic-2026): al 500 más cercano (16.304 -> 16.500; 16.200 -> 16.000), como pagan los compradores.
//  2.0.10 (23-dic-2026): hora local en las ciudades del mundo y, en cada moneda, la hora de la ciudad más
//  importante de su huso (euro: Fráncfort; libra: Londres; yen: Tokio...). Calculada en la placa (logica.h).
//  2.0.11 (23-dic-2026): noticia de NASA Ciencia en español (canal oficial ciencia.nasa.gov), de los últimos 7 días.
//  2.0.20 (25-dic-2026): las redes escritas en config.h (carga por cable) se copian a la memoria de Ajustes y se
//  leen de vuelta; solo se dan por copiadas si quedaron bien (antes se marcaban aunque la memoria llena las
//  rechazara, y al actualizar por internet la matriz quedaba sin redes). Nueva dirección /redes.json, igual que el
//  tablero: dice qué redes quedaron guardadas (sin claves), para el programa de la Mac.
//  2.0.19 (25-dic-2026): la memoria de ajustes (NVS, 20 KB) ya no guarda datos grandes que la podían llenar
//  (en el tablero eso hizo que los nombres y las redes no quedaran guardados): la copia de datos (3 KB que se
//  reescribían cada 10 minutos), la lista de temas (hasta 8 KB) y los titulares ya avisados pasan a la memoria de
//  archivos (LittleFS). Al arrancar se borra lo viejo de la NVS. Si un guardado de Ajustes falla, la página lo dice.
//  2.0.18 (24-dic-2026): los avisos (sismo, tsunami, dólar, goles, F1, última hora, fichajes...) cortan al momento
//  lo que esté pasando, sin esperar a que termine el texto ni a la hora. Uno menos importante no corta a otro
//  (tsunami > sismo > urgentes > los demás); el cortado vuelve a la cola. De noche, igual que antes, solo urgentes.
//  Al terminar el aviso, el mensaje que se cortó vuelve a salir desde su parte y la rueda sigue donde iba.
//  2.0.17 (24-dic-2026): la actualización por internet usa el mismo esquema que el tablero: la carpeta
//  matriz/binarios del repositorio proyectos-esp32, que llena sola la tarea automática de GitHub
//  (version.txt, manifiesto.txt con tamaño y MD5, matriz_MAX7219_8x32.bin). Revisa 3 minutos después de
//  conectarse y luego cada 6 horas; verifica tamaño y MD5 antes de instalar, y no reinstala una versión que falló.
//  2.0.16 (24-dic-2026, por llamada): el código ya no lleva nombres de la familia (el repositorio de GitHub es
//  público): el saludo, el niño de los retos, quien cocina y el perro se escriben en Ajustes y quedan en la placa;
//  sin escribirlos sale "familia", "el niño", "mamá" y "el perro". Los fichajes del América avisan en la pretemporada de
//  cada liga, todos los años (60 días antes del arranque de la Liga I y de la Liga II, fechas en Ajustes).
//  2.0.15 también: zumbador activo o pasivo (config.h o Ajustes) y config.h preparado para crecer (N_MODULOS, N_FILAS).
//  2.0.15 (24-dic-2026, por llamada): las contrataciones nuevas del América de Cali salen de repente, como aviso
//  con "¡FICHA!" parpadeando y su sonido, una vez por noticia, hasta que arranque la Liga 2027-I (23-ene-2027,
//  según la Dimayor); la fecha se cambia en Ajustes y después de ella no busca más.
//  2.0.14 (24-dic-2026): ACTUALIZACIÓN POR INTERNET (OTA), como pidió Francisco: la placa revisa sola si hay
//  versión nueva en la misma carpeta de descargas de GitHub que el tablero (matriz_version.txt y
//  MatrizESP32.ino.bin), a los 10 minutos de encender y cada madrugada a las 3, la baja y se reinicia con
//  ella. Si la versión nueva no logra conectarse y funcionar 3 minutos, la placa vuelve sola a la anterior.
//  Desde esta versión el esquema de particiones es "Minimal SPIFFS (1.9MB APP with OTA)", no "Huge APP".
//  2.0.13 (24-dic-2026, pedidos por llamada): los retos para el niño son problemas redactados con cosas de la
//  casa (el arroz, el botellón, la leche, el sancocho, la huerta), sobre todo de multiplicar y de capacidad y
//  volumen, con nivel que sube cada 2 semanas; la respuesta ya no va junto al reto: sale sola 8 pantallas
//  después. "COLOMBIA GANA" máximo una vez al día y sin repetir la misma noticia con otras palabras (7 días);
//  igual "ÚLTIMA HORA" (2 días). Un titular de tema que sigue igual más de un día sale cada 6 horas.
//  2.0.12 (24-dic-2026): saludo a la familia sin el "&" (él lo pidió el 23-dic). En un festivo sin
//  fecha especial parpadea "¡Feliz festivo!" (antes "¡Festivo!"), y el 19 de marzo "¡Día del Hombre!", como en el tablero.
//  2.0.7 (23-dic-2026): se quita la letra gruesa de la matriz. Él la probó: "se ve gruesa y no se lee
//  bien"; la negrita era solo para las OLED. La matriz vuelve a la letra normal de la 2.0.5.
//  IMPORTANTE AL COMPILAR (desde la 2.0): el programa ocupa 1,44 MB y no cabe en la partición de
//  fábrica (1,25 MB). En el IDE: Herramientas -> Partition Scheme -> "Minimal SPIFFS (1.9MB APP with OTA/128KB SPIFFS)" (2.0.14; antes Huge APP).
// =====================================================================
#include <WiFi.h>
#include <esp_wifi.h>          // 2.0.3: país (canales de Colombia)
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <time.h>
#include <mutex>
#include <LittleFS.h>
#include <Update.h>         // 2.0.14/2.0.17: actualización por internet
#include <esp_ota_ops.h>
#include "config.h"
#include "logica.h"
#include "pantalla.h"
int luzTipo = LUZ_TIPO_DEF, luzSeg = LUZ_SEG_DEF, luzBrillo = LUZ_BRILLO_DEF;   // 2.0.21 (luz.h las usa)
bool zumbadorActivo = ZUMBADOR_ACTIVO_DEF;    // 2.0.15 (sonidos.h la usa)
int zumbadorModo = ZUMBADOR_MODO_DEF;        // 2.0.25: 0 pasivo, 1 activo, 2 los dos
int volumenZ = 100; bool sonandoUrgente = false; bool volSuave = false;   // 2.0.33: volSuave = siesta
int siestaDesde = SIESTA_DESDE_DEF, siestaHasta = SIESTA_HASTA_DEF;   // 2.0.33: minutos desde medianoche   // 2.0.31: volumen de melodías y avisos (sismo y tsunami, siempre 100 %)
#include "sonidos.h"
#include "luz.h"           // 2.0.21: LED RGB de 4 patas
#include "fecha.h"         // 1.7: fecha y festivos de Colombia
#define VILLANCICO_PAUSA pausaZ   // 2.0.28
#define VILLANCICO_TONO zTono      // 2.0.31: con el volumen de Ajustes
#define VILLANCICO_SILENCIO zSilencio
#define VILLANCICO_CORTAR cortarSonido   // 2.0.38
#define VILLANCICO_TRANSPONER -12      // 2.0.42: villancicos una octava más abajo, más suaves
volatile bool cortarSonido = false;   // 2.0.38: el botón BOOT silencia la alarma
#include "animaciones.h"   // 2.0.29
#include "villancicos.h"   // 1.7: villancicos en la hora en punto
#include "contenidos.h"    // 2.0: mensajes del día para la familia

#define VERSION "2.0.46"
static const char* AGENTE = "Mozilla/5.0 (Windows NT 10.0; Win64; x64) Matriz-ESP32";

// ----------------------------- ajustes -----------------------------
// 2.0.3: potencias del Wi-Fi que acepta el ESP32 (cuartos de dBm, como wifi_power_t)
struct Potencia { int q; const char* txt; };
struct RedVista { int i; int rssi; };              // 2.0.4: red guardada que se ve, con su señal (arriba por los prototipos del IDE)
const Potencia POTENCIAS[] = {{34, "8,5 dBm (fábrica)"}, {44, "11 dBm"}, {52, "13 dBm"}, {60, "15 dBm"}, {68, "17 dBm"}, {74, "18,5 dBm"}, {78, "19,5 dBm (máxima)"}};
const int N_POTENCIAS = sizeof(POTENCIAS) / sizeof(POTENCIAS[0]);
int potenciaValida(int q) { for (int i = 0; i < N_POTENCIAS; i++) if (POTENCIAS[i].q == q) return q; return WIFI_POTENCIA_DEF; }
struct Ajustes {
  String ssid[4], clave[4], equipos, busqLuz, busqAgua, webClave;
  int wifiPot;                                      // 2.0.3: potencia del Wi-Fi (cuartos de dBm)
  int brillo, velocidad, brilloNoche, silDesde, silHasta, atenDesde, ahorroMin, nocheMin, cacaoColSeg;   // 1.9.2: nocheMin y segundos del cacao de Colombia   // 1.3: horas en minutos del día
  String urlAct; bool autoAct;
  String liga1, liga2; int fichDias; bool zumbActivo;   // 2.0.16: pretemporadas del América (MM-DD) y días antes
  String saludo, nino, cocina, perro;              // 2.0.16: nombres de la casa (en la placa, no en el código)              // 2.0.15: zumbador activo (pita solo) o pasivo (piezo)
                                  // 2.0.15: avisos de fichajes del América hasta esta fecha                      // 2.0.14: carpeta de descargas (GitHub) y revisión sola
  bool presencia, hora12, alternar, villancicos;   // 1.7: villancicos en diciembre
  // 1.3: noticias por temas y economía escrita a mano (como el tablero)
  String temasTxt, inflMes, desempMes, usuraMes, cacaoRefMes;
  float tasaBR, inflacion, inflacionAnt, desempleo, desempleoAnt, usura, cacaoRef;   // 2.0.34: sin cacaoSuma
  float dolarMin, dolarMax, cacaoBase, cacaoPct, popLib, popCdt;            // 1.3: umbrales y respaldo del Popular
  float umbral, stAlerta, uvAlerta; bool verTasas, familia;   // 2.0.39: stAlerta, uvAlerta
                                       // 2.0: cambio brusco (%), tasas de crédito, mensajes del día
} AJ;
// 1.3: noticias por temas (Google Noticias): de cada tema, el titular más reciente
#define MAX_TEMAS 53          // 2.0.43: 49 de fábrica (con Ferrari, MotoGP y fútbol colombiano) y espacio para 4 más
struct Tema { char nombre[28]; uint16_t cIni, cLen; char tit[220]; bool nuevo; time_t desde, visto; uint32_t vistos[VISTOS_TEMA]; uint8_t nVistos; long long ultSeg; };   // 2.0.43: vistos y fecha de la más nueva
// 2.0.46 (29-dic, pedido suyo: más RAM libre): la búsqueda de cada tema ya no se copia (300 bytes por tema,
// 16 KB en total): se lee del texto de los temas, que ya está en la memoria (AJ.temasTxt).   // 1.6: titular completo; 2.0.13: desde cuándo y última vez
Tema temas[MAX_TEMAS]; int nTemas = 0;
String consultaTema(int i) { return AJ.temasTxt.substring(temas[i].cIni, temas[i].cIni + temas[i].cLen); }   // 2.0.46
bool esDeporte(const char* nombre) {
  static const char* const D[] = {"América de Cali", "Bayern Múnich", "Selección Colombia", "Colombianos afuera", "David Alonso",
                                  "Aprilia", "Fórmula 1", "Ciclismo", "Más deportes", "Pesas", "Voleibol",
                                  "Ferrari", "MotoGP", "Fútbol colombiano"};   // 2.0.43
  for (const char* d : D) if (!strcmp(nombre, d)) return true;
  return false;
}
struct Equipo { char liga[24]; char nombre[32]; };
Equipo equipos[MAX_SEGUIDOS]; int nEquipos = 0;

// 2.0.4: huella de las redes escritas en config.h. La placa la guarda; si al encender la huella del
// programa cargado es distinta (usted cambió las redes en config.h), toma esas redes y reemplaza las
// guardadas, sin tocar los demás ajustes y sin "Erase All Flash". Si config.h no trae redes, o la huella
// es la misma, se respeta lo guardado en la página de Ajustes.
uint32_t huellaRedes(const char* const s[4], const char* const c[4]) {
  uint32_t h = 2166136261u;
  for (int i = 0; i < 4; i++) {
    for (const char* q = s[i]; *q; q++) { h ^= (uint8_t)*q; h *= 16777619u; } h ^= 0x1F; h *= 16777619u;
    for (const char* q = c[i]; *q; q++) { h ^= (uint8_t)*q; h *= 16777619u; } h ^= 0x1E; h *= 16777619u;
  }
  return h;
}
bool redesDeConfig(const char* const s[4], const char* const c[4]) {
  bool hay = false; for (int i = 0; i < 4; i++) if (s[i][0]) hay = true;
  uint32_t h = huellaRedes(s, c);
  Preferences p; p.begin("matriz", false);
  // 2.0.20: "redcfg2" se anota solo si las redes quedaron de verdad en la memoria (se leen de vuelta). La marca
  // vieja "redcfg" se ponía aunque la escritura fallara, así que no se tiene en cuenta.
  bool cambio = hay && p.getUInt("redcfg2", 0) != h;
  if (cambio) {
    bool bien = false;
    for (int intento = 0; intento < 2 && !bien; intento++) {
      bien = true;
      for (int i = 0; i < 4; i++) {
        char k[8]; snprintf(k, sizeof(k), "ssid%d", i); p.putString(k, s[i]); AJ.ssid[i] = s[i];
        if (p.getString(k, "\x01") != s[i]) bien = false;
        snprintf(k, sizeof(k), "clave%d", i); p.putString(k, c[i]); AJ.clave[i] = c[i];
        if (p.getString(k, "\x01") != c[i]) bien = false;
      }
    }
    if (bien) { p.putUInt("redcfg2", h); Serial.println("[Wi-Fi] redes de config.h copiadas a la memoria de Ajustes"); }
    else Serial.println("[Wi-Fi] no se pudieron guardar las redes de config.h: se intenta otra vez al próximo arranque");
  }
  p.remove("redcfg");
  p.end();
  return cambio;
}
// 2.0.19: la lista de temas en la memoria de archivos (antes un bloque de hasta 8 KB en la NVS)
extern bool fsListo;
String vistoLeer(const char* k); void vistoGuardar(const char* k, const String& v);
bool guardarTemasArchivo(const String& t) {
  if (!fsListo) return false;
  File f = LittleFS.open("/temas.tmp", "w"); if (!f) return false;
  size_t n = f.write((const uint8_t*)t.c_str(), t.length()); f.close();
  if (n != t.length()) { LittleFS.remove("/temas.tmp"); return false; }
  LittleFS.remove("/temas.txt"); return LittleFS.rename("/temas.tmp", "/temas.txt");
}
// 2.0.22 (como el tablero): copia de las redes, sus claves y los nombres de la casa en un archivo aparte
// (/respaldo.txt, en la memoria de archivos, no en la NVS). Si un día la memoria de ajustes amanece sin
// ninguna red (borrada o dañada), la matriz las vuelve a poner sola desde la copia. Si usted borra las
// redes a propósito en Ajustes (quedan vacías), no se restauran y la copia se borra.
// 2.0.23 (26-dic): la copia lleva TODOS los ajustes (no solo redes y nombres), con su tipo, y se hace también
// justo antes de instalar una versión. Cada línea: tipo:clave=valor (s texto, i entero, b sí/no, f decimal).
// Lee también la copia de la 2.0.22 (líneas clave=valor, todas de texto).
struct ClaveR { const char* k; char t; };
static const ClaveR CLAVES_RESPALDO[] = {
  {"ssid0",'s'},{"clave0",'s'},{"ssid1",'s'},{"clave1",'s'},{"ssid2",'s'},{"clave2",'s'},{"ssid3",'s'},{"clave3",'s'},
  {"nsalu",'s'},{"nnino",'s'},{"ncoci",'s'},{"nperr",'s'},{"bagua",'s'},{"bluz",'s'},{"cacrefm",'s'},{"desemm",'s'},{"equipos",'s'},
  {"inflm",'s'},{"liga1",'s'},{"liga2",'s'},{"urlact",'s'},{"usuram",'s'},{"webclave",'s'},
  {"ahorro",'i'},{"atenm",'i'},{"bnoche",'i'},{"brillo",'i'},{"cacseg",'i'},{"eqv",'i'},{"fichd",'i'},{"nochem",'i'},{"sildm",'i'},
  {"silhm",'i'},{"temasv",'i'},{"vel",'i'},{"wpot",'i'},{"luztipo",'i'},{"luzseg",'i'},{"luzbri",'i'},
  {"famil",'b'},{"autoact2",'b'},{"h12",'b'},{"halt",'b'},{"pres",'b'},{"villa",'b'},{"vtasas",'b'},{"zactivo",'b'},{"zmodo",'i'},{"vol",'i'},{"vol70",'b'},{"sied",'i'},{"sieh",'i'},
  {"brusco",'f'},{"stal",'f'},{"uval",'f'},{"cacbase",'f'},{"cacpct",'f'},{"cacref",'f'},{"desem",'f'},{"desema",'f'},{"dmax",'f'},{"dmin",'f'},
  {"infl",'f'},{"infla",'f'},{"popcdt",'f'},{"poplib",'f'},{"tbr",'f'},{"usura",'f'}};
bool respaldoRecuperado = false; int respaldoDatos = 0; bool urlCambiada = false;   // 2.0.31
static String leerArchivoTexto(const char* ruta) {
  String t; File f = LittleFS.open(ruta, "r"); if (!f) return t;
  uint8_t b[128]; size_t n; while ((n = f.read(b, sizeof b)) > 0) for (size_t i = 0; i < n; i++) t += (char)b[i];
  f.close(); return t;
}
static String escaparR(const String& v) { String o; for (unsigned i = 0; i < v.length(); i++) { char c = v.charAt(i);
  if (c == '\\') o += "\\\\"; else if (c == '\n') o += "\\n"; else if (c == '\r') o += "\\r"; else o += c; } return o; }
static String desescaparR(const String& v) { String o; for (unsigned i = 0; i < v.length(); i++) { char c = v.charAt(i);
  if (c == '\\' && i + 1 < v.length()) { char d = v.charAt(++i); o += d == 'n' ? '\n' : d == 'r' ? '\r' : d; } else o += c; } return o; }
// Devuelve cuántos datos copió (0 = no hay redes: no hay copia)
int respaldarAjustes() {
  if (!fsListo) return 0;
  Preferences q; q.begin("matriz", true);
  String t = "# respaldo de la matriz: todos los ajustes (se restaura solo si la memoria amanece sin redes)\n"; bool hayRed = false; int n = 0;
  for (const ClaveR& c : CLAVES_RESPALDO) {
    if (!q.isKey(c.k)) continue;
    String v;
    switch (c.t) {
      case 'i': v = String(q.getInt(c.k, 0)); break;
      case 'b': v = q.getBool(c.k, false) ? "1" : "0"; break;
      case 'f': { char b[24]; snprintf(b, sizeof b, "%.6g", q.getFloat(c.k, 0)); v = b; } break;
      default:  v = q.getString(c.k, ""); if (!strncmp(c.k, "ssid", 4) && v.length()) hayRed = true;
    }
    t += c.t; t += ':'; t += c.k; t += '='; t += escaparR(v); t += '\n'; n++;
  }
  q.end();
  if (!hayRed) { LittleFS.remove("/respaldo.txt"); return 0; }
  if (leerArchivoTexto("/respaldo.txt") == t) return n;      // igual que antes: no gasta la memoria
  File f = LittleFS.open("/respaldo.tmp", "w"); if (!f) return 0;
  size_t w = f.write((const uint8_t*)t.c_str(), t.length()); f.close();
  if (w != t.length()) { LittleFS.remove("/respaldo.tmp"); return 0; }
  LittleFS.remove("/respaldo.txt"); LittleFS.rename("/respaldo.tmp", "/respaldo.txt");
  Serial.printf("[Ajustes] respaldo de %d ajustes actualizado\n", n);
  return n;
}
bool restaurarRespaldo() {
  if (!fsListo || !LittleFS.exists("/respaldo.txt")) return false;
  Preferences q; q.begin("matriz", false);
  for (int i = 0; i < 4; i++) { char k[8]; snprintf(k, sizeof k, "ssid%d", i); if (q.isKey(k)) { q.end(); return false; } }   // hay redes: nada que hacer
  String t = leerArchivoTexto("/respaldo.txt"); int n = 0, i = 0;
  while (i < (int)t.length()) {
    int f = t.indexOf('\n', i); if (f < 0) f = t.length();
    String l = t.substring(i, f); i = f + 1;
    if (!l.length() || l.charAt(0) == '#') continue;
    int e = l.indexOf('='); if (e <= 0) continue;
    String k = l.substring(0, e), v = desescaparR(l.substring(e + 1));
    char tipo = 's'; if (k.length() > 2 && k.charAt(1) == ':') { tipo = k.charAt(0); k = k.substring(2); }   // 2.0.22: sin tipo = texto
    for (const ClaveR& c : CLAVES_RESPALDO) if (k == c.k) {
      bool bien = false;
      switch (tipo) {
        case 'i': q.putInt(c.k, v.toInt()); bien = q.getInt(c.k, -999999) == v.toInt(); break;
        case 'b': q.putBool(c.k, v == "1"); bien = q.isKey(c.k); break;
        case 'f': q.putFloat(c.k, v.toFloat()); bien = q.isKey(c.k); break;
        default:  q.putString(c.k, v); bien = q.getString(c.k, "\x01") == v;
      }
      if (bien) n++;
    }
  }
  q.end();
  if (n) Serial.printf("[Ajustes] la memoria no tenía redes: se restauraron %d ajustes del respaldo\n", n);
  respaldoDatos = n;
  return n > 0;
}
void cargarAjustes() {
  if (restaurarRespaldo()) respaldoRecuperado = true;   // 2.0.22
  Preferences p; p.begin("matriz", true);
  const char* s[4] = {WIFI_SSID1, WIFI_SSID2, WIFI_SSID3, WIFI_SSID4};
  const char* c[4] = {WIFI_CLAVE1, WIFI_CLAVE2, WIFI_CLAVE3, WIFI_CLAVE4};
  for (int i = 0; i < 4; i++) {
    char k[8]; snprintf(k, sizeof(k), "ssid%d", i); AJ.ssid[i] = p.getString(k, s[i]);
    snprintf(k, sizeof(k), "clave%d", i); AJ.clave[i] = p.getString(k, c[i]);
  }
  p.end();
  redesDeConfig(s, c);                             // 2.0.4: si cambió config.h, mandan sus redes
  respaldarAjustes();                              // 2.0.22: la copia aparte, al día
  p.begin("matriz", true);
  AJ.equipos   = p.getString("equipos", EQUIPOS_DEF);
  if (p.getInt("eqv", 0) < 216) {                 // 2.0.16: suma la Copa BetPlay y las copas de la Conmebol al América
    String add; for (const char* l : {"col.copa|América de Cali", "conmebol.libertadores|América de Cali", "conmebol.sudamericana|América de Cali"})
      if (AJ.equipos.indexOf(l) < 0 && AJ.equipos.indexOf("América") >= 0) add += String("\n") + l;
    if (add.length()) { AJ.equipos += add; }
  }
  AJ.busqLuz   = p.getString("bluz", BUSQ_LUZ_DEF);
  AJ.busqAgua  = p.getString("bagua", BUSQ_AGUA_DEF);
  AJ.webClave  = p.getString("webclave", "");
  AJ.brillo    = constrain(p.getInt("brillo", BRILLO_DEF), 0, 15);
  AJ.velocidad = constrain(p.getInt("vel", VELOCIDAD_DEF), 10, 200);
  AJ.brilloNoche = constrain(p.getInt("bnoche", BRILLO_NOCHE), 0, 15);
  AJ.wifiPot = potenciaValida(p.getInt("wpot", WIFI_POTENCIA_DEF));   // 2.0.3
  AJ.silDesde  = constrain(p.getInt("sildm", SILENCIO_DESDE * 60), 0, 1439);   // 1.3: minutos del día (21:30 = 1290)
  AJ.silHasta  = constrain(p.getInt("silhm", SILENCIO_HASTA * 60), 0, 1439);
  AJ.atenDesde = constrain(p.getInt("atenm", ATENUAR_DESDE * 60), 0, 1439);
  AJ.presencia = p.getBool("pres", false);
  AJ.hora12    = p.getBool("h12", HORA12_DEF);   // 1.2: hora en 12 o 24 horas
  AJ.ahorroMin = constrain(p.getInt("ahorro", AHORRO_MIN_DEF), 1, 120);
  AJ.villancicos = p.getBool("villa", true);              // 1.7
  AJ.nocheMin  = constrain(p.getInt("nochem", 2), 1, 30);
  AJ.cacaoColSeg = constrain(p.getInt("cacseg", 10), 3, 30); // 1.9.3: 10 s (él lo pidió), más que los 5 s de Nueva York    // 1.9.2: cada cuántos minutos los datos de noche
  AJ.alternar  = p.getBool("halt", ALTERNAR_DEF);          // 1.3: la hora alterna 12 y 24 horas
  bool temasViejos = false;                          // 2.0.19: ¿quedó la lista en la NVS? se pasa a archivo
  if (fsListo && LittleFS.exists("/temas.txt")) {    // 2.0.19: la lista de temas, en la memoria de archivos
    File f = LittleFS.open("/temas.txt", "r"); std::string t; uint8_t b[256]; size_t n;
    if (f) { while ((n = f.read(b, sizeof(b))) > 0) t.append((const char*)b, n); f.close(); }
    AJ.temasTxt = t.length() ? String(t.c_str()) : String(TEMAS_DEF);
    temasViejos = p.getBytesLength("temasb") > 0 || p.getString("temas", "").length() > 0;
  } else { size_t L = p.getBytesLength("temasb");             // 1.6: como bloque (un texto de la NVS no pasa de 4000 bytes)
    if (L > 0 && L < 8000) { char* b = (char*)malloc(L + 1); if (b) { p.getBytes("temasb", b, L); b[L] = 0; AJ.temasTxt = b; free(b); } temasViejos = true; }
    else AJ.temasTxt = p.getString("temas", TEMAS_DEF); }
  // 1.6: la página de Ajustes guarda los temas cada vez; los guardados antes de esta versión son los
  // de fábrica viejos, así que se cambian una vez por los nuevos (Intel, Raspberry Pi, Apple, Microchip, ESP32)
  if (p.getInt("temasv", 0) < 16) AJ.temasTxt = TEMAS_DEF;
  // 2.0: a los temas guardados se les agregan, una vez, los tres del mercado del cacao
  if (p.getInt("temasv", 0) < 20 && AJ.temasTxt.indexOf("Cacao: bolsa|") < 0) {
    String d = TEMAS_DEF; int a = d.indexOf("Cacao: bolsa|");
    if (a >= 0) { if (AJ.temasTxt.length() && AJ.temasTxt.charAt(AJ.temasTxt.length() - 1) != '\n') AJ.temasTxt += "\n"; AJ.temasTxt += d.substring(a); }
  }
  // 2.0.8: "Audio y streaming" se parte en tres: Spotify (lo principal), las demás plataformas de música
  // (Amazon Music, Tidal, Apple Music, Qobuz...) y los parlantes. Una vez, también en los temas guardados.
  if (p.getInt("temasv", 0) < 21) {
    int a = AJ.temasTxt.indexOf("Audio y streaming|");
    if (a >= 0) { int f = AJ.temasTxt.indexOf('\n', a); String d = TEMAS_DEF; int b = d.indexOf("Spotify|"), e = d.indexOf("Microchip|");
      if (b >= 0 && e > b) AJ.temasTxt = AJ.temasTxt.substring(0, a) + d.substring(b, e) + (f >= 0 ? AJ.temasTxt.substring(f + 1) : String("")); }
  }
  // 2.0.43 (28-dic, pedido suyo): Ferrari aparte de la Fórmula 1, MotoGP en general aparte de Aprilia y
  // David Alonso, y el fútbol colombiano. A los temas guardados se les suman (si tiene esos deportes) y el
  // América y la Fórmula 1 se cambian solo si siguen como venían de fábrica: lo que él cambió se respeta.
  bool migrar43 = p.getInt("temasv", 0) < 22;
  if (migrar43) {
    String d = TEMAS_DEF, t0 = AJ.temasTxt;
    auto lineaDef = [&](const char* nom) { int a = d.indexOf((String(nom) + "|").c_str()); if (a < 0) return String(""); int f = d.indexOf('\n', a); return d.substring(a, f < 0 ? d.length() : f); };
    auto cambiar = [&](const char* viejo, const String& nuevo) { int a = AJ.temasTxt.indexOf(viejo); if (a >= 0) AJ.temasTxt = AJ.temasTxt.substring(0, a) + nuevo + AJ.temasTxt.substring(a + strlen(viejo)); };
    auto sumarTras = [&](const char* tras, const char* nom) {
      if (AJ.temasTxt.indexOf((String("\n") + nom + "|").c_str()) >= 0 || AJ.temasTxt.startsWith((String(nom) + "|").c_str())) return;
      int a = AJ.temasTxt.indexOf((String(tras) + "|").c_str()); if (a < 0) return;
      int f = AJ.temasTxt.indexOf('\n', a); String l = lineaDef(nom); if (!l.length()) return;
      if (f < 0) AJ.temasTxt += "\n" + l; else AJ.temasTxt = AJ.temasTxt.substring(0, f + 1) + l + "\n" + AJ.temasTxt.substring(f + 1); };
    cambiar("América de Cali|\"América de Cali\" when:3d", lineaDef("América de Cali"));
    cambiar("Fórmula 1|\"Fórmula 1\" Ferrari when:3d", lineaDef("Fórmula 1"));
    if (AJ.temasTxt.indexOf("Fórmula 1|") >= 0 && AJ.temasTxt.indexOf("Ferrari|") < 0) {   // Ferrari antes de la Fórmula 1
      int a = AJ.temasTxt.indexOf("Fórmula 1|"); AJ.temasTxt = AJ.temasTxt.substring(0, a) + lineaDef("Ferrari") + "\n" + AJ.temasTxt.substring(a); }
    sumarTras("Aprilia", "MotoGP");
    sumarTras("Colombianos afuera", "Fútbol colombiano");
    migrar43 = AJ.temasTxt != t0;                  // se guarda abajo, ya con la memoria de archivos lista
  }
  AJ.tasaBR    = p.getFloat("tbr", TASA_BR_DEF);
  AJ.inflacion = p.getFloat("infl", INFLACION_DEF);   AJ.inflacionAnt = p.getFloat("infla", INFLACION_ANT_DEF);
  AJ.inflMes   = p.getString("inflm", INFLACION_MES_DEF);
  AJ.desempleo = p.getFloat("desem", DESEMPLEO_DEF);  AJ.desempleoAnt = p.getFloat("desema", DESEMPLEO_ANT_DEF);
  AJ.desempMes = p.getString("desemm", DESEMPLEO_MES_DEF);
  AJ.usura     = p.getFloat("usura", USURA_DEF);      AJ.usuraMes = p.getString("usuram", USURA_MES_DEF);
  AJ.cacaoRef  = p.getFloat("cacref", CACAO_REF_DEF); AJ.cacaoRefMes = p.getString("cacrefm", CACAO_REF_MES_DEF);
  if (AJ.cacaoRef == 13904.0f && AJ.cacaoRefMes == "nov") { AJ.cacaoRef = CACAO_REF_DEF; AJ.cacaoRefMes = CACAO_REF_MES_DEF; }   // 2.0.8: el de noviembre guardado se cambia por el de diciembre
  AJ.dolarMin  = p.getFloat("dmin", DOLAR_MIN_DEF);   AJ.dolarMax = p.getFloat("dmax", DOLAR_MAX_DEF);
  AJ.cacaoBase = p.getFloat("cacbase", 0);            AJ.cacaoPct = p.getFloat("cacpct", CACAO_PCT_DEF);   // 0 = se toma el de hoy
  AJ.popLib    = p.getFloat("poplib", POP_LIBRANZA_DEF); AJ.popCdt = p.getFloat("popcdt", POP_CDT_DEF);
  AJ.umbral    = constrain(p.getFloat("brusco", UMBRAL_BRUSCO_DEF), 0.5f, 50.0f);   // 2.0
  AJ.stAlerta  = constrain(p.getFloat("stal", ST_ALERTA_DEF), 25.0f, 50.0f); AJ.uvAlerta = constrain(p.getFloat("uval", UV_ALERTA_DEF), 1.0f, 15.0f);   // 2.0.39
  AJ.verTasas  = p.getBool("vtasas", false); AJ.familia = p.getBool("famil", true);  // 2.0
  AJ.urlAct = p.getString("urlact", URL_ACTUALIZA_DEF); AJ.urlAct.trim();
  // 2.0.31 (26-dic, pedido suyo): la prueba por GitHub salió bien dos veces; si quedó la carpeta de prueba
  // (o vacía), se cambia sola a la normal, sin pegar nada
  // 2.0.33: ese cambio se hace UNA sola vez (marca "urlmig"); después la carpeta de prueba puesta a mano se respeta
  if (!p.getBool("urlmig", false)) {
    Preferences q; q.begin("matriz", false);
    if (!AJ.urlAct.length() || AJ.urlAct.indexOf("/matriz/prueba-ota") >= 0) { AJ.urlAct = URL_ACTUALIZA_DEF; urlCambiada = true; q.putString("urlact", AJ.urlAct); }
    q.putBool("urlmig", true); q.end();
  }
  if (!AJ.urlAct.length()) AJ.urlAct = URL_ACTUALIZA_DEF;
  AJ.autoAct = p.getBool("autoact2", false);   // 2.0.14; 2.0.23: casilla nueva, apagada de fábrica hasta probar que los ajustes se conservan
  AJ.liga1 = p.getString("liga1", LIGA1_DEF); AJ.liga2 = p.getString("liga2", LIGA2_DEF); AJ.fichDias = constrain(p.getInt("fichd", FICHAJES_DIAS_DEF), 0, 180);   // 2.0.16
  AJ.saludo = p.getString("nsalu", SALUDO_DEF); AJ.nino = p.getString("nnino", NINO_DEF); AJ.cocina = p.getString("ncoci", COCINA_DEF); AJ.perro = p.getString("nperr", PERRO_DEF);   // 2.0.16
  if (!AJ.saludo.length()) AJ.saludo = SALUDO_DEF; if (!AJ.cocina.length()) AJ.cocina = COCINA_DEF; if (!AJ.perro.length()) AJ.perro = PERRO_DEF;
  AJ.zumbActivo = p.getBool("zactivo", ZUMBADOR_ACTIVO_DEF);   // 2.0.15
  zumbadorModo = constrain(p.getInt("zmodo", AJ.zumbActivo ? 1 : ZUMBADOR_MODO_DEF), 0, 2);
  volumenZ = constrain(p.getInt("vol", VOL_DEF), 10, 100);   // 2.0.31
  // 2.0.42 (28-dic, pedido suyo: "bájale el volumen a un 70 % de lo que está"): una sola vez, al llegar esta
  // versión, el volumen guardado baja al 70 % (en pasos de 10). Después manda lo que él elija en Ajustes.
  bool bajarVol = !p.getBool("vol70", false), volGuardado = p.isKey("vol");
  siestaDesde = constrain(p.getInt("sied", SIESTA_DESDE_DEF), 0, 1439); siestaHasta = constrain(p.getInt("sieh", SIESTA_HASTA_DEF), 0, 1439);   // 2.0.33   // 2.0.25: sin elegir, lo de antes
  zumbadorActivo = zumbadorModo == 1; AJ.zumbActivo = zumbadorActivo;
  luzTipo = constrain(p.getInt("luztipo", LUZ_TIPO_DEF), 0, 2); luzSeg = constrain(p.getInt("luzseg", LUZ_SEG_DEF), 3, 120);   // 2.0.21
  luzBrillo = constrain(p.getInt("luzbri", LUZ_BRILLO_DEF), 1, 100);
  p.end();
  { Preferences w; if (w.begin("matriz", false)) {   // 2.0.43: los temas nuevos quedan guardados una sola vez
      if (w.getInt("temasv", 0) < 22) { if (!migrar43 || !fsListo || guardarTemasArchivo(AJ.temasTxt)) w.putInt("temasv", 22); }
      w.end(); } }
  if (bajarVol) {                                  // 2.0.42: solo si ya tenía un volumen guardado (100 → 70)
    if (volGuardado) volumenZ = constrain((volumenZ * 7 + 50) / 100 * 10, 10, 100);   // en pasos de 10: 100→70, 80→60
    Preferences w; if (w.begin("matriz", false)) { w.putInt("vol", volumenZ); w.putBool("vol70", true); w.end(); }
  }
  // 2.0.19: lo grande sale de la NVS: la lista de temas pasa a /temas.txt y se borran las listas de avisados viejas
  if (temasViejos && fsListo && (LittleFS.exists("/temas.txt") || guardarTemasArchivo(AJ.temasTxt))) {
    Preferences q; q.begin("matriz", false); q.remove("temasb"); q.remove("temas"); q.end();
  }
  if (fsListo) { Preferences q; q.begin("mvisto", false);
    for (const char* k : {"bganar", "bultr", "bamer"}) if (q.isKey(k)) { String v = q.getString(k, ""); q.remove(k); if (v.length()) vistoGuardar(k, v); }
    q.end(); }
  // 1.3: temas de noticias, "nombre|búsqueda" por línea
  nTemas = 0; { int a = 0; const String& t = AJ.temasTxt;   // 2.0.46: sin copia
    while (a < (int)t.length() && nTemas < MAX_TEMAS) {
      int b = t.indexOf('\n', a); if (b < 0) b = t.length();
      int s = a, e = b; while (s < e && isspace((unsigned char)t.charAt(s))) s++; while (e > s && isspace((unsigned char)t.charAt(e - 1))) e--;
      int c = t.indexOf('|', s); if (c >= e) c = -1;
      if (c > s && c < e - 1) {
        snprintf(temas[nTemas].nombre, sizeof(temas[0].nombre), "%s", t.substring(s, c).c_str());
        temas[nTemas].cIni = (uint16_t)(c + 1); temas[nTemas].cLen = (uint16_t)min(e - c - 1, 299);   // 2.0.46
        temas[nTemas].tit[0] = 0; temas[nTemas].nuevo = false; temas[nTemas].nVistos = 0; temas[nTemas].ultSeg = 0; nTemas++;
      }
      a = b + 1;
    } }
  nEquipos = 0; int i = 0; String t = AJ.equipos;
  while (i < (int)t.length() && nEquipos < MAX_SEGUIDOS) {
    int j = t.indexOf('\n', i); if (j < 0) j = t.length();
    String l = t.substring(i, j); l.trim(); int b = l.indexOf('|');
    if (b > 0) {
      snprintf(equipos[nEquipos].liga, sizeof(equipos[nEquipos].liga), "%s", l.substring(0, b).c_str());
      snprintf(equipos[nEquipos].nombre, sizeof(equipos[nEquipos].nombre), "%s", l.substring(b + 1).c_str());
      nEquipos++;
    }
    i = j + 1;
  }
}

// ------------------- texto para la matriz (solo ASCII) -------------------
// 1.4: las minúsculas con tilde, ñ, ü y ¡ ¿ se dibujan a mano (pantalla.h); las mayúsculas van
// sin tilde y los demás acentos -> letra sin acento.
// 1.2: ° se dibuja (GRADO).
void aMatriz(const char* in, char* out, size_t n) {
  size_t k = 0, i = 0, L = strlen(in);
  while (i < L && k + 1 < n) {
    uint32_t cp = utf8Leer(in, &i);
    char c = 0;
    if (cp < 128) c = (char)cp;
    else switch (cp) {
      // 1.4: tildes, eñe y signos dibujados a mano (ver pantalla.h)
      case 0xE1: c = '\x01'; break;  case 0xE9: c = '\x02'; break;  case 0xED: c = '\x03'; break;   // á é í
      case 0xF3: c = '\x04'; break;  case 0xFA: c = '\x05'; break;  case 0xF1: c = '\x06'; break;   // ó ú ñ
      case 0xFC: c = '\x07'; break;                                                                    // ü
      case 0xA1: c = '\x1C'; break;  case 0xBF: c = '\x1D'; break;                                    // ¡ ¿
      case 0xE0: case 0xE4: case 0xE2: case 0xE3: c = 'a'; break;            // 2.0: ã (São Paulo)
      case 0xC1: case 0xC0: case 0xC4: case 0xC2: case 0xC3: c = 'A'; break;
      case 0xE8: case 0xEB: case 0xEA: c = 'e'; break;
      case 0xC9: case 0xC8: case 0xCB: case 0xCA: c = 'E'; break;
      case 0xEC: case 0xEF: case 0xEE: c = 'i'; break;
      case 0xCD: case 0xCC: case 0xCF: case 0xCE: c = 'I'; break;
      case 0xF2: case 0xF6: case 0xF4: case 0xF5: c = 'o'; break;            // 2.0: õ
      case 0xD3: case 0xD2: case 0xD6: case 0xD4: case 0xD5: c = 'O'; break;
      case 0xF9: case 0xFB: c = 'u'; break;
      case 0xDA: case 0xD9: case 0xDC: case 0xDB: c = 'U'; break;
      case 0xE7: c = 'c'; break;  case 0xC7: c = 'C'; break;  case 0xD1: c = 'N'; break;   // Ñ -> N
      case 0x2018: case 0x2019: c = '\''; break;
      case 0x201C: case 0x201D: case 0xAB: case 0xBB: c = '"'; break;
      case 0x2013: case 0x2014: c = '-'; break;
      case 0xB0: c = GRADO[0]; break;                 // 1.2: símbolo de grado dibujado a mano
      default: c = 0;                                   // lo demás se quita
    }
    if (c) out[k++] = c;
  }
  out[k] = 0;
}

// ------------------------------- red -------------------------------
int redActual = -1; uint32_t tRed = 0; bool apActivo = false, redLista = false;
WebServer servidor(80);

int redesConfiguradas() { int n = 0; for (int i = 0; i < 4; i++) if (AJ.ssid[i].length()) n++; return n; }
// 2.0.3: el radio del Wi-Fi para encontrar y sostener mejor la red. La sensibilidad del receptor no
// se puede subir por programa; lo que sí ayuda: no dormir el radio entre paquetes (setSleep false),
// buscar en todos los canales y quedarse con el punto de acceso de mejor señal si hay varios con el
// mismo nombre, canales de Colombia (1 a 13) y la potencia escogida en Ajustes.
void prepararRadio() {
  WiFi.setSleep(false);
  WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);
  WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL);
  wifi_country_t pais = {};
  memcpy(pais.cc, WIFI_PAIS, 2); pais.cc[2] = ' '; pais.schan = 1; pais.nchan = 13; pais.policy = WIFI_COUNTRY_POLICY_MANUAL;
  esp_wifi_set_country(&pais);
  WiFi.setTxPower((wifi_power_t)AJ.wifiPot);
}
// Calidad de la señal en palabras
const char* calidadSenal(int rssi) {
  if (rssi >= -55) return "excelente";
  if (rssi >= -67) return "buena";
  if (rssi >= -75) return "regular";
  return "débil";
}
void probarRed(int i) {
  redActual = i; tRed = millis();
  WiFi.disconnect(); WiFi.begin(AJ.ssid[i].c_str(), AJ.clave[i].c_str());
  WiFi.setTxPower((wifi_power_t)AJ.wifiPot);         // 2.0.3: algunas versiones la reponen al conectar
  Serial.printf("[Wi-Fi] probando %s\n", AJ.ssid[i].c_str());
}
// 2.0.6: el Wi-Fi se maneja por detrás, sin mostrar nada (él lo pidió así el 23-dic): la matriz arranca
// con la bienvenida, la hora y lo guardado; mientras tanto busca las redes, prueba solo las guardadas que
// ve, de la mejor señal a la peor (INTENTOS_POR_RED veces cada una) y, si no ve ninguna o ninguna deja
// entrar, no insiste: espera PAUSA_REDES_S segundos y vuelve a buscar. Solo avisa cuando ya conectó
// ("¡Conexión lista!") y entonces empieza a mostrar lo que se baja. Todo queda en el Monitor Serie.
enum EstadoRed { R_BUSCAR, R_BUSCANDO, R_PROBANDO, R_PAUSA, R_CONECTADA };
EstadoRed estRed = R_BUSCAR; uint32_t tEstRed = 0; RedVista ordenRed[4]; int nOrdenRed = 0, idxRed = 0, intentoRed = 0;
// Con la búsqueda ya hecha: las redes guardadas que se ven, de la mejor señal a la peor
int ordenarVistas(int n, RedVista* orden) {
  int k = 0;
  for (int j = 0; j < n; j++) {
    String nom = WiFi.SSID(j); int r = WiFi.RSSI(j);
    Serial.printf("[Wi-Fi] veo %s  %d dBm\n", nom.c_str(), r);
    for (int i = 0; i < 4; i++) {
      if (!AJ.ssid[i].length() || AJ.ssid[i] != nom) continue;
      bool ya = false;                             // la misma red en dos aparatos: se queda la mejor señal
      for (int q = 0; q < k; q++) if (orden[q].i == i) { ya = true; if (r > orden[q].rssi) orden[q].rssi = r; }
      if (!ya && k < 4) orden[k++] = {i, r};
    }
  }
  for (int a = 1; a < k; a++) for (int b = a; b > 0 && orden[b].rssi > orden[b - 1].rssi; b--) { RedVista x = orden[b]; orden[b] = orden[b - 1]; orden[b - 1] = x; }
  return k;
}
bool vioRedGuardada = false;   // 2.0.45: alguna red guardada apareció en la búsqueda desde que encendió
void gestorRed() {
  if (WiFi.status() == WL_CONNECTED) { if (estRed != R_CONECTADA) { estRed = R_CONECTADA; Serial.println("[Wi-Fi] conectada"); } return; }
  if (estRed == R_CONECTADA) { estRed = R_BUSCAR; Serial.println("[Wi-Fi] se perdió la red; busco otra vez"); }
  if (!redesConfiguradas()) return;
  // 2.0.4: mientras alguien esté conectado a Matriz-Config no se busca ni se prueba nada (la red de Ajustes se caía)
  if (apActivo && WiFi.softAPgetStationNum() > 0) return;
  switch (estRed) {
    case R_BUSCAR:
      WiFi.disconnect(); WiFi.scanNetworks(true); estRed = R_BUSCANDO; tEstRed = millis();
      Serial.println("[Wi-Fi] buscando redes"); break;
    case R_BUSCANDO: {
      int n = WiFi.scanComplete();
      if (n == WIFI_SCAN_RUNNING && millis() - tEstRed < 15000UL) break;
      nOrdenRed = n > 0 ? ordenarVistas(n, ordenRed) : 0; WiFi.scanDelete();
      if (nOrdenRed) vioRedGuardada = true;            // 2.0.45: para no culpar a la versión nueva de la falta de señal
      if (!nOrdenRed) { estRed = R_PAUSA; tEstRed = millis(); Serial.printf("[Wi-Fi] no veo ninguna red guardada; busco otra vez en %d s\n", PAUSA_REDES_S); break; }
      Serial.printf("[Wi-Fi] veo %d red(es) guardada(s)\n", nOrdenRed);
      idxRed = 0; intentoRed = 1; probarRed(ordenRed[0].i); estRed = R_PROBANDO; break;
    }
    case R_PROBANDO: {
      int e = WiFi.status();
      bool fin = millis() - tRed >= SEG_INTENTO * 1000UL || ((e == WL_NO_SSID_AVAIL || e == WL_CONNECT_FAILED) && millis() - tRed > 4000UL);
      if (!fin) break;
      if (++intentoRed > INTENTOS_POR_RED) {
        Serial.printf("[Wi-Fi] %s no dejó entrar\n", AJ.ssid[ordenRed[idxRed].i].c_str());
        intentoRed = 1;
        if (++idxRed >= nOrdenRed) { estRed = R_PAUSA; tEstRed = millis(); WiFi.disconnect(); Serial.printf("[Wi-Fi] ninguna dejó entrar; busco otra vez en %d s\n", PAUSA_REDES_S); break; }
      }
      probarRed(ordenRed[idxRed].i); break;
    }
    case R_PAUSA: if (millis() - tEstRed >= PAUSA_REDES_S * 1000UL) estRed = R_BUSCAR; break;
    default: break;
  }
}

// ------------------------------ datos ------------------------------
static bool abrir(HTTPClient& http, WiFiClientSecure& cli, const String& url, const char* cab = nullptr, const char* val = nullptr) {
  if (WiFi.status() != WL_CONNECTED) return false;
  cli.setInsecure();
  http.useHTTP10(true); http.setTimeout(12000); http.setConnectTimeout(10000);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  if (!http.begin(cli, url)) return false;
  http.setUserAgent(AGENTE);
  if (cab && val) http.addHeader(cab, val);
  int code = http.GET();
  if (code != HTTP_CODE_OK) { Serial.printf("[HTTP] %d en %s\n", code, url.c_str()); http.end(); return false; }
  return true;
}
static bool pedirJson(const String& url, JsonDocument& filtro, JsonDocument& doc, const char* cab = nullptr, const char* val = nullptr) {
  WiFiClientSecure cli; HTTPClient http;
  if (!abrir(http, cli, url, cab, val)) return false;
  DeserializationError e = deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filtro));
  http.end();
  return !e;
}
static float numero(JsonVariant v) { return v.isNull() ? NAN : v.as<float>(); }

float trmVar = NAN;   // 1.2: variación de la TRM frente a la anterior
float trm = NAN, dolarMerc = NAN, dolarAnt = NAN, dolarVar = NAN, eurCop = NAN; long long dolarT = 0;
// 1.3 (20-dic): divisas como el tablero. Con Yahoo (no oficial) cada moneda frente al dólar
// ("EUR=X" = euros por dólar) y el dólar en pesos ("COP=X"): pesos por unidad = COP / moneda,
// y su cambio frente al cierre anterior (triangulito). Si Yahoo falla queda el valor de
// ExchangeRate-API, sin triangulito. Región 0 = Europa (euro y libra, salen junto al dólar y
// también en la vuelta corta), 1 = Latinoamérica, 2 = Asia.
// 2.0.10: cada moneda con la ciudad más importante de su huso horario y su hora (él lo pidió el 23-dic)
struct Divisa { const char* cod; const char* sim; uint8_t region; const char* ciudad; int16_t zonaMin; uint8_t regla;
                float cop = NAN, var = NAN, er = NAN; long long t = 0; };
Divisa divs[] = { {"EUR", "EUR%3DX", 0, "Fráncfort", 60, RV_EUROPA}, {"GBP", "GBP%3DX", 0, "Londres", 0, RV_EUROPA},
                  {"MXN", "MXN%3DX", 1, "Ciudad de México", -360, RV_NINGUNO}, {"BRL", "BRL%3DX", 1, "São Paulo", -180, RV_NINGUNO},
                  {"CLP", "CLP%3DX", 1, "Santiago", -240, RV_CHILE}, {"PEN", "PEN%3DX", 1, "Lima", -300, RV_NINGUNO},
                  {"CNY", "CNY%3DX", 2, "Shanghái", 480, RV_NINGUNO}, {"JPY", "JPY%3DX", 2, "Tokio", 540, RV_NINGUNO},
                  {"KRW", "KRW%3DX", 2, "Seúl", 540, RV_NINGUNO}, {"INR", "INR%3DX", 2, "Bombay", 330, RV_NINGUNO} };
const int N_DIV = sizeof(divs) / sizeof(divs[0]);
#define MAX_DIV 10
// Cotizaciones de Yahoo (no oficiales), en los grupos del tablero
enum Grupo : uint8_t { G_CACAO, G_PETRO, G_ENERGIA, G_METAL, G_AGRO, G_GRANO, G_INDICE, G_TEC, G_COL };
struct Cotiz { const char* sim; const char* nombre; uint8_t grupo; float precio = NAN, var = NAN; long long t = 0; };
Cotiz cotiz[] = {
  {"CC%3DF", "CACAO", G_CACAO}, {"BZ%3DF", "BRENT", G_PETRO},
  {"CL%3DF", "WTI", G_ENERGIA}, {"MTF%3DF", "CARBON", G_ENERGIA}, {"NG%3DF", "GAS", G_ENERGIA},          // USD
  {"GC%3DF", "ORO", G_METAL}, {"SI%3DF", "PLATA", G_METAL}, {"PL%3DF", "PLATINO", G_METAL}, {"HG%3DF", "COBRE", G_METAL},
  {"KC%3DF", "CAFE", G_AGRO}, {"SB%3DF", "AZUCAR", G_AGRO}, {"ZR%3DF", "ARROZ", G_AGRO},                   // en COP/kg
  {"ZC%3DF", "MAIZ", G_GRANO}, {"ZW%3DF", "TRIGO", G_GRANO}, {"ZS%3DF", "SOYA", G_GRANO}, {"B0%3DF", "GLP", G_GRANO},
  {"%5EDJI", "DOW", G_INDICE}, {"%5EGSPC", "S&P500", G_INDICE}, {"%5EIXIC", "NASDAQ", G_INDICE}, 
  {"MCHP", "MCHP", G_TEC}, {"MSFT", "MSFT", G_TEC}, {"NVDA", "NVDA", G_TEC}, {"AMD", "AMD", G_TEC},
  {"INTC", "INTC", G_TEC}, {"AAPL", "AAPL", G_TEC}, {"GOOGL", "GOOGL", G_TEC}, {"AMZN", "AMZN", G_TEC},
  {"688018.SS", "ESPRESSIF", G_TEC},   // 2.0.43 (pedido suyo): en vez del COLCAP; Shanghái, pasado a USD. Si no llega, Qualcomm
  {"EC", "EC", G_COL}, {"CIB", "CIB", G_COL}, {"AVAL", "AVAL", G_COL}, {"TGLS", "TGLS", G_COL} };   // Ecopetrol, Bancolombia, Grupo Aval, Tecnoglass (Nueva York, USD)
const int N_COTIZ = sizeof(cotiz) / sizeof(cotiz[0]);
#define MAX_COTIZ 32
#define COT_CACAO 0
#define COT_BRENT 1
// Criptomonedas (CoinGecko, no oficial), en dólares, con su cambio de 24 horas
#define N_CRIPTO 6
const char* const CRIPTO_ID[N_CRIPTO] = {"bitcoin", "ethereum", "solana", "ripple", "binancecoin", "cardano"};
const char* const CRIPTO_COD[N_CRIPTO] = {"BTC", "ETH", "SOL", "XRP", "BNB", "ADA"};
float criptoUsd[N_CRIPTO] = {NAN, NAN, NAN, NAN, NAN, NAN}, criptoVar[N_CRIPTO] = {NAN, NAN, NAN, NAN, NAN, NAN};
// Economía de Colombia (oficial): tasa del Banco de la República (su servicio web), usura e
// interés bancario corriente, libranza y CDT del Banco Popular (Superfinanciera, datos.gov.co).
// Inflación y desempleo (DANE) se escriben en Ajustes, como en el tablero.
float tasaBrOf = NAN, tasaBrOfAnt = NAN, usuraOf = NAN, ibcOf = NAN, libOf = NAN, cdtOf = NAN;
bool libEsPopular = false; char usuraOfMes[6] = "";
bool cacaoDeAgronet = false;   // 2.0.8: el precio del cacao ya se leyó de Agronet en esta sesión
static const char* MESES_CORTOS[12] = {"ene","feb","mar","abr","may","jun","jul","ago","sep","oct","nov","dic"};
// 1.3: próximas horas de Tumaco (Open-Meteo, no oficial): hora, temperatura y probabilidad de lluvia
#define N_HORAS 6
struct HoraPron { int8_t h = -1; float t = NAN, p = NAN; int cod = -1; } pronH[N_HORAS];
int solSaleMin = 6 * 60, solPoneMin = 18 * 60;      // minutos del día (para el UV y los íconos de noche)
float presion = NAN, prob3[3] = {NAN, NAN, NAN}; float lluvia5 = NAN;
float lluviaHoyMm = NAN;     // 2.0: lluvia del día en Tumaco (modelo, mm), para el consejo de las matas
// 2.0.1: contenido del día bajado de internet (si falta, sale el guardado en contenidos.h)
char efemRed[300] = ""; int efemRedAnio = 0; bool efemRedNace = false; long efemRedDia = -1;
char versoRed[400] = ""; const char* versoRedCita = ""; long versoRedDia = -1;
// Otras ciudades (las del tablero), con su sigla de 3 letras
// 1.7: nombre completo, ícono del tiempo, temperatura, máxima/mínima y probabilidad de lluvia del día
// (Open-Meteo, no oficial). Las 5 primeras son de Colombia; las demás, del mundo (salen por turnos).
// 2.0.10: las ciudades del mundo llevan su huso horario (minutos frente a la hora universal y regla de verano)
struct Ciudad { const char* nombre; float lat, lon; int16_t zonaMin = -300; uint8_t regla = RV_NINGUNO;
                float temp = NAN, tmax = NAN, tmin = NAN, prob = NAN; int cod = -1; bool dia = true; };
// 2.0.33 (27-dic, como el tablero 2.0.32): 24 ciudades por continentes y 6 de reserva (si una no trae datos,
// entra una de reserva en su lugar). Husos revisados con tzdata 2026-2029.
Ciudad ciudades[] = { {"Bogotá", 4.711, -74.072}, {"Medellín", 6.244, -75.581}, {"Cali", 3.452, -76.532}, {"Pasto", 1.214, -77.281},
                      {"Pereira", 4.813, -75.696},
                      // América
                      {"Caracas", 10.481, -66.904, -240}, {"Lima", -12.046, -77.043, -300}, {"Brasilia", -15.794, -47.882, -180},
                      {"São Paulo", -23.551, -46.633, -180}, {"Río de Janeiro", -22.907, -43.173, -180}, {"Buenos Aires", -34.604, -58.382, -180},
                      {"San José, Costa Rica", 9.928, -84.091, -360}, {"Ciudad de México", 19.433, -99.133, -360}, {"La Habana", 23.113, -82.366, -300, RV_CUBA},
                      {"Nueva York", 40.713, -74.006, -300, RV_EEUU},
                      // Europa
                      {"Londres", 51.507, -0.128, 0, RV_EUROPA}, {"París", 48.857, 2.352, 60, RV_EUROPA}, {"Madrid", 40.417, -3.704, 60, RV_EUROPA},
                      {"Múnich", 48.137, 11.575, 60, RV_EUROPA}, {"Moscú", 55.756, 37.617, 180},
                      // Asia y Oceanía
                      {"Tokio", 35.690, 139.692, 540}, {"Pekín", 39.904, 116.407, 480}, {"Seúl", 37.567, 126.978, 540}, {"Sídney", -33.869, 151.209, 600, RV_AUSTRALIA},
                      // de reserva
                      {"Nueva Delhi", 28.614, 77.209, 330}, {"Tel Aviv", 32.085, 34.782, 120, RV_ISRAEL}, {"Teherán", 35.689, 51.389, 210},
                      {"Pretoria", -25.747, 28.188, 120}, {"El Cairo", 30.044, 31.236, 120, RV_EGIPTO}, {"Roma", 41.903, 12.496, 60, RV_EUROPA} };
#define N_RESERVA 6
const int N_CIUDADES_TOTAL = sizeof(ciudades) / sizeof(ciudades[0]);
const int N_CIUDADES = N_CIUDADES_TOTAL - N_RESERVA;   // las de la rueda; las de reserva van al final
#define N_COLOMBIA 5            // las de Colombia van primero
#define MUNDO_POR_VUELTA 4      // de las del mundo salen 4 en cada vuelta, por turnos
float temp = NAN, humedad = NAN, lluviaProb = NAN; int codCielo = -1;
// 1.2: más del clima de Tumaco (Open-Meteo, no oficial)
float tMax = NAN, tMin = NAN, sensacion = NAN, viento = NAN, vientoDir = NAN, uv = NAN, lluviaProxHora = NAN;   // 2.0.41: vientoDir (grados)
char amanecer[8] = "", atardecer[8] = "";
float lluviaAyer = NAN;                 // mm medidos ayer por el IDEAM en Tumaco (oficial)
Extremo pleamar, bajamar; bool hayPleamar = false, hayBajamar = false;   // 1.2: también bajamar
Sismo ultimoSismo; bool haySismo = false, sismoOficial = true;
// 2.0: los 5 sismos más fuertes y cercanos de hoy y de ayer (para la rueda), y la alerta de tsunami vigente
Sismo sismosHoy[SISMOS_MAX]; int nSismosHoy = 0;
char tsunamiTxt[180] = ""; long long tsunamiSeg = 0;
// 2.0: estado del mar en puntos de la costa de Nariño (Open-Meteo Marine, no oficial). Las coordenadas
// son de un punto de mar frente a cada lugar (la consulta toma la celda de mar más cercana).
struct PuntoMar { const char* nombre; float lat, lon; float ola = NAN, fondo = NAN, periodo = NAN, olaMax = NAN, fondoMax = NAN; };
PuntoMar puntosMar[] = { {"Bocagrande", 1.84, -78.80}, {"Cabo Manglares", 1.61, -79.08}, {"Salahonda", 2.12, -78.77},
                         {"Mosquera", 2.55, -78.55}, {"La Tola", 2.62, -78.33}, {"El Charco", 2.70, -78.22}, {"Iscuandé", 2.76, -78.06} };
const int N_MAR = sizeof(puntosMar) / sizeof(puntosMar[0]);
char f1txt[90] = ""; long long f1fecha = 0;
// Marcador de cada equipo seguido, solo si juega hoy (en vivo o terminado)
char marcador[MAX_SEGUIDOS][64]; bool enVivo[MAX_SEGUIDOS];

// 1.4: las descargas corren en su propia tarea, mientras la matriz sigue mostrando. Estos
// candados cuidan lo que comparten: los textos de los datos y la lista de avisos.
std::mutex muDatos, muAvisos;
#define BLOQUEAR_DATOS std::lock_guard<std::mutex> _candado(muDatos)
// 1.3: declaraciones adelantadas
String vistoLeer(const char* k); void vistoGuardar(const char* k, const String& v);
void horaFija(char* out, size_t n);
Sonido sonidoPendiente = SON_NADA; bool escenaPendiente = false;   // 2.0.32   // suena al empezar el siguiente mensaje (F1, Claude, MotoGP), no de noche
bool bajarTrm() {          // TRM oficial de la Superfinanciera
  JsonDocument f, d; f.add<JsonObject>()["valor"] = true;
  if (!pedirJson("https://www.datos.gov.co/resource/32sa-8pi3.json?$limit=2&$order=vigenciadesde%20DESC", f, d)) return false;
  const char* v = d[0]["valor"] | ""; if (!v[0]) return false;
  trm = atof(v);
  const char* v2 = d[1]["valor"] | ""; float ant = v2[0] ? atof(v2) : 0;   // 1.2: la TRM anterior
  trmVar = ant > 0 ? (trm - ant) / ant * 100.0f : NAN; return true;
}
// 1.3: Yahoo, común a todo: precio, cierre anterior y hora de la última cotización
bool yahoo(const char* sim, float& p, float& a, long long& t) {
  JsonDocument f, d;
  JsonObject m = f["chart"]["result"].add<JsonObject>()["meta"].to<JsonObject>();
  m["regularMarketPrice"] = true; m["chartPreviousClose"] = true; m["previousClose"] = true; m["regularMarketTime"] = true;
  bool ok = false;
  for (int s = 1; s <= 2 && !ok; s++)          // dos servidores: si query1 no responde, query2
    ok = pedirJson(String("https://query") + s + ".finance.yahoo.com/v8/finance/chart/" + sim + "?range=1d&interval=1d", f, d, "Accept", "application/json");
  if (!ok) return false;
  JsonObject meta = d["chart"]["result"][0]["meta"];
  p = numero(meta["regularMarketPrice"]);
  a = numero(meta["chartPreviousClose"]); if (isnan(a)) a = numero(meta["previousClose"]);
  t = (long long)(meta["regularMarketTime"] | 0L);
  return !isnan(p);
}
bool bajarDolarMercado() { // Yahoo COP=X
  float p, a; long long t;
  if (!yahoo("COP%3DX", p, a, t)) return false;
  dolarMerc = p; dolarAnt = a; dolarT = t; dolarVar = a > 0 ? (p - a) / a * 100.0f : NAN; return true;
}
bool bajarCotiz(int i) {   // Yahoo: precio y cambio frente al cierre anterior
  float p, a; long long t;
  if (!strcmp(cotiz[i].sim, "688018.SS")) {        // 2.0.43: Espressif (yuanes) pasado a dólares; tres fallas seguidas: Qualcomm
    static int fallas = 0; float cny, cnyA; long long tc;
    if (yahoo(cotiz[i].sim, p, a, t) && yahoo("CNY%3DX", cny, cnyA, tc) && cny > 1) { fallas = 0; p /= cny; a /= cny; }
    else { if (++fallas >= 3) { cotiz[i].sim = "QCOM"; cotiz[i].nombre = "QCOM"; } return false; }
  } else
  if (!yahoo(cotiz[i].sim, p, a, t)) return false;
  cotiz[i].precio = p; cotiz[i].t = t; cotiz[i].var = a > 0 ? (p - a) / a * 100.0f : NAN; return true;
}
bool bajarDivisa(int i) {  // 1.3: pesos por unidad y su cambio frente al cierre anterior
  if (isnan(dolarMerc)) return false;                     // primero el dólar (se reintenta pronto)
  float p, a; long long t;
  if (!yahoo(divs[i].sim, p, a, t)) return false;
  float cop = cruceCop(dolarMerc, p), prev = cruceCop(dolarAnt, a);
  if (isnan(cop)) return false;
  divs[i].cop = cop; divs[i].t = t; divs[i].var = prev > 0 ? (cop - prev) / prev * 100.0f : NAN; return true;
}
bool bajarEuro() {         // respaldo de las divisas (ExchangeRate-API, no oficial, una vez al día)
  JsonDocument f, d; f["rates"]["COP"] = true;
  for (int i = 0; i < N_DIV; i++) f["rates"][divs[i].cod] = true;
  if (!pedirJson("https://open.er-api.com/v6/latest/USD", f, d)) return false;
  float cop = numero(d["rates"]["COP"]);
  if (!(cop > 0)) return false;
  for (int i = 0; i < N_DIV; i++) { float r = numero(d["rates"][divs[i].cod]); divs[i].er = r > 0 ? cop / r : NAN; }
  eurCop = divs[0].er; return true;
}
// 1.3: cripto en dólares con su cambio de 24 horas (CoinGecko, no oficial)
bool bajarCripto() {
  JsonDocument f, d;
  for (int i = 0; i < N_CRIPTO; i++) { f[CRIPTO_ID[i]]["usd"] = true; f[CRIPTO_ID[i]]["usd_24h_change"] = true; }
  String url = "https://api.coingecko.com/api/v3/simple/price?ids=bitcoin,ethereum,solana,ripple,binancecoin,cardano&vs_currencies=usd&include_24hr_change=true";
  bool ok = strlen(COINGECKO_CLAVE) ? pedirJson(url, f, d, "x-cg-demo-api-key", COINGECKO_CLAVE) : pedirJson(url, f, d);
  if (!ok) return false;
  bool alguno = false;
  for (int i = 0; i < N_CRIPTO; i++) {
    criptoUsd[i] = numero(d[CRIPTO_ID[i]]["usd"]); criptoVar[i] = numero(d[CRIPTO_ID[i]]["usd_24h_change"]);
    if (!isnan(criptoUsd[i])) alguno = true;
  }
  return alguno;
}
// 1.3: tasa de política monetaria del Banco de la República (servicio SDMX, XML, oficial)
bool bajarTasaBanrep() {
  WiFiClientSecure cli; HTTPClient http;
  if (!abrir(http, cli, "https://totoro.banrep.gov.co/nsi-jax-ws/rest/data/ESTAT,DF_CBR_DAILY_LATEST,1.0/all/ALL/?detail=full")) return false;
  String x; x.reserve(4000); Stream& st = http.getStream(); uint32_t t0 = millis();
  while (millis() - t0 < 12000 && x.length() < 60000) {
    int d = st.available(); if (d <= 0) { if (!http.connected()) break; delay(2); continue; }
    while (d-- > 0) x += (char)st.read();
  }
  http.end();
  float u, a; if (!ultimosValoresSdmx(x.c_str(), u, a)) return false;
  tasaBrOf = u; tasaBrOfAnt = a; return true;
}
// 2.0.8: precio semanal del cacao en la portada de Agronet (oficial). Él pidió (23-dic) nada de datos
// fijos: siempre el último precio de la fuente oficial. Cuando se lee, queda guardado como respaldo
// (con su mes) para cuando Agronet no responda. Si la portada cambia y no se encuentra, sigue el guardado.
bool bajarCacaoAgronet() {
  WiFiClientSecure cli; HTTPClient http;
  if (!abrir(http, cli, "https://www.agronet.gov.co/")) return false;
  LectorCacaoAgronet* L = new LectorCacaoAgronet(); Stream& st = http.getStream();
  uint32_t t0 = millis(); long leidas = 0;
  while (!L->listo && millis() - t0 < 25000 && leidas < 1500000L) {
    int d = st.available(); if (d <= 0) { if (!http.connected()) break; delay(2); continue; }
    while (d-- > 0 && !L->listo) { L->letra((char)st.read()); leidas++; }
  }
  http.end();
  bool ok = L->hallado(); float v = L->precio; String mes = L->mes[0] ? String(L->mes) : String("");
  delete L;
  Serial.printf("[Agronet] %s (%ld letras): %.0f COP/kg %s\n", ok ? "cacao leído" : "no encontré el cacao", leidas, ok ? v : 0.0f, mes.c_str());
  if (!ok) return false;
  { BLOQUEAR_DATOS; AJ.cacaoRef = v; if (mes.length()) AJ.cacaoRefMes = mes; cacaoDeAgronet = true; }
  Preferences p; p.begin("matriz", false); p.putFloat("cacref", v); if (mes.length()) p.putString("cacrefm", mes); p.end();
  return true;
}
// 2.0.11: la noticia más reciente de NASA Ciencia, en español (ciencia.nasa.gov, canal RSS oficial). Él la pidió
// el 23-dic para todos los tableros. Sale en la rueda junto a las noticias si es de los últimos 7 días.
char nasaTit[240] = ""; int nasaDia = 0, nasaMes = 0, nasaAnio = 0;
bool bajarNasa() {
  WiFiClientSecure cli; HTTPClient http;
  if (!abrir(http, cli, "https://ciencia.nasa.gov/feed/")) return false;
  LectorRssPrimero* L = new LectorRssPrimero(); Stream& st = http.getStream(); uint32_t t0 = millis(); long leidas = 0;
  while (!L->listo() && millis() - t0 < 20000 && leidas < 400000L) {
    int d = st.available(); if (d <= 0) { if (!http.connected()) break; delay(2); continue; }
    while (d-- > 0 && !L->listo()) { L->letra((char)st.read()); leidas++; }
  }
  http.end();
  char t[240]; limpiarTextoRss(L->tit, t, sizeof(t)); int d = 0, m = 0, a = 0; bool f = fechaRss(L->fecha, d, m, a);
  delete L;
  Serial.printf("[NASA] %s\n", t[0] ? t : "(sin titular)");
  if (!t[0]) return false;
  BLOQUEAR_DATOS; snprintf(nasaTit, sizeof(nasaTit), "%s", t); if (f) { nasaDia = d; nasaMes = m; nasaAnio = a; } else nasaDia = 0;
  return true;
}
// 1.3: usura (1,5 x interés bancario corriente), libranza y CDT del Banco Popular (Superfinanciera)
bool bajarTasas() {
  bool alguno = false;
  { JsonDocument f, d; JsonObject f0 = f.add<JsonObject>(); f0["interes_bancario_corriente"] = true; f0["vigencia_desde"] = true;
    if (pedirJson("https://www.datos.gov.co/resource/pare-7x5i.json?$where=modalidad%3D%27CONSUMO%20Y%20ORDINARIO%27"
                  "&$order=vigencia_desde%20DESC&$limit=1", f, d)) {
      float ibc = atof(d[0]["interes_bancario_corriente"] | ""); const char* v = d[0]["vigencia_desde"] | "";
      if (ibc > 5 && ibc < 80 && strlen(v) >= 7) {
        ibcOf = ibc; usuraOf = roundf(ibc * 150.0f) / 100.0f; int m = atoi(v + 5);
        { BLOQUEAR_DATOS; snprintf(usuraOfMes, sizeof(usuraOfMes), "%s", (m >= 1 && m <= 12) ? MESES_CORTOS[m - 1] : ""); } alguno = true;
      } } }
  const char* urls[2] = {
    "https://www.datos.gov.co/resource/w9zh-vetq.json?$select=fecha_corte,avg(tasa_efectiva_promedio)"
    "&$where=tipo_entidad%3D%271%27%20AND%20codigo_entidad%3D%272%27%20AND%20producto_de_cr_dito%20like%20%27Libranza%25%27"
    "&$group=fecha_corte&$order=fecha_corte%20DESC&$limit=1",
    "https://www.datos.gov.co/resource/w9zh-vetq.json?$select=fecha_corte,avg(tasa_efectiva_promedio)"
    "&$where=tipo_entidad%3D%271%27%20AND%20producto_de_cr_dito%20like%20%27Libranza%25%27"
    "&$group=fecha_corte&$order=fecha_corte%20DESC&$limit=1" };
  for (int k = 0; k < 2; k++) {
    JsonDocument f, d; JsonObject f0 = f.add<JsonObject>(); f0["avg_tasa_efectiva_promedio"] = true;
    if (!pedirJson(urls[k], f, d)) continue;
    float t = atof(d[0]["avg_tasa_efectiva_promedio"] | "");
    if (t > 3 && t < 60) { libOf = t; libEsPopular = (k == 0); alguno = true; break; }
  }
  { JsonDocument f, d; JsonObject f0 = f.add<JsonObject>(); f0["tasa"] = true;
    if (pedirJson("https://www.datos.gov.co/resource/axk9-g2nh.json?$where=nombreentidad%3D%27Banco%20Popular%27"
                  "%20AND%20uca%3D%271%27%20AND%20subcuenta%3D%27130%27&$order=fechacorte%20DESC&$limit=1", f, d)) {
      float t = atof(d[0]["tasa"] | ""); if (t > 1 && t < 40) { cdtOf = t; alguno = true; } } }
  return alguno;
}
bool bajarClima() {
  char url[520];          // 2.0.41: 520 (dirección del viento); 1.4: antes 300 y la dirección (unos 400 caracteres) se cortaba
  snprintf(url, sizeof(url), "https://api.open-meteo.com/v1/forecast?latitude=%.3f&longitude=%.3f"
           "&current=temperature_2m,relative_humidity_2m,pressure_msl,weather_code,apparent_temperature,wind_speed_10m,wind_direction_10m,uv_index"
           "&daily=precipitation_probability_max,temperature_2m_max,temperature_2m_min,sunrise,sunset,precipitation_sum"
           "&hourly=precipitation_probability,temperature_2m,weather_code&forecast_hours=8"
           "&forecast_days=3&timezone=America%%2FBogota", LATITUD, LONGITUD);
  JsonDocument f, d; f["current"] = true; f["daily"] = true; f["hourly"]["precipitation_probability"] = true;
  f["hourly"]["temperature_2m"] = true; f["hourly"]["time"] = true; f["hourly"]["weather_code"] = true;          // 1.3: próximas horas
  if (!pedirJson(url, f, d)) return false;
  temp = numero(d["current"]["temperature_2m"]); humedad = numero(d["current"]["relative_humidity_2m"]);
  codCielo = d["current"]["weather_code"] | -1;
  lluviaProb = numero(d["daily"]["precipitation_probability_max"][0]);
  lluviaHoyMm = numero(d["daily"]["precipitation_sum"][0]);   // 2.0
  presion = numero(d["current"]["pressure_msl"]);
  for (int i = 0; i < 3; i++) prob3[i] = numero(d["daily"]["precipitation_probability_max"][i]);
  // 1.2: máxima y mínima, sensación, viento, UV, sol y lluvia en la próxima hora
  tMax = numero(d["daily"]["temperature_2m_max"][0]); tMin = numero(d["daily"]["temperature_2m_min"][0]);
  sensacion = numero(d["current"]["apparent_temperature"]); viento = numero(d["current"]["wind_speed_10m"]); vientoDir = numero(d["current"]["wind_direction_10m"]);   // 2.0.41: de dónde sopla
  uv = numero(d["current"]["uv_index"]);
  float p0 = numero(d["hourly"]["precipitation_probability"][0]), p1 = numero(d["hourly"]["precipitation_probability"][1]);
  lluviaProxHora = isnan(p1) ? p0 : (isnan(p0) ? p1 : max(p0, p1));
  // 1.3: las próximas 6 horas (la primera es la hora que viene)
  for (int i = 0; i < N_HORAS; i++) {
    const char* tt = d["hourly"]["time"][i + 1] | "";         // "2026-12-20T18:00"
    pronH[i].h = strlen(tt) >= 13 ? atoi(tt + 11) : -1;
    pronH[i].t = numero(d["hourly"]["temperature_2m"][i + 1]); pronH[i].p = numero(d["hourly"]["precipitation_probability"][i + 1]);
    pronH[i].cod = d["hourly"]["weather_code"][i + 1] | -1;
  }
  const char* sa = d["daily"]["sunrise"][0] | ""; const char* ss = d["daily"]["sunset"][0] | "";   // "2026-12-20T06:02"
  amanecer[0] = atardecer[0] = 0;
  if (strlen(sa) >= 16) solSaleMin = atoi(sa + 11) * 60 + atoi(sa + 14);
  if (strlen(ss) >= 16) solPoneMin = atoi(ss + 11) * 60 + atoi(ss + 14);
  BLOQUEAR_DATOS;                                    // 1.4: textos de la hora del sol
  if (strlen(sa) >= 16) { int h = atoi(sa + 11), m = atoi(sa + 14); snprintf(amanecer, sizeof(amanecer), "%d:%02d", h % 12 ? h % 12 : 12, m); }
  if (strlen(ss) >= 16) { int h = atoi(ss + 11), m = atoi(ss + 14); snprintf(atardecer, sizeof(atardecer), "%d:%02d", h % 12 ? h % 12 : 12, m); }
  return !isnan(temp);
}
// Temperatura actual de las otras ciudades, en una sola consulta (Open-Meteo, no oficial)
// 1.7: un grupo de ciudades en una sola consulta: ahora, máxima, mínima y lluvia del día (hora local de cada una)
bool bajarGrupoCiudades(int desde, int hasta) {
  String la, lo;
  for (int i = desde; i < hasta; i++) { if (i > desde) { la += ","; lo += ","; } la += String(ciudades[i].lat, 3); lo += String(ciudades[i].lon, 3); }
  String url = "https://api.open-meteo.com/v1/forecast?latitude=" + la + "&longitude=" + lo +
               "&current=temperature_2m,weather_code,is_day&daily=temperature_2m_max,temperature_2m_min,precipitation_probability_max"
               "&forecast_days=1&timezone=auto";
  JsonDocument f, d; JsonObject f0 = f.add<JsonObject>();
  f0["current"]["temperature_2m"] = true; f0["current"]["weather_code"] = true; f0["current"]["is_day"] = true; f0["daily"] = true;
  if (!pedirJson(url, f, d)) {          // 1.3: si el filtro de lista fallara, sin filtro (la respuesta es pequeña)
    JsonDocument todo; todo.set(true);
    if (!pedirJson(url, todo, d)) return false;
  }
  bool alguno = false;
  for (int i = desde; i < hasta; i++) {
    // 1.9.1: los tres lados del ?: como JsonVariant (ArduinoJson 7 no mezcla un elemento con un JsonVariant)
    JsonVariant c = d.is<JsonArray>() ? d[i - desde].as<JsonVariant>() : (i == desde ? d.as<JsonVariant>() : JsonVariant());
    Ciudad& x = ciudades[i];
    x.temp = numero(c["current"]["temperature_2m"]); x.cod = c["current"]["weather_code"] | -1; x.dia = (c["current"]["is_day"] | 1) != 0;
    x.tmax = numero(c["daily"]["temperature_2m_max"][0]); x.tmin = numero(c["daily"]["temperature_2m_min"][0]);
    x.prob = numero(c["daily"]["precipitation_probability_max"][0]);
    if (!isnan(x.temp)) alguno = true;
  }
  Serial.printf("[Ciudades %d-%d] %s\n", desde, hasta - 1, alguno ? "ok" : "sin datos");
  return alguno;
}
bool bajarCiudades() { return bajarGrupoCiudades(0, N_COLOMBIA); }
bool bajarMundo() { return bajarGrupoCiudades(N_COLOMBIA, N_CIUDADES_TOTAL); }   // 2.0.33: con las de reserva
// Lluvia de ayer medida por el IDEAM en su estación automática de Tumaco (datos.gov.co, oficial)
bool bajarLluviaAyer() {    // ayer y los últimos 5 días, sumas diarias
  time_t a = time(nullptr); if (a < 1700000000) return false;
  time_t hoy = (a - 5 * 3600) / 86400 * 86400, desde = hoy - 5 * 86400;   // días de Colombia
  char d1[12], d2[12]; struct tm g;
  gmtime_r(&desde, &g); strftime(d1, sizeof(d1), "%Y-%m-%d", &g); gmtime_r(&hoy, &g); strftime(d2, sizeof(d2), "%Y-%m-%d", &g);
  char url[420];
  snprintf(url, sizeof(url), "https://www.datos.gov.co/resource/s54a-sgyg.json?$select=date_trunc_ymd(fechaobservacion)%%20as%%20dia,"
           "sum(valorobservado)%%20as%%20mm&$where=codigoestacion%%3D%%27%s%%27%%20AND%%20fechaobservacion%%3E%%3D%%27%s%%27"
           "%%20AND%%20fechaobservacion%%3C%%27%s%%27&$group=dia&$order=dia", IDEAM_ESTACION, d1, d2);
  JsonDocument f, d; JsonObject f0 = f.add<JsonObject>(); f0["dia"] = true; f0["mm"] = true;
  if (!pedirJson(url, f, d)) return false;
  int n = d.size(); if (n < 1) return false;
  float suma = 0;
  for (int i = 0; i < n; i++) { const char* v = d[i]["mm"] | ""; if (v[0]) suma += atof(v); }
  const char* ult = d[n - 1]["mm"] | "";
  char ayer[12]; time_t ay = hoy - 86400; gmtime_r(&ay, &g); strftime(ayer, sizeof(ayer), "%Y-%m-%d", &g);
  const char* dia = d[n - 1]["dia"] | "";
  lluviaAyer = (!strncmp(dia, ayer, 10) && ult[0]) ? atof(ult) : NAN;
  lluvia5 = suma; return true;
}
// Frase corta de cómo van estos días: lluvia medida (IDEAM) de 5 días, probabilidad de los
// próximos 3 días y si viene puja (pleamar alta).
void resumenClima(float mm5, const float* prob, bool puja, char* out, size_t n) {
  int lluviosos = 0, secos = 0, validos = 0;
  for (int i = 0; i < 3; i++) if (!isnan(prob[i])) { validos++; if (prob[i] >= 70) lluviosos++; if (prob[i] < 30) secos++; }
  const char* pasado = isnan(mm5) ? "" : (mm5 >= 40 ? "Días muy lluviosos" : (mm5 >= 10 ? "Días de lluvia" : "Días secos"));
  const char* viene = !validos ? "" : (lluviosos >= 2 ? "sigue la lluvia" : (secos >= 2 ? "vienen días secos" : "lluvia a ratos"));
  bool llovio = !isnan(mm5) && mm5 >= 10, seco = !isnan(mm5) && mm5 < 10;
  if (llovio && lluviosos >= 2) viene = "y sigue la lluvia";
  else if (seco && secos >= 2) viene = "y siguen así";
  else if (pasado[0] && viene[0]) { char v[40]; snprintf(v, sizeof(v), "%s", viene); snprintf(out, n, "%s; %s%s", pasado, v, puja ? ". Mar en puja" : ""); return; }
  snprintf(out, n, "%s%s%s%s", pasado, (pasado[0] && viene[0]) ? " " : "", viene, puja ? ". Mar en puja" : "");
}
// Próxima pleamar en Tumaco (modelo de Open-Meteo: no oficial; la DIMAR solo publica PDF)
bool bajarMarea() {
  char url[260];
  snprintf(url, sizeof(url), "https://marine-api.open-meteo.com/v1/marine?latitude=%.3f&longitude=%.3f"
           "&hourly=sea_level_height_msl&forecast_days=2&timezone=America%%2FBogota", MAREA_LAT, MAREA_LON);
  JsonDocument f, d; f["hourly"] = true;
  if (!pedirJson(url, f, d)) return false;
  static float serie[48]; int n = 0;
  for (JsonVariant x : d["hourly"]["sea_level_height_msl"].as<JsonArray>()) { if (n >= 48) break; serie[n++] = numero(x); }
  if (n < 6) return false;
  Extremo e[12]; int k = buscarExtremos(serie, n, isoASegundos(d["hourly"]["time"][0] | ""), e, 12);
  time_t a = time(nullptr); long long ahoraLocal = (long long)a - 5 * 3600;
  hayPleamar = false; hayBajamar = false;
  for (int i = 0; i < k; i++) if (e[i].alta && e[i].seg >= ahoraLocal) { pleamar = e[i]; hayPleamar = true; break; }
  for (int i = 0; i < k; i++) if (!e[i].alta && e[i].seg >= ahoraLocal) { bajamar = e[i]; hayBajamar = true; break; }   // 1.2
  return true;
}
// 2.0: olas y mar de fondo ahora y lo más alto de las próximas 12 horas, en los 7 puntos de una vez
bool bajarMar() {
  String la, lo;
  for (int i = 0; i < N_MAR; i++) { if (i) { la += ","; lo += ","; } la += String(puntosMar[i].lat, 2); lo += String(puntosMar[i].lon, 2); }
  String url = "https://marine-api.open-meteo.com/v1/marine?latitude=" + la + "&longitude=" + lo +
               "&current=wave_height,swell_wave_height,swell_wave_period&hourly=wave_height,swell_wave_height"
               "&forecast_hours=12&cell_selection=sea&timezone=America%2FBogota";
  JsonDocument f, d; JsonObject f0 = f.add<JsonObject>();
  f0["current"]["wave_height"] = true; f0["current"]["swell_wave_height"] = true; f0["current"]["swell_wave_period"] = true;
  f0["hourly"]["wave_height"] = true; f0["hourly"]["swell_wave_height"] = true;
  if (!pedirJson(url, f, d)) { JsonDocument todo; todo.set(true); if (!pedirJson(url, todo, d)) return false; }
  bool alguno = false;
  BLOQUEAR_DATOS;
  for (int i = 0; i < N_MAR; i++) {
    JsonVariant c = d.is<JsonArray>() ? d[i].as<JsonVariant>() : (i == 0 ? d.as<JsonVariant>() : JsonVariant());
    PuntoMar& m = puntosMar[i];
    m.ola = numero(c["current"]["wave_height"]); m.fondo = numero(c["current"]["swell_wave_height"]); m.periodo = numero(c["current"]["swell_wave_period"]);
    float mo = m.ola, mf = m.fondo;
    for (JsonVariant x : c["hourly"]["wave_height"].as<JsonArray>()) { float v = numero(x); if (!isnan(v) && (isnan(mo) || v > mo)) mo = v; }
    for (JsonVariant x : c["hourly"]["swell_wave_height"].as<JsonArray>()) { float v = numero(x); if (!isnan(v) && (isnan(mf) || v > mf)) mf = v; }
    m.olaMax = mo; m.fondoMax = mf;
    if (!isnan(m.ola)) alguno = true;
  }
  return alguno;
}
// 2.0.1: limpia un texto bajado: saltos de línea y espacios dobles -> un espacio; sin espacios al final
static void limpiarTexto(char* t) {
  char* o = t; bool esp = true;
  for (char* p = t; *p; p++) { char c = (*p == '\n' || *p == '\r' || *p == '\t') ? ' ' : *p;
    if (c == ' ') { if (!esp) *o++ = ' '; esp = true; } else { *o++ = c; esp = false; } }
  while (o > t && o[-1] == ' ') o--;
  *o = 0;
}
long diaLocal();
// 2.0.1: versículo del día (bible-api.com, Reina-Valera 1909, dominio público): una de las citas
// escogidas en contenidos.h. Una vez al día; si falla, sale el guardado.
bool bajarVersiculo() {
  long d = diaLocal(); if (!d) return false;
  if (versoRedDia == d) return true;
  const RefVerso& r = REFS_VERSOS[delDia(d, N_REFS_VERSOS, 0)];
  JsonDocument f, doc; f["text"] = true;
  if (!pedirJson(String("https://bible-api.com/") + r.consulta + "?translation=rv1909", f, doc)) return false;
  const char* t = doc["text"] | ""; if (strlen(t) < 10) return false;
  BLOQUEAR_DATOS; snprintf(versoRed, sizeof(versoRed), "%s", t); limpiarTexto(versoRed); recortarUtf8(versoRed, 300);
  versoRedCita = r.cita; versoRedDia = d; return true;
}
// 2.0.1: efeméride de ciencia del día (Wikipedia en español, "Un día como hoy"): primero los
// acontecimientos escogidos; si ninguno es de ciencia o tecnología, los nacimientos. Una vez al día.
static int efemerideWiki(const char* tipo, long d, int mes, int dia) {   // 1 hay, 0 ninguna de ciencia, -1 no respondió
  char url[120]; snprintf(url, sizeof(url), "https://es.wikipedia.org/api/rest_v1/feed/onthisday/%s/%02d/%02d", tipo, mes, dia);
  JsonDocument f, doc; JsonObject x = f[tipo].add<JsonObject>(); x["text"] = true; x["year"] = true;
  if (!pedirJson(url, f, doc)) return -1;
  JsonArray a = doc[tipo].as<JsonArray>(); int nCien = 0;
  for (JsonVariant e : a) if (esDeCiencia(e["text"] | "")) nCien++;
  if (!nCien) return 0;
  int elegido = delDia(d, nCien, 0), k = 0;
  for (JsonVariant e : a) {
    const char* t = e["text"] | ""; if (!esDeCiencia(t)) continue;
    if (k++ != elegido) continue;
    BLOQUEAR_DATOS; snprintf(efemRed, sizeof(efemRed), "%s", t); limpiarTexto(efemRed); recortarUtf8(efemRed, 240);
    efemRedAnio = e["year"] | 0; efemRedNace = !strcmp(tipo, "births"); efemRedDia = d; return 1;
  }
  return 0;
}
bool bajarEfemeride() {
  long d = diaLocal(); if (!d) return false;
  static long sinCiencia = -1;
  if (efemRedDia == d || sinCiencia == d) return true;
  time_t a = time(nullptr); struct tm t; localtime_r(&a, &t);
  int r1 = efemerideWiki("selected", d, t.tm_mon + 1, t.tm_mday); if (r1 > 0) return true;
  int r2 = efemerideWiki("births", d, t.tm_mon + 1, t.tm_mday); if (r2 > 0) return true;
  if (r1 < 0 && r2 < 0) return false;    // Wikipedia no respondió: se reintenta (mientras, la guardada)
  sinCiencia = d; return true;           // hoy no hubo de ciencia: sale la guardada (no se reintenta hasta mañana)
}
// Ferrari en la última carrera de F1 (Jolpica, no oficial): solo si fue hace 3 días o menos
bool bajarF1() {
  JsonDocument f, d;
  JsonObject r = f["MRData"]["RaceTable"]["Races"].add<JsonObject>();
  r["raceName"] = true; r["date"] = true;
  JsonObject x = r["Results"].add<JsonObject>(); x["position"] = true; x["Driver"]["familyName"] = true;
  if (!pedirJson("https://api.jolpi.ca/ergast/f1/current/last/constructors/ferrari/results.json", f, d)) return false;
  JsonObject c = d["MRData"]["RaceTable"]["Races"][0]; f1txt[0] = 0;
  if (c.isNull()) return true;
  f1fecha = isoASegundos(c["date"] | "");
  int mejor = 99; const char* quien = "";
  for (JsonObject res : c["Results"].as<JsonArray>()) { int p = atoi(res["position"] | "0"); if (p > 0 && p < mejor) { mejor = p; quien = res["Driver"]["familyName"] | ""; } }
  if (mejor < 99) { BLOQUEAR_DATOS; snprintf(f1txt, sizeof(f1txt), "Ferrari: %s P%d en %s", quien, mejor, (const char*)(c["raceName"] | "")); }
  if (f1txt[0]) {                                    // 1.3: resultado nuevo = semáforo de largada (sin aviso: sale en la rueda)
    String antes = vistoLeer("f1"); if (antes != f1txt) { vistoGuardar("f1", f1txt); if (antes.length()) sonidoPendiente = SON_F1; }
  }
  return true;
}

// 2.0.2: "am"/"pm" pegados a la hora (2.0.4: sin espacio, a una columna, con las letras de la fuente)
static const char* amPm(int h) { return h < 12 ? "am" : "pm"; }   // 2.0.4: letras de la fuente, a 1 columna
static void horaCorta(long long segLocal, char* out, size_t n) {
  long long s = ((segLocal % 86400) + 86400) % 86400; int h = s / 3600, m = s % 3600 / 60;
  snprintf(out, n, "%d:%02d%s", h % 12 ? h % 12 : 12, m, amPm(h));
}
// ------------------------------ avisos ------------------------------
// (sonidoPendiente se declara arriba) 1.3: suena al empezar el siguiente mensaje (F1, Claude, MotoGP), no de noche
// 1.3: ícono del tiempo según el código de Open-Meteo (WMO) y si es de día
// 2.0.36 (28-dic, pedido suyo): la olita que va junto al oleaje, según la altura real de las olas
const char* iconoOla(float h) { return h >= OLEAJE_FUERTE_M ? ICONO_OLA3 : h >= 1.0f ? ICONO_OLA2 : ICONO_OLA1; }
const char* iconoCielo(int cod, bool dia) {
  if (cod < 0) return "";
  if (cod >= 95) return ICONO_TORMENTA;
  if ((cod >= 51 && cod <= 67) || (cod >= 80 && cod <= 82)) return ICONO_LLUVIA;
  if (cod <= 1) return dia ? ICONO_SOL : ICONO_LUNA;
  if (cod == 2) return dia ? ICONO_PARCIAL : ICONO_LUNA;
  return ICONO_NUBE;                                   // nublado, niebla y lo demás
}
// 1.9: el estado del tiempo en palabras, en minúscula (código WMO de Open-Meteo); nullptr si no hay
const char* estadoCielo(int c) {
  switch (c) {
    case 0: return "despejado";             case 1: return "casi despejado";
    case 2: return "parcialmente nublado";  case 3: return "nublado";
    case 45: case 48: return "niebla";
    case 51: return "llovizna débil";       case 53: return "llovizna";          case 55: return "llovizna fuerte";
    case 56: case 57: return "llovizna helada";
    case 61: return "lluvia ligera";        case 63: return "lluvia moderada";   case 65: return "lluvia fuerte";
    case 66: case 67: return "lluvia helada";
    case 71: case 73: case 75: case 77: return "nieve";
    case 80: return "chubascos";            case 81: return "chubascos fuertes"; case 82: return "aguacero";
    case 85: case 86: return "chubascos de nieve";
    case 95: return "tormenta eléctrica";   case 96: case 99: return "tormenta con granizo";
    default: return nullptr;
  }
}
// Con la primera letra en mayúscula, para cuando va solo ("Parcialmente nublado")
void estadoMayus(int c, char* out, size_t n) {
  const char* e = estadoCielo(c); if (!e) { if (n) out[0] = 0; return; }
  snprintf(out, n, "%s", e); if (out[0] >= 'a' && out[0] <= 'z') out[0] -= 32;
}
int minutoDelDia() { time_t a = time(nullptr); if (a < 1700000000) return -1; struct tm t; localtime_r(&a, &t); return t.tm_hour * 60 + t.tm_min; }
// 2.0: número del día en Colombia (días desde 1970); 0 si todavía no hay hora
long diaLocal() { time_t a = time(nullptr); return a < 1700000000 ? 0 : (long)(((long long)a - 5 * 3600) / 86400); }
bool esDeDia(int minuto) { return minuto < 0 || (minuto >= solSaleMin && minuto < solPoneMin); }
#define MAX_AVISOS 4
// urgente = sismo o tsunami: pasa también de noche. Los demás esperan a la mañana.
struct Aviso { char t[260]; bool urgente; Sonido son; char rot[16]; bool rotAuto; bool unaVez; };   // 2.0.33: unaVez = pasa una sola vez (la IP del botón BOOT)   // 2.0.28: rotAuto = rótulo puesto por la matriz   // 1.6: textos largos completos; 2.0.6: rótulo que parpadea
Aviso avisos[MAX_AVISOS]; int nAvisos = 0; Aviso avisoMostrado;   // 1.4: el que está pasando (copia)
// 2.0: cuál aviso pasa ahora: la alerta de tsunami siempre primero; luego el sismo; luego lo demás,
// en orden de llegada (de noche solo los urgentes). -1 si no hay. Se llama con el candado de avisos.
int elegirAviso(bool noche) {
  for (int i = 0; i < nAvisos; i++) if (avisos[i].son == SON_TSUNAMI) return i;
  for (int i = 0; i < nAvisos; i++) if (avisos[i].son == SON_SISMO) return i;
  for (int i = 0; i < nAvisos; i++) if (avisos[i].urgente || !noche) return i;
  return -1;
}
void quitarAviso(int i) { for (int j = i + 1; j < nAvisos; j++) avisos[j - 1] = avisos[j]; nAvisos--; }
// 2.0.28 (26-dic, pedido suyo): rótulo corto de cada tipo de aviso (cabe quieto en 32 columnas); parpadea
// mientras suena la melodía y después pasa el texto completo. Los avisos sin melodía no llevan.
const char* rotuloDeSonido(Sonido s) {
  switch (s) {
    case SON_GOL_AMERICA: case SON_GOL_BAYERN: case SON_GOL_OTRO: return "¡GOL!";   // 21 columnas (2.0.29: el gol de los otros equipos también)
    case SON_COLOMBIA: case SON_VICTORIA: return "¡GANA!";               // 27
    case SON_SISMO: return "¡SISMO!";                                      // 31
    case SON_SISMO_LEJANO: return "SISMO";                                 // 27
    case SON_TSUNAMI: return "¡OLA!";                                      // 21 (¡TSUNAMI! ocupa 43)
    case SON_LUZ: return "LUZ"; case SON_AGUA: return "AGUA";
    case SON_ULTIMA: return "¡YA!"; case SON_CLAUDE: return "IA";
    case SON_DOLAR_SUBE: case SON_DOLAR_BAJA: return "DÓLAR";             // 29
    case SON_CACAO: return "CACAO";                                        // 29
    case SON_LLUVIA: case SON_TORMENTA: return "CLIMA";                    // 27 (LLUVIA ocupa 33)
    case SON_PUJA: return "¡PUJA!"; case SON_F1: return "F1"; case SON_MOTO: return "MOTO";
    default: return nullptr;                                               // Wi-Fi, bienvenida, melodías sueltas
  }
}
// 2.0.6: "rotulo" (corto, cabe quieto) parpadea ROTULO_SEG segundos antes de cada pasada del aviso
void nuevoAviso(const char* t, bool urgente = false, Sonido son = SON_NADA, const char* rotulo = nullptr) {
  std::lock_guard<std::mutex> candado(muAvisos);       // 1.4: las descargas también agregan avisos
  if (nAvisos >= MAX_AVISOS) {                         // lleno: sale el más viejo que no sea urgente
    int i = 0; while (i < nAvisos && avisos[i].urgente) i++;
    quitarAviso(i < nAvisos ? i : 0);
  }
  aMatriz(t, avisos[nAvisos].t, sizeof(avisos[0].t)); avisos[nAvisos].urgente = urgente; avisos[nAvisos].son = son;
  if (rotulo) aMatriz(rotulo, avisos[nAvisos].rot, sizeof(avisos[0].rot)); else avisos[nAvisos].rot[0] = 0;
  avisos[nAvisos].rotAuto = false; avisos[nAvisos].unaVez = false;
  if (!rotulo) { const char* r = rotuloDeSonido(son);   // 2.0.28: todo aviso con melodía trae su rótulo corto, que parpadea mientras suena
    if (r) { aMatriz(r, avisos[nAvisos].rot, sizeof(avisos[0].rot)); avisos[nAvisos].rotAuto = true; } }
  nAvisos++;
  Serial.printf("[Aviso] %s\n", t);
}
Preferences visto;      // lo ya avisado (para no repetir al reiniciar)
// 2.0.19: las listas de titulares ya avisados (claves que terminan en "r", hasta 1,5 KB cada una) van en
// archivos de LittleFS; en la NVS quedan solo las huellas cortas.
extern bool fsListo;
static bool esLista(const char* k) { size_t n = strlen(k); return n && k[n - 1] == 'r'; }
String vistoLeer(const char* k) {
  if (esLista(k) && fsListo) {
    char ruta[24]; snprintf(ruta, sizeof(ruta), "/v_%s.txt", k);
    if (!LittleFS.exists(ruta)) return String();
    File f = LittleFS.open(ruta, "r"); if (!f) return String();
    std::string t; uint8_t b[128]; size_t n; while ((n = f.read(b, sizeof(b))) > 0) t.append((const char*)b, n); f.close();
    return String(t.c_str());
  }
  visto.begin("mvisto", true); String s = visto.getString(k, ""); visto.end(); return s;
}
void vistoGuardar(const char* k, const String& v) {
  if (esLista(k) && fsListo) {
    char ruta[24], tmp[24]; snprintf(ruta, sizeof(ruta), "/v_%s.txt", k); snprintf(tmp, sizeof(tmp), "/v_%s.tmp", k);
    File f = LittleFS.open(tmp, "w"); if (!f) return; size_t w = f.write((const uint8_t*)v.c_str(), v.length()); f.close();
    if (w != v.length()) { LittleFS.remove(tmp); return; }   // 2.0.30: si no cupo, se queda la lista anterior (antes se borraba)
    LittleFS.remove(ruta); LittleFS.rename(tmp, ruta); return;
  }
  visto.begin("mvisto", false); visto.putString(k, v); visto.end();
}

// 1.3: avisos de lluvia, tormenta y puja, como el tablero (una vez por evento)
void revisarClimaAviso() {
  static bool lluviaAvisada = false, tormentaAvisada = false;
  bool tormenta = codCielo >= 95;
  for (int i = 0; i < 3; i++) if (pronH[i].cod >= 95) tormenta = true;
  if (tormenta && !tormentaAvisada) nuevoAviso("Tormenta eléctrica cerca de Tumaco *", false, SON_TORMENTA);
  tormentaAvisada = tormenta;
  bool lluvia = !isnan(lluviaProxHora) && lluviaProxHora >= 60;
  if (lluvia && !lluviaAvisada && !tormenta) {
    char t[80]; snprintf(t, sizeof(t), "Viene lluvia en la próxima hora (%.0f%%) *", lluviaProxHora); nuevoAviso(t, false, SON_LLUVIA);
  }
  lluviaAvisada = lluvia;
}
void revisarPujaAviso() {
  static long long avisada = 0;
  if (!hayPleamar || pleamar.altura < PUJA_M || pleamar.seg == avisada) return;
  avisada = pleamar.seg;
  char a[16], b[12], t[100]; horaCorta(pleamar.seg, a, sizeof(a)); fmtNum(pleamar.altura, 1, b, sizeof(b));
  snprintf(t, sizeof(t), "Marea de puja: pleamar %s (%s m) *", a, b); nuevoAviso(t, false, SON_PUJA, "¡PUJA!");
}
// 2.0: mar de leva y marea alta con oleaje fuerte (el oleaje se está comiendo las playas aun sin puja).
// Una vez por día el de leva y una vez por pleamar el de marea alta. No oficial: la DIMAR no tiene un
// servicio que la placa pueda leer.
void revisarMarAviso() {
  int peor = -1, nivel = 0; float olaMax = NAN;
  for (int i = 0; i < N_MAR; i++) {
    const PuntoMar& m = puntosMar[i];
    int nv = nivelMar(m.olaMax, m.fondoMax, m.periodo, OLEAJE_FUERTE_M, MAR_LEVA_M, MAR_LEVA_FONDO_M, MAR_LEVA_PERIODO_S);
    if (nv > nivel || (nv == nivel && nv > 0 && peor >= 0 && m.fondoMax > puntosMar[peor].fondoMax)) { nivel = nv; peor = i; }
    if (!isnan(m.olaMax) && (isnan(olaMax) || m.olaMax > olaMax)) olaMax = m.olaMax;
  }
  long long ahora = time(nullptr); char t[200], a[12], b[12];
  if (nivel == 2 && ahora > 1700000000) {
    static long levaDia = -1; long dia = (long)((ahora - 5 * 3600) / 86400);
    String hoy = String(dia);
    if (levaDia != dia && vistoLeer("leva") != hoy) {      // una vez al día (también si se reinicia)
      levaDia = dia; vistoGuardar("leva", hoy); const PuntoMar& m = puntosMar[peor];
      fmtNum(m.fondoMax, 1, a, sizeof(a));
      if (!isnan(m.periodo)) snprintf(b, sizeof(b), ", %.0f s", m.periodo); else b[0] = 0;
      snprintf(t, sizeof(t), "MAR DE LEVA en la costa de Nariño: mar de fondo hasta %s m en %s%s. Cuidado en las playas *", a, m.nombre, b);
      nuevoAviso(t, false, SON_PUJA, "¡LEVA!");
    }
  }
  static long long pleaAvisada = 0;
  if (hayPleamar && pleamar.altura >= PUJA_M && !isnan(olaMax) && olaMax >= OLEAJE_FUERTE_M && pleamar.seg != pleaAvisada) {
    pleaAvisada = pleamar.seg;
    char h[16]; horaCorta(pleamar.seg, h, sizeof(h)); fmtNum(pleamar.altura, 1, a, sizeof(a)); fmtNum(olaMax, 1, b, sizeof(b));
    snprintf(t, sizeof(t), "Marea alta con oleaje fuerte: pleamar %s (%s m) y olas de %s m. Las playas se pueden erosionar *", h, a, b);
    nuevoAviso(t, false, SON_PUJA, "¡OLAS!");
  }
}
TablaGoles tablaGoles;
bool revisarGol(int k) {
  char fecha[12] = ""; time_t a = time(nullptr);
  if (a > 1700000000) { struct tm g; gmtime_r(&a, &g); strftime(fecha, sizeof(fecha), "%Y%m%d", &g); }
  String url = String("https://site.api.espn.com/apis/site/v2/sports/soccer/") + equipos[k].liga + "/scoreboard";
  if (fecha[0]) url += String("?dates=") + fecha;
  JsonDocument f, d;
  JsonObject e = f["events"].add<JsonObject>(); e["id"] = true; e["status"]["type"]["state"] = true;
  JsonObject cp = e["competitions"].add<JsonObject>()["competitors"].add<JsonObject>();
  cp["score"] = true; cp["team"]["displayName"] = true;
  if (!pedirJson(url, f, d)) return false;
  marcador[k][0] = 0; enVivo[k] = false;
  for (JsonObject ev : d["events"].as<JsonArray>()) {
    JsonArray cs = ev["competitions"][0]["competitors"]; if (cs.size() < 2) continue;
    int mio = -1;
    for (int i = 0; i < (int)cs.size(); i++) if (contieneNombre(cs[i]["team"]["displayName"] | "", equipos[k].nombre)) { mio = i; break; }
    if (mio < 0) continue;
    const char* est = ev["status"]["type"]["state"] | "";
    if (strcmp(est, "in") && strcmp(est, "post")) continue;
    int g = atoi(cs[mio]["score"] | "0"), gr = atoi(cs[mio ? 0 : 1]["score"] | "0");
    if (!marcador[k][0] || !strcmp(est, "in")) {        // para la rueda: el partido de hoy (el que va en juego manda)
      enVivo[k] = !strcmp(est, "in");
      BLOQUEAR_DATOS; snprintf(marcador[k], sizeof(marcador[k]), "%s %d-%d %s", equipos[k].nombre, g, gr, (const char*)(cs[mio ? 0 : 1]["team"]["displayName"] | ""));
    }
    if (tablaGoles.nuevos(ev["id"] | "", g) > 0) {
      char t[160]; snprintf(t, sizeof(t), "¡GOL de %s!  %s %d - %d %s *", equipos[k].nombre, equipos[k].nombre, g, gr,
                            (const char*)(cs[mio ? 0 : 1]["team"]["displayName"] | ""));
      Sonido son = strstr(equipos[k].nombre, "Bayern") ? SON_GOL_BAYERN :
                   (strstr(equipos[k].nombre, "America") || strstr(equipos[k].nombre, "América")) ? SON_GOL_AMERICA : SON_GOL_OTRO;
      nuevoAviso(t, false, son);
    }
  }
  return true;
}
// Sismos: primero el Servicio Geológico Colombiano (oficial); si falla, el USGS.
// 2.0: además del último (para el aviso), junta en "lista" los más fuertes y cercanos de hoy y de ayer.
static bool ultimoSismoSgc(Sismo& mejor, Sismo* lista, int& n) {
  JsonDocument f, d;
  JsonObject ft = f["features"].add<JsonObject>();
  ft["id"] = true; ft["geometry"]["coordinates"] = true;
  ft["properties"]["mag"] = true; ft["properties"]["place"] = true; ft["properties"]["utcTime"] = true;
  if (!pedirJson("https://archive.sgc.gov.co/feed/v1.0.1/summary/five_days_all.json", f, d)) return false;
  bool hay = false; long long ahora = time(nullptr); n = 0;
  for (JsonObject e : d["features"].as<JsonArray>()) {
    Sismo s;
    if (!leerSismoSgc(e["id"] | "", numero(e["geometry"]["coordinates"][0]), numero(e["geometry"]["coordinates"][1]),
                      numero(e["geometry"]["coordinates"][2]), numero(e["properties"]["mag"]), e["properties"]["place"] | "",
                      e["properties"]["utcTime"] | "", LATITUD, LONGITUD, s)) continue;
    if (s.mag < SISMO_MAG || s.distKm > SISMO_KM) continue;
    if (ahora > 1700000000 && deHoyOAyer(ahora, s.segUTC)) meterSismo(lista, n, SISMOS_MAX, s);   // 2.0
    if (!hay || s.segUTC > mejor.segUTC) { mejor = s; hay = true; }
  }
  if (!hay) mejor.id[0] = 0;
  return true;
}
static bool ultimoSismoUsgs(Sismo& s, Sismo* lista, int& n) {
  char url[320], desde[32] = ""; long long ahora = time(nullptr); n = 0;
  if (ahora > 1700000000) {                          // 2.0: desde ayer a medianoche (hora de Colombia)
    time_t ay = (time_t)(((ahora - 5 * 3600) / 86400 - 1) * 86400 + 5 * 3600); struct tm g; gmtime_r(&ay, &g);
    strftime(desde, sizeof(desde), "&starttime=%Y-%m-%dT%H:%M:%S", &g);
  }
  snprintf(url, sizeof(url), "https://earthquake.usgs.gov/fdsnws/event/1/query?format=text&latitude=%.3f&longitude=%.3f"
           "&maxradiuskm=%d&minmagnitude=%.1f&limit=%d&orderby=time%s", LATITUD, LONGITUD, SISMO_KM, SISMO_MAG, desde[0] ? 30 : 1, desde);
  WiFiClientSecure cli; HTTPClient http;
  if (!abrir(http, cli, url)) return false;
  Stream& st = http.getStream(); bool hay = false; uint32_t t0 = millis();
  while (millis() - t0 < 10000) {
    String l = st.readStringUntil('\n');
    if (!l.length()) { if (!http.connected() && !st.available()) break; continue; }
    char buf[300]; snprintf(buf, sizeof(buf), "%s", l.c_str());
    Sismo x; if (!leerLineaSismo(buf, x, LATITUD, LONGITUD)) continue;
    if (!hay) { s = x; hay = true; }                   // la primera línea es la más reciente
    if (ahora > 1700000000 && deHoyOAyer(ahora, x.segUTC)) meterSismo(lista, n, SISMOS_MAX, x);
  }
  http.end();
  if (!hay) s.id[0] = 0;
  return true;
}
bool revisarSismos() {
  Sismo s; bool oficial = true; static Sismo lista[SISMOS_MAX]; int n = 0;
  if (!ultimoSismoSgc(s, lista, n)) { oficial = false; if (!ultimoSismoUsgs(s, lista, n)) return false; }
  { BLOQUEAR_DATOS; for (int i = 0; i < n; i++) sismosHoy[i] = lista[i]; nSismosHoy = n; if (s.id[0]) sismoOficial = oficial; }   // 2.0
  if (!s.id[0]) return true;
  { BLOQUEAR_DATOS; ultimoSismo = s; haySismo = true; sismoOficial = oficial; }           // para el aviso (último relevante)
  long long ahora = time(nullptr);
  if (ahora > 1700000000 && ahora - s.segUTC > 6 * 3600) return true;    // solo de las últimas 6 horas
  String antes = vistoLeer("sismo");
  if (antes == s.id) return true;
  vistoGuardar("sismo", s.id);
  if (!antes.length()) return true;                                       // al estrenar no avisa lo viejo
  char m[8], t[180]; fmtNum(s.mag, 1, m, sizeof(m));
  snprintf(t, sizeof(t), "SISMO M%s a %.0f km: %s%s", m, s.distKm, s.lugar, oficial ? "" : " *");
  nuevoAviso(t, true, SON_SISMO);
  return true;
}
bool revisarTsunami() {
  WiFiClientSecure cli; HTTPClient http;
  if (!abrir(http, cli, "https://www.tsunami.gov/events/xml/PHEBAtom.xml")) return false;
  String x; x.reserve(8000); Stream& st = http.getStream(); uint32_t t0 = millis();
  while (millis() - t0 < 12000 && x.length() < 30000) {
    int n = st.available(); if (n <= 0) { if (!http.connected()) break; delay(2); continue; }
    while (n-- > 0) x += (char)st.read();
  }
  http.end();
  BoletinTsunami b[4]; int n = leerAtomTsunami(x.c_str(), b, 4);
  long long ahora = time(nullptr);
  for (int i = 0; i < n; i++) {
    if (nivelTsunami(b[i].categoria) < 1) continue;
    if (distanciaKm(LATITUD, LONGITUD, b[i].lat, b[i].lon) > TSUNAMI_KM) continue;
    if (ahora > 1700000000 && ahora - b[i].segUTC > 3 * 3600) continue;
    { BLOQUEAR_DATOS;                                  // 2.0: queda vigente 3 horas, primero en la rueda
      snprintf(tsunamiTxt, sizeof(tsunamiTxt), "%s TSUNAMI: %s. Atienda a DIMAR y UNGRD",
               nivelTsunami(b[i].categoria) == 2 ? "AMENAZA DE" : "VIGILANCIA DE", b[i].region); tsunamiSeg = b[i].segUTC; }
    String clave = String((long)(b[i].segUTC / 60));
    if (vistoLeer("tsu") == clave) continue;
    vistoGuardar("tsu", clave);
    char t[180]; snprintf(t, sizeof(t), "%s TSUNAMI: %s. Atienda a DIMAR y UNGRD",
                          nivelTsunami(b[i].categoria) == 2 ? "AMENAZA DE" : "VIGILANCIA DE", b[i].region);
    nuevoAviso(t, true, SON_TSUNAMI);
    return true;
  }
  return true;
}
// El titular más reciente de una búsqueda de Google Noticias (ventana: "12h", "1d"...)
bool ultimoTitular(const String& consulta, const char* ventana, char* tit, size_t n) {
  tit[0] = 0;
  char q[640]; codificarUrl(consulta.c_str(), q, sizeof(q));   // 1.6: consultas más largas
  String url = String("https://news.google.com/rss/search?q=") + q + ((ventana && ventana[0]) ? String("+when:") + ventana : String("")) + "&hl=es-419&gl=CO&ceid=CO:es-419";   // 1.3: el tema puede traer su ventana
  WiFiClientSecure cli; HTTPClient http;
  if (!abrir(http, cli, url)) return false;
  Stream& st = http.getStream(); static LectorRSS L; L.reiniciar();
  bool listo = false; uint32_t t0 = millis(); size_t leidos = 0; uint8_t b[256];
  while (!listo && millis() - t0 < 15000 && leidos < 200000) {
    int d = st.available(); if (d <= 0) { if (!http.connected()) break; delay(2); continue; }
    int k = st.readBytes(b, d > 256 ? 256 : d); leidos += k;
    for (int j = 0; j < k && !listo; j++) if (L.alimentar((char)b[j])) { snprintf(tit, n, "%s", L.buf); listo = true; }
  }
  http.end();
  if (tit[0]) { char fuente[32]; separarFuente(tit, fuente, sizeof(fuente)); }
  return true;
}
// 2.0.40 (28-dic-2026, pedido suyo): las vías Pasto–Tumaco y Cali–Popayán–Pasto. Fuente oficial: la tabla
// "Estado de las vías" de la Policía Nacional (policia.gov.co), que se lee completa (las 4 primeras páginas,
// las más recientes). Quedan las filas de Nariño y Cauca de sus vías que siguen vigentes. Un cierre total o
// un derrumbe, explosión, ataque o bloqueo nuevo sale como aviso (¡VÍA!); lo demás va en el mensaje de las vías.
// Las noticias (Google Noticias, últimas 24 h, con asterisco) avisan lo que la tabla todavía no trae.
#define MAX_VIAS 6
struct NovedadVia { char t[200]; bool grave; };
NovedadVia vias[MAX_VIAS]; int nVias = 0; bool viasLeidas = false;
static bool contieneSinMayus(const char* t, const char* q) {
  size_t L = strlen(q);
  for (const char* p = t; *p; p++) { size_t i = 0; while (i < L && p[i] && tolower((unsigned char)p[i]) == tolower((unsigned char)q[i])) i++; if (i == L) return true; }
  return false;
}
static bool viaGrave(const char* cond, const char* motivo) {
  if (contieneSinMayus(cond, "total")) return true;
  for (const char* k : {"derrumbe", "desliz", "explos", "atent", "ataque", "orden p", "bloqueo", "manifest", "paro", "accidente", "remoci", "hundim", "pérdida de banca"})
    if (contieneSinMayus(motivo, k) || contieneSinMayus(cond, k)) return true;
  return false;
}
bool bajarViasPolicia() {
  static LectorTabla L; NovedadVia nuevas[MAX_VIAS]; int n = 0; bool leyo = false;
  long hoy = diaLocal();
  int iVia = 0, iDep = 1, iSec = 2, iCond = 4, iMot = 5, iIni = 7, iFin = 8, iIndef = 9;   // orden de la página; la cabecera lo confirma
  for (int pag = 0; pag < 4 && n < MAX_VIAS; pag++) {
    WiFiClientSecure cli; HTTPClient http;
    String url = String(URL_VIAS_POLICIA) + (pag ? "?page=" + String(pag) : String(""));
    if (!abrir(http, cli, url)) { if (!pag) return false; break; }
    Stream& st = http.getStream(); L.reiniciar(); uint32_t t0 = millis(); size_t leidos = 0; uint8_t b[256]; int filas = 0;
    while (millis() - t0 < 20000 && leidos < 600000) {
      int d = st.available(); if (d <= 0) { if (!http.connected()) break; delay(2); continue; }
      int k = st.readBytes(b, d > 256 ? 256 : d); leidos += k;
      for (int j = 0; j < k; j++) if (L.alimentar((char)b[j])) {
        if (L.filaCab) {                               // la cabecera dice en qué columna va cada cosa
          for (int c = 0; c < L.nc; c++) { const char* h = L.celdas[c];
            if (!strcmp(h, "Vía") || !strcmp(h, "Via")) iVia = c; else if (strstr(h, "Departamento")) iDep = c; else if (strstr(h, "Sector")) iSec = c;
            else if (strstr(h, "Condici")) iCond = c; else if (strstr(h, "Motivo")) iMot = c; else if (strstr(h, "Inicio")) iIni = c;
            else if (strstr(h, "Fin ")) iFin = c; else if (strstr(h, "indefinido")) iIndef = c; }
          continue;
        }
        filas++;
        int mx = max(max(max(iVia, iDep), max(iSec, iCond)), max(iMot, iIni)); if (L.nc <= mx) continue;
        char lugar[240]; snprintf(lugar, sizeof lugar, "%s %s", L.celdas[iVia], L.celdas[iSec]);
        if (!esViaSuya(L.celdas[iDep], lugar)) continue;
        long long fin = iFin < L.nc ? diaDeFechaVia(L.celdas[iFin]) : -1, ini = diaDeFechaVia(L.celdas[iIni]);
        bool indef = iIndef < L.nc && contieneSinMayus(L.celdas[iIndef], "s");
        if (hoy > 0 && fin >= 0 && fin < hoy) continue;                       // ya terminó
        if (hoy > 0 && fin < 0 && !indef && ini >= 0 && hoy - ini > 30) continue;   // vieja y sin fecha de fin
        NovedadVia& v = nuevas[n];
        char cond[110]; snprintf(cond, sizeof cond, "%s", L.celdas[iCond]);
        snprintf(v.t, sizeof v.t, "%s en %s, %s (%s)%s%s", cond, L.celdas[iVia], L.celdas[iSec], L.celdas[iDep],
                 L.celdas[iMot][0] ? ": " : "", L.celdas[iMot]);
        v.grave = viaGrave(L.celdas[iCond], L.celdas[iMot]);
        bool rep = false; for (int q = 0; q < n; q++) if (!strcmp(nuevas[q].t, v.t)) rep = true;
        if (!rep && n < MAX_VIAS) n++;
      }
    }
    http.end(); leyo = leyo || filas > 0;
    if (!filas) break;                                 // página vacía: no hay más
  }
  if (!leyo) return false;
  // avisos: lo grave que no se había visto (por su texto); la primera vez solo se guarda
  String antes = vistoLeer("vpol"), lista;
  for (int i = 0; i < n; i++) {
    uint32_t h = 2166136261u; for (const char* p = nuevas[i].t; *p; p++) { h ^= (uint8_t)*p; h *= 16777619u; }
    String hs = String(h) + ",";
    lista += hs;
    if (nuevas[i].grave && viasLeidas && antes.indexOf(hs.c_str()) < 0) {
      char t[260]; snprintf(t, sizeof t, "Vía: %s. Policía de Tránsito", nuevas[i].t); recortarUtf8(t, 255);
      nuevoAviso(t, false, SON_ULTIMA, "¡VÍA!");
    }
  }
  if (lista != antes) vistoGuardar("vpol", lista);
  { BLOQUEAR_DATOS; nVias = n; for (int i = 0; i < n; i++) vias[i] = nuevas[i]; }
  viasLeidas = true;
  Serial.printf("[Vías] %d novedades en sus vías\n", n);
  return true;
}
// 2.0.15: los fichajes del América se buscan solo antes del arranque de la liga
bool fichajesActivos() {                          // 2.0.16: en la pretemporada de cada liga, todos los años
  time_t a = time(nullptr); if (a < 1700000000 || AJ.fichDias <= 0) return false;
  struct tm t; localtime_r(&a, &t);
  return enPretemporada(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, AJ.liga1.c_str(), AJ.liga2.c_str(), AJ.fichDias);
}
bool revisarBusqueda(const String& consulta, const char* nombre, const char* clave, const char* ventana = "12h") {   // 2.0.40: ventana
  if (!consulta.length()) return true;
  char tit[400];
  if (!ultimoTitular(consulta, ventana, tit, sizeof(tit))) return false;
  if (!tit[0]) return true;
  uint32_t h = 2166136261u; for (const char* p = tit; *p; p++) { h ^= (uint8_t)*p; h *= 16777619u; }
  String hs = String(h);
  String antes = vistoLeer(clave);
  if (antes == hs) return true;
  vistoGuardar(clave, hs);
  if (!antes.length()) return true;
  // 2.0.13: que no se repita la misma noticia con otras palabras (Francisco, 24-dic: el campeón de la Copa
  // BetPlay salía muy seguido). Se guardan los últimos titulares avisados con su día; uno parecido no se avisa.
  // De "COLOMBIA GANA", además, máximo uno al día.
  bool gana = !strcmp(nombre, "COLOMBIA GANA"), ultima = !strcmp(nombre, "ULTIMA HORA") || !strcmp(nombre, "VIA"), fichaje = !strcmp(nombre, "AMERICA FICHA");
  if (gana || ultima || fichaje) {
    long hoy = diaLocal(); String clr = String(clave) + "r"; String lista = vistoLeer(clr.c_str());
    if (gana && hoy > 0 && lista.startsWith(String(hoy) + "|")) return true;           // ya hubo uno hoy
    if (titularRepetido(lista.c_str(), tit, hoy, gana || fichaje ? GANA_DIAS : ULTIMA_DIAS)) return true;
    String nueva = String(hoy) + "|" + String(tit); int nl = 0, ini = 0;
    while (ini < (int)lista.length() && nl < 5) { int f = lista.indexOf('\n', ini); if (f < 0) f = lista.length();
      nueva += "\n" + lista.substring(ini, f); nl++; ini = f + 1; }
    vistoGuardar(clr.c_str(), nueva);
  }
  char t[300]; snprintf(t, sizeof(t), "%s: %s", nombre, tit); recortarUtf8(t, 255);   // 1.6: el titular completo
  if (!strcmp(nombre, "VIA")) {                   // 2.0.40: novedad en sus vías (noticia, no oficial: con asterisco)
    snprintf(t, sizeof(t), "Vía: %s *", tit); recortarUtf8(t, 255); nuevoAviso(t, false, SON_ULTIMA, "¡VÍA!"); return true; }
  if (fichaje) {                                   // 2.0.15: de repente, con su rótulo que parpadea y el tadá
    if (!esDelAmerica(tit)) return true;            // 2.0.43 (pedido suyo): fichajes de otros equipos, no
    snprintf(t, sizeof(t), "%s", tit);
    recortarUtf8(t, 255);
    nuevoAviso(t, false, SON_COLOMBIA, ROTULO_AMERICA); return true;
  }
  Sonido son = !strcmp(nombre, "LUZ") ? SON_LUZ : !strcmp(nombre, "AGUA") ? SON_AGUA :
               !strcmp(nombre, "COLOMBIA GANA") ? SON_COLOMBIA : SON_ULTIMA;    // 1.3: última hora y triunfos colombianos
  nuevoAviso(t, false, son);
  return true;
}
// 1.3: el titular más reciente de un tema (si trae su "when:" se respeta; si no, 2 días)
// 2.0.43 (28-dic, pedido suyo: "que se esté renovando, que no sea estático"): se leen hasta 15 noticias y
// queda la más nueva (por su fecha) que todavía no haya salido en la matriz y que no diga lo mismo que la
// que está; cuando ya salieron todas, se vuelve a empezar. Del América solo las que lo nombran.
static bool temaVio(int i, uint32_t h) { for (int k = 0; k < temas[i].nVistos; k++) if (temas[i].vistos[k] == h) return true; return false; }
static uint32_t hashTexto(const char* p) { uint32_t h = 2166136261u; for (; *p; p++) { h ^= (uint8_t)*p; h *= 16777619u; } return h; }
void temaMarcarVisto(int i) {                      // se llama cuando el titular sale en la matriz
  Tema& m = temas[i]; uint32_t h = hashTexto(m.tit); if (!m.tit[0] || temaVio(i, h)) return;
  if (m.nVistos < VISTOS_TEMA) m.vistos[m.nVistos++] = h;
  else { memmove(m.vistos, m.vistos + 1, (VISTOS_TEMA - 1) * sizeof(uint32_t)); m.vistos[VISTOS_TEMA - 1] = h; }
}
bool bajarTema(int i) {
  Tema& m = temas[i];
  String cons = consultaTema(i);
  bool propia = strstr(cons.c_str(), "when:") != nullptr, soloAmerica = !strcmp(m.nombre, "América de Cali");
  char q[640]; codificarUrl(cons.c_str(), q, sizeof(q));
  String url = String("https://news.google.com/rss/search?q=") + q + (propia ? String("") : String("+when:2d")) + "&hl=es-419&gl=CO&ceid=CO:es-419";
  WiFiClientSecure cli; HTTPClient http;
  if (!abrir(http, cli, url)) return false;
  Stream& st = http.getStream(); static LectorItems L; L.reiniciar();
  static char mejor[220], otra[220]; mejor[0] = otra[0] = 0; long long segMejor = -1, segOtra = -1, segMax = 0; int leidas = 0;
  uint32_t t0 = millis(); size_t bytes = 0; uint8_t b[256];
  while (leidas < 15 && millis() - t0 < 15000 && bytes < 200000) {
    int d = st.available(); if (d <= 0) { if (!http.connected()) break; delay(2); continue; }
    int k = st.readBytes(b, d > 256 ? 256 : d); bytes += k;
    for (int j = 0; j < k && leidas < 15; j++) if (L.alimentar((char)b[j])) {
      leidas++;
      char fuente[32]; separarFuente(L.tit, fuente, sizeof(fuente)); recortarUtf8(L.tit, sizeof(mejor) - 1);
      if (!L.tit[0] || (soloAmerica && !esDelAmerica(L.tit))) continue;
      if (L.seg > segMax) segMax = L.seg;
      bool vista = temaVio(i, hashTexto(L.tit));
      bool igual = m.tit[0] && strcmp(L.tit, m.tit) && palabrasComunes(L.tit, m.tit) >= 3;   // dice lo mismo que la de ahora
      if (!vista && !igual && L.seg > segMejor) { segMejor = L.seg; snprintf(mejor, sizeof(mejor), "%s", L.tit); }
      if (L.seg > segOtra && strcmp(L.tit, m.tit)) { segOtra = L.seg; snprintf(otra, sizeof(otra), "%s", L.tit); }   // por si ya salieron todas
    }
  }
  http.end();
  const char* tit = mejor[0] ? mejor : "";
  if (!tit[0] && otra[0] && m.tit[0] && temaVio(i, hashTexto(m.tit))) { m.nVistos = 0; tit = otra; }   // ya salieron todas: vuelve a empezar
  if (!tit[0] && leidas == 0) tit = "";                                                               // sin noticias en la ventana: no sale
  else if (!tit[0]) return true;                                                                      // la de ahora no ha salido: se queda
  BLOQUEAR_DATOS;
  if (tit[0] && m.tit[0] && strcmp(tit, m.tit) && segMax > m.ultSeg && m.ultSeg > 0) m.nuevo = true;   // de verdad nueva: su sonido
  if (segMax > m.ultSeg) m.ultSeg = segMax;
  if (strcmp(tit, m.tit)) { m.desde = time(nullptr); m.visto = 0; }   // 2.0.13
  snprintf(m.tit, sizeof(m.tit), "%s", tit);
  return true;
}
// 1.3: umbrales del dólar y del cacao (como el tablero). Avisan al cruzar, una vez por cruce.
float tasaPesos() { return !isnan(trm) ? trm : dolarMerc; }
float tasaPesosVar() { return !isnan(trm) ? trmVar : dolarVar; }
float cacaoCopKg() { float t = tasaPesos(); return (isnan(t) || isnan(cotiz[COT_CACAO].precio)) ? NAN : cotiz[COT_CACAO].precio * t / 1000.0f; }
void revisarUmbrales() {
  static int8_t edoDolar = 0, edoCacao = 0;        // -1 abajo, 0 normal, 1 arriba
  char t[160], v[20], r[20];
  if (!isnan(dolarMerc)) {
    int8_t e = (AJ.dolarMin > 0 && dolarMerc < AJ.dolarMin) ? -1 : (AJ.dolarMax > 0 && dolarMerc > AJ.dolarMax) ? 1 : 0;
    if (e && e != edoDolar) {
      fmtNum(dolarMerc, 2, v, sizeof(v)); fmtNum(e < 0 ? AJ.dolarMin : AJ.dolarMax, 0, r, sizeof(r));
      snprintf(t, sizeof(t), "DÓLAR %s de $%s: $%s *", e < 0 ? "por debajo" : "por encima", r, v);
      nuevoAviso(t, false, e < 0 ? SON_DOLAR_BAJA : SON_DOLAR_SUBE);
    }
    edoDolar = e;
  }
  float c = cacaoCopKg();
  if (!isnan(c)) {
    if (!(AJ.cacaoBase > 0)) {                       // primera lectura (o 0 en Ajustes): la de hoy queda de referencia
      AJ.cacaoBase = roundf(c); Preferences p; p.begin("matriz", false); p.putFloat("cacbase", AJ.cacaoBase); p.end();
      Serial.printf("[Cacao] referencia %.0f COP/kg\n", AJ.cacaoBase);
    }
    float pct = (c / AJ.cacaoBase - 1.0f) * 100.0f;
    int8_t e = (AJ.cacaoPct > 0 && pct <= -AJ.cacaoPct) ? -1 : (AJ.cacaoPct > 0 && pct >= AJ.cacaoPct) ? 1 : 0;
    if (e && e != edoCacao) {
      char pc[16]; fmtNum(c, 0, v, sizeof(v)); fmtNum(AJ.cacaoBase, 0, r, sizeof(r)); fmtPct(pct, pc, sizeof(pc));
      snprintf(t, sizeof(t), "CACAO %s: $%s/kg, %s frente a $%s *", e < 0 ? "bajo" : "alto", v, pc, r);
      nuevoAviso(t, false, SON_CACAO);
    }
    edoCacao = e;
  }
}

// ---------------------- qué se baja y cuándo ----------------------
enum { D_TRM, D_DOLAR, D_EURO, D_CLIMA, D_CIUDADES, D_SISMO, D_TSUNAMI, D_LUZ, D_AGUA, D_ULTIMA, D_GANA, D_LLUVIA, D_MAREA, D_F1,
       D_CRIPTO, D_BANREP, D_TASAS, D_MUNDO, D_MAR, D_VERSO, D_EFEM, D_AGRONET, D_NASA, D_AMERICA, D_VIAS, D_VIASNOT, D_COT0, D_DIV0 = D_COT0 + MAX_COTIZ, D_TEMA0 = D_DIV0 + MAX_DIV,
       D_GOL0 = D_TEMA0 + MAX_TEMAS, D_TOTAL = D_GOL0 + MAX_SEGUIDOS };
uint32_t ultimo[D_TOTAL]; bool hecho[D_TOTAL];
// Minutos entre descargas. 1.3: con el mercado quieto (fin de semana, festivo) se espacian.
uint32_t cadaMin(int t) {
  long long ahora = time(nullptr);
  if (t >= D_COT0 && t < D_DIV0) {
    const Cotiz& c = cotiz[t - D_COT0];
    uint32_t base = (c.grupo == G_CACAO || c.grupo == G_PETRO) ? 20 : (c.grupo == G_INDICE || c.grupo == G_TEC || c.grupo == G_COL) ? 30 : 60;
    return mercadoQuieto(ahora, c.t) ? min(base * 4, (uint32_t)120) : base;
  }
  if (t >= D_DIV0 && t < D_TEMA0) {
    const Divisa& v = divs[t - D_DIV0]; uint32_t base = v.region == 0 ? 20 : 60;
    return mercadoQuieto(ahora, v.t) ? 120 : base;
  }
  if (t >= D_TEMA0 && t < D_GOL0) return esDeporte(temas[t - D_TEMA0].nombre) ? 30 : 60;
  if (t >= D_GOL0) return 2;                         // goles cada 2 minutos
  switch (t) {
    case D_TRM: return 120; case D_DOLAR: return 15; case D_EURO: return 180; case D_CIUDADES: return 30; case D_MUNDO: return 60; case D_CLIMA: return 15;
    case D_SISMO: return 3; case D_TSUNAMI: return 5; case D_LUZ: case D_AGUA: case D_ULTIMA: return 15; case D_GANA: return 30;
    case D_LLUVIA: return 120; case D_MAREA: return 180; case D_F1: return 60; case D_MAR: return 60; case D_VERSO: case D_EFEM: return 60;   // 2.0.1: se bajan una vez al día
    case D_CRIPTO: return 20; case D_BANREP: return 360; case D_TASAS: return 720; case D_AGRONET: return 360;   // 2.0.8
    case D_NASA: return 120;      // 2.0.11
    case D_AMERICA: return 30;    // 2.0.15
    case D_VIAS: return 30; case D_VIASNOT: return 15;   // 2.0.40: vías Pasto–Tumaco y Cali–Pasto
    default: return 60;
  }
}
bool activa(int t) {
  if (t >= D_COT0 && t < D_DIV0) return t - D_COT0 < N_COTIZ;
  if (t >= D_DIV0 && t < D_TEMA0) return t - D_DIV0 < N_DIV;
  if (t >= D_TEMA0 && t < D_GOL0) return t - D_TEMA0 < nTemas;
  if (t >= D_GOL0) return t - D_GOL0 < nEquipos;
  return true;
}
bool ejecutarUno(int t) {
  if (t >= D_COT0 && t < D_DIV0) { bool ok = bajarCotiz(t - D_COT0); if (ok && t - D_COT0 == COT_CACAO) revisarUmbrales(); return ok; }
  if (t >= D_DIV0 && t < D_TEMA0) return bajarDivisa(t - D_DIV0);
  if (t >= D_TEMA0 && t < D_GOL0) return bajarTema(t - D_TEMA0);
  if (t >= D_GOL0) return revisarGol(t - D_GOL0);
  switch (t) {
    case D_TRM: return bajarTrm();
    case D_DOLAR: { bool ok = bajarDolarMercado(); if (ok) revisarUmbrales(); return ok; }
    case D_EURO: return bajarEuro();
    case D_CIUDADES: return bajarCiudades();
    case D_MUNDO: return bajarMundo();
    case D_CLIMA: { bool ok = bajarClima(); if (ok) revisarClimaAviso(); return ok; }
    case D_SISMO: return revisarSismos();
    case D_TSUNAMI: return revisarTsunami();
    case D_LUZ: return revisarBusqueda(AJ.busqLuz, "LUZ", "bluz");
    case D_AGUA: return revisarBusqueda(AJ.busqAgua, "AGUA", "bagua");
    case D_ULTIMA: return revisarBusqueda(BUSQ_ULTIMA_DEF, "ULTIMA HORA", "bult");
    case D_GANA: return revisarBusqueda(BUSQ_GANA_DEF, "COLOMBIA GANA", "bgana");
    case D_LLUVIA: return bajarLluviaAyer();
    case D_MAREA: { bool ok = bajarMarea(); if (ok) revisarPujaAviso(); return ok; }
    case D_F1: return bajarF1();
    case D_MAR: { bool ok = bajarMar(); if (ok) revisarMarAviso(); return ok; }   // 2.0
    case D_VERSO: return bajarVersiculo();         // 2.0.1
    case D_EFEM: return bajarEfemeride();
    case D_CRIPTO: return bajarCripto();
    case D_BANREP: return bajarTasaBanrep();
    case D_TASAS: return bajarTasas();
    case D_AGRONET: return bajarCacaoAgronet();     // 2.0.8
    case D_NASA: return bajarNasa();                // 2.0.11
    case D_VIAS: return bajarViasPolicia();                                // 2.0.40
    case D_VIASNOT: return revisarBusqueda(BUSQ_VIAS_DEF, "VIA", "bvia", "1d");
    case D_AMERICA: return fichajesActivos() ? revisarBusqueda(BUSQ_AMERICA_DEF, "AMERICA FICHA", "bame") : true;   // 2.0.15
    default: return false;
  }
}
// ------------------- 1.4: copia de los últimos datos -------------------
// okEpoch = cuándo se bajó bien cada cosa (hora real). deCopia = el dato viene de la copia guardada
// y todavía no se ha renovado desde que encendió.
long long okEpoch[D_TOTAL]; bool deCopia[D_TOTAL]; bool okDesdeArranque = false;
bool ejecutar(int t) {
  bool ok = ejecutarUno(t);
  if (ok) { long long a = time(nullptr); okEpoch[t] = a > 1700000000 ? a : 0; deCopia[t] = false; okDesdeArranque = true; }
  return ok;
}
// ¿Este dato está viejo? Viene de la copia, o lleva más de 3 veces su intervalo (mínimo 1 hora) sin renovarse.
bool datoViejo(int t) {
  if (t < 0 || t >= D_TOTAL) return false;
  if (deCopia[t]) return true;
  long long a = time(nullptr);
  if (a < 1700000000 || okEpoch[t] <= 0) return false;
  long long lim = max((long long)cadaMin(t) * 3 * 60, 3600LL);
  return a - okEpoch[t] > lim;
}
// "(dato de las 2:05 pm)", o "(dato del 19/12, 2:05 pm)" si no es de hoy
void textoDatoViejo(int t, char* out, size_t n) {
  long long e = okEpoch[t]; if (e <= 0) { snprintf(out, n, "(dato anterior)"); return; }
  char h[16]; horaCorta(e - 5 * 3600, h, sizeof(h));
  long long a = time(nullptr);
  bool hoy = a > 1700000000 && (a - 5 * 3600) / 86400 == (e - 5 * 3600) / 86400;
  if (hoy) { snprintf(out, n, "(dato de las %s)", h); return; }
  time_t el = (time_t)(e - 5 * 3600); struct tm g; gmtime_r(&el, &g);
  snprintf(out, n, "(dato del %d/%02d, %s)", g.tm_mday, g.tm_mon + 1, h);
}
#define COPIA_VERSION 22      // 2.0.8: lectura de Agronet; 2.0.11: NASA (cambia la lista de descargas)
// 1.6: los titulares completos van en un archivo de LittleFS (/titulares.bin), no en la NVS, que es
// pequeña (20 KB). Cada uno: largo (1 byte) y el texto. Se escribe en un archivo temporal y luego se
// cambia de nombre, para no dejar una copia a medias si se va la luz.
bool fsListo = false;
uint32_t firmaTemas();
void cargarTitulares() {
  if (!fsListo || !LittleFS.exists("/titulares.bin")) return;
  File f = LittleFS.open("/titulares.bin", "r"); if (!f) return;
  uint32_t firma = 0; int64_t ep = 0; uint8_t n = 0;
  if (f.read((uint8_t*)&firma, 4) == 4 && f.read((uint8_t*)&ep, 8) == 8 && f.read(&n, 1) == 1 && firma == firmaTemas() && n == nTemas) {
    for (int i = 0; i < n; i++) {
      uint8_t L = 0; if (f.read(&L, 1) != 1) break;
      char b[256]; if (f.read((uint8_t*)b, L) != L) break; b[L] = 0;
      if (L && L < sizeof(temas[0].tit)) { memcpy(temas[i].tit, b, L + 1); okEpoch[D_TEMA0 + i] = ep; deCopia[D_TEMA0 + i] = true; }
    }
  }
  f.close();
}
void guardarTitulares() {        // con el candado de datos: unos milisegundos sin armar mensajes
  if (!fsListo) return;
  File f = LittleFS.open("/titulares.tmp", "w"); if (!f) return;
  uint32_t firma = firmaTemas(); long long a = time(nullptr); int64_t ep = a > 1700000000 ? a : 0; uint8_t n = (uint8_t)nTemas;
  f.write((const uint8_t*)&firma, 4); f.write((const uint8_t*)&ep, 8); f.write(&n, 1);
  BLOQUEAR_DATOS;
  for (int i = 0; i < nTemas; i++) { uint8_t L = (uint8_t)strnlen(temas[i].tit, sizeof(temas[0].tit) - 1); f.write(&L, 1); f.write((const uint8_t*)temas[i].tit, L); }
  f.close();
  LittleFS.remove("/titulares.bin"); LittleFS.rename("/titulares.tmp", "/titulares.bin");
}
struct CopiaCot { float precio, var; long long t; };
struct CopiaDiv { float cop, var, er; long long t; };
struct CopiaMatriz {
  uint16_t version; uint32_t firma; long long okEpoch[D_COT0 + MAX_COTIZ + MAX_DIV];
  float trm, trmVar, dolarMerc, dolarAnt, dolarVar; long long dolarT;
  CopiaDiv div[MAX_DIV]; CopiaCot cot[MAX_COTIZ];
  float criptoUsd[N_CRIPTO], criptoVar[N_CRIPTO];
  float tasaBrOf, tasaBrOfAnt, usuraOf, ibcOf, libOf, cdtOf; bool libEsPopular; char usuraOfMes[6];
  float temp, humedad, lluviaProb, presion, prob3[3], lluvia5, tMax, tMin, sensacion, viento, uv, lluviaProxHora, lluviaAyer;
  int codCielo, solSaleMin, solPoneMin; char amanecer[8], atardecer[8]; HoraPron pronH[N_HORAS];
  struct { float temp, tmax, tmin, prob; int cod; bool dia; } ciudad[N_CIUDADES_TOTAL];
  Extremo pleamar, bajamar; bool hayPleamar, hayBajamar;
  Sismo sismo; bool haySismo, sismoOficial;
  char f1txt[90]; long long f1fecha;
  Sismo sismosHoy[SISMOS_MAX]; int nSismosHoy; float lluviaHoyMm;                // 2.0
  struct { float ola, fondo, periodo, olaMax, fondoMax; } mar[7];
};
// Firma de las listas: si cambian (otro programa con otras monedas o acciones), la copia no se usa
uint32_t firmaCopia() {
  uint32_t h = 2166136261u;
  auto mezclar = [&](const char* t) { for (const char* c = t; *c; c++) { h ^= (uint8_t)*c; h *= 16777619u; } h ^= '|'; h *= 16777619u; };
  for (int i = 0; i < N_COTIZ; i++) mezclar(cotiz[i].sim);
  for (int i = 0; i < N_DIV; i++) mezclar(divs[i].sim);
  return h ^ (uint32_t)(N_COTIZ * 131 + N_DIV * 7 + N_CRIPTO + N_CIUDADES_TOTAL * 1009 + N_MAR * 65537);
}
uint32_t firmaTemas() { uint32_t h = 2166136261u; for (int i = 0; i < nTemas; i++) for (const char* c = temas[i].nombre; *c; c++) { h ^= (uint8_t)*c; h *= 16777619u; } return h ^ nTemas; }
long long copiaGuardada = 0;     // hora de la copia que se cargó al encender (0 = ninguna)
// 2.0.19: la copia va en /copia.bin (LittleFS). Si todavía está en la NVS (versiones anteriores), se lee
// de allí una vez y se borra de la NVS para dejarle espacio a los ajustes.
static bool leerCopiaArchivo(void* c, size_t n) {
  if (!fsListo || !LittleFS.exists("/copia.bin")) return false;
  File f = LittleFS.open("/copia.bin", "r"); if (!f) return false;
  bool ok = f.read((uint8_t*)c, n) == n; f.close(); return ok;
}
static CopiaMatriz copiaRam;   // 2.0.46: una sola para leer y guardar (antes dos de 3,3 KB)
void cargarCopia() {
  CopiaMatriz& c = copiaRam;
  bool ok = leerCopiaArchivo(&c, sizeof(c));
  { Preferences p; if (p.begin("copia", false)) {                 // lo viejo de la NVS
      if (!ok && p.getBytesLength("datos") == sizeof(c)) ok = p.getBytes("datos", &c, sizeof(c)) == sizeof(c);
      if (p.getBytesLength("datos") || p.getBytesLength("titul")) { p.clear(); Serial.println("[Copia] se borró la copia vieja de la NVS"); }
      p.end(); } }
  ok = ok && c.version == COPIA_VERSION && c.firma == firmaCopia();
  if (ok) {
    for (int t = 0; t < D_COT0 + MAX_COTIZ + MAX_DIV && t < D_TOTAL; t++) { okEpoch[t] = c.okEpoch[t]; deCopia[t] = c.okEpoch[t] > 0; }
    trm = c.trm; trmVar = c.trmVar; dolarMerc = c.dolarMerc; dolarAnt = c.dolarAnt; dolarVar = c.dolarVar; dolarT = c.dolarT;
    for (int i = 0; i < N_DIV; i++) { divs[i].cop = c.div[i].cop; divs[i].var = c.div[i].var; divs[i].er = c.div[i].er; divs[i].t = c.div[i].t; }
    eurCop = divs[0].er;
    for (int i = 0; i < N_COTIZ; i++) { cotiz[i].precio = c.cot[i].precio; cotiz[i].var = c.cot[i].var; cotiz[i].t = c.cot[i].t; }
    for (int i = 0; i < N_CRIPTO; i++) { criptoUsd[i] = c.criptoUsd[i]; criptoVar[i] = c.criptoVar[i]; }
    tasaBrOf = c.tasaBrOf; tasaBrOfAnt = c.tasaBrOfAnt; usuraOf = c.usuraOf; ibcOf = c.ibcOf; libOf = c.libOf; cdtOf = c.cdtOf;
    libEsPopular = c.libEsPopular; memcpy(usuraOfMes, c.usuraOfMes, sizeof(usuraOfMes));
    temp = c.temp; humedad = c.humedad; lluviaProb = c.lluviaProb; presion = c.presion; memcpy(prob3, c.prob3, sizeof(prob3));
    lluvia5 = c.lluvia5; tMax = c.tMax; tMin = c.tMin; sensacion = c.sensacion; viento = c.viento; uv = c.uv;
    lluviaProxHora = c.lluviaProxHora; lluviaAyer = c.lluviaAyer; codCielo = c.codCielo; solSaleMin = c.solSaleMin; solPoneMin = c.solPoneMin;
    memcpy(amanecer, c.amanecer, sizeof(amanecer)); memcpy(atardecer, c.atardecer, sizeof(atardecer));
    for (int i = 0; i < N_HORAS; i++) pronH[i] = c.pronH[i];
    for (int i = 0; i < N_CIUDADES_TOTAL; i++) { Ciudad& x = ciudades[i]; x.temp = c.ciudad[i].temp; x.tmax = c.ciudad[i].tmax; x.tmin = c.ciudad[i].tmin;
                                           x.prob = c.ciudad[i].prob; x.cod = c.ciudad[i].cod; x.dia = c.ciudad[i].dia; }
    pleamar = c.pleamar; bajamar = c.bajamar; hayPleamar = c.hayPleamar; hayBajamar = c.hayBajamar;
    ultimoSismo = c.sismo; haySismo = c.haySismo; sismoOficial = c.sismoOficial;
    ultimoSismo.rumbo = puntoCardinal(rumboGrados(LATITUD, LONGITUD, ultimoSismo.lat, ultimoSismo.lon));   // no se guarda el puntero
    memcpy(f1txt, c.f1txt, sizeof(f1txt)); f1fecha = c.f1fecha;
    nSismosHoy = c.nSismosHoy < 0 || c.nSismosHoy > SISMOS_MAX ? 0 : c.nSismosHoy;   // 2.0
    for (int i = 0; i < nSismosHoy; i++) { sismosHoy[i] = c.sismosHoy[i]; sismosHoy[i].rumbo = puntoCardinal(rumboGrados(LATITUD, LONGITUD, sismosHoy[i].lat, sismosHoy[i].lon)); }
    lluviaHoyMm = c.lluviaHoyMm;
    for (int i = 0; i < N_MAR && i < 7; i++) { PuntoMar& m = puntosMar[i]; m.ola = c.mar[i].ola; m.fondo = c.mar[i].fondo; m.periodo = c.mar[i].periodo; m.olaMax = c.mar[i].olaMax; m.fondoMax = c.mar[i].fondoMax; }
    long long mas = 0; for (int t = 0; t < D_COT0; t++) if (c.okEpoch[t] > mas) mas = c.okEpoch[t];
    copiaGuardada = mas;
    Serial.println("[Copia] datos anteriores cargados");
  }
  cargarTitulares();                                 // 1.6: los titulares, de la memoria de archivos
}

void guardarCopia(bool conTitulares) {
  CopiaMatriz& c = copiaRam;
  {
  BLOQUEAR_DATOS;                                    // 1.4: se copia en RAM con candado y se escribe en la flash sin él
  memset((void*)&c, 0, sizeof(c));
  c.version = COPIA_VERSION; c.firma = firmaCopia();
  for (int t = 0; t < D_COT0 + MAX_COTIZ + MAX_DIV && t < D_TOTAL; t++) c.okEpoch[t] = okEpoch[t];
  c.trm = trm; c.trmVar = trmVar; c.dolarMerc = dolarMerc; c.dolarAnt = dolarAnt; c.dolarVar = dolarVar; c.dolarT = dolarT;
  for (int i = 0; i < N_DIV; i++) c.div[i] = {divs[i].cop, divs[i].var, divs[i].er, divs[i].t};
  for (int i = 0; i < N_COTIZ; i++) c.cot[i] = {cotiz[i].precio, cotiz[i].var, cotiz[i].t};
  for (int i = 0; i < N_CRIPTO; i++) { c.criptoUsd[i] = criptoUsd[i]; c.criptoVar[i] = criptoVar[i]; }
  c.tasaBrOf = tasaBrOf; c.tasaBrOfAnt = tasaBrOfAnt; c.usuraOf = usuraOf; c.ibcOf = ibcOf; c.libOf = libOf; c.cdtOf = cdtOf;
  c.libEsPopular = libEsPopular; memcpy(c.usuraOfMes, usuraOfMes, sizeof(usuraOfMes));
  c.temp = temp; c.humedad = humedad; c.lluviaProb = lluviaProb; c.presion = presion; memcpy(c.prob3, prob3, sizeof(prob3));
  c.lluvia5 = lluvia5; c.tMax = tMax; c.tMin = tMin; c.sensacion = sensacion; c.viento = viento; c.uv = uv;
  c.lluviaProxHora = lluviaProxHora; c.lluviaAyer = lluviaAyer; c.codCielo = codCielo; c.solSaleMin = solSaleMin; c.solPoneMin = solPoneMin;
  memcpy(c.amanecer, amanecer, sizeof(amanecer)); memcpy(c.atardecer, atardecer, sizeof(atardecer));
  for (int i = 0; i < N_HORAS; i++) c.pronH[i] = pronH[i];
  for (int i = 0; i < N_CIUDADES_TOTAL; i++) { const Ciudad& x = ciudades[i]; c.ciudad[i] = {x.temp, x.tmax, x.tmin, x.prob, x.cod, x.dia}; }
  c.pleamar = pleamar; c.bajamar = bajamar; c.hayPleamar = hayPleamar; c.hayBajamar = hayBajamar;
  c.sismo = ultimoSismo; c.sismo.rumbo = nullptr; c.haySismo = haySismo; c.sismoOficial = sismoOficial;
  memcpy(c.f1txt, f1txt, sizeof(f1txt)); c.f1fecha = f1fecha;
  c.nSismosHoy = nSismosHoy; for (int i = 0; i < nSismosHoy; i++) { c.sismosHoy[i] = sismosHoy[i]; c.sismosHoy[i].rumbo = nullptr; }   // 2.0
  c.lluviaHoyMm = lluviaHoyMm;
  for (int i = 0; i < N_MAR && i < 7; i++) { const PuntoMar& m = puntosMar[i]; c.mar[i] = {m.ola, m.fondo, m.periodo, m.olaMax, m.fondoMax}; }
  }
  if (!fsListo) return;                              // 2.0.19: en la memoria de archivos, no en la NVS
  { File f = LittleFS.open("/copia.tmp", "w"); if (!f) return;
    size_t n = f.write((const uint8_t*)&c, sizeof(c)); f.close();
    if (n != sizeof(c)) { LittleFS.remove("/copia.tmp"); return; }
    LittleFS.remove("/copia.bin"); LittleFS.rename("/copia.tmp", "/copia.bin"); }
  if (conTitulares) guardarTitulares();
  Serial.printf("[Copia] guardada (%u bytes%s)\n", (unsigned)sizeof(c), conTitulares ? " + titulares" : "");
}
// En el loop: la primera a los 3 minutos de encendida, luego cada 10 minutos lo que se está mostrando;
// los titulares cada 30 minutos. Solo si bajó algo nuevo desde la última copia (no reescribe lo mismo).
// Unas 150 escrituras al día de unos 2 KB: la memoria de la placa lo aguanta por muchos años.
void copiaSiToca() {
  static uint32_t ultima = 0, ultimaTit = 0; static bool primera = true;
  uint32_t ahora = millis();
  if (primera ? ahora < 180000UL : ahora - ultima < 600000UL) return;
  if (!okDesdeArranque) { ultima = ahora; primera = false; return; }
  bool tit = primera || ahora - ultimaTit >= 1800000UL;
  guardarCopia(tit);
  okDesdeArranque = false;
  ultima = ahora; primera = false; if (tit) ultimaTit = ahora;
}

// Baja UNA cosa, la más atrasada (entre mensaje y mensaje, para no frenar el texto)
bool descargarUna(float minimo = 1.0f) {
  if (WiFi.status() != WL_CONNECTED) return false;
  int elegida = -1; float peor = minimo; uint32_t ahora = millis();
  for (int t = 0; t < D_TOTAL; t++) {
    if (!activa(t)) continue;
    float atraso = hecho[t] ? (float)(ahora - ultimo[t]) / (cadaMin(t) * 60000.0f) : 99.0f;
    if (atraso > peor || (elegida < 0 && atraso >= peor)) { peor = atraso; elegida = t; }   // 1.4: en empate, el primero (clima y dólar antes)
  }
  if (elegida < 0) return false;
  bool ok = ejecutar(elegida);
  ultimo[elegida] = millis(); hecho[elegida] = true;
  if (!ok) ultimo[elegida] -= cadaMin(elegida) * 60000UL * 3 / 4;   // si falló, reintenta pronto
  return true;
}
// 1.1 (20-dic): al conectar, baja enseguida lo principal (clima, dólar, cacao, sismos, marea,
// divisas) para que la rueda arranque con datos y no se quede en la hora.
void cargaInicial() {
  // 1.3.1 / 1.4: lo principal queda "sin bajar" (máxima prioridad) y lo demás casi vencido; la tarea
  // de descargas lo baja de a uno mientras la matriz sigue mostrando la hora y lo que tenga.
  const int prim[] = {D_TSUNAMI, D_SISMO, D_CLIMA, D_CIUDADES, D_TRM, D_DOLAR, D_DIV0, D_DIV0 + 1, D_COT0 + COT_CACAO, D_COT0 + COT_BRENT, D_CRIPTO, D_EURO, D_MAREA, D_MAR, D_LLUVIA};
  bool esPrim[D_TOTAL] = {false};
  for (int t : prim) esPrim[t] = true;
  for (int t = 0; t < D_TOTAL; t++) if (!esPrim[t] && activa(t) && !hecho[t]) {
    hecho[t] = true; ultimo[t] = millis() - cadaMin(t) * 60000UL / 10 * 9;
  }
}
// 1.4: tarea de descargas. Corre aparte del loop: baja lo vencido de a uno, sin frenar el texto
// que corre ni la hora. Sin Wi-Fi espera y la matriz sigue rotando con lo que tiene.
uint32_t tConectada = 0;                          // cuándo quedó conectada (antes más abajo; 2.0.14 la usa aquí)
// ------------- 2.0.14/2.0.17: actualización por internet (OTA desde GitHub) -------------
// En AJ.urlAct va la carpeta PÚBLICA con los binarios (de fábrica la del repositorio proyectos-esp32,
// ver URL_ACTUALIZA_DEF en config.h). La tarea automática del repositorio (.github/workflows/matriz.yml)
// compila cada versión nueva y deja allí, igual que para el tablero:
//   version.txt                  solo el número, por ejemplo 2.0.18
//   manifiesto.txt               "MAX7219_8x32 <tamaño> <MD5 de 32 cifras>"
//   matriz_MAX7219_8x32.bin      el programa
// La placa lee version.txt; si es más nueva, busca su línea del manifiesto, baja el binario a la otra
// mitad de la memoria, comprueba tamaño y MD5 y solo entonces reinicia con la nueva. Si algo falla,
// sigue con la que tiene. La nueva arranca "a prueba" (ver confirmarVersion); si no logra quedar,
// vuelve la anterior y esa versión no se vuelve a instalar.
#define MATRIZ_ID "MAX7219_8x32"
volatile bool pedirActualiza = false;
String estadoActualiza = "Sin revisar todavía.";
char actualizandoA[16] = "";                      // el loop muestra el número mientras baja
static String leerCorto(const String& url, size_t maxLargo = 16) {
  WiFiClientSecure cli; HTTPClient http;
  if (!abrir(http, cli, url)) return String();
  String t = http.getString(); http.end(); t.trim();
  return t.length() > maxLargo ? String() : t;     // el archivo de versión es corto; otra cosa es un error
}
bool tocaActualizar() {
  if (pedirActualiza) return true;
  if (!AJ.autoAct || !AJ.urlAct.length() || !tConectada) return false;
  static uint32_t ultimaRevision = 0;              // 0 = todavía no ha revisado desde que encendió
  if (!ultimaRevision) {
    if (millis() - tConectada > ACT_MIN_TRAS_ARRANQUE * 60000UL) { ultimaRevision = millis() | 1; return true; }
    return false;
  }
  if (millis() - ultimaRevision > ACT_CADA_H * 3600000UL) { ultimaRevision = millis() | 1; return true; }
  return false;
}
// 2.0.45 (28-dic): memoria de la placa para actualizar (RAM libre, bloque mayor, programa y espacio de la versión nueva)
String memoriaTxt() {
  const esp_partition_t* sig = esp_ota_get_next_update_partition(nullptr);
  char b[240]; snprintf(b, sizeof b, "RAM libre %u KB (bloque mayor %u KB; la más baja desde que encendió %u KB); programa %u KB; espacio para la versión nueva %u KB",
    (unsigned)(ESP.getFreeHeap() / 1024), (unsigned)(ESP.getMaxAllocHeap() / 1024), (unsigned)(ESP.getMinFreeHeap() / 1024), (unsigned)(ESP.getSketchSize() / 1024), (unsigned)(sig ? sig->size / 1024 : 0));
  return String(b);
}
bool instalarLimpio = false;   // 2.0.45: arrancó solo para instalar, con la RAM despejada (antes de bajar datos)
static void marcarFalloOta() { Preferences p; p.begin("ota", false); p.putUInt("fallos", p.getUInt("fallos", 0) + 1); p.end(); }
void buscarActualizacion() {
  bool busquedaManual = pedirActualiza;
  pedirActualiza = false;
  if (!AJ.urlAct.length()) { estadoActualiza = "Falta la carpeta de descargas de GitHub en Ajustes."; return; }
  String base = AJ.urlAct; if (!base.endsWith("/")) base += "/";
  estadoActualiza = "Buscando versión nueva en GitHub...";   // 2.0.31: que se sepa que está en eso
  String v = leerCorto(base + ACT_ARCHIVO_VERSION);
  if (!versionValida(v.c_str())) { estadoActualiza = "No se pudo leer " ACT_ARCHIVO_VERSION " en GitHub."; return; }
  if (compararVersion(v.c_str(), VERSION) <= 0) { estadoActualiza = "Ya tiene la última versión (" VERSION ")."; return; }
  { Preferences p; p.begin("ota", true); String malo = p.getString("malo", ""); p.end();   // 2.0.45: pedida a mano (BOOT o el botón), se vuelve a intentar
    if (malo == v && !busquedaManual) { estadoActualiza = "La " + v + " no logró funcionar en esta placa; con el botón Buscar versión nueva ahora (o BOOT 4 s) se intenta otra vez."; return; } }
  String man = leerCorto(base + ACT_ARCHIVO_MANIFIESTO, 2048);
  long tam = 0; char md5[40], nucleo[16] = "";
  if (!man.length() || !buscarEnManifiesto(man.c_str(), MATRIZ_ID, &tam, md5, sizeof md5, nucleo, sizeof nucleo)) { estadoActualiza = "La " + v + " no trae binario para la matriz."; return; }
  if (strcmp(nucleo, NUCLEO_PLACA)) {              // 2.0.23: otro núcleo: no se instala
    estadoActualiza = "La " + v + " fue compilada con " + (nucleo[0] ? String("el núcleo ") + nucleo : String("un núcleo que no dice")) + " y esta usa el " NUCLEO_PLACA ": no se instala (protege los ajustes).";
    Serial.printf("[Actualización] %s\n", estadoActualiza.c_str()); return; }
  if (!respaldarAjustes() && redesConfiguradas()) { estadoActualiza = "No se pudo guardar la copia de los ajustes; no se instaló la " + v + "."; return; }   // 2.0.23
  { const esp_partition_t* sig = esp_ota_get_next_update_partition(nullptr);   // 2.0.45: ¿hay dónde ponerla y cabe?
    if (!sig) { estadoActualiza = "Esta placa no tiene espacio para una segunda versión: se cargó por cable con otro esquema de partición. Hay que cargarla una vez por cable con Minimal SPIFFS."; return; }
    if ((uint32_t)tam > sig->size) { estadoActualiza = "La " + v + " (" + String(tam / 1024) + " KB) no cabe en el espacio para la versión nueva (" + String((unsigned)(sig->size / 1024)) + " KB). Hay que cargarla una vez por cable con Minimal SPIFFS."; return; } }
  // 2.0.45 (28-dic, la matriz decía que no podía): poca RAM libre, o ya falló una vez: reinicia y la instala
  // apenas se conecte, antes de bajar los datos, con la memoria despejada.
  { Preferences p; p.begin("ota", true); uint32_t fallos = p.getUInt("fallos", 0); p.end();
    if (!instalarLimpio && (fallos > 0 || ESP.getMaxAllocHeap() < OTA_BLOQUE_MIN || ESP.getFreeHeap() < OTA_RAM_MIN)) {
      Preferences w; w.begin("ota", false); w.putString("pend", v); w.end();
      estadoActualiza = "Reiniciando para instalar la " + v + " con la memoria despejada...";
      Serial.printf("[Actualización] %s; %s\n", estadoActualiza.c_str(), memoriaTxt().c_str());
      delay(2500); ESP.restart(); return; } }
  Serial.printf("[Actualización] %s -> %s, %ld bytes\n", VERSION, v.c_str(), tam);
  snprintf(actualizandoA, sizeof(actualizandoA), "%s", v.c_str());
  estadoActualiza = "Bajando la " + v + " (1,5 MB; con señal débil puede tardar unos minutos)...";   // 2.0.31
  delay(1500);                                     // que el loop alcance a mostrarlo
  WiFiClientSecure cli; HTTPClient http;
  if (!abrir(http, cli, base + ACT_ARCHIVO_BIN)) { actualizandoA[0] = 0; marcarFalloOta(); estadoActualiza = "No se pudo bajar el binario de la " + v + " (" + memoriaTxt() + ")."; return; }
  int largo = http.getSize();
  if (largo > 0 && largo != tam) { http.end(); actualizandoA[0] = 0; estadoActualiza = "El binario de la " + v + " no tiene el tamaño anunciado; no se instaló."; return; }
  if (Update.isRunning()) Update.abort();          // 2.0.45: una instalación anterior a medias no deja empezar
  if (!Update.begin(tam)) { http.end(); actualizandoA[0] = 0; marcarFalloOta();
    String e = Update.errorString(); if (e == "No Error") e = "faltó memoria RAM";   // el búfer de 4 KB no se pudo reservar
    estadoActualiza = "No se pudo empezar a instalar la " + v + ": " + e + " (" + memoriaTxt() + "). La próxima vez reinicia antes para tener la memoria despejada."; return; }
  Update.setMD5(md5);                              // Update.end() compara el MD5 de lo escrito
  size_t escritos = Update.writeStream(http.getStream());
  http.end();
  if ((long)escritos != tam) { Update.abort(); actualizandoA[0] = 0; marcarFalloOta(); estadoActualiza = "Se cortó la descarga de la " + v + "; sigue la " VERSION "."; return; }
  { esp_app_desc_t nueva; const esp_partition_t* sig = esp_ota_get_next_update_partition(nullptr);   // 2.0.23: mismo ESP-IDF
    const char* idfCorre = esp_app_get_description()->idf_ver;
    if (!sig || esp_ota_get_partition_description(sig, &nueva) != ESP_OK || strcmp(nueva.idf_ver, idfCorre)) {
      Update.abort(); actualizandoA[0] = 0;
      estadoActualiza = "La " + v + " trae otro ESP-IDF (" + String(sig ? nueva.idf_ver : "?") + "; esta, " + idfCorre + "): no se instala (protege los ajustes).";
      Serial.printf("[Actualización] %s\n", estadoActualiza.c_str()); return; } }
  if (!Update.end()) { String e = Update.errorString(); Update.abort(); actualizandoA[0] = 0; marcarFalloOta(); estadoActualiza = "La " + v + " llegó dañada (" + e + "); sigue la " VERSION "."; return; }   // 2.0.45: abort, para que la próxima pueda empezar
  { Preferences p; p.begin("ota", false); p.putString("intento", v); p.remove("fallos"); p.end(); }
  estadoActualiza = "Instalada la " + v + ". Reiniciando...";
  Serial.println("[Actualización] instalada y verificada; reinicio");
  delay(500); ESP.restart();
}
// 2.0.24 (26-dic): historial de arranques, para entender la próxima vez qué pasó si una placa amanece sin
// ajustes. Cada arranque deja una línea en /arranques.txt (2.0.46: quedan las últimas 5 actualizaciones y el arranque más reciente): número de arranque, versión,
// núcleo y ESP-IDF, por qué se reinició, cuántas redes había en la memoria de ajustes y cuántos lugares
// libres le quedan, si hubo que formatear la memoria de archivos y si se restauró la copia de los ajustes.
bool fsFormateada = false; String ultimoArranque; bool historialGuardado = false;   // 2.0.30: ¿se pudo escribir la línea de este arranque?
static const char* motivoTxt(int m) {
  switch (m) { case ESP_RST_POWERON: return "encendido"; case ESP_RST_SW: return "reinicio del programa"; case ESP_RST_PANIC: return "falla del programa";
    case ESP_RST_INT_WDT: case ESP_RST_TASK_WDT: case ESP_RST_WDT: return "se colgó (perro guardián)"; case ESP_RST_BROWNOUT: return "bajón de voltaje";
    case ESP_RST_EXT: return "botón de reinicio"; default: return "otro"; }
}
void anotarArranque() {
  int redes = 0; size_t libres = 0; uint32_t n = 0;
  { Preferences q; q.begin("matriz", true); for (int i = 0; i < 4; i++) { char k[8]; snprintf(k, sizeof k, "ssid%d", i); if (q.getString(k, "").length()) redes++; } libres = q.freeEntries(); q.end(); }
  { Preferences q; q.begin("diag", false); n = q.getUInt("arranques", 0) + 1; q.putUInt("arranques", n); q.end(); }
  char cop[40]; if (respaldoRecuperado) snprintf(cop, sizeof cop, "RESTAURADA (%d ajustes)", respaldoDatos); else snprintf(cop, sizeof cop, "no hizo falta");
  char l[240]; snprintf(l, sizeof l, "#%lu v%s núcleo %s ESP-IDF %s | %s | redes en memoria: %d, lugares libres: %u | archivos: %s | copia: %s",
    (unsigned long)n, VERSION, NUCLEO_PLACA, esp_app_get_description()->idf_ver, motivoTxt((int)esp_reset_reason()), redes, (unsigned)libres,
    fsFormateada ? "SE FORMATEÓ" : "bien", cop);
  String linea = l;
  // 2.0.30 (26-dic): tras la 2.0.29 por GitHub el historial no mostró los arranques nuevos; ahora cada línea
  // dice cuánto ocupa la memoria de archivos, y si no se puede guardar, la página lo avisa (la línea queda en RAM)
  if (fsListo) { char m[60]; snprintf(m, sizeof m, " | memoria de archivos: %u de %u KB", (unsigned)(LittleFS.usedBytes() / 1024), (unsigned)(LittleFS.totalBytes() / 1024)); linea += m; }
  ultimoArranque = linea; Serial.printf("[Arranque] %s\n", linea.c_str());
  historialGuardado = false;
  if (!fsListo) return;
  String t = leerArchivoTexto("/arranques.txt") + linea + "\n";
  int lineas = 0; for (unsigned i = 0; i < t.length(); i++) if (t.charAt(i) == '\n') lineas++;
  while (lineas > 20) { int f = t.indexOf('\n'); t = t.substring(f + 1); lineas--; }
  t = String(recortarHistorial(std::string(t.c_str()), HIST_ACTUALIZACIONES).c_str());   // 2.0.46: las últimas 5 actualizaciones y el arranque más reciente
  File f = LittleFS.open("/arranques.txt", "w");
  if (f) { historialGuardado = f.write((const uint8_t*)t.c_str(), t.length()) == t.length(); f.close(); }
  if (historialGuardado) historialGuardado = leerArchivoTexto("/arranques.txt").endsWith((linea + "\n").c_str());   // se lee de vuelta
  if (!historialGuardado) {                         // no cupo: se dejan solo las líneas más nuevas que quepan en 480 bytes
    while (t.length() > 480 && t.indexOf('\n') >= 0 && t.indexOf('\n') < (int)t.length() - 1) t = t.substring(t.indexOf('\n') + 1);
    LittleFS.remove("/arranques.txt");
    File g = LittleFS.open("/arranques.txt", "w");
    if (g) { historialGuardado = g.write((const uint8_t*)t.c_str(), t.length()) == t.length(); g.close(); }
  }
}
// 2.0.30: lista de archivos de la memoria de la matriz con su tamaño (para ver qué la llena)
String listaArchivos() {
  String o; if (!fsListo) return o;
  File d = LittleFS.open("/", "r"); if (!d) return o;
  for (File f = d.openNextFile(); f; f = d.openNextFile()) { o += f.name(); o += ": "; o += String((unsigned)f.size()); o += " bytes\n"; }
  char m[80]; snprintf(m, sizeof m, "En uso: %u de %u bytes", (unsigned)LittleFS.usedBytes(), (unsigned)LittleFS.totalBytes()); o += m;
  return o;
}
// Al encender: si se intentó instalar una versión y la que corre es otra, esa versión falló y volvió la anterior
void revisarIntento() {
  Preferences p; p.begin("ota", false); String intento = p.getString("intento", "");
  if (intento.length() && intento != VERSION) {
    p.putString("malo", intento); p.putString("intento", "");
    estadoActualiza = "La " + intento + " no logró funcionar: volvió sola a la " VERSION " y no se instalará de nuevo.";
  }
  p.end();
}
// Prueba de la versión nueva: el núcleo deja la imagen "por verificar" (verifyRollbackLater, en config.h).
// Si en ACT_PRUEBA_MIN minutos se conecta y funciona 3, queda; si no, o si se reinicia antes, vuelve la anterior.
bool versionRevisada = false;   // 2.0.45: global (antes static) para poder probarla
void confirmarVersion() {
  bool& listo = versionRevisada; if (listo) return;
  const esp_partition_t* corre = esp_ota_get_running_partition(); esp_ota_img_states_t edo;
  if (!corre || esp_ota_get_state_partition(corre, &edo) != ESP_OK || edo != ESP_OTA_IMG_PENDING_VERIFY) { listo = true; return; }
  if (tConectada && millis() - tConectada > 3 * 60000UL) {
    esp_ota_mark_app_valid_cancel_rollback(); listo = true;
    { Preferences p; p.begin("ota", false); p.putString("intento", ""); p.end(); }
    char t[120]; snprintf(t, sizeof(t), "Versión %s instalada por internet", VERSION); nuevoAviso(t, false, SON_WIFI);
  } else if (millis() > ACT_PRUEBA_MIN * 60000UL) {
    // 2.0.45 (28-dic): si en estos minutos no apareció ninguna de sus redes, la culpa es de la señal (la matriz
    // estaba afuera, sin cobertura), no de la versión: se queda. Solo vuelve la anterior si veía sus redes y no
    // logró entrar, o si perdió las redes guardadas.
    if (redesConfiguradas() && !vioRedGuardada) {
      esp_ota_mark_app_valid_cancel_rollback(); listo = true;
      { Preferences p; p.begin("ota", false); p.putString("intento", ""); p.end(); }
      char t[140]; snprintf(t, sizeof(t), "Versión %s instalada (sin señal de Wi-Fi a la vista: se queda)", VERSION); nuevoAviso(t, false, SON_NADA);
      return; }
    Serial.println("[Actualización] la versión nueva no logró funcionar: vuelve la anterior");
    esp_ota_mark_app_invalid_rollback_and_reboot();
  }
}
// 2.0.20: /redes.json, como el tablero: qué redes tiene la matriz y si quedaron guardadas en la memoria
// (nunca manda las claves; solo si tiene una). Lo lee el programa de la Mac después de Guardar.
void paginaRedes() {
  auto jtxt = [](const String& v) { String o = "\""; for (unsigned i = 0; i < v.length(); i++) { char ch = v.charAt(i);
      if (ch == '"' || ch == '\\') { o += '\\'; o += ch; } else if ((uint8_t)ch < 0x20) { char e[8]; snprintf(e, sizeof(e), "\\u%04x", (uint8_t)ch); o += e; } else o += ch; }
    return o + "\""; };
  String t = String("{\"version\":\"") + VERSION + "\",\"placa\":\"matriz\",\"redes\":[";
  Preferences q; q.begin("matriz", true); bool primera = true;
  for (int i = 0; i < 4; i++) {
    char k1[8], k2[8]; snprintf(k1, 8, "ssid%d", i); snprintf(k2, 8, "clave%d", i);
    String nv = q.getString(k1, "\x01"); bool enNvs = nv != "\x01";
    String nombre = enNvs ? nv : AJ.ssid[i]; if (!nombre.length()) continue;
    bool guardada = enNvs && nv == AJ.ssid[i], conClave = (enNvs ? q.getString(k2, "") : AJ.clave[i]).length() > 0;
    if (!primera) t += ","; primera = false;
    t += String("{\"nombre\":") + jtxt(nombre) + ",\"guardada\":" + (guardada ? "true" : "false") + ",\"con_clave\":" + (conClave ? "true" : "false") + "}";
  }
  q.end();
  t += "]}";
  servidor.send(200, "application/json; charset=utf-8", t);
}
// 2.0.21 (pedido suyo: no volver a escribir lo mismo en cada placa): el archivo «ajustes_placas.txt», el
// mismo de los tableros, con líneas nombre=valor. Se sube desde Ajustes (botón) o lo manda el programa de
// la Mac (POST /cargar-ajustes, campo «archivo»; con «json=1» responde en JSON; con «reiniciar=1» se
// reinicia si todo quedó). Las líneas vacías, las que empiezan con # y los valores vacíos no cambian nada.
// red1..red4 y clave1..clave4: las redes. hijo, mascota y mama: los nombres de los retos ({nino}, {perro},
// {cocina}); apellido: el saludo («familia Cortés...»). Los que empiezan con matriz_ son solo para la matriz
// (matriz_saludo, matriz_cocina, matriz_hijo, matriz_mascota) y mandan sobre los generales. Los nombres
// del tablero que la matriz no usa (recordatorio, nombre_placa, red_propia) se pasan por alto.
struct ClaveArchivoM { const char* nombre; const char* clave; };
static const ClaveArchivoM CLAVES_ARCHIVO_M[] = {
  {"red1", "ssid0"}, {"clave1", "clave0"}, {"red2", "ssid1"}, {"clave2", "clave1"},
  {"red3", "ssid2"}, {"clave3", "clave2"}, {"red4", "ssid3"}, {"clave4", "clave3"},
  {"apellido", "nsalu"}, {"hijo", "nnino"}, {"mama", "ncoci"}, {"mascota", "nperr"},
  {"matriz_saludo", "nsalu"}, {"matriz_hijo", "nnino"}, {"matriz_cocina", "ncoci"}, {"matriz_mascota", "nperr"}};
// Devuelve cuántos datos quedaron guardados (leídos de vuelta); anota los que no y los nombres que no conoce.
int cargarAjustesTexto(const String& txt, String& noGuardados, String& desconocidos, int& fallos) {
  // Primero se leen todas las líneas; los matriz_ van al final para que manden sobre los generales
  String k2[24], v2[24]; int n2 = 0;
  for (int ronda = 0; ronda < 2; ronda++) {
    int i = 0;
    while (i < (int)txt.length()) {
      int f = txt.indexOf('\n', i); if (f < 0) f = txt.length();
      String l = txt.substring(i, f); i = f + 1;
      l.replace("\r", ""); l.trim();
      if (!l.length() || l.charAt(0) == '#') continue;
      int e = l.indexOf('='); if (e <= 0) continue;
      String k = l.substring(0, e), v = l.substring(e + 1); k.trim(); k.toLowerCase(); v.trim();
      if (k.startsWith("\xEF\xBB\xBF")) k = k.substring(3);   // marca BOM de algunos editores
      bool propia = k.startsWith("matriz_");
      if (propia != (ronda == 1)) continue;
      bool conocida = false;
      for (const ClaveArchivoM& c : CLAVES_ARCHIVO_M) if (k == c.nombre) conocida = true;
      if (!conocida) {
        if (ronda == 0 && (k == "recordatorio" || k == "nombre_placa" || k == "red_propia")) continue;   // del tablero
        if (desconocidos.length()) desconocidos += ", "; desconocidos += k; continue;
      }
      if (!v.length()) continue;                    // vacío: no cambia
      if (k == "apellido" && !v.startsWith("familia")) v = "familia " + v;
      if (n2 < 24) { k2[n2] = k; v2[n2] = v; n2++; }
    }
  }
  int n = 0; fallos = 0;
  Preferences p; p.begin("matriz", false);
  for (int j = 0; j < n2; j++) {
    const char* clave = nullptr;
    for (const ClaveArchivoM& c : CLAVES_ARCHIVO_M) if (k2[j] == c.nombre) clave = c.clave;
    bool bien = false;
    for (int intento = 0; intento < 2 && !bien; intento++) { p.putString(clave, v2[j]); bien = p.getString(clave, "\x01") == v2[j]; }
    if (bien) n++; else { fallos++; if (noGuardados.length()) noGuardados += ", "; noGuardados += k2[j]; }
  }
  // Las redes del archivo mandan: las de config.h ya no se vuelven a copiar encima
  if (n2 && !fallos) {
    const char* s[4] = {WIFI_SSID1, WIFI_SSID2, WIFI_SSID3, WIFI_SSID4};
    const char* c[4] = {WIFI_CLAVE1, WIFI_CLAVE2, WIFI_CLAVE3, WIFI_CLAVE4};
    p.putUInt("redcfg2", huellaRedes(s, c));
  }
  p.end();
  return n;
}
void paginaCargarAjustes() {
  if (AJ.webClave.length() && servidor.arg("wc") != AJ.webClave) { servidor.send(403, "text/plain", "Clave equivocada"); return; }
  auto jtxt = [](const String& v) { String o = "\""; for (unsigned i = 0; i < v.length(); i++) { char ch = v.charAt(i);
      if (ch == '"' || ch == '\\') { o += '\\'; o += ch; } else if ((uint8_t)ch < 0x20) { char e[8]; snprintf(e, sizeof(e), "\\u%04x", (uint8_t)ch); o += e; } else o += ch; }
    return o + "\""; };
  auto htxt = [](const String& v) { String o = v; o.replace("&", "&amp;"); o.replace("<", "&lt;"); o.replace(">", "&gt;"); return o; };
  String noG, desc; int fallos = 0;
  int n = cargarAjustesTexto(servidor.arg("archivo"), noG, desc, fallos);
  bool json = servidor.hasArg("json");
  String redes;
  { Preferences q; q.begin("matriz", true);
    for (int i = 0; i < 4; i++) { char k1[8], k2[8]; snprintf(k1, 8, "ssid%d", i); snprintf(k2, 8, "clave%d", i);
      String nm = q.getString(k1, ""); if (!nm.length()) continue; bool c = q.getString(k2, "").length() > 0;
      if (json) { if (redes.length()) redes += ","; redes += jtxt(nm); }
      else redes += "<li>" + htxt(nm) + (c ? " (con clave)" : " (sin clave)") + "</li>"; }
    q.end(); }
  bool reiniciar = servidor.hasArg("reiniciar") && !fallos && n > 0;
  if (json) {
    servidor.send(200, "application/json; charset=utf-8", String("{\"version\":\"") + VERSION + "\",\"placa\":\"matriz\",\"guardados\":" + n + ",\"fallos\":" + fallos +
      ",\"no_guardados\":" + jtxt(noG) + ",\"desconocidos\":" + jtxt(desc) + ",\"redes\":[" + redes + "],\"reinicia\":" + (reiniciar ? "true" : "false") + "}");
  } else {
    String h = "<meta charset='utf-8'><meta name='viewport' content='width=device-width'>" CSS_AJ "<body>";   // 2.0.26: fondo oscuro
    if (fallos) h += "<h1>No se guardó todo</h1><p>No se guardaron: " + htxt(noG) + ". Apague y prenda la matriz y cárguelo otra vez.</p>";
    else if (!n) h += "<h1>No había nada que guardar</h1><p>El archivo no trae datos (¿quedaron vacíos?).</p>";
    else h += "<h1>Ajustes cargados</h1><p>Se guardaron " + String(n) + " datos." + (reiniciar ? " La matriz se reinicia en 2 segundos." : "") + "</p>";
    if (redes.length()) h += "<p>Redes guardadas en la matriz (leídas de la memoria):</p><ul>" + redes + "</ul>";
    if (desc.length()) h += "<p><small>Nombres que la matriz no usa: " + htxt(desc) + ".</small></p>";
    h += "<p><a href='/'>Volver a Ajustes</a></p>";
    servidor.send(200, "text/html; charset=utf-8", h);
  }
  Serial.printf("[Ajustes] archivo: %d guardados, %d fallos\n", n, fallos);
  if (n) respaldarAjustes();                       // 2.0.22
  if (reiniciar) { delay(2000); ESP.restart(); }
}
void paginaActualizar() {
  pedirActualiza = true;
  servidor.send(200, "text/html; charset=utf-8", "<meta charset='utf-8'>" CSS_AJ "<meta http-equiv='refresh' content='20;url=/'>"
                "Buscando versión nueva en GitHub... Si hay una, la matriz la baja y se reinicia sola.");
}

void tareaDescargas(void*) {
  bool preparada = false;
  for (;;) {
    if (WiFi.status() == WL_CONNECTED) {
      if (instalarLimpio) {                          // 2.0.45: primero la versión nueva, con la RAM despejada
        estadoActualiza = "Instalando la versión nueva con la memoria despejada..."; pedirActualiza = true; buscarActualizacion();
        instalarLimpio = false; { Preferences p; p.begin("ota", false); p.remove("fallos"); p.end(); } }   // si falla otra vez, no se repite el reinicio
      if (!preparada) { preparada = true; cargaInicial(); }
      if (tocaActualizar()) buscarActualizacion();   // 2.0.14
      delay(descargarUna() ? 50 : 1000);
    } else delay(1000);
  }
}

// ----------------------------- mensajes -----------------------------
// 1.3: formato de la hora de esta vez. Si "alternar" está marcado (de fábrica), cambia cada vez
// que sale la hora: 12 horas (5:33 pm) y luego 24 horas (17:33).
bool formato12 = true;
bool deNoche() {
  time_t a = time(nullptr); if (a < 1700000000) return false;
  struct tm t; localtime_r(&a, &t); return enSilencio(t.tm_hour * 60 + t.tm_min, AJ.silDesde, AJ.silHasta);
}
// 1.3: brillo bajo desde la hora de atenuar (9 pm) hasta el final de la noche
bool atenuada() { int m = minutoDelDia(); return deNoche() || (m >= 0 && enSilencio(m, AJ.atenDesde, AJ.silHasta)); }
// "21:30" o "21" -> minutos del día; texto -> "21:30"
int leerHoraMin(const String& v, int def) {
  String t = v; t.trim(); if (!t.length()) return def;
  int c = t.indexOf(':'); int h = (c < 0 ? t : t.substring(0, c)).toInt(), m = c < 0 ? 0 : t.substring(c + 1).toInt();
  if (h < 0 || h > 23 || m < 0 || m > 59) return def;
  return h * 60 + m;
}
String horaMinTxt(int m) { char b[16]; snprintf(b, sizeof(b), "%d:%02d", m / 60, m % 60); return String(b); }
// 2.0.4: él vio que a veces a la hora le faltaba la primera columna (el piquito del 1). Si la hora
// llega a una columna del borde, los dos puntos pasan a la versión angosta (0x0E) para dejar margen.
void angostar(char* t) {
  int w = PANT.anchoTexto(t), c = PANT.columnas();
  if (w + 1 < c || w - 1 > c) return;              // cabe con margen, o igual va a pasar corriendo
  for (char* q = t; *q; q++) if (*q == ':') *q = '\x0E';
}
void textoHora(char* out, size_t n) {
  time_t a = time(nullptr);
  if (a < 1700000000) { snprintf(out, n, "Sin hora"); return; }   // 2.0.2: antes "--:--"
  struct tm t; localtime_r(&a, &t);
  if (!formato12) { snprintf(out, n, "%d:%02d", t.tm_hour, t.tm_min); angostar(out); return; }
  // 1.2: 12 horas. Si cabe va "5:25 pm"; si no, "5:25p"; y si tampoco, "5:25".
  int h = t.tm_hour % 12 ? t.tm_hour % 12 : 12;
  // 1.3.1: siempre "10:45 pm" completo; si no cabe en la matriz, mostrarHora lo hace correr
  // 2.0.2: "10:45pm" con el am/pm pegado (dos columnas de separación en vez de cuatro)
  snprintf(out, n, "%d:%02d%s", h, t.tm_min, amPm(t.tm_hour));
  angostar(out);
}
// 1.3.1: hora quieta (mientras baja datos): si la de 12 horas no cabe, va en 24 horas
void horaFija(char* out, size_t n) {
  textoHora(out, n); if (PANT.anchoTexto(out) <= PANT.columnas()) return;
  if (time(nullptr) < 1700000000) return;          // 2.0.2: "Sin hora" se queda como está
  time_t a = time(nullptr); struct tm t; localtime_r(&a, &t); snprintf(out, n, "%d:%02d", t.tm_hour, t.tm_min); angostar(out);
}
static void conCop(float v, char* out, size_t n) { if (isnan(v)) snprintf(out, n, "--"); else fmtNum(v, 2, out, n); }

// Un mensaje es una lista corta de partes: el nombre y luego el valor. Lo que cabe en la
// matriz entra y sale con un efecto al azar; lo que no cabe pasa corriendo.
// "*" = dato de fuente no oficial (Yahoo, ExchangeRate-API, Open-Meteo, ESPN).
struct Parte { char t[260]; Efecto entra, sale; uint16_t pausa; bool parpadea; uint16_t parpadeoMs; };   // 1.8: cuánto parpadea   // 1.6: parpadea = quieto y parpadeando   // 1.6: titulares completos
#define MAX_PARTES 24     // 1.8: un grupo con 6 indicadores que cambiaron: título + 3 partes por cada uno
Parte partes[MAX_PARTES]; int nPartes = 0, parteActual = 0;
// 1.3.1: sin persiana ni disolver, que eran las transiciones más lentas
const Efecto ENTRADAS[] = {EF_CAER, EF_SUBIR, EF_ABRIR, EF_CRECER, EF_BARRER, EF_DIAGONAL};   // 1.3.1: sin tajada (lenta)
const Efecto SALIDAS[]  = {EF_CAER, EF_SUBIR, EF_CERRAR, EF_BARRER};
void parte(const char* utf8, uint16_t pausa = 1600) {
  if (nPartes >= MAX_PARTES) return;
  Parte& p = partes[nPartes++]; p.parpadea = false; p.parpadeoMs = 5000;
  aMatriz(utf8, p.t, sizeof(p.t));
  if (PANT.anchoTexto(p.t) <= PANT.columnas()) {
    p.entra = ENTRADAS[random(sizeof(ENTRADAS) / sizeof(ENTRADAS[0]))];
    p.sale  = SALIDAS[random(sizeof(SALIDAS) / sizeof(SALIDAS[0]))];
    p.pausa = pausa;
  } else { p.entra = EF_CORRER; p.sale = EF_CORRER; p.pausa = 0; }
}
// 1.8: ¿la variación muestra un cambio? (triangulito que sube o baja; "=" o vacío = quieto)
static bool cambio(const char* var) { return var && (var[0] == '\x1E' || var[0] == '\x1F'); }
// 1.8: una parte quieta y parpadeando "ms" milisegundos (si no cabe en la matriz, pasa corriendo)
// Si el precio no cabe (p. ej. 3.942,50 en 32 columnas), se detiene redondeado sin centavos (3.943)
// y, si tampoco, sin punto de miles (3943); si ni así cabe, pasa corriendo.
void parteParpadea(const char* utf8, uint16_t ms, float valor = NAN) {
  parte(utf8); Parte& p = partes[nPartes - 1];
  if (PANT.anchoTexto(p.t) > PANT.columnas() && !isnan(valor)) {
    char r[24]; fmtNum(valor, 0, r, sizeof(r)); aMatriz(r, p.t, sizeof(p.t));
    if (PANT.anchoTexto(p.t) > PANT.columnas()) { snprintf(r, sizeof(r), "%.0f", valor); aMatriz(r, p.t, sizeof(p.t)); }
    if (PANT.anchoTexto(p.t) > PANT.columnas()) aMatriz(utf8, p.t, sizeof(p.t));
  }
  if (PANT.anchoTexto(p.t) <= PANT.columnas()) { p.parpadea = true; p.parpadeoMs = ms; p.entra = p.sale = EF_CAER; p.pausa = 0; }
}
// 2.0: una parte que no se queda quieta: entra con un efecto al azar y sale enseguida (títulos de
// los grupos, "=" del mercado cerrado). Si no cabe en la matriz, pasa corriendo.
void parteDePaso(const char* utf8) { parte(utf8, 250); }
// 1.8 / 2.0: un indicador que se detiene: el nombre, el precio quieto y parpadeando, y la variación con
// su triangulito también parpadeando (si no se movió, "=" pasa con un efecto). "largo" = los de su
// interés (dólar, euro, bitcoin, Brent, cacao, café): 5 s y 3 s; los que cambiaron de golpe, 3 s y 2 s.
void indicador(const char* nombre, const char* precio, const char* var, bool largo = false, float valor = NAN) {
  parte(nombre, 900);
  parteParpadea(precio, largo ? 5000 : 3000, valor);
  if (cambio(var)) parteParpadea(var, largo ? 3000 : 2000); else if (var && var[0]) parteDePaso(var);
}
// 2.0: ¿este indicador sale? Los de su interés siempre; los demás solo si cambiaron más del umbral.
static bool sale(const ItemInd& x) { return x.interes || cambioBrusco(x.pct, AJ.umbral); }
// 2.0: un grupo (Latinoamérica, Asia, índices, acciones, materias primas, cripto): el título pasa con
// un efecto y luego cada indicador que sale se detiene y parpadea. Si ninguno sale, el grupo no sale.
// (struct ItemInd está en logica.h: el IDE de Arduino pone los prototipos antes de lo definido aquí)
bool armarGrupo(const char* titulo, const ItemInd* it, int n) {
  int salen = 0; for (int i = 0; i < n; i++) if (sale(it[i])) salen++;
  if (!salen) return false;
  char t[64]; snprintf(t, sizeof(t), "%s *", titulo); parteDePaso(t);
  for (int i = 0; i < n; i++) if (sale(it[i])) indicador(it[i].nom, it[i].val, it[i].var, it[i].interes, it[i].num);
  return true;
}
// Arma el mensaje número k de la rueda. Devuelve false si todavía no hay dato para él (se salta:
// ninguna pantalla vacía). "*" = dato de fuente no oficial.
// 1.3 (20-dic): la matriz lleva lo mismo del tablero, cada cosa en una línea corta.
enum { M_DOLAR, M_EUROPA, M_LATAM, M_ASIA, M_INDICES, M_TEC, M_TEC2, M_COLOMB, M_BRENT, M_ENERGIA, M_METALES, M_AGRO,
       M_GRANOS, M_CACAO, M_CRIPTO, M_ECON, M_CREDITO, M_TUMACO, M_HORAS, M_CLIMA, M_CIUDADES, M_LUNA, M_SISMO, M_F1, M_MUNDO,
       M_TSUNAMI, M_MAR, M_NASA, M_VIAS, MSG_FIJOS };   // 2.0.40: vías   // 2.0.11: NASA Ciencia   // 2.0: tsunami vigente y estado del mar
#define M_PARTIDO0 MSG_FIJOS                    // los partidos de hoy de sus equipos
#define M_TEMA0 (MSG_FIJOS + MAX_SEGUIDOS)      // las noticias por temas
// La rueda va por categorías, en el orden del tablero: el tiempo (Tumaco, próximas horas, cómo va
// el clima, ciudades) > luna y marea > sismo > mercados (dólar, euro y libra, Latinoamérica, Asia,
// índices, tecnológicas, colombianas, Brent, energía, metales, agro, granos, cacao, cripto) >
// economía > noticias (partidos de hoy y deportes primero, Ferrari, y luego los demás temas por turnos).
// -1 = partidos de hoy, -2 = noticias de deportes (todas), -3 = otras noticias (NOTICIAS_POR_VUELTA por vuelta).
// 2.0: primero el tsunami (si hay alerta vigente) y los sismos; el mar junto a la marea; las noticias
// del cacao (-4) después de sus precios; mensajes para la familia (-5) en tres tandas por vuelta.
const int8_t RUEDA_COMPLETA[] = {M_TSUNAMI, M_SISMO, M_TUMACO, M_HORAS, M_CLIMA, M_CIUDADES, M_MUNDO, M_LUNA, M_MAR, M_VIAS, -5,
  M_DOLAR, M_EUROPA, M_LATAM, M_ASIA, M_INDICES, M_TEC, M_TEC2, M_COLOMB, M_BRENT, M_ENERGIA, M_METALES, M_AGRO, M_GRANOS, M_CACAO, -4, M_CRIPTO,
  M_ECON, M_CREDITO, -5, -1, -2, M_F1, M_NASA, -3, -5};
// Lo que más le interesa sale el doble: después de cada vuelta completa, una corta con esto
// 2.0: tsunami y sismos primero; luego clima, dólar, euro, cacao y Brent
const int8_t RUEDA_PRINCIPAL[] = {M_TSUNAMI, M_SISMO, M_VIAS, M_CLIMA, M_DOLAR, M_EUROPA, M_CACAO, M_BRENT};
// Titular corto: hasta unas 60 letras, cortado en una palabra, con "..." si sigue
static void titularCorto(const char* in, char* out, size_t n, int maxLetras = 60) {
  char t[220]; aMatriz(in, t, sizeof(t));
  if ((int)strlen(t) <= maxLetras) { snprintf(out, n, "%s", t); return; }
  int corte = maxLetras; while (corte > 20 && t[corte] != ' ') corte--;
  t[corte] = 0; snprintf(out, n, "%s...", t);
}
// "=" si el mercado está quieto (fin de semana, festivo), triangulito con el % si se movió, "" sin dato
static void textoVar(float var, long long t, char* out, size_t n) {
  if (mercadoQuieto(time(nullptr), t)) { snprintf(out, n, "="); return; }
  if (isnan(var)) { if (n) out[0] = 0; return; }
  fmtPct(var, out, n);
}
// Lo que se muestra de cada cotización: lo agro y los granos en pesos por kilo (como el tablero)
static bool enPesos(int i) { return cotiz[i].grupo == G_AGRO || cotiz[i].grupo == G_GRANO; }
static float valorCotiz(int i, float tasa, int& dec) {
  const Cotiz& c = cotiz[i]; float p = c.precio; dec = 2;
  if (isnan(p)) return NAN;
  const char* n = c.nombre;
  if (enPesos(i)) {
    if (isnan(tasa)) return NAN;
    dec = 0;
    if (!strcmp(n, "CAFE") || !strcmp(n, "AZUCAR")) return p / 100.0f * 2.20462f * tasa;   // centavos de USD por libra
    if (!strcmp(n, "ARROZ")) return (p > 100 ? p / 100.0f : p) * tasa / 45.3592f;          // USD por quintal de 100 lb
    if (!strcmp(n, "MAIZ")) return p / 100.0f * tasa / 25.4012f;                          // centavos por bushel de 25,4 kg
    if (!strcmp(n, "GLP")) return p * tasa / 1.923f;                                       // propano: USD por galón de 1,92 kg
    return p / 100.0f * tasa / 27.2155f;                                                    // trigo y soya: bushel de 27,2 kg
  }
  if (c.grupo == G_INDICE) dec = 0;   // 2.0.43: sin el COLCAP
  if (c.grupo == G_CACAO) dec = 0;
  return p;
}
// Una línea con un grupo: "Metales USD: ORO 2.650,10 ^0,4%  PLATA 31,40 v0,2% ... *"
static bool lineaGrupo(uint8_t g, const char* titulo, char* tx, size_t n, int desde = 0, int hasta = 99, ItemInd* items = nullptr, int* nItems = nullptr) {
  float tasa = tasaPesos(), tasaVar = tasaPesosVar();
  snprintf(tx, n, "%s:", titulo); int hay = 0, k = 0;
  for (int i = 0; i < N_COTIZ; i++) {
    if (cotiz[i].grupo != g) continue;
    int pos = k++; if (pos < desde || pos >= hasta) continue;
    int dec; float v = valorCotiz(i, tasa, dec); if (isnan(v)) continue;
    char a[20], b[16], una[60]; fmtNum(v, dec, a, sizeof(a));
    textoVar(enPesos(i) ? varCompuesta(cotiz[i].var, tasaVar) : cotiz[i].var, cotiz[i].t, b, sizeof(b));
    snprintf(una, sizeof(una), "%s%s %s%s%s", hay ? SEP : " ", cotiz[i].nombre, a, b[0] ? " " : "", b);
    if (items && hay < 8) { ItemInd& x = items[hay]; x.num = v; snprintf(x.nom, sizeof(x.nom), "%s", cotiz[i].nombre); snprintf(x.val, sizeof(x.val), "%s", a); snprintf(x.var, sizeof(x.var), "%s", b);
      x.pct = mercadoQuieto(time(nullptr), cotiz[i].t) ? 0.0f : (enPesos(i) ? varCompuesta(cotiz[i].var, tasaVar) : cotiz[i].var);   // 2.0
      x.interes = !strcmp(cotiz[i].nombre, "CAFE"); }                                                                             // 2.0: el café siempre
    strlcat(tx, una, n); hay++;
  }
  if (nItems) *nItems = hay < 8 ? hay : 8;
  if (!hay) return false;
  strlcat(tx, " *", n); return true;
}
// 2.0.10: "EUR/COP* (Fráncfort 9:45pm)": la moneda con la hora de la ciudad más importante de su huso
static void nombreDivisa(int i, const char* tras, char* out, size_t n) {
  time_t a = time(nullptr);
  if (a > 1700000000 && divs[i].ciudad) { char h[12]; horaEnZona(a, divs[i].zonaMin, divs[i].regla, AJ.hora12, h, sizeof(h)); snprintf(out, n, "%s%s (%s %s)", divs[i].cod, tras, divs[i].ciudad, h); }
  else snprintf(out, n, "%s%s", divs[i].cod, tras);
}
static bool lineaDivisas(uint8_t region, const char* titulo, char* tx, size_t n, ItemInd* items = nullptr, int* nItems = nullptr) {
  snprintf(tx, n, "%s:", titulo); int hay = 0;
  for (int i = 0; i < N_DIV; i++) {
    if (divs[i].region != region) continue;
    bool yh = !isnan(divs[i].cop); float v = yh ? divs[i].cop : divs[i].er; if (isnan(v)) continue;
    char a[20], b[16], una[56]; fmtNum(v, 2, a, sizeof(a));
    if (yh) textoVar(divs[i].var, divs[i].t, b, sizeof(b)); else b[0] = 0;
    snprintf(una, sizeof(una), "%s%s %s%s%s", hay ? SEP : " ", divs[i].cod, a, b[0] ? " " : "", b);
    if (items && hay < 8) { ItemInd& x = items[hay]; x.num = v; nombreDivisa(i, "", x.nom, sizeof(x.nom)); snprintf(x.val, sizeof(x.val), "%s", a); snprintf(x.var, sizeof(x.var), "%s", b);
      x.pct = !yh ? NAN : (mercadoQuieto(time(nullptr), divs[i].t) ? 0.0f : divs[i].var); x.interes = false; }   // 2.0
    strlcat(tx, una, n); hay++;
  }
  if (nItems) *nItems = hay < 8 ? hay : 8;
  if (!hay) return false;
  strlcat(tx, " *", n); return true;
}
static void pct2(float v, char* out, size_t n) { fmtNum(v, 2, out, n); strlcat(out, "%", n); }
bool armarMensajeBase(int k) {
  char a[24], b[48], tx[280]; nPartes = 0;
  ItemInd it[8]; int nit = 0;                                 // 1.8: indicadores de un grupo
  time_t ahora = time(nullptr);
  if (k >= M_TEMA0) {                                         // noticias por temas: titular corto
    int i = k - M_TEMA0; if (i >= nTemas || !temas[i].tit[0]) return false;
    { time_t ya = time(nullptr);                              // 2.0.13: un titular de hace más de un día sale cada tanto
      if (temas[i].desde && ya - temas[i].desde > NOTICIA_VIEJA_H * 3600L && temas[i].visto && ya - temas[i].visto < NOTICIA_VIEJA_CADA_H * 3600L) return false;
      temas[i].visto = ya; temaMarcarVisto(i); }   // 2.0.43
    char c[240], nom[40]; aMatriz(temas[i].tit, c, sizeof(c)); aMatriz(temas[i].nombre, nom, sizeof(nom));   // 1.6: completo
    if (contieneNombre(c, nom)) snprintf(tx, sizeof(tx), "%s *", c);         // el titular ya lo nombra
    else snprintf(tx, sizeof(tx), "%s: %s *", nom, c);
    if (temas[i].nuevo) {                                     // novedad: su sonido (Claude, MotoGP, F1)
      temas[i].nuevo = false;
      if (strstr(temas[i].nombre, "Claude")) sonidoPendiente = SON_CLAUDE;
      else if (strstr(temas[i].nombre, "Alonso") || strstr(temas[i].nombre, "Aprilia") || strstr(temas[i].nombre, "MotoGP")) sonidoPendiente = SON_MOTO;
      else if (strstr(temas[i].nombre, "rmula 1") || strstr(temas[i].nombre, "Ferrari")) sonidoPendiente = SON_F1;
    }
    parte(tx); return true;
  }
  if (k >= M_PARTIDO0) {                                      // partidos de hoy (en vivo o terminados)
    int e = k - M_PARTIDO0; if (e < 0 || e >= nEquipos || !marcador[e][0]) return false;
    for (int i = 0; i < e; i++) if (!strcmp(marcador[i], marcador[e])) return false;   // mismo partido en dos ligas
    snprintf(tx, sizeof(tx), "%s%s *", enVivo[e] ? "EN VIVO " : "Final ", marcador[e]);
    parte(tx); return true;
  }
  switch (k) {
    case M_DOLAR:                                             // TRM (oficial) y dólar de mercado
      if (isnan(trm) && isnan(dolarMerc)) return false;
      // 1.8: si cambió, el precio se detiene y parpadea con su triangulito
      if (!isnan(trm)) { fmtNum(trm, 2, a, sizeof(a)); b[0] = 0; if (!isnan(trmVar)) fmtPct(trmVar, b, sizeof(b)); indicador("TRM", a, b, true, trm); }
      if (!isnan(dolarMerc)) { fmtNum(dolarMerc, 2, a, sizeof(a)); textoVar(dolarVar, dolarT, b, sizeof(b)); indicador("USD/COP*", a, b, true, dolarMerc); }
      return true;
    case M_EUROPA: {                                          // euro y libra, igual que el dólar, con su triangulito
      int hay = 0;
      for (int i = 0; i < N_DIV; i++) {
        if (divs[i].region != 0) continue;
        bool yh = !isnan(divs[i].cop); float v = yh ? divs[i].cop : divs[i].er; if (isnan(v)) continue;
        char nom[48]; nombreDivisa(i, "/COP*", nom, sizeof(nom));   // 2.0.10: con la hora de su ciudad
        fmtNum(v, 2, a, sizeof(a)); b[0] = 0; if (yh) textoVar(divs[i].var, divs[i].t, b, sizeof(b));
        // 2.0: el euro siempre se detiene; la libra, solo si cambió más del umbral
        float pc = !yh ? NAN : (mercadoQuieto(time(nullptr), divs[i].t) ? 0.0f : divs[i].var);
        if (i != 0 && !cambioBrusco(pc, AJ.umbral)) continue;
        indicador(nom, a, b, i == 0, v);
        hay++;
      }
      return hay > 0;
    }
    case M_LATAM: if (!lineaDivisas(1, "Latinoamérica", tx, sizeof(tx), it, &nit)) return false; return armarGrupo("Latinoamérica", it, nit);
    case M_ASIA:  if (!lineaDivisas(2, "Asia", tx, sizeof(tx), it, &nit)) return false; return armarGrupo("Asia", it, nit);
    case M_INDICES: if (!lineaGrupo(G_INDICE, "Indices", tx, sizeof(tx), 0, 99, it, &nit)) return false; return armarGrupo("Indices", it, nit);
    case M_TEC:   if (!lineaGrupo(G_TEC, "Tecnológicas", tx, sizeof(tx), 0, 4, it, &nit)) return false; return armarGrupo("Tecnológicas", it, nit);
    case M_TEC2:  if (!lineaGrupo(G_TEC, "Tecnológicas", tx, sizeof(tx), 4, 99, it, &nit)) return false; return armarGrupo("Tecnológicas", it, nit);
    case M_COLOMB: if (!lineaGrupo(G_COL, "Colombianas en NY", tx, sizeof(tx), 0, 99, it, &nit)) return false; return armarGrupo("Colombianas en NY", it, nit);
    case M_ENERGIA: if (!lineaGrupo(G_ENERGIA, "Energía US$", tx, sizeof(tx), 0, 99, it, &nit)) return false; return armarGrupo("Energía US$", it, nit);
    case M_METALES: if (!lineaGrupo(G_METAL, "Metales US$", tx, sizeof(tx), 0, 99, it, &nit)) return false; return armarGrupo("Metales US$", it, nit);
    case M_AGRO:  if (!lineaGrupo(G_AGRO, "Agro $/kg", tx, sizeof(tx), 0, 99, it, &nit)) return false; return armarGrupo("Agro $/kg", it, nit);
    case M_GRANOS: if (!lineaGrupo(G_GRANO, "Granos y gas $/kg", tx, sizeof(tx), 0, 99, it, &nit)) return false; return armarGrupo("Granos y gas $/kg", it, nit);
    case M_BRENT: {                                           // Brent: la referencia del crudo colombiano
      Cotiz& c = cotiz[COT_BRENT]; if (isnan(c.precio)) return false;
      fmtNum(c.precio, 2, a, sizeof(a)); textoVar(c.var, c.t, b, sizeof(b)); indicador("BRENT*", a, b, true, c.precio); return true;   // 2.0: siempre se detiene
    }
    case M_CACAO: {                                           // 1.9.2: primero el precio en Colombia; luego la bolsa de Nueva York
      Cotiz& c = cotiz[COT_CACAO];
      if (isnan(c.precio) && !(AJ.cacaoRef > 0)) return false;
      if (AJ.cacaoRef > 0) {                                  // 1.9.2: Colombia (Agronet, oficial), quieto y parpadeando 5 s como el de NY
        // 2.0.34 (27-dic, pedido suyo): el precio de Agronet sin sumarle nada.
        // 2.0.35 (27-dic): redondeado al 500 más cercano, como pagan los compradores (desde 250 sube):
        // 16.304 -> 16.500; 16.200 -> 16.000; 16.250 -> 16.500. Después pasa el valor real.
        float kilo = roundf(AJ.cacaoRef / 500.0f) * 500.0f; char v[20], rot[80]; fmtNum(kilo, 0, v, sizeof(v));
        snprintf(rot, sizeof(rot), "Cacao en Colombia $/kg (Agronet %s)", AJ.cacaoRefMes.c_str());
        parte(rot); parteParpadea(v, (uint16_t)(AJ.cacaoColSeg * 1000), kilo);   // 10 s de fábrica (NY: 5 s)
        if (fabsf(roundf(AJ.cacaoRef) - kilo) >= 1) { char r[20], t[48]; fmtNum(AJ.cacaoRef, 0, r, sizeof(r)); snprintf(t, sizeof t, "Valor real de Agronet: $%s/kg", r); parte(t); }   // 2.0.34: y el valor real
      }
      // 2.0: la bolsa de Nueva York (y su precio en pesos) solo si cambió más del umbral en el día
      float pcNy = mercadoQuieto((long long)ahora, c.t) ? 0.0f : c.var;
      if (isnan(c.precio) || !cambioBrusco(pcNy, AJ.umbral)) return AJ.cacaoRef > 0;
      fmtNum(c.precio, 0, a, sizeof(a)); textoVar(c.var, c.t, b, sizeof(b));   // USD por tonelada
      indicador("CACAO NY US$/t*", a, b, false, c.precio);    // 1.8
      float kg = cacaoCopKg();
      if (!isnan(kg)) {                                       // 1.6: el precio en pesos por kilo, quieto y parpadeando
        char v[20], pc[16]; fmtNum(kg, 0, v, sizeof(v)); textoVar(varCompuesta(c.var, tasaPesosVar()), c.t, pc, sizeof(pc));
        parte("Bolsa NY en pesos, $/kg *");
        parteParpadea(v, 5000, kg);                           // siempre quieto y parpadeando (1.6)
        if (cambio(pc)) parteParpadea(pc, 3000); else if (pc[0]) parte(pc, 1100);   // 1.8
      }
      return true;
    }
    case M_CRIPTO: {
      int hay = 0;                                            // 1.8: como los demás grupos
      for (int i = 0; i < N_CRIPTO && hay < 8; i++) if (!isnan(criptoUsd[i])) {
        ItemInd& x = it[hay++]; x.num = criptoUsd[i]; snprintf(x.nom, sizeof(x.nom), "%s", CRIPTO_COD[i]);
        fmtNum(criptoUsd[i], criptoUsd[i] >= 1000 ? 0 : 2, x.val, sizeof(x.val));
        if (!isnan(criptoVar[i])) fmtPct(criptoVar[i], x.var, sizeof(x.var)); else x.var[0] = 0;
        x.pct = criptoVar[i]; x.interes = (i == 0);           // 2.0: el bitcoin siempre
      }
      return armarGrupo("Cripto US$", it, hay);
    }
    case M_ECON: {                                            // oficial: BanRep, DANE (a mano en Ajustes)
      // 2.0: la tasa del Banco de la República y la inflación siempre se detienen y parpadean; el
      // desempleo, solo si cambió más del umbral frente al dato anterior. La tasa real ya no sale.
      float tbr = !isnan(tasaBrOf) ? tasaBrOf : AJ.tasaBR;
      float tbrAnt = !isnan(tasaBrOf) ? (isnan(tasaBrOfAnt) ? tasaBrOf : tasaBrOfAnt) : NAN;
      char v[16], ant[40]; int hay = 0;
      auto antes = [&](float act, float an) {                 // "▼ antes 9,50%" pasa con un efecto
        const char* f = flecha(act, an); if (!f[0] || f[0] == '=') return;
        char x[16]; pct2(an, x, sizeof(x)); snprintf(ant, sizeof(ant), "%s antes %s", f, x); parteDePaso(ant); };
      if (tbr > 0) { pct2(tbr, v, sizeof(v)); parte("Tasa BanRep", 900); parteParpadea(v, 5000); antes(tbr, tbrAnt); hay++; }
      if (AJ.inflacion > 0) { pct2(AJ.inflacion, v, sizeof(v)); snprintf(b, sizeof(b), "Inflación %s", AJ.inflMes.c_str());
        parte(b, 900); parteParpadea(v, 5000); antes(AJ.inflacion, AJ.inflacionAnt); hay++; }
      if (AJ.desempleo > 0 && AJ.desempleoAnt > 0 && cambioBrusco((AJ.desempleo / AJ.desempleoAnt - 1) * 100, AJ.umbral)) {
        fmtNum(AJ.desempleo, 1, v, sizeof(v)); strlcat(v, "%", sizeof(v)); snprintf(b, sizeof(b), "Desempleo %s", AJ.desempMes.c_str());
        parte(b, 900); parteParpadea(v, 3000); antes(AJ.desempleo, AJ.desempleoAnt); hay++; }
      return hay > 0;
    }
    case M_CREDITO: {                                         // oficial: Superfinanciera (o Ajustes de respaldo)
      if (!AJ.verTasas) return false;                         // 2.0: no cambian en el día; se prenden en Ajustes
      char v[16]; tx[0] = 0;
      bool us = !isnan(usuraOf); float u = us ? usuraOf : AJ.usura;
      if (u > 0) { pct2(u, v, sizeof(v)); snprintf(b, sizeof(b), "Usura %s %s", v, us ? usuraOfMes : AJ.usuraMes.c_str()); strlcat(tx, b, sizeof(tx)); }
      if (!isnan(ibcOf)) { pct2(ibcOf, v, sizeof(v)); snprintf(b, sizeof(b), SEP "Interés corriente %s", v); strlcat(tx, b, sizeof(tx)); }
      float lib = !isnan(libOf) ? libOf : AJ.popLib;
      if (lib > 0) { pct2(lib, v, sizeof(v)); snprintf(b, sizeof(b), "%sLibranza %s %s", tx[0] ? SEP : "", (isnan(libOf) || libEsPopular) ? "Popular" : "promedio", v); strlcat(tx, b, sizeof(tx)); }
      float cdt = !isnan(cdtOf) ? cdtOf : AJ.popCdt;
      if (cdt > 0) { pct2(cdt, v, sizeof(v)); snprintf(b, sizeof(b), "%sCDT Popular %s", tx[0] ? SEP : "", v); strlcat(tx, b, sizeof(tx)); }
      if (!tx[0]) return false;
      char t2[240]; snprintf(t2, sizeof(t2), "Tasas: %s", tx); parte(t2); return true;
    }
    case M_TUMACO: {
      if (isnan(temp)) return false;
      int mi = minutoDelDia(); bool dia = esDeDia(mi);
      escenaPendiente = true;                                 // 2.0.32: antes, la escena del clima (sol, nubes, luna o lluvia)
      parte(CIUDAD); snprintf(a, sizeof(a), "%s%.0f" GRADO "*", iconoCielo(codCielo, dia), temp); parte(a);   // 1.3: con ícono
      { char e[40]; estadoMayus(codCielo, e, sizeof(e)); if (e[0]) { strlcat(e, "*", sizeof(e)); parte(e); } }   // 1.9: en palabras
      if (!isnan(tMax) && !isnan(tMin)) { snprintf(b, sizeof(b), "Máx %.0f" GRADO " Mín %.0f" GRADO "*", tMax, tMin); parte(b); }
      if (!isnan(lluviaProb)) { snprintf(b, sizeof(b), "Lluvia hoy %.0f%%*", lluviaProb); parte(b); }
      if (!isnan(presion)) { snprintf(b, sizeof(b), "%.0f hPa*", presion); parte(b); }
      if (!isnan(sensacion)) {
        if (sensacion > AJ.stAlerta) {                          // 2.0.39 (28-dic, pedido suyo): desde 35 °C la sensación térmica titila
          parte("Sensación térmica alta*"); snprintf(b, sizeof(b), "ST %.0f" GRADO, sensacion); parteParpadea(b, 5000, sensacion);
        } else { snprintf(b, sizeof(b), "Sensación térmica %.0f" GRADO "C*", sensacion); parte(b); }
      }
      if (!isnan(viento)) { snprintf(b, sizeof(b), "Viento %.0f km/h%s%s*", viento, isnan(vientoDir) ? "" : " ", isnan(vientoDir) ? "" : puntoCardinal(vientoDir)); parte(b); }   // 2.0.41: con la sigla
      if (!isnan(uv) && uv > 0 && dia) {                      // 1.3: el UV solo de día
        const char* n = uv < 3 ? "bajo" : uv < 6 ? "moderado" : uv < 8 ? "alto" : uv < 11 ? "muy alto" : "extremo";
        // 2.0.39: con UV muy alto (8 o más de fábrica, en Ajustes), la gorra y el bloqueador animados y el consejo
        if (uv >= AJ.uvAlerta) snprintf(b, sizeof(b), "UV %.0f %s %s Use gorra y bloqueador*", uv, n, ICONO_PROTEGER);
        else snprintf(b, sizeof(b), "UV %.0f %s*", uv, n);
        parte(b); }
      if (amanecer[0] && atardecer[0]) { snprintf(b, sizeof(b), "Sol sale %s am, se oculta %s pm*", amanecer, atardecer); parte(b); }
      return true;
    }
    case M_HORAS: {                                           // 1.3: próximas horas: ícono, temperatura y lluvia
      snprintf(tx, sizeof(tx), "Próximas horas:"); int hay = 0;
      for (int i = 0; i < N_HORAS; i++) {
        if (pronH[i].h < 0 || isnan(pronH[i].t)) continue;
        char h[8], una[40], pp[8] = ""; horaPron(pronH[i].h, true, h, sizeof(h));
        if (!isnan(pronH[i].p)) snprintf(pp, sizeof(pp), " %.0f%%", pronH[i].p);
        snprintf(una, sizeof(una), "%s%s %s%.0f" GRADO "%s", hay ? SEP : " ", h, iconoCielo(pronH[i].cod, esDeDia(pronH[i].h * 60)), pronH[i].t, pp);
        strlcat(tx, una, sizeof(tx)); hay++;
      }
      if (!hay) return false;
      strlcat(tx, " *", sizeof(tx)); parte(tx); return true;
    }
    case M_CLIMA: {                                           // cómo van estos días
      bool puja = hayPleamar && pleamar.altura >= PUJA_M;
      resumenClima(lluvia5, prob3, puja, tx, sizeof(tx));
      if (!tx[0]) return false;
      if (!isnan(lluviaAyer)) { fmtNum(lluviaAyer, 1, a, sizeof(a)); snprintf(b, sizeof(b), ". Ayer %s mm (IDEAM)", a); strlcat(tx, b, sizeof(tx)); }
      parte(tx); return true;
    }
    case M_LUNA: {                                            // luna, marea y saber tradicional
      double edad = edadLuna((long long)ahora);
      char luna[40]; aMatriz(nombreFase(faseLuna(edad)), luna, sizeof(luna));
      parte(luna);
      tx[0] = 0;
      if (hayPleamar) { horaCorta(pleamar.seg, a, sizeof(a)); fmtNum(pleamar.altura, 1, b, 12);
                        snprintf(tx, sizeof(tx), "Pleamar %s (%s m)", a, b); }
      if (hayBajamar) { char c2[48]; horaCorta(bajamar.seg, a, sizeof(a)); fmtNum(bajamar.altura, 1, b, 12);
                        snprintf(c2, sizeof(c2), "%sBajamar %s (%s m)", tx[0] ? SEP : "", a, b); strlcat(tx, c2, sizeof(tx)); }
      if (hayPleamar && pleamar.altura >= PUJA_M) strlcat(tx, SEP "Puja", sizeof(tx));
      if (!isnan(puntosMar[0].ola)) {                         // 2.0: el oleaje junto a la marea
        char o[12]; fmtNum(puntosMar[0].ola, 1, o, sizeof(o));
        char c2[56]; snprintf(c2, sizeof(c2), "%s%sOlas en %s %s m", tx[0] ? SEP : "", iconoOla(puntosMar[0].ola), puntosMar[0].nombre, o); strlcat(tx, c2, sizeof(tx)); }   // 2.0.36: con olita
      if (tx[0]) { strlcat(tx, " *", sizeof(tx)); parte(tx); }
      GuiaCampo g = guiaTradicional(edad);
      snprintf(tx, sizeof(tx), "Saber tradicional. Sembrar: %s. Podar: %s", g.sembrar, g.podar); parte(tx);
      snprintf(tx, sizeof(tx), "Cosechar: %s. Pesca: %s. Cacao: %s", g.cosechar, g.pescar, g.cacao); parte(tx);
      { const Planta& pl = PLANTAS[delDia(diaLocal(), N_PLANTAS, 0)];   // 2.0: planta medicinal de la región
        snprintf(tx, sizeof(tx), "Planta medicinal: %s, %s. " NOTA_PLANTAS, pl.nombre, pl.uso); parte(tx); }
      return true;
    }
    case M_SISMO: {                                           // 2.0: los 5 más fuertes y cercanos de hoy y de ayer
      int n = 0;
      for (int i = 0; i < nSismosHoy; i++) {
        const Sismo& x = sismosHoy[i];
        if (ahora > 1700000000 && !deHoyOAyer((long long)ahora, x.segUTC)) continue;   // nada más viejo que ayer
        if (!n) parteDePaso(sismoOficial ? "Sismos hoy y ayer" : "Sismos hoy y ayer *");
        char m[8], cuando[24]; fmtNum(x.mag, 1, m, sizeof(m));
        bool hoy = ahora < 1700000000 || ((long long)ahora - 5 * 3600) / 86400 == (x.segUTC - 5 * 3600) / 86400;
        if (hoy) haceCuanto(ahora, x.segUTC, cuando, sizeof(cuando));
        else { char h[16]; horaCorta(x.segUTC - 5 * 3600, h, sizeof(h)); snprintf(cuando, sizeof(cuando), "ayer %s", h); }
        snprintf(tx, sizeof(tx), "M%s %s, %.0f km, %s", m, x.lugar, x.distKm, cuando);
        if (n < MAX_PARTES - 2) parte(tx);
        n++;
      }
      return n > 0;
    }
    case M_TSUNAMI: {                                         // 2.0: alerta vigente (3 horas), siempre primero
      if (!tsunamiTxt[0] || (ahora > 1700000000 && (long long)ahora - tsunamiSeg > 3 * 3600)) return false;
      parte(tsunamiTxt); return true;
    }
    case M_VIAS: {                                            // 2.0.40: novedades vigentes en sus vías (Policía)
      if (!nVias) return false;
      parteDePaso("Vías Cali-Pasto-Tumaco (Policía de Tránsito)");
      for (int i = 0; i < nVias && nPartes < MAX_PARTES - 1; i++) parte(vias[i].t);
      return true;
    }
    case M_MAR: {                                             // 2.0: olas y mar de fondo en la costa de Nariño
      int n = 0;
      for (int i = 0; i < N_MAR; i++) {
        const PuntoMar& m = puntosMar[i]; if (isnan(m.ola)) continue;
        if (!n) parteDePaso("Estado del mar *");
        char o[12], f[12], ex[40] = "";
        fmtNum(m.ola, 1, o, sizeof(o));
        if (!isnan(m.fondo)) { fmtNum(m.fondo, 1, f, sizeof(f)); snprintf(ex, sizeof(ex), ", mar de fondo %s m", f);
          if (!isnan(m.periodo)) { char pe[12]; snprintf(pe, sizeof(pe), " (%.0f s)", m.periodo); strlcat(ex, pe, sizeof(ex)); } }
        int nv = nivelMar(m.olaMax, m.fondoMax, m.periodo, OLEAJE_FUERTE_M, MAR_LEVA_M, MAR_LEVA_FONDO_M, MAR_LEVA_PERIODO_S);
        snprintf(tx, sizeof(tx), "%s: %solas %s m%s%s", m.nombre, iconoOla(m.ola), o, ex, nv == 2 ? ". Mar de leva" : nv == 1 ? ". Oleaje fuerte" : "");
        parte(tx); n++;
      }
      if (n) strlcat(partes[nPartes - 1].t, " *", sizeof(partes[nPartes - 1].t));
      return n > 0;
    }
    case M_NASA: {                                            // 2.0.11: NASA Ciencia (oficial, sin asterisco)
      if (!nasaTit[0]) return false;
      char f[24] = "";
      if (nasaDia) {
        if (ahora > 1700000000) {                             // solo si es de los últimos 7 días
          long hoy = (long)((ahora - 5 * 3600) / 86400); long dn = (long)diasCivil(nasaAnio, nasaMes, nasaDia);
          if (hoy - dn > 7) return false;
        }
        snprintf(f, sizeof(f), " (%d de %s)", nasaDia, MESES_LARGOS[(nasaMes - 1) % 12]);
      }
      snprintf(tx, sizeof(tx), "NASA Ciencia: %s%s", nasaTit, f); parte(tx); return true;
    }
    case M_F1: {                                              // Ferrari, solo si corrió en los últimos 3 días
      bool f1ok = f1txt[0] && f1fecha && !(ahora > 1700000000 && ahora - f1fecha > 3 * 86400);
      if (!f1ok) return false;
      char c[120]; aMatriz(f1txt, c, sizeof(c)); snprintf(tx, sizeof(tx), "%s *", c); parte(tx); return true;
    }
    case M_CIUDADES: case M_MUNDO: {                          // 1.7: "Bogotá (ícono)18°, 20°/11°, lluvia 40%  Medellín ..."
      static int turnoMundo = 0;
      int desde = 0, hasta = N_COLOMBIA;
      if (k == M_MUNDO) {                                     // del mundo, 4 por vuelta y por turnos
        int nm = N_CIUDADES - N_COLOMBIA; if (nm <= 0) return false;
        desde = N_COLOMBIA + (turnoMundo % nm); hasta = desde + MUNDO_POR_VUELTA;
        turnoMundo = (turnoMundo + MUNDO_POR_VUELTA) % nm;
      }
      int hay = 0, sigReserva = 0;                            // 1.9: una parte por ciudad (con el estado en palabras)
      for (int n = desde; n < hasta; n++) {
        int i = k == M_MUNDO ? N_COLOMBIA + (n - N_COLOMBIA) % (N_CIUDADES - N_COLOMBIA) : n;
        if (isnan(ciudades[i].temp) && k == M_MUNDO) {        // 2.0.33: sin datos: entra una de reserva en su lugar
          while (sigReserva < N_RESERVA && isnan(ciudades[N_CIUDADES + sigReserva].temp)) sigReserva++;
          if (sigReserva < N_RESERVA) i = N_CIUDADES + sigReserva++;
        }
        const Ciudad& x = ciudades[i]; if (isnan(x.temp)) continue;
        char una[140], mm[24] = "", ll[20] = "", es[32] = "";
        if (!isnan(x.tmax) && !isnan(x.tmin)) snprintf(mm, sizeof(mm), ", %.0f" GRADO "/%.0f" GRADO, x.tmax, x.tmin);
        if (!isnan(x.prob)) snprintf(ll, sizeof(ll), ", lluvia %.0f%%", x.prob);
        if (estadoCielo(x.cod)) snprintf(es, sizeof(es), ", %s", estadoCielo(x.cod));
        char hz[24] = "";                                     // 2.0.10: la hora de allá, en las ciudades del mundo
        if (k == M_MUNDO && ahora > 1700000000) { char h[12]; horaEnZona(ahora, x.zonaMin, x.regla, AJ.hora12, h, sizeof(h)); snprintf(hz, sizeof(hz), " (%s)", h); }
        snprintf(una, sizeof(una), "%s%s%s %s%.0f" GRADO "%s%s%s", (k == M_MUNDO && !hay) ? "Mundo: " : "", x.nombre, hz,
                 iconoCielo(x.cod, x.dia), x.temp, es, mm, ll);
        if (hay < MAX_PARTES - 1) { parte(una); hay++; }
      }
      if (!hay) return false;
      strlcat(partes[nPartes - 1].t, " *", sizeof(partes[nPartes - 1].t));   // fuente no oficial, al final
      return true;
    }
    default: return false;
  }
}
// 2.0: mensajes del día para la familia (contenidos.h). Van por turnos: en cada tanda salen
// FAMILIA_POR_TANDA tipos distintos. Lo "del día" (dato, reto, efeméride, frases, versículo...) es el
// mismo todo el día; los consejos cambian cada hora.
enum { F_DATO, F_RETO, F_PACO, F_EFEMERIDE, F_SALUD, F_VERSICULO, F_VALOR, F_FRASE, F_TUMACO, F_ENERGIA, F_STEAM,
       F_UNIVERSAL, F_LECTURA, F_RESIDUOS, F_ARTE, F_TIEMPO, F_MATAS, F_CULTIVAR, F_PACO2, N_FAMILIA };
// 2.0.16: los nombres de la casa salen de Ajustes, no del código
void ponerNombres(char* t, size_t n) {
  cambiarMarca(t, n, "{Perro}", AJ.perro.c_str(), true); cambiarMarca(t, n, "{perro}", AJ.perro.c_str(), false);
  cambiarMarca(t, n, "{nino}", AJ.nino.length() ? AJ.nino.c_str() : "el niño", false);
  cambiarMarca(t, n, "{cocina}", AJ.cocina.c_str(), false);
}
// 2.0.13: la respuesta del reto sale aparte, varias pantallas después de la pregunta
long retoPendiente = -1, retoRespondido = -1; int pantallasReto = 0;
bool armarRespuestaReto() {
  if (retoPendiente < 0 || pantallasReto < RETO_PANTALLAS_RESPUESTA) return false;
  char pr[220], rs[64], tm[32]; retoDelDia(retoPendiente, pr, sizeof(pr), rs, sizeof(rs), tm, sizeof(tm));
  char tx[160]; snprintf(tx, sizeof(tx), "Respuesta del reto %s: %s", tm, rs);
  nPartes = 0; parte(tx); retoRespondido = retoPendiente; retoPendiente = -1; return true;
}
bool armarFamilia(int tipo) {
  nPartes = 0; if (!AJ.familia) return false;
  long d = diaLocal(); time_t a = time(nullptr); struct tm t; localtime_r(&a, &t);
  long hora = d * 24 + (a > 1700000000 ? t.tm_hour : 0);
  char tx[280];
  switch (tipo) {
    case F_DATO: snprintf(tx, sizeof(tx), "Dato curioso: %s", DATOS_CIENCIA[delDia(d, N_DATOS, 0)]); break;
    case F_RETO: {                                             // 2.0.1: uno nuevo cada 3 horas
      // 2.0.13: la respuesta ya no va junto al reto: sale sola RETO_PANTALLAS_RESPUESTA pantallas después
      long ant, n = retoActual(d, a > 1700000000 ? t.tm_hour : 12, ant);
      if (n == retoRespondido) return false;                   // ya salió su respuesta: espera el siguiente
      char pr[220], rs[64]; retoDelDia(n, pr, sizeof(pr), rs, sizeof(rs));
      if (AJ.nino.length()) snprintf(tx, sizeof(tx), "Reto para %s: %s", AJ.nino.c_str(), pr); else snprintf(tx, sizeof(tx), "Reto de matemáticas: %s", pr);
      if (retoPendiente != n) { retoPendiente = n; pantallasReto = 0; }
      break; }
    case F_PACO: case F_PACO2:
      if (a > 1700000000 && (t.tm_mday == 1 || t.tm_mday == 15) && tipo == F_PACO) snprintf(tx, sizeof(tx), "%s", PACO_SALUD);
      else snprintf(tx, sizeof(tx), "%s", PACO[delDia(hora, N_DE(PACO), tipo == F_PACO2 ? 2 : 0)]);
      break;
    case F_EFEMERIDE: { if (a < 1700000000) return false;
      if (efemRedDia == d && efemRed[0]) {                     // 2.0.1: la de Wikipedia de hoy
        snprintf(tx, sizeof(tx), "Un día como hoy, en %d%s %s (Wikipedia) *", efemRedAnio, efemRedNace ? ", nació" : ":", efemRed); break; }
      int dif; const Efemeride* e = efemerideCercana(t.tm_mon + 1, t.tm_mday, dif); if (!e) return false;
      if (dif == 0) snprintf(tx, sizeof(tx), "Un día como hoy, en %d, %s.", e->anio, e->t);
      else snprintf(tx, sizeof(tx), "Efeméride (%d de %s de %d): %s.", e->dia, MESES_LARGOS[e->mes - 1], e->anio, e->t);
      break; }
    case F_SALUD: snprintf(tx, sizeof(tx), "Salud en casa: %s", CONSEJOS_SALUD[delDia(hora, N_DE(CONSEJOS_SALUD), 0)]); break;
    case F_VERSICULO: {
      if (versoRedDia == d && versoRed[0]) {                   // 2.0.1: el bajado hoy de bible-api.com
        snprintf(tx, sizeof(tx), "Versículo del día: «%s» (%s, Reina-Valera 1909)", versoRed, versoRedCita); break; }
      const Versiculo& v = VERSICULOS[delDia(d, N_VERSICULOS, 0)];
      snprintf(tx, sizeof(tx), "Versículo del día: «%s» (%s, Reina-Valera 1909)", v.t, v.cita); break; }
    case F_VALOR: snprintf(tx, sizeof(tx), "%s", VALORES[delDia(d, N_DE(VALORES), 3)]); break;
    case F_FRASE: snprintf(tx, sizeof(tx), "Frase del día: %s", FRASES_INSPIRAN[delDia(d, N_FRASES, 5)]); break;
    case F_TUMACO: snprintf(tx, sizeof(tx), "Historia de Tumaco: %s", HISTORIA_TUMACO[delDia(d, N_HISTORIA, 0)]); break;
    case F_ENERGIA: snprintf(tx, sizeof(tx), "En casa: %s", CONSEJOS_ENERGIA[delDia(hora, N_DE(CONSEJOS_ENERGIA), 1)]); break;
    case F_STEAM: snprintf(tx, sizeof(tx), "%s", STEAM[delDia(d, N_DE(STEAM), 2)]); break;
    case F_UNIVERSAL: snprintf(tx, sizeof(tx), "Para pensar: %s", FRASES_UNIVERSALES[delDia(d, N_UNIVERSALES, 7)]); break;
    case F_LECTURA: snprintf(tx, sizeof(tx), "%s", LECTURA[delDia(d, N_DE(LECTURA), 1)]); break;
    case F_RESIDUOS: snprintf(tx, sizeof(tx), "Reciclaje: %s", CONSEJOS_RESIDUOS[delDia(hora, N_DE(CONSEJOS_RESIDUOS), 2)]); break;
    case F_ARTE: snprintf(tx, sizeof(tx), "%s", ARTE[delDia(d, N_DE(ARTE), 4)]); break;
    case F_TIEMPO: snprintf(tx, sizeof(tx), "%s", TIEMPO_LIBRE[delDia(d, N_DE(TIEMPO_LIBRE), 3)]); break;
    case F_MATAS: {                                            // según la lluvia del día en Tumaco
      bool tarde = a > 1700000000 && t.tm_hour >= 14;
      if (tarde && !isnan(lluviaHoyMm) && lluviaHoyMm < 1.0f) snprintf(tx, sizeof(tx), "Las matas: hoy casi no ha llovido; agradecen agua al final de la tarde *");
      else if (!isnan(lluviaHoyMm) && lluviaHoyMm >= 5.0f) snprintf(tx, sizeof(tx), "Las matas: hoy llueve; ya tienen agua. Vale la pena revisar que no se encharquen *");
      else snprintf(tx, sizeof(tx), "Las matas: %s", CONSEJOS_MATAS[delDia(hora, N_DE(CONSEJOS_MATAS), 0)]);
      break; }
    case F_CULTIVAR: snprintf(tx, sizeof(tx), "Plantas medicinales en casa: %s", CULTIVAR[delDia(d, N_DE(CULTIVAR), 1)]); break;
    default: return false;
  }
  ponerNombres(tx, sizeof(tx));                    // 2.0.16: {perro}, {nino}, {cocina}
  parte(tx); return true;
}
int turnoFamilia = 0;
// 1.4: qué descarga respalda cada mensaje (para marcar lo viejo)
int datoDeMensaje(int k) {
  if (k >= M_TEMA0) return D_TEMA0 + (k - M_TEMA0);
  if (k >= M_PARTIDO0) return -1;
  auto grupo = [](uint8_t g) { for (int i = 0; i < N_COTIZ; i++) if (cotiz[i].grupo == g) return D_COT0 + i; return -1; };
  auto region = [](uint8_t r) { for (int i = 0; i < N_DIV; i++) if (divs[i].region == r) return D_DIV0 + i; return -1; };
  switch (k) {
    case M_DOLAR: return D_DOLAR;  case M_EUROPA: return region(0); case M_LATAM: return region(1); case M_ASIA: return region(2);
    case M_INDICES: return grupo(G_INDICE); case M_TEC: case M_TEC2: return grupo(G_TEC); case M_COLOMB: return grupo(G_COL);
    case M_BRENT: return D_COT0 + COT_BRENT; case M_ENERGIA: return grupo(G_ENERGIA); case M_METALES: return grupo(G_METAL);
    case M_AGRO: return grupo(G_AGRO); case M_GRANOS: return grupo(G_GRANO); case M_CACAO: return D_COT0 + COT_CACAO;
    case M_CRIPTO: return D_CRIPTO; case M_ECON: return D_BANREP; case M_CREDITO: return D_TASAS;
    case M_TUMACO: case M_HORAS: return D_CLIMA; case M_CLIMA: return D_LLUVIA; case M_CIUDADES: return D_CIUDADES; case M_MUNDO: return D_MUNDO;
    case M_LUNA: return D_MAREA; case M_SISMO: return D_SISMO; case M_F1: return D_F1; case M_MAR: return D_MAR; case M_NASA: return D_NASA;
    default: return -1;
  }
}
// 2.0.2: en los primeros minutos después de conectar no sale nada de lo guardado: solo lo recién bajado.
extern uint32_t tConectada;
bool soloNuevos() { return tConectada && WiFi.status() == WL_CONNECTED && millis() - tConectada < MIN_SOLO_NUEVOS * 60000UL; }
bool armarMensaje(int k) {
  int d = datoDeMensaje(k);
  if (d >= 0 && d < D_TOTAL && deCopia[d] && soloNuevos()) return false;   // 2.0.2
  if (!armarMensajeBase(k)) return false;
  if (d >= 0 && datoViejo(d) && nPartes < 8) { char t[48]; textoDatoViejo(d, t, sizeof(t)); parte(t, 1200); }   // 1.4
  return true;
}
// El siguiente mensaje de la rueda (completa, luego la corta de lo principal).
// Arma el mensaje y devuelve true; false si no hay ningún dato todavía.
bool enPrincipal = false; int posRueda = 0, posPartido = 0, posDeporte = 0, revisadosNot = 0, mostradosNot = 0, cursorNot = 0;
int posCacao = 0, enTanda = 0, intentosFam = 0;   // 2.0
// 2.0: los temas del mercado del cacao ("Cacao: bolsa", "Cacao: clima en África"...)
bool esTemaCacao(const char* n) { return !strncmp(n, "Cacao: ", 7); }
// La hora sale cada 3 mensajes, y junto a ella la temperatura y la lluvia de Tumaco.
#define MENSAJES_ENTRE_HORAS 3
int mensajesSinHora = 0;
int largoRueda() { return enPrincipal ? (int)sizeof(RUEDA_PRINCIPAL) : (int)sizeof(RUEDA_COMPLETA); }
int8_t itemRueda(int i) { return enPrincipal ? RUEDA_PRINCIPAL[i] : RUEDA_COMPLETA[i]; }
void avanzarRueda() { if (++posRueda >= largoRueda()) { posRueda = 0; enPrincipal = !enPrincipal; } }
bool siguienteMensaje0();
bool siguienteMensaje() {                            // 2.0.13: cuenta las pantallas para la respuesta del reto
  escenaPendiente = false;                           // 2.0.32: solo la pone el mensaje del clima que se arme ahora
  if (retoPendiente >= 0 && AJ.familia) { pantallasReto++; if (armarRespuestaReto()) return true; }
  return siguienteMensaje0();
}
// 2.0.33 (como el tablero 2.0.32): el clima de Tumaco y la marea (luna) salen al menos cada 5 minutos, y el
// dólar y el cacao cada 10, intercalados en la vuelta; nunca dos de estos seguidos (de noche no hay rueda).
struct Frecuente { int8_t m; uint32_t cadaMs; uint32_t ultimo; };
Frecuente FRECUENTES[] = { {M_TUMACO, 300000UL, 0}, {M_LUNA, 300000UL, 0}, {M_DOLAR, 600000UL, 0}, {M_CACAO, 600000UL, 0} };
bool ultimoFrecuente = false;
void marcarMostrado(int k) { for (Frecuente& f : FRECUENTES) if (f.m == k) f.ultimo = millis() | 1; }
bool siguienteMensaje0() {
  BLOQUEAR_DATOS;                                    // 1.4: arma el mensaje sin que una descarga cambie un texto a mitad
  if (!ultimoFrecuente) {
    for (Frecuente& f : FRECUENTES)
      if (f.ultimo && millis() - f.ultimo >= f.cadaMs && armarMensaje(f.m)) { f.ultimo = millis() | 1; ultimoFrecuente = true; return true; }
  }
  ultimoFrecuente = false;
  int vueltas = 0;
  while (vueltas < 3 * (int)(sizeof(RUEDA_COMPLETA) + sizeof(RUEDA_PRINCIPAL))) {
    int8_t it = itemRueda(posRueda);
    if (it == -1) {                                    // los partidos de hoy, uno por uno
      while (posPartido < nEquipos) { int k = M_PARTIDO0 + posPartido++; if (armarMensaje(k)) return true; }
      posPartido = 0; avanzarRueda(); vueltas++; continue;
    }
    if (it == -2) {                                    // 1.3: noticias de deportes, todas
      while (posDeporte < nTemas) { int i = posDeporte++; if (esDeporte(temas[i].nombre) && armarMensaje(M_TEMA0 + i)) return true; }
      posDeporte = 0; avanzarRueda(); vueltas++; continue;
    }
    if (it == -4) {                                    // 2.0: noticias del mercado del cacao, después de sus precios
      while (posCacao < nTemas) { int i = posCacao++; if (esTemaCacao(temas[i].nombre) && armarMensaje(M_TEMA0 + i)) return true; }
      posCacao = 0; avanzarRueda(); vueltas++; continue;
    }
    if (it == -5) {                                    // 2.0: mensajes para la familia, FAMILIA_POR_TANDA por tanda
      while (enTanda < FAMILIA_POR_TANDA && intentosFam < N_FAMILIA) {
        int f = turnoFamilia; turnoFamilia = (turnoFamilia + 1) % N_FAMILIA; intentosFam++;
        if (armarFamilia(f)) { enTanda++; return true; }
      }
      enTanda = intentosFam = 0; avanzarRueda(); vueltas++; continue;
    }
    if (it == -3) {                                    // 1.3: las demás noticias, unas cuantas por vuelta y por turnos
      while (nTemas > 0 && mostradosNot < NOTICIAS_POR_VUELTA && revisadosNot < nTemas) {
        int i = cursorNot % nTemas; cursorNot = (i + 1) % nTemas; revisadosNot++;
        if (!esDeporte(temas[i].nombre) && !esTemaCacao(temas[i].nombre) && armarMensaje(M_TEMA0 + i)) { mostradosNot++; return true; }
      }
      mostradosNot = revisadosNot = 0; avanzarRueda(); vueltas++; continue;
    }
    avanzarRueda(); vueltas++;
    if (armarMensaje(it)) { marcarMostrado(it); return true; }
  }
  return false;
}
// 1.9.2: de noche, entre hora y hora, un titular completo de lo más relevante, por turnos
bool temaDeNoche(const char* n) {
  static const char* const R[] = {"Mundo", "Colombia", "Geopolítica", "Guerras", "Pandemias", "Medio ambiente", "Claude y Anthropic"};
  if (esDeporte(n)) return true;
  for (const char* r : R) if (!strcmp(n, r)) return true;
  return false;
}
bool titularDeNoche() {
  BLOQUEAR_DATOS;
  static int cursor = 0;
  for (int v = 0; v < nTemas; v++) {
    int i = (cursor + v) % nTemas;
    if (temaDeNoche(temas[i].nombre) && armarMensaje(M_TEMA0 + i)) { cursor = (i + 1) % nTemas; return true; }
  }
  return false;
}
// 2.0.32 (26-dic, pedido suyo): antes de la pantalla del clima de Tumaco, 3 s de escena según el cielo:
// despejado de día = sol con rayos que giran; de noche = luna y estrellas; parcial = sol y una nube que pasa;
// nublado o niebla = nubes que pasan; lluvia = gotas (más fuerte, más gotas); tormenta = lluvia con rayo. Sin sonido.
#define ESCENA_MS 3000
uint32_t escenaHasta = 0;
Animacion animDeCielo(int cod, bool dia, uint8_t* fuerza) {
  *fuerza = 1;
  if (cod < 0) return AN_NADA;
  if (cod >= 95) { *fuerza = 3; return AN_TORMENTA; }
  if ((cod >= 51 && cod <= 67) || (cod >= 80 && cod <= 82)) {
    *fuerza = (cod == 65 || cod == 67 || cod == 82) ? 3 : (cod == 63 || cod == 81 || cod == 53 || cod == 55) ? 2 : 1; return AN_LLUVIA; }
  if (cod <= 1) return dia ? AN_SOL : AN_NOCHE;
  if (cod == 2) return dia ? AN_PARCIAL : AN_NOCHE;
  return AN_NUBES;                                     // 3 cubierto, 45 y 48 niebla
}
#define PARPADEO_MS 5000      // 1.6: cuánto se queda parpadeando el precio del cacao en pesos
uint32_t parpadeoDesde = 0;
extern EstadoAnim anim; extern uint32_t animUltimo; extern uint8_t animCols[32];
// Empieza un mensaje: si es el del clima, primero la escena (el loop la anima y luego muestra la parte 0)
void empezarMensaje() {
  parteActual = 0;
  if (escenaPendiente) {
    escenaPendiente = false; uint8_t f; Animacion a = animDeCielo(codCielo, esDeDia(minutoDelDia()), &f);
    if (a != AN_NADA) { animEmpezar(anim, a, f, millis()); animUltimo = 0; escenaHasta = (millis() + ESCENA_MS) | 1; return; }
  }
  mostrarParte();
}
void mostrarParte() {
  const Parte& p = partes[parteActual];
  if (p.parpadea) { PANT.fijo(p.t); parpadeoDesde = millis() | 1; }   // quieto; el loop lo hace parpadear
  else PANT.mostrar(p.t, p.entra, p.sale, p.pausa, AJ.velocidad);
  if (parteActual == 0 && sonidoPendiente != SON_NADA) { if (!deNoche()) sonar(sonidoPendiente); sonidoPendiente = SON_NADA; }   // 1.3
}

enum Estado { E_HORA, E_TEXTO, E_AVISO };
// 2.0.6: una pasada de un aviso. Los críticos de marea (puja, mar de leva, oleaje) traen un rótulo
// corto ("¡PUJA!") que primero parpadea quieto ROTULO_SEG segundos; él pidió (23-dic) que esas alarmas
// parpadeen aunque no tengan un fondo distinto. Luego el texto pasa completo, como siempre.
uint32_t rotuloDesde = 0;
// 2.0.8: él pidió (23-dic) que esas alarmas también suenen para advertir el peligro: el zumbador suena
// en cada una de las tres pasadas (la primera ya suena al empezar el aviso). De noche siguen calladas,
// como todo menos sismo y tsunami.
extern int avisoVeces;
// 2.0.28: mientras suena la melodía, lo que está quieto en la matriz (el rótulo del aviso o la hora) parpadea
uint32_t parpadeoSonando = 0; int8_t faseSonando = -1;
EstadoAnim anim; uint32_t animUltimo = 0; uint8_t animCols[32];   // 2.0.29
void alSonar() {
  luzActualizar();
  if (anim.tipo != AN_NADA) {                       // 2.0.29: gotas, rayo o confeti mientras suena
    if (millis() - animUltimo >= ANIM_CUADRO_MS) { animUltimo = millis(); animCuadro(anim, animCols); PANT.puntos(animCols); }
    return;
  }
  if (!parpadeoSonando) return;
  int8_t f = ((millis() - parpadeoSonando) % 650) < 400 ? 1 : 0;
  if (f != faseSonando) { faseSonando = f; PANT.encender(f); }
}
void (*mientrasSuena)() = alSonar;
void sonarParpadeando(Sonido s) { parpadeoSonando = millis() | 1; faseSonando = -1; sonar(s); parpadeoSonando = 0; PANT.encender(true); }
// El sonido del aviso: si su rótulo está quieto, parpadea mientras suena; el tiempo del rótulo empieza al terminar la melodía
// 2.0.29: qué tan fuerte viene la lluvia (1 a 3), por el código del tiempo de ahora y de las próximas horas
// (Open-Meteo, códigos de la OMM: 61/80 ligera, 63/81 moderada, 65/82 fuerte) y por la probabilidad.
uint8_t fuerzaLluvia() {
  int f = 1; int cods[4] = {codCielo, pronH[0].cod, pronH[1].cod, pronH[2].cod};
  for (int c : cods) { if (c == 63 || c == 81 || c == 53 || c == 55) f = f < 2 ? 2 : f; if (c == 65 || c == 82 || c == 67 || c >= 95) f = 3; }
  if (!isnan(lluviaProxHora) && lluviaProxHora >= 90 && f < 2) f = 2;
  return (uint8_t)f;
}
// 2.0.29 (26-dic, pedido suyo): lluvia y tormenta con gotas que caen; triunfos con confeti
// (recibe el sonido y si el rótulo es automático, no el Aviso: el IDE pone los prototipos antes del struct)
Animacion animacionDeAviso(Sonido son, bool rotAuto) {
  if (son == SON_LLUVIA) return AN_LLUVIA;
  if (son == SON_TORMENTA) return AN_TORMENTA;
  if ((son == SON_COLOMBIA || son == SON_VICTORIA) && rotAuto) return AN_CONFETI;   // no en el fichaje (¡FICHA!)
  return AN_NADA;
}
void sonarAviso() {
  if (rotuloDesde) {                               // el rótulo sigue al menos 1,5 s más y en total no menos de ROTULO_SEG
    Animacion an = animacionDeAviso(avisoMostrado.son, avisoMostrado.rotAuto);
    if (an != AN_NADA) { animEmpezar(anim, an, an == AN_TORMENTA ? 3 : fuerzaLluvia(), millis()); animUltimo = 0; }
    uint32_t t0 = millis(); sonarParpadeando(avisoMostrado.son);
    if (an != AN_NADA) { anim.tipo = AN_NADA; PANT.fijo(avisoMostrado.rot); }   // vuelve el rótulo y luego pasa el texto
    uint32_t dur = millis() - t0, falta = dur + 1500 >= ROTULO_SEG * 1000UL ? 1500 : ROTULO_SEG * 1000UL - dur;
    rotuloDesde = (millis() - (ROTULO_SEG * 1000UL - falta)) | 1;
  }
  else sonar(avisoMostrado.son);
}
void pasarAviso() {
  if (avisoMostrado.rot[0] && (!avisoMostrado.rotAuto || avisoVeces == 0)) {   // 2.0.28: el rótulo automático solo en la primera pasada
    PANT.fijo(avisoMostrado.rot); rotuloDesde = millis() | 1;
    if (avisoVeces > 0 && (!deNoche() || avisoMostrado.urgente)) sonarAviso();
  }
  else PANT.mostrar(avisoMostrado.t, EF_CORRER, EF_CORRER, 0, AJ.velocidad);
}
Estado estado = E_HORA; uint32_t tEstado = 0; int prox = 0, avisoVeces = 0, avisoActual = -1; bool bajado = false;
char hora[12] = "", horaMostrada[12] = ""; int climaHora = 0;
int fechaPaso = 0; uint32_t fechaParpadeo = 0; bool fechaCorre = false;
bool enRondaNoche = false; uint32_t ultimaRondaNoche = 0;   // 1.9.2: los datos de noche, por intervalos   // 1.7: 0 falta la fecha, 1 parpadeó "¡Festivo!", 2 ya salió
int villancicoTurno = 0; long villancicoHora = -1;
// 2.0.33 (27-dic, como el tablero 2.0.32): ¿toca la hora en punto? En los primeros 5 minutos de cada hora,
// una vez por hora, todo el año (en Navidad, villancico; el resto del año, las melodías de la hora).
// 2.0.33: la siesta (franja de Ajustes; desde == hasta: sin siesta)
bool enSiesta(int m) { int d = siestaDesde, h = siestaHasta; if (d == h || m < 0) return false; return d < h ? (m >= d && m < h) : (m >= d || m < h); }
int melodiaPedida = -1;                                // 2.0.33: botones de Ajustes (0-2 de la hora, 3-4 de la siesta)
bool horaToca() {
  if (PIN_ZUMBADOR < 0) return false;
  time_t a = time(nullptr); if (a < 1700000000) return false;
  struct tm t; localtime_r(&a, &t);
  if (t.tm_min >= 5) return false;
  long h = (long)(a / 3600); if (h == villancicoHora) return false;
  villancicoHora = h; return true;
}   // 1.1: 0 hora, 1 temperatura, 2 lluvia y humedad
// La hora cae desde arriba y se queda; si cambia el minuto mientras está, entra la nueva.
void mostrarHora(uint32_t quedaMs) {
  strcpy(horaMostrada, hora);
  // 1.3.1: si no cabe (p. ej. "10:45 pm" en 32 columnas), pasa corriendo para que se vea entera
  if (PANT.anchoTexto(hora) > PANT.columnas()) PANT.mostrar(hora, EF_CORRER, EF_CORRER, 0, AJ.velocidad);
  else PANT.mostrar(hora, EF_CAER, EF_SUBIR, quedaMs > 300 ? quedaMs : 300, AJ.velocidad);
}
bool volverATexto = false;                          // 2.0.18: al terminar el aviso, ¿se retoma el mensaje que se cortó?
// 2.0.18: si llegó un aviso, corta lo que esté pasando y sale ya. true si empezó un aviso.
bool avisoAlMomento() {
  // importancia: el de más corta al de menos, nunca al revés (lambdas: el IDE no les arma prototipos)
  auto prioridad = [](const Aviso& a) { return a.son == SON_TSUNAMI ? 3 : a.son == SON_SISMO ? 2 : a.urgente ? 1 : 0; };
  auto devolver = [](const Aviso& a) {             // el cortado vuelve a la cola, de primero (sin quitar uno urgente)
    if (nAvisos >= MAX_AVISOS) { int i = nAvisos - 1; while (i >= 0 && avisos[i].urgente) i--; if (i < 0) return; quitarAviso(i); }
    for (int j = nAvisos; j > 0; j--) avisos[j] = avisos[j - 1];
    avisos[0] = a; nAvisos++;
  };
  bool noche = deNoche();
  {
    std::lock_guard<std::mutex> candado(muAvisos);
    int i = elegirAviso(noche); if (i < 0) return false;
    if (estado == E_AVISO) {
      if (prioridad(avisos[i]) <= prioridad(avisoMostrado)) return false;   // no corta a uno igual o más importante
      Aviso cortado = avisoMostrado; avisoMostrado = avisos[i]; quitarAviso(i); devolver(cortado);
    } else {
      volverATexto = estado == E_TEXTO && parteActual < nPartes;
      avisoMostrado = avisos[i]; quitarAviso(i);
    }
  }
  parpadeoDesde = 0; fechaParpadeo = 0; fechaCorre = false; rotuloDesde = 0; PANT.encender(true);
  if (escenaHasta) { escenaHasta = 0; anim.tipo = AN_NADA; }   // 2.0.32: el aviso corta la escena del clima (después vuelve el mensaje)
  estado = E_AVISO; avisoVeces = 0; avisoActual = 0; pasarAviso();
  if (!noche || avisoMostrado.urgente) sonarAviso();   // 2.0.28: parpadea mientras suena
  return true;
}
// 2.0.28 (26-dic, pedido suyo): en la hora en punto (villancico de diciembre a Reyes) se corta lo que esté
// pasando, la hora parpadea mientras suena la melodía y luego sigue exactamente lo que iba: la misma parte
// del mensaje (desde su comienzo) o la hora. Antes esperaba a que la matriz volviera a la hora.
// 2.0.33 (27-dic, como el tablero 2.0.32): todo el año. En Navidad (hasta Reyes, con la casilla de
// villancicos) suena un villancico; el resto del año rotan Westminster, Arpegio de reloj y Ding-dong; en la
// siesta (1:30 a 4 p. m. de fábrica) rotan la canción de cuna de Brahms (completa) y la Gymnopédie n.º 1 de Satie, bajito (2.0.37).
// De noche no sale ni suena. Los botones de Ajustes tocan cualquiera de las cinco, a cualquier hora.
int cualHora = 0, cualSiesta = 0; String ultimaHoraTocada;
bool horaEnPunto() {
  int prueba = melodiaPedida;
  if (estado == E_AVISO) return false;
  if (prueba < 0 && (deNoche() || !horaToca())) return false;
  melodiaPedida = -1;
  if (escenaHasta) { escenaHasta = 0; anim.tipo = AN_NADA; }               // 2.0.33: la escena se corta antes de sonar (si no, tapaba el parpadeo)
  bool enTexto = estado == E_TEXTO && parteActual < nPartes;
  char hf[16]; horaFija(hf, sizeof(hf)); PANT.encender(true); PANT.fijo(hf);
  parpadeoSonando = millis() | 1; faseSonando = -1;
  time_t a = time(nullptr); struct tm t; localtime_r(&a, &t);
  bool navidad = prueba < 0 && AJ.villancicos && epocaVillancicos(t.tm_mon + 1, t.tm_mday);
  cortarSonido = false;
  if (zumbadorActivo) { zOn(0); pausaZ(120); zOff(); pausaZ(1500); ultimaHoraTocada = "pitido"; }   // 2.0.15: el activo no hace melodías
  else if (navidad) { tocarVillancico(villancicoTurno++, PIN_ZUMBADOR); ultimaHoraTocada = "villancico"; }
  else {
    bool sie = prueba >= 0 ? prueba >= 3 : enSiesta(minutoDelDia());
    int k = prueba >= 0 ? prueba : sie ? 3 + (cualSiesta++ % 2) : (cualHora++ % 3);
    cortarSonido = false; volSuave = sie; notasLigadas(MEL_HORA5[k].m, MEL_HORA5[k].n); volSuave = false;
    ultimaHoraTocada = MEL_HORA5[k].nombre; Serial.printf("[Hora] %s%s\n", MEL_HORA5[k].nombre, sie ? " (siesta, bajito)" : "");
  }
  parpadeoSonando = 0; PANT.encender(true);
  if (enTexto) { parpadeoDesde = 0; mostrarParte(); }                     // la misma parte, desde su comienzo
  else entrarHora();
  return true;
}
void entrarHora() { if (rotuloDesde) { rotuloDesde = 0; PANT.encender(true); }   // 2.0.6
  if (escenaHasta) { escenaHasta = 0; anim.tipo = AN_NADA; }   // 2.0.32
  formato12 = AJ.alternar ? !formato12 : AJ.hora12; estado = E_HORA; tEstado = millis(); bajado = false; climaHora = 0; fechaPaso = 0; mensajesSinHora = 0; textoHora(hora, sizeof(hora)); mostrarHora(SEG_HORA * 1000UL); }

// 2.0.26 (26-dic, pedidos suyos): Ajustes con fondo oscuro, el nombre de la placa a la vista, palomitas de lo
// que quedó guardado (leído de la memoria), un formulario corto solo para la red (guarda rápido desde el
// celular) y botones de prueba de los avisos (gol, sismo, tsunami...), como los tableros.
static String nombrePlaca() { return String("Matriz MAX7219 8x") + String(N_MODULOS * 8); }
static String escH(const String& v) { String o = v; o.replace("&", "&amp;"); o.replace("'", "&#39;"); o.replace("\"", "&quot;"); o.replace("<", "&lt;"); return o; }
static String cabezaAj(const char* titulo) {
  String h = F("<!doctype html><html><head><meta charset='utf-8'><meta name='viewport' content='width=device-width'><title>");
  h += nombrePlaca(); h += F("</title>" CSS_AJ "</head><body>");
  h += "<h1>" + nombrePlaca() + "</h1><p class='sub'>" + String(titulo) + " · versión " VERSION + (WiFi.status() == WL_CONNECTED ? " · matriz.local · " + WiFi.localIP().toString() : String(" · red propia Matriz-Config, 192.168.4.1")) + "</p>";
  return h;
}
// ✓ o ⚠ de cada red, leída de la memoria (no del programa)
static String estadoRedAj(int i) {
  Preferences q; q.begin("matriz", true); char k1[8], k2[8]; snprintf(k1, 8, "ssid%d", i); snprintf(k2, 8, "clave%d", i);
  String n = q.getString(k1, "\x01"); bool clave = q.getString(k2, "").length() > 0; q.end();
  if (n != "\x01" && n.length() && n == AJ.ssid[i]) return String("<p class='ok'>✓ Guardada en la matriz") + (clave ? ", con su clave" : ", sin clave") + "</p>";
  if (AJ.ssid[i].length()) return F("<p class='av'>⚠ Solo está en el programa cargado por cable: toque Guardar para que quede en la matriz</p>");
  return String();
}
static String estadoDatoAj(const char* k, const String& v) {
  Preferences q; q.begin("matriz", true); String n = q.getString(k, "\x01"); q.end();
  if (n != "\x01" && n == v && v.length()) return F("<p class='ok'>✓ Leído de la memoria</p>");
  return String();
}
// Formulario corto: solo la red 1 (lo que hace falta para conectarla). POST pequeño, rápido desde el celular.
void guardarRed() {
  if (AJ.webClave.length() && servidor.arg("wc") != AJ.webClave) { servidor.send(403, "text/plain", "Clave equivocada"); return; }
  String s = servidor.arg("s0"), c = servidor.arg("c0"); s.trim();
  String h = cabezaAj("Red Wi-Fi");
  if (!s.length()) { h += F("<p class='av'>⚠ Escriba el nombre de la red.</p><p><a href='/'>Volver</a></p>"); servidor.send(200, "text/html; charset=utf-8", h); return; }
  bool bien = false;
  { Preferences p; p.begin("matriz", false);
    for (int k = 0; k < 2 && !bien; k++) { p.putString("ssid0", s); if (c.length()) p.putString("clave0", c);
      bien = p.getString("ssid0", "\x01") == s && (!c.length() || p.getString("clave0", "\x01") == c); }
    p.end(); }
  if (!bien) { h += F("<p class='av'>⚠ La memoria de ajustes no aceptó la red. Apague y prenda la matriz y repita.</p><p><a href='/'>Volver</a></p>"); servidor.send(500, "text/html; charset=utf-8", h); return; }
  AJ.ssid[0] = s; if (c.length()) AJ.clave[0] = c; respaldarAjustes();
  h += "<p class='ok' style='font-size:1.1em'>✓ Red 1 guardada en la matriz: <b>" + escH(s) + "</b>" + (c.length() ? " (con su clave)" : " (clave sin cambio)") + "</p>"
       "<p>Leída de vuelta de la memoria. La matriz se reinicia en 3 segundos y se conecta sola cuando la red esté prendida.</p>";
  servidor.send(200, "text/html; charset=utf-8", h);
  delay(3000); ESP.restart();
}
// Botones de prueba: cada uno pasa su aviso con su sonido y su luz, a cualquier hora
struct PruebaAj { const char* id; const char* boton; const char* texto; Sonido son; const char* rot; };
static const PruebaAj PRUEBAS_AJ[] = {
  {"gol", "Gol del América", "PRUEBA: ¡GOL de América de Cali! América 1 - 0 Rival", SON_GOL_AMERICA, nullptr},
  {"bayern", "Gol del Bayern", "PRUEBA: ¡GOL del Bayern Múnich! Bayern 1 - 0 Rival", SON_GOL_BAYERN, nullptr},
  {"colombia", "Triunfo colombiano", "PRUEBA: ¡Colombia gana!", SON_COLOMBIA, nullptr},
  {"ficha", "Fichaje del América", "PRUEBA: América de Cali anuncia un refuerzo", SON_COLOMBIA, "¡FICHA!"},
  {"sismo", "Sismo fuerte", "PRUEBA: SISMO FUERTE cerca de Tumaco", SON_SISMO, nullptr},
  {"sismol", "Sismo lejano", "PRUEBA: sismo lejano", SON_SISMO_LEJANO, nullptr},
  {"tsunami", "Tsunami", "PRUEBA: ALERTA DE TSUNAMI: aléjese de la playa", SON_TSUNAMI, nullptr},
  {"dsube", "Dólar sube", "PRUEBA: el dólar sube fuerte", SON_DOLAR_SUBE, nullptr},
  {"dbaja", "Dólar baja", "PRUEBA: el dólar baja fuerte", SON_DOLAR_BAJA, nullptr},
  {"cacao", "Cacao", "PRUEBA: el cacao se mueve fuerte", SON_CACAO, nullptr},
  {"puja", "Puja", "PRUEBA: puja en Tumaco", SON_PUJA, "¡PUJA!"},
  {"lluvia", "Lluvia", "PRUEBA: lluvia fuerte en Tumaco", SON_LLUVIA, nullptr},
  {"f1", "Fórmula 1", "PRUEBA: arranca la Fórmula 1", SON_F1, nullptr},
  {"ultima", "Última hora", "PRUEBA: última hora", SON_ULTIMA, nullptr},
  {"luz", "Corte de luz", "PRUEBA: corte de luz (Cedenar)", SON_LUZ, nullptr},
  {"agua", "Corte de agua", "PRUEBA: corte de agua (Aguas de Tumaco)", SON_AGUA, nullptr}};
String ultimaPrueba;
void probarAviso() {
  if (AJ.webClave.length() && servidor.arg("wc") != AJ.webClave) { servidor.send(403, "text/plain", "Clave equivocada"); return; }
  String id = servidor.arg("p"); ultimaPrueba = "";
  for (const PruebaAj& x : PRUEBAS_AJ) if (id == x.id) { nuevoAviso(x.texto, true, x.son, x.rot); ultimaPrueba = x.boton; }   // urgente: también de noche
  if (servidor.hasArg("h")) { int k = servidor.arg("h").toInt(); if (k >= 0 && k < 5) { melodiaPedida = k; ultimaPrueba = String("Hora en punto: ") + MEL_HORA5[k].nombre; } }   // 2.0.33
  servidor.sendHeader("Location", "/#pruebas"); servidor.send(303, "text/plain", "");
}
void paginaInicio() {
  auto campo = [](const char* n, const char* et, const String& v, bool clave = false) {
    String h = String("<label>") + et + "</label><input name='" + n + "' value='" + (clave ? String() : escH(v)) + "'";   // 2.0.26: con comillas escapadas
    if (clave) h += " type='password' placeholder='(sin cambio)'";
    return h + ">";
  };
  // 2.0.46 (29-dic, pedido suyo: que siempre quede RAM): la página (unos 20 KB) se manda por partes de 2 KB;
  // antes se armaba entera en la RAM y, al crecer, la iba picando en pedazos.
  servidor.setContentLength(CONTENT_LENGTH_UNKNOWN); servidor.send(200, "text/html; charset=utf-8", "");
  String h; h.reserve(2600); h = cabezaAj("Ajustes");   // 2.0.26: fondo oscuro y el nombre de la placa
  auto volcar = [&]() { if (h.length() > 2048) { servidor.sendContent(h); h = ""; } };
  // 2.0.33 (como el tablero): índice con los íconos para saltar a cada sección
  h += F("<p style='line-height:2.2'><a class='ir' href='#red'>📶 Red</a> <a class='ir' href='#pruebas'>🧪 Pruebas</a> <a class='ir' href='#archivo'>📄 Archivo</a> "
         "<a class='ir' href='#wifi'>📡 Redes</a> <a class='ir' href='#pantalla'>🖥️ Pantalla</a> <a class='ir' href='#avisos'>⚠️ Avisos</a> <a class='ir' href='#umbrales'>📊 Umbrales</a> "
         "<a class='ir' href='#economia'>💹 Economía</a> <a class='ir' href='#noticias'>📰 Noticias</a> <a class='ir' href='#actualizacion'>⬇️ Actualización</a></p>"
         "<style>.ir{display:inline-block;padding:4px 10px;margin:2px;border-radius:14px;background:#2a2f3a;color:#e8e8e8;text-decoration:none;white-space:nowrap}</style>");
  // 2.0.26: red rápida (formulario corto) y pruebas
  h += F("<div class='caja'><h2 id='red' style='margin-top:4px'>📶 Red Wi-Fi (rápido)</h2><form method='post' action='/guardar-red'>");
  volcar();
  if (AJ.webClave.length()) h += campo("wc", "Clave de esta página", "", true);
  h += campo("s0", "Red 1 (nombre exacto de la red del celular)", AJ.ssid[0]); h += estadoRedAj(0);
  volcar();
  h += campo("c0", "Clave", "", true);
  volcar();
  h += F("<button>💾 Guardar la red y reiniciar</button></form></div>");
  volcar();
  h += F("<div class='caja pr' id='pruebas'><h2 style='margin-top:4px'>🧪 Pruebas</h2><small>Cada botón pasa su aviso con su sonido y la luz, a cualquier hora.</small><form method='post' action='/probar'>");
  volcar();
  if (AJ.webClave.length()) h += campo("wc", "Clave de esta página", "", true);
  for (const PruebaAj& x : PRUEBAS_AJ) h += String("<button name='p' value='") + x.id + "'>" + x.boton + "</button>";
  // 2.0.33 (como el tablero): las cinco melodías de la hora en punto, con la hora parpadeando
  h += F("<p><small>🕐 Melodías de la hora en punto (fuera de Navidad rotan las tres; en la siesta, las dos suaves, bajito):</small></p>");
  volcar();
  for (int k = 0; k < 5; k++) h += String("<button name='h' value='") + k + "'>" + (k < 3 ? "" : "Siesta: ") + MEL_HORA5[k].nombre + "</button>";
  h += F("</form>");
  volcar();
  if (ultimaPrueba.length()) h += "<p class='ok'>✓ Prueba enviada: " + ultimaPrueba + "</p>";
  h += F("</div>");
  volcar();
  // 2.0.21: el mismo archivo de los tableros (ajustes_placas.txt): redes y nombres de una vez
  // 2.0.27 (pedido suyo): el selector muestra solo archivos .txt, y si se elige otro, avisa y no lo manda
  h += F("<h2 id='archivo'>📄 Cargar ajustes desde archivo</h2><p>Elija su <b>ajustes_placas.txt</b> (por ejemplo, de Descargas): se guardan sus redes y nombres de una vez y la matriz se reinicia.</p>"
         "<form method='post' action='/cargar-ajustes' id='fa'><input type='file' accept='.txt,text/plain' id='fa_f'><input type='hidden' name='archivo' id='fa_t'><input type='hidden' name='reiniciar' value='1'>");
  if (AJ.webClave.length()) h += campo("wc", "Clave de esta página", "", true);
  h += F("<button type='button' onclick=\"var f=document.getElementById('fa_f').files[0];if(!f){alert('Elija el archivo');return;}if(!/\\.txt$/i.test(f.name)){alert('Ese no es un archivo .txt: elija su ajustes_placas.txt');return;}var r=new FileReader();r.onload=function(){document.getElementById('fa_t').value=r.result;document.getElementById('fa').submit();};r.readAsText(f);\">Cargar ajustes desde archivo</button></form>");
  volcar();
  h += F("<form method='post' action='/guardar'>");
  volcar();
  if (AJ.webClave.length()) h += campo("wc", "Clave de esta página", "", true);
  h += F("<h2 id='wifi'>📶 Wi-Fi (se prueban en orden)</h2>");
  volcar();
  for (int i = 0; i < 4; i++) {
    char n1[8], n2[8], e1[24]; snprintf(n1, 8, "s%d", i); snprintf(n2, 8, "c%d", i); snprintf(e1, 24, "Red %d", i + 1);
    h += campo(n1, e1, AJ.ssid[i]); h += estadoRedAj(i); h += campo(n2, "Clave", "", true);   // 2.0.26: ✓
  }
  // 2.0.3: potencia del Wi-Fi
  h += F("<label>Potencia del Wi-Fi (de fábrica 8,5 dBm: en la Super Mini suele conectar mejor que a toda potencia)</label><select name='wpot'>");
  volcar();
  for (int i = 0; i < N_POTENCIAS; i++) {
    h += "<option value='" + String(POTENCIAS[i].q) + "'" + (AJ.wifiPot == POTENCIAS[i].q ? " selected" : "") + ">" + POTENCIAS[i].txt + "</option>";
  }
  h += F("</select>");
  volcar();
  h += F("<h2 id='pantalla'>🖥️ Pantalla</h2>");
  volcar();
  h += campo("brillo", "Brillo (0 a 15; con 2 o 3 basta el USB)", String(AJ.brillo));
  volcar();
  h += campo("vel", "Velocidad del texto (ms por paso; menos = más rápido)", String(AJ.velocidad));
  volcar();
  h += campo("bnoche", "Brillo de noche (0 a 15)", String(AJ.brilloNoche));
  volcar();
  h += campo("aten", "Brillo bajo desde (hora, p. ej. 21:00 o 21:30)", horaMinTxt(AJ.atenDesde));
  volcar();
  h += campo("sild", "Noche desde (p. ej. 22:00): solo la hora, sin sonido; pasan sismo y tsunami", horaMinTxt(AJ.silDesde));
  volcar();
  h += campo("silh", "Hasta (p. ej. 5:00)", horaMinTxt(AJ.silHasta));
  volcar();
  h += campo("nochem", "De noche, cada cuántos minutos pasan el clima, la luna y un titular (1 a 30; entre medias, la hora)", String(AJ.nocheMin));   // 1.9.2
  volcar();
  h += String("<label><input type='checkbox' name='halt' style='width:auto'") + (AJ.alternar ? " checked" : "") +
       "> La hora alterna: una vez en 12 horas (5:33 pm) y la siguiente en 24 (17:33)</label>";
  h += String("<label><input type='checkbox' name='h12' style='width:auto'") + (AJ.hora12 ? " checked" : "") +
       "> Si no alterna: hora en 12 horas (am/pm); sin marcar, 24 horas</label>";
  h += String("<label><input type='checkbox' name='pres' style='width:auto'") + (AJ.presencia ? " checked" : "") +
       "> Hay un sensor de presencia en el GPIO 3: la matriz se apaga cuando no hay nadie</label>";
  h += campo("ahorro", "Minutos sin nadie para apagar", String(AJ.ahorroMin));
  volcar();
  h += String("<label><input type='checkbox' name='villa' style='width:auto'") + (AJ.villancicos ? " checked" : "") +
       "> Villancicos en la hora en punto, del 1 de diciembre al 6 de enero (nunca de noche)</label>";   // 1.7
  h += F("<h2 id='avisos'>⚠️ Avisos</h2><label>Equipos para el gol (liga de ESPN|nombre, uno por línea)</label><textarea name='eq' rows='4'>");
  volcar();
  h += AJ.equipos; h += F("</textarea>");
  volcar();
  h += campo("bl", "Búsqueda de cortes de luz (vacía = apagada)", AJ.busqLuz);
  volcar();
  h += campo("ba", "Búsqueda de cortes de agua (vacía = apagada)", AJ.busqAgua);
  volcar();
  // 1.3: umbrales, economía y cacao (como el tablero)
  h += F("<h2 id='umbrales'>📊 Umbrales</h2>");
  volcar();
  // 2.0: los ocho de su interés siempre se detienen; los demás, solo con un cambio brusco
  h += campo("stal", "🌡️ La sensación térmica titila cuando pasa de estos grados", String(AJ.stAlerta, 0));   // 2.0.39
  volcar();
  h += campo("uval", "🧢 Con el índice UV desde este valor sale la gorra y el bloqueador (8 = muy alto, según la OMS)", String(AJ.uvAlerta, 0));
  volcar();
  h += campo("brusco", "Los demás indicadores salen solo si cambian más de este % en el día (dólar, euro, bitcoin, Brent, cacao de Colombia, tasa BanRep, inflación y café salen siempre)", String(AJ.umbral, 1));
  volcar();
  h += String("<label><input type='checkbox' name='vtasas' style='width:auto'") + (AJ.verTasas ? " checked" : "") +
       "> Mostrar también las tasas de crédito (usura, interés corriente, libranza, CDT)</label>";
  h += String("<label><input type='checkbox' name='famil' style='width:auto'") + (AJ.familia ? " checked" : "") +
       "> Mensajes para la familia (dato curioso, reto, consejos, el perro, versículo, recordatorio de la noche)</label>";
  // 2.0.14: actualización por internet
  h += F("<h3 id='actualizacion'>⬇️ Actualización por internet</h3>");
  volcar();
  h += campo("urlact", "Carpeta de binarios en GitHub (de fábrica, la del repositorio proyectos-esp32)", AJ.urlAct);
  volcar();
  h += String("<label style='display:flex;align-items:center;gap:12px'><input type='checkbox' name='autoact' style='width:30px;height:30px;flex:none'") + (AJ.autoAct ? " checked" : "") +   // 2.0.30: casilla grande (pedido suyo)
       "> Actualizarse sola (revisa 3 minutos después de conectarse y luego cada 6 horas). Apagada de fábrica: sin marcar, solo con el botón <b>Buscar versión nueva ahora</b></label>";   // 2.0.23
  h += "<p style='color:#f0b429'>Este arranque: " + ultimoArranque + (historialGuardado ? String() : String(" <b>(no se pudo guardar en el historial)</b>")) + "</p>";   // 2.0.30
  volcar();
  { String hist = fsListo ? leerArchivoTexto("/arranques.txt") : String(); hist.replace("&", "&amp;"); hist.replace("<", "&lt;");   // 2.0.24
    String arch = listaArchivos(); arch.replace("&", "&amp;"); arch.replace("<", "&lt;");   // 2.0.30
    { String inv; int fin = hist.length();   // 2.0.30 (pedido suyo): lo más reciente primero
      while (fin > 0) { int ini = hist.lastIndexOf('\n', fin - 2); String l = hist.substring(ini + 1, fin); if (!l.endsWith("\n")) l += "\n"; if (l.length() > 1) inv += l; fin = ini + 1; if (ini < 0) break; }
      hist = inv; }
    // 2.0.44 (28-dic, pedido suyo: "que aparezca la última actualización y el resto recogido para desplegarlo"):
    // a la vista, el arranque más reciente y la última actualización (el arranque más nuevo con una versión
    // distinta de la del arranque anterior); los demás arranques y los archivos, recogidos en "Ver anteriores".
    String primero, resto, ultAct; int nResto = 0;
    { auto verDe = [](const String& l) { int a = l.indexOf(" v"), b = l.indexOf(" n", a + 2); return (a >= 0 && b > a) ? l.substring(a + 2, b) : String(""); };
      String prev; String prevLinea; int i = 0, k = 0;
      while (i < (int)hist.length()) { int f = hist.indexOf('\n', i); if (f < 0) f = hist.length(); String l = hist.substring(i, f); i = f + 1;
        if (!l.length()) continue;
        String v = verDe(l);
        if (k > 0 && !ultAct.length() && v.length() && prev.length() && v != prev) ultAct = prevLinea;   // la de arriba trajo versión nueva
        if (k++ == 0) primero = l; else { resto += "<div style='color:#9aa0a6;padding:3px 8px'>" + l + "</div>"; nResto++; }
        prev = v; prevLinea = l; } }
    String ua;
    if (ultAct.length()) { int a = ultAct.indexOf(" v"), b = ultAct.indexOf(" n", a + 2); String v = (a >= 0 && b > a) ? ultAct.substring(a + 2, b) : String("");
      int c = ultAct.indexOf(' '); ua = "⬆️ Última actualización: <b>versión " + v + "</b>, en el arranque " + ultAct.substring(0, c > 0 ? c : 0) + (ultAct == primero ? " (este)" : "") + "."; }
    else if (primero.length()) ua = "⬆️ Última actualización: no aparece en los arranques guardados (todos con la versión " + String(VERSION) + ").";
    h += "<div style='border:1px solid #f0b429;border-radius:8px;padding:6px 10px;margin:8px 0'><p style='color:#f0b429;margin:2px 0 6px'>🕘 Historial de arranques</p>";
    if (ua.length()) h += "<p style='margin:4px 0 6px'>" + ua + "</p>";
    if (primero.length()) h += "<div style='font-size:.85em;font-family:monospace;background:#fff;color:#111;padding:6px 8px;border-radius:6px;margin:4px 0'>" + primero + "</div>";
    h += "<details style='margin-top:6px'><summary style='color:#f0b429;cursor:pointer'>Ver las " + String(nResto) + " actualizaciones anteriores y los archivos</summary><div style='font-size:.85em;font-family:monospace'>" + resto +
         "</div><p style='color:#f0b429;margin:6px 0 2px'>Archivos en la memoria de la matriz</p><pre style='font-size:.8em;white-space:pre-wrap;color:#ffe2a6'>" + arch + "</pre></details></div>"; }
  h += F("<p><small>Antes de instalar, la matriz guarda una copia de todos los ajustes, y no instala una versión compilada con otro núcleo (este es el " NUCLEO_PLACA ") ni con otro ESP-IDF.</small></p>");
  volcar();
  { Preferences q; q.begin("matriz", true); size_t libres = q.freeEntries(); q.end();   // 2.0.19
    h += String("<p><small>Versión ") + VERSION + ". " + estadoActualiza + " Memoria: " + memoriaTxt() + ". Memoria de ajustes: " + String((int)libres) + " lugares libres" + (libres < 40 ? " (poca: avise)" : "") + ". " +
         (LittleFS.exists("/respaldo.txt") ? "Respaldo de redes y nombres: guardado aparte." : "Respaldo de redes y nombres: todavía no hay (se hace al guardar una red).") + "</small></p>"; }
  { const char* zt[3] = { "Pasivo (piezo) en el GPIO 10: hace las melodías", "Activo en el GPIO 10: pita solo, un solo tono", "Los dos: pasivo en el GPIO 10 y activo en el GPIO 5 (las alarmas fuertes suenan en los dos)" };   // 2.0.25
    h += F("<label>🔔 Zumbador</label><select name='zmodo'>");
    for (int i = 0; i < 3; i++) h += String("<option value='") + i + "'" + (zumbadorModo == i ? " selected" : "") + ">" + zt[i] + "</option>";
    h += F("</select>");
    // 2.0.31 (pedido suyo): volumen de melodías y avisos; sismo y tsunami siempre a todo volumen
    h += String("<label>🔊 Volumen de melodías y avisos: <b id='volv'>") + volumenZ + " %</b></label><input type='range' name='vol' min='10' max='100' step='10' value='" + volumenZ +
         "' oninput=\"document.getElementById('volv').textContent=this.value+' %'\" style='width:100%'>";
    h += zumbadorModo == 1 ? F("<p><small>Con el zumbador activo el volumen no se puede bajar: solo prende o apaga.</small></p>")
                           : F("<p><small>Sismo y tsunami suenan siempre a todo volumen. Pruebe el volumen con los botones de Pruebas.</small></p>"); }
  { char d[8], t[8]; snprintf(d, sizeof d, "%02d:%02d", siestaDesde / 60, siestaDesde % 60); snprintf(t, sizeof t, "%02d:%02d", siestaHasta / 60, siestaHasta % 60);   // 2.0.33
    h += String("<label>😴 Siesta: desde</label><input type='time' name='sied' value='") + d + "'><label>😴 Siesta: hasta</label><input type='time' name='sieh' value='" + t + "'><p><small>En la siesta la hora en punto suena bajito y relajante. Con la misma hora en las dos, no hay siesta.</small></p>"; }
  { // 2.0.21: LED RGB de 4 patas (rojo GPIO 0, verde GPIO 20, azul GPIO 21)
    const char* tipos[3] = { "Sin LED", "Cátodo común (pata larga a GND)", "Ánodo común (pata larga a 3V3)" };
    h += F("<label>💡 LED RGB de 4 patas: un color por aviso (rojo GPIO 0, verde GPIO 20, azul GPIO 21)</label><select name='luztipo'>");
    for (int i = 0; i < 3; i++) h += String("<option value='") + i + "'" + (luzTipo == i ? " selected" : "") + ">" + tipos[i] + "</option>";
    h += F("</select>");
    h += campo("luzseg", "Segundos que parpadea cada aviso (3 a 120; sismo y tsunami, el doble)", String(luzSeg));
    h += campo("luzbri", "Brillo del LED (1 a 100 %)", String(luzBrillo)); }
  // 2.0.16: nombres de la casa (quedan en la placa; el programa publicado en GitHub no los lleva)
  h += F("<h3>🏠 Nombres de la casa</h3>");
  volcar();
  h += campo("nsalu", "A quién saluda: ¡Buenas noches, ...! (de fábrica: familia)", AJ.saludo); h += estadoDatoAj("nsalu", AJ.saludo);
  volcar();
  h += campo("nnino", "Nombre del niño de los retos (vacío: Reto de matemáticas)", AJ.nino); h += estadoDatoAj("nnino", AJ.nino);
  volcar();
  h += campo("ncoci", "Quién cocina el arroz en los retos", AJ.cocina); h += estadoDatoAj("ncoci", AJ.cocina);
  volcar();
  h += campo("nperr", "Nombre del perro (de fábrica: el perro)", AJ.perro); h += estadoDatoAj("nperr", AJ.perro);
  volcar();
  h += F("<h3>⚽ Fichajes del América de Cali</h3>");
  volcar();
  h += campo("liga1", "Arranque de la Liga I (MM-DD; 2027: 01-23)", AJ.liga1);
  volcar();
  h += campo("liga2", "Arranque de la Liga II (MM-DD)", AJ.liga2);
  volcar();
  h += campo("fichd", "Avisar desde cuántos días antes de cada arranque (0 = nunca)", String(AJ.fichDias));
  volcar();
  h += campo("dmin", "Aviso si el dólar baja de (COP; 0 = sin aviso)", String(AJ.dolarMin, 0));
  volcar();
  h += campo("dmax", "Aviso si el dólar sube de (COP; 0 = sin aviso)", String(AJ.dolarMax, 0));
  volcar();
  h += campo("cacbase", "Cacao: referencia en COP/kg (bolsa de NY en pesos; 0 = tomar el de hoy)", String(AJ.cacaoBase, 0));
  volcar();
  h += campo("cacpct", "Cacao: aviso si se aleja este % arriba o abajo (0 = sin aviso)", String(AJ.cacaoPct, 1));
  volcar();
  h += F("<h2 id='economia'>💹 Economía (a mano, como el tablero)</h2>");
  volcar();
  h += campo("tbr", "Tasa del Banco de la República % (respaldo: la placa la baja sola)", String(AJ.tasaBR, 2));
  volcar();
  h += campo("infl", "Inflación anual % (DANE)", String(AJ.inflacion, 2));
  volcar();
  h += campo("infla", "Inflación del mes anterior % (para el triangulito)", String(AJ.inflacionAnt, 2));
  volcar();
  h += campo("inflm", "Mes de la inflación (ene, feb...)", AJ.inflMes);
  volcar();
  h += campo("desem", "Desempleo % (DANE)", String(AJ.desempleo, 1));
  volcar();
  h += campo("desema", "Desempleo anterior % (para el triangulito)", String(AJ.desempleoAnt, 1));
  volcar();
  h += campo("desemm", "Mes del desempleo", AJ.desempMes);
  volcar();
  h += campo("usura", "Usura % (respaldo: la placa la calcula de la Superfinanciera)", String(AJ.usura, 2));
  volcar();
  h += campo("usuram", "Mes de la usura", AJ.usuraMes);
  volcar();
  h += campo("poplib", "Banco Popular libranza % (respaldo; 0 = no se muestra)", String(AJ.popLib, 2));
  volcar();
  h += campo("popcdt", "Banco Popular CDT % (respaldo; 0 = no se muestra)", String(AJ.popCdt, 2));
  volcar();
  h += campo("cacref", "Precio del cacao seco en Colombia, COP/kg (respaldo: la placa lo lee de Agronet)", String(AJ.cacaoRef, 0));
  volcar();
  h += campo("cacrefm", "Mes de ese precio", AJ.cacaoRefMes);
  volcar();
  h += campo("cacseg", "Segundos que se queda parpadeando el cacao de Colombia (3 a 30)", String(AJ.cacaoColSeg));   // 1.9.2
  volcar();
  h += F("<h2 id='noticias'>📰 Noticias</h2><label>Temas (nombre|búsqueda de Google Noticias, uno por línea; los deportes van primero)</label><textarea name='temas' rows='10'>");
  volcar();
  h += AJ.temasTxt; h += F("</textarea>");
  volcar();
  h += F("<button>💾 Guardar y reiniciar</button></form>"
         "<form method='post' action='/actualizar'><button>⬇️ Buscar versión nueva ahora</button></form></body></html>");
  servidor.sendContent(h); servidor.sendContent("");   // 2.0.46: lo que queda y el final
}
void guardar() {
  if (AJ.webClave.length() && servidor.arg("wc") != AJ.webClave) { servidor.send(403, "text/plain", "Clave equivocada"); return; }
  Preferences p; p.begin("matriz", false);
  for (int i = 0; i < 4; i++) {
    char n1[8], n2[8], k1[8], k2[8]; snprintf(n1, 8, "s%d", i); snprintf(n2, 8, "c%d", i); snprintf(k1, 8, "ssid%d", i); snprintf(k2, 8, "clave%d", i);
    String s = servidor.arg(n1); s.trim(); p.putString(k1, s);
    if (servidor.arg(n2).length()) p.putString(k2, servidor.arg(n2));
    if (!s.length()) p.putString(k2, "");
  }
  p.putInt("brillo", constrain(servidor.arg("brillo").toInt(), 0, 15));
  p.putInt("vel", constrain(servidor.arg("vel").toInt(), 10, 200));
  p.putInt("bnoche", constrain(servidor.arg("bnoche").toInt(), 0, 15));
  p.putInt("wpot", potenciaValida(servidor.arg("wpot").toInt()));   // 2.0.3
  p.putBool("pres", servidor.hasArg("pres")); p.putBool("h12", servidor.hasArg("h12")); p.putInt("ahorro", constrain(servidor.arg("ahorro").toInt(), 1, 120));
  p.putInt("sildm", leerHoraMin(servidor.arg("sild"), AJ.silDesde)); p.putInt("silhm", leerHoraMin(servidor.arg("silh"), AJ.silHasta));
  p.putInt("atenm", leerHoraMin(servidor.arg("aten"), AJ.atenDesde)); p.putBool("halt", servidor.hasArg("halt")); p.putBool("villa", servidor.hasArg("villa")); p.putInt("cacseg", constrain(servidor.arg("cacseg").toInt() > 0 ? servidor.arg("cacseg").toInt() : AJ.cacaoColSeg, 3, 30)); p.putInt("nochem", constrain(servidor.arg("nochem").toInt() > 0 ? servidor.arg("nochem").toInt() : AJ.nocheMin, 1, 30));
  // 1.3: números con coma o punto
  auto num = [](const char* k, float def) { String v = servidor.arg(k); v.trim(); v.replace(",", "."); return v.length() ? v.toFloat() : def; };
  p.putFloat("dmin", num("dmin", AJ.dolarMin)); p.putFloat("dmax", num("dmax", AJ.dolarMax));
  p.putFloat("cacbase", num("cacbase", AJ.cacaoBase)); p.putFloat("cacpct", num("cacpct", AJ.cacaoPct));
  p.putFloat("tbr", num("tbr", AJ.tasaBR)); p.putFloat("infl", num("infl", AJ.inflacion)); p.putFloat("infla", num("infla", AJ.inflacionAnt));
  p.putFloat("desem", num("desem", AJ.desempleo)); p.putFloat("desema", num("desema", AJ.desempleoAnt));
  p.putFloat("usura", num("usura", AJ.usura)); p.putFloat("poplib", num("poplib", AJ.popLib)); p.putFloat("popcdt", num("popcdt", AJ.popCdt));
  p.putFloat("cacref", num("cacref", AJ.cacaoRef)); p.remove("cacsum");   // 2.0.34: ya no se suma nada
  p.putFloat("stal", constrain(num("stal", AJ.stAlerta), 25.0f, 50.0f)); p.putFloat("uval", constrain(num("uval", AJ.uvAlerta), 1.0f, 15.0f));   // 2.0.39
  p.putFloat("brusco", constrain(num("brusco", AJ.umbral), 0.5f, 50.0f)); p.putBool("vtasas", servidor.hasArg("vtasas")); p.putBool("famil", servidor.hasArg("famil"));   // 2.0
  { String u = servidor.arg("urlact"); u.trim(); p.putString("urlact", u); p.putBool("autoact2", servidor.hasArg("autoact")); }   // 2.0.14; 2.0.23: clave nueva (apagada de fábrica)
  { auto txt = [&](const char* k) { String v = servidor.arg(k); v.trim(); p.putString(k, v); };   // 2.0.16
    txt("nsalu"); txt("nnino"); txt("ncoci"); txt("nperr"); txt("liga1"); txt("liga2");
    p.putInt("fichd", constrain(servidor.arg("fichd").length() ? servidor.arg("fichd").toInt() : AJ.fichDias, 0, 180)); }
  if (servidor.hasArg("zmodo")) { int zm = constrain(servidor.arg("zmodo").toInt(), 0, 2); p.putInt("zmodo", zm); p.putBool("zactivo", zm == 1); }   // 2.0.25
  if (servidor.hasArg("vol")) p.putInt("vol", constrain(servidor.arg("vol").toInt(), 10, 100));   // 2.0.31
  { auto minutos = [](const String& v) { int c = v.indexOf(':'); if (c < 1) return -1; int h = v.substring(0, c).toInt(), m = v.substring(c + 1).toInt(); return (h >= 0 && h < 24 && m >= 0 && m < 60) ? h * 60 + m : -1; };   // 2.0.33
    int d = minutos(servidor.arg("sied")), t = minutos(servidor.arg("sieh")); if (d >= 0) p.putInt("sied", d); if (t >= 0) p.putInt("sieh", t); }
  if (servidor.hasArg("luztipo")) { p.putInt("luztipo", constrain(servidor.arg("luztipo").toInt(), 0, 2));   // 2.0.21
    p.putInt("luzseg", constrain(servidor.arg("luzseg").length() ? servidor.arg("luzseg").toInt() : luzSeg, 3, 120));
    p.putInt("luzbri", constrain(servidor.arg("luzbri").length() ? servidor.arg("luzbri").toInt() : luzBrillo, 1, 100)); }
  p.putString("inflm", servidor.arg("inflm")); p.putString("desemm", servidor.arg("desemm"));
  p.putString("usuram", servidor.arg("usuram")); p.putString("cacrefm", servidor.arg("cacrefm"));
  bool temasOk = true;                             // 2.0.19: la lista de temas va a /temas.txt, no a la NVS
  if (servidor.hasArg("temas")) { String t = servidor.arg("temas"); temasOk = guardarTemasArchivo(t); if (temasOk) { p.remove("temasb"); p.remove("temas"); } p.putInt("temasv", 22); }   // 2.0.43: 22; 2.0: 20 = ya trae los temas del cacao; 2.0.8: 21 = Spotify y streaming aparte
  p.putString("equipos", servidor.arg("eq")); p.putInt("eqv", 216); p.putString("bluz", servidor.arg("bl")); p.putString("bagua", servidor.arg("ba"));
  p.end();
  // 2.0.19: se comprueba que lo importante quedó guardado (redes y nombres); si la memoria falló, se avisa y no reinicia
  bool ok = temasOk;
  { Preferences q; q.begin("matriz", true);
    for (int i = 0; i < 4; i++) { char n1[8], k1[8]; snprintf(n1, 8, "s%d", i); snprintf(k1, 8, "ssid%d", i); String v = servidor.arg(n1); v.trim(); if (q.getString(k1, "\x01") != v) ok = false; }
    for (const char* k : {"nsalu", "nnino", "ncoci", "nperr"}) { String v = servidor.arg(k); v.trim(); if (q.getString(k, "\x01") != v) ok = false; }
    q.end(); }
  if (!ok) {
    servidor.send(500, "text/html; charset=utf-8", "<meta charset='utf-8'>" CSS_AJ "<p><b>⚠ No se pudo guardar todo.</b> La memoria de ajustes de la placa no aceptó los cambios. "
                  "Vuelva atrás y guarde otra vez; si sigue igual, apague y prenda la matriz y repita.</p><p><a href='/'>Volver a Ajustes</a></p>");
    Serial.println("[Ajustes] el guardado falló"); return;
  }
  { String h = cabezaAj("Guardado"); Preferences q; q.begin("matriz", true);   // 2.0.26: lo guardado, leído de la memoria
    h += F("<p class='ok' style='font-size:1.1em'>✓ Guardado. Esto quedó en la memoria de la matriz:</p><ul>");
    for (int i = 0; i < 4; i++) { char k1[8], k2[8]; snprintf(k1, 8, "ssid%d", i); snprintf(k2, 8, "clave%d", i); String n = q.getString(k1, "");
      if (n.length()) h += "<li class='ok'>✓ Red " + String(i + 1) + ": " + escH(n) + (q.getString(k2, "").length() ? " (con su clave)" : " (sin clave)") + "</li>"; }
    const char* nk[4] = {"nsalu", "nnino", "ncoci", "nperr"}; const char* nt[4] = {"Saludo", "Niño", "Quién cocina", "Perro"};
    for (int i = 0; i < 4; i++) { String v = q.getString(nk[i], ""); if (v.length()) h += String("<li class='ok'>✓ ") + nt[i] + ": " + escH(v) + "</li>"; }
    q.end(); h += F("</ul><p>La matriz se reinicia en 3 segundos.</p>");
    servidor.send(200, "text/html; charset=utf-8", h); }
  respaldarAjustes();
  delay(3000); ESP.restart();
}

// 1.4: bienvenida al encender. El saludo según la hora sale como primer mensaje cuando el reloj se
// pone en hora (2.0.2: la bienvenida va después de conectar, así que casi siempre ya hay hora).
// 2.0: saludo para toda la familia ("¡Hola!", "familia"; luego "¡Buenas noches, familia!"), sin nombre.
void esperarPantalla() { while (!PANT.termino()) { delay(1); } }
void bienvenida() {
  char t[80];
  aMatriz("¡Hola!", t, sizeof(t)); PANT.mostrar(t, EF_ABRIR, EF_CERRAR, 900, AJ.velocidad / 2 + 5); esperarPantalla();
  luzPrueba();                                     // 2.0.21: rojo, verde y azul: prueba del LED RGB
  sonar(SON_INICIO);                               // 2.0.21: bienvenida melódica y suave (antes, la fanfarria de victoria)
  snprintf(t, sizeof(t), "%s", AJ.saludo.c_str()); char m[80]; aMatriz(t, m, sizeof(m));   // 2.0: "familia" (va en la sala)
  // 2.0.4: el saludo a la familia no cabe quieto: pasa corriendo
  if (PANT.anchoTexto(m) <= PANT.columnas()) PANT.mostrar(m, EF_CAER, EF_SUBIR, 900, AJ.velocidad / 2 + 5);
  else PANT.mostrar(m, EF_CORRER, EF_CORRER, 0, AJ.velocidad);
  esperarPantalla();
  // 1.9.5: la versión del programa al encender (él lo pidió). 2.0.8: más discreta, al final del mismo
  // texto que corre, en vez de quedarse quieta 2 segundos
  snprintf(m, sizeof(m), "Tablero informativo Tumaco   v%s", VERSION); aMatriz(m, t, sizeof(t));
  PANT.mostrar(t, EF_CORRER, EF_CORRER, 0, AJ.velocidad); esperarPantalla();
}
// "¡Buenas tardes, familia!" según la hora; 2.0.8: en la temporada que se acerca,
// con "¡Feliz Navidad!" o "¡Feliz Año Nuevo!" en el mismo saludo
void textoSaludo(time_t a, char* t, size_t n) {
  struct tm tt; localtime_r(&a, &tt);
  const char* s = tt.tm_hour >= 5 && tt.tm_hour < 12 ? "Buenos días" : (tt.tm_hour >= 12 && tt.tm_hour < 19 ? "Buenas tardes" : "Buenas noches");
  snprintf(t, n, "¡%s, %s!", s, AJ.saludo.c_str());         // 2.0: "¡Buenas noches, familia!"
  const char* temp = saludoTemporada(tt.tm_mon + 1, tt.tm_mday);
  if (temp) { strlcat(t, " ", n); strlcat(t, temp, n); }
}
// Saludo según la hora, una vez, cuando el reloj ya está en hora
void saludoSiToca() {
  static bool hecho = false; if (hecho) return;
  time_t a = time(nullptr); if (a < 1700000000) return;
  hecho = true; char t[120]; textoSaludo(a, t, sizeof(t));
  nuevoAviso(t, true, SON_NADA);                   // pasa también de noche, sin sonido
}
// 2.0: recordatorio de la noche (RECORDATORIO_NOCHE_MIN antes de la hora de la noche, una vez) y
// "¡Buenos días, familia!" cuando termina la noche. Tono indirecto, sin sonido.
void avisosDelDia() {
  time_t a = time(nullptr); if (a < 1700000000) return;
  struct tm t; localtime_r(&a, &t); int m = t.tm_hour * 60 + t.tm_min; long d = diaLocal();
  static long recordado = -1, saludado = -1; static bool eraNoche = false;
  int desde = (AJ.silDesde - RECORDATORIO_NOCHE_MIN + 1440) % 1440;
  if (AJ.familia && recordado != d && enSilencio(m, desde, AJ.silDesde)) { recordado = d; char rn[200]; snprintf(rn, sizeof(rn), "%s", RECORDATORIO_NOCHE); ponerNombres(rn, sizeof(rn)); nuevoAviso(rn, false, SON_NADA); }
  bool noche = deNoche();
  if (eraNoche && !noche && saludado != d) { saludado = d; char s[120]; snprintf(s, sizeof(s), "¡Buenos días, %s!", AJ.saludo.c_str());
    const char* temp = saludoTemporada(t.tm_mon + 1, t.tm_mday); if (temp) { strlcat(s, " ", sizeof(s)); strlcat(s, temp, sizeof(s)); }   // 2.0.8
    nuevoAviso(s, false, SON_NADA); }
  eraNoche = noche;
}
// Red propia para los Ajustes (Matriz-Config); con aviso corriendo si se pide
void abrirRedAjustes(bool conAviso) {
  WiFi.mode(WIFI_AP_STA); WiFi.softAP(AP_NOMBRE, AP_CLAVE); apActivo = true;
  prepararRadio();                                 // 2.0.3: al cambiar de modo se repone la potencia
  char u[120], t[120]; snprintf(u, sizeof(u), "Sin Wi-Fi. Conéctese a %s (clave %s) y abra 192.168.4.1", AP_NOMBRE, AP_CLAVE);
  aMatriz(u, t, sizeof(t));                        // 2.0.3: con la tilde de la matriz (antes salía sin convertir)
  if (conAviso) { PANT.mostrar(t, EF_CORRER, EF_CORRER, 0, AJ.velocidad); while (!PANT.termino()) { servidor.handleClient(); delay(1); } }
  else if (!redesConfiguradas()) nuevoAviso(t);
  // 2.0.6: con redes guardadas la red de Ajustes se abre callada (él no quiere ver el proceso del Wi-Fi);
  // queda anotado en el Monitor Serie y en el manual
  Serial.printf("[Wi-Fi] red de Ajustes abierta: %s (clave %s), 192.168.4.1\n", AP_NOMBRE, AP_CLAVE);
}
// Lo que se hace una vez al quedar conectada (al encender o después, en el loop)
void alConectar() {
  redLista = true; tConectada = millis() | 1;
  if (MDNS.begin("matriz")) MDNS.addService("http", "tcp", 80);
  // 2.0.3: mensaje claro de conexión lograda, con la señal en palabras y en dBm
  int r = WiFi.RSSI();
  char t[160]; snprintf(t, sizeof(t), "¡Conexión lista! Red %s, señal %s (%d dBm), IP %s", WiFi.SSID().c_str(), calidadSenal(r), r, WiFi.localIP().toString().c_str());
  nuevoAviso(t, false, SON_WIFI);                  // 2.0.6: el único mensaje de la red, ya conectada
}

// 2.0.33 (27-dic, pedido suyo, como el tablero 2.0.34): el botón BOOT (GPIO 9). La interrupción anota al
// instante cuándo se oprime y cuándo se suelta, así no se pierde aunque la matriz esté ocupada.
// 2.0.38 (28-dic, pedido suyo, igual que el tablero):
//   toque corto: silencia la alarma que está sonando (si no suena nada, no hace nada)
//   unos 2 s: pasa una vez la red, la IP, la señal y la versión (al soltarlo)
//   unos 4 s: busca a mano una versión nueva en GitHub: "Buscando versión nueva..." y luego el resultado
volatile uint32_t bootAbajo = 0, bootArriba = 0;
void IRAM_ATTR bootCambio() {
  if (digitalRead(PIN_BOOT) == LOW) { bootAbajo = millis() | 1; bootArriba = 0; cortarSonido = true; }   // silencia al oprimir
  else if (bootAbajo) bootArriba = millis() | 1;
}
String textoRed() {
  char t[200];
  if (WiFi.status() == WL_CONNECTED) {
    int r = WiFi.RSSI();
    snprintf(t, sizeof t, "Red %s, IP %s, matriz.local, señal %s (%d dBm), versión %s", WiFi.SSID().c_str(), WiFi.localIP().toString().c_str(), calidadSenal(r), r, VERSION);
  } else if (apActivo) snprintf(t, sizeof t, "Sin red: conéctese a %s, IP 192.168.4.1, versión %s", AP_NOMBRE, VERSION);
  else snprintf(t, sizeof t, "Sin red: buscando las redes guardadas, versión %s", VERSION);
  return String(t);
}
void avisoUnaVez(const String& txt) {               // como un aviso urgente (sale también de noche), una sola pasada, sin sonido
  { std::lock_guard<std::mutex> candado(muAvisos);
    if (nAvisos >= MAX_AVISOS) quitarAviso(nAvisos - 1);
    for (int j = nAvisos; j > 0; j--) avisos[j] = avisos[j - 1];
    Aviso& a = avisos[0]; memset(&a, 0, sizeof a);
    aMatriz(txt.c_str(), a.t, sizeof a.t); a.urgente = true; a.son = SON_NADA; a.unaVez = true; nAvisos++; }
  Serial.printf("[BOOT] %s\n", txt.c_str());
}
void avisoRed() { avisoUnaVez(textoRed()); }
bool bootBuscando = false; uint32_t bootBuscaDesde = 0;
void bootBuscarVersion() {
  if (WiFi.status() != WL_CONNECTED) { avisoUnaVez("Sin red: no se puede buscar una versión nueva. Versión " VERSION); return; }
  estadoActualiza = "Buscando versión nueva en GitHub..."; pedirActualiza = true; bootBuscando = true; bootBuscaDesde = millis();
  avisoUnaVez("Buscando versión nueva en GitHub... (esta es la " VERSION ")");
}
void revisarBoot() {
  if (bootBuscando) {                               // 2.0.38: cuando la búsqueda termina, se muestra el resultado
    String e = estadoActualiza;
    if (!pedirActualiza && e.length() && e.indexOf("Buscando") < 0) { bootBuscando = false; avisoUnaVez(e); }
    else if (millis() - bootBuscaDesde > 120000UL) { bootBuscando = false; avisoUnaVez("No hubo respuesta de GitHub. Pruebe otra vez más tarde."); }
  }
  uint32_t abajo = bootAbajo, arriba = bootArriba;
  if (!abajo) return;
  uint32_t dur = (arriba ? arriba : millis()) - abajo;
  if (dur >= BOOT_BUSCAR_MS) { bootAbajo = 0; bootArriba = 0; bootBuscarVersion(); return; }   // 4 s (aún oprimido o ya suelto)
  if (!arriba) return;                                                                          // sigue oprimido: espera
  bootAbajo = 0; bootArriba = 0;
  if (dur >= BOOT_MS) avisoRed();                    // soltado entre 2 y 4 s
  // toque corto: ya silenció al oprimir
}
void setup() {
  Serial.begin(115200);
  fsListo = LittleFS.begin(false);                 // 1.6: memoria de archivos (2.0.19: antes de los ajustes: los temas están ahí)
  if (!fsListo) { fsFormateada = true; fsListo = LittleFS.begin(true); }   // 2.0.24: si hubo que formatearla, queda anotado
  cargarAjustes();
  revisarIntento();                                // 2.0.17: ¿falló una versión que se intentó instalar?
  { Preferences p; p.begin("ota", false); if (p.getString("pend", "").length()) { instalarLimpio = true; p.remove("pend"); } p.end(); }   // 2.0.45
  anotarArranque();                                // 2.0.24: historial de arranques para diagnóstico
  cargarCopia();                                   // 1.4: lo último guardado, con la hora del dato
  PANT.iniciar(); PANT.brillo(AJ.brillo);
  randomSeed(esp_random());
  if (PIN_ZUMBADOR >= 0) pinMode(PIN_ZUMBADOR, OUTPUT);
  if (PIN_ZUMBADOR2 >= 0) { pinMode(PIN_ZUMBADOR2, OUTPUT); digitalWrite(PIN_ZUMBADOR2, LOW); }   // 2.0.25: segundo zumbador (activo)
  if (PIN_PRESENCIA >= 0) pinMode(PIN_PRESENCIA, INPUT_PULLDOWN);
  if (PIN_BOOT >= 0) { pinMode(PIN_BOOT, INPUT_PULLUP); attachInterrupt(digitalPinToInterrupt(PIN_BOOT), bootCambio, CHANGE); }   // 2.0.33
  luzIniciar();                                    // 2.0.21: LED RGB apagado al arrancar
  WiFi.mode(WIFI_STA); WiFi.persistent(false); WiFi.setAutoReconnect(false);
  prepararRadio();                                 // 2.0.3: radio despierto, todos los canales, mejor señal
  configTzTime("<-05>5", "pool.ntp.org", "time.google.com");     // Colombia, UTC-5
  servidor.on("/", HTTP_GET, paginaInicio);
  servidor.on("/guardar", HTTP_POST, guardar);
  servidor.on("/actualizar", HTTP_POST, paginaActualizar);   // 2.0.14
  servidor.on("/redes.json", HTTP_GET, paginaRedes);         // 2.0.20
  servidor.on("/cargar-ajustes", HTTP_POST, paginaCargarAjustes);   // 2.0.21: ajustes_placas.txt
  servidor.on("/guardar-red", HTTP_POST, guardarRed);        // 2.0.26: formulario corto de la red
  servidor.on("/probar", HTTP_POST, probarAviso);            // 2.0.26: botones de prueba
  servidor.on("/arranques.txt", HTTP_GET, [] { servidor.send(200, "text/plain; charset=utf-8", fsListo ? leerArchivoTexto("/arranques.txt") : String("sin memoria de archivos")); });   // 2.0.24
  servidor.begin();
  // 2.0.6: la bienvenida de una vez; el Wi-Fi se busca por detrás (gestorRed, en el loop)
  bienvenida();
  if (respaldoRecuperado) nuevoAviso("La memoria de ajustes estaba vacía: se recuperaron las redes y los ajustes del respaldo", false, SON_NADA);   // 2.0.22/2.0.23
  if (!redesConfiguradas()) abrirRedAjustes(true);  // sin redes guardadas: cómo entrar a los Ajustes
  xTaskCreate(tareaDescargas, "descargas", 16384, nullptr, 1, nullptr);   // 1.4: descargas por detrás
  entrarHora();
}

void loop() {
  delay(1);                                        // 1.4: cede un momento a la tarea de descargas
  servidor.handleClient();
  luzActualizar();                                 // 2.0.21: parpadeo del LED RGB del último aviso
  revisarBoot();                                   // 2.0.33: botón BOOT sostenido: red, IP y señal
  confirmarVersion();                              // 2.0.14: la versión nueva queda, o vuelve la anterior
  if (actualizandoA[0]) {                          // 2.0.14: mientras baja la versión nueva
    static char visto[16] = ""; if (strcmp(visto, actualizandoA)) {
      snprintf(visto, sizeof(visto), "%s", actualizandoA); char t[48]; snprintf(t, sizeof(t), "v%s", actualizandoA); PANT.fijo(t); }
    return;
  }
  copiaSiToca();                                   // 1.4: copia de los datos cada 10 minutos
  saludoSiToca();                                  // 1.4: saludo cuando ya hay hora (2.0: a la familia)
  avisosDelDia();                                  // 2.0: recordatorio de la noche y buenos días
  // 1.4: arrancó con la copia y al minuto no hay Wi-Fi: abre la red de Ajustes (sigue mostrando los datos)
  if (!apActivo && !redLista && WiFi.status() != WL_CONNECTED && millis() > 60000UL) abrirRedAjustes(false);
  gestorRed();                                     // 2.0.6: busca y prueba redes por detrás
  if (WiFi.status() == WL_CONNECTED && !redLista) alConectar();   // "¡Conexión lista!" y a bajar datos
  PANT.brillo(atenuada() ? AJ.brilloNoche : AJ.brillo);
  // 1.3: Wi-Fi perdido: dos pitidos que bajan (no de noche)
  static bool estabaConectada = false; bool conectada = WiFi.status() == WL_CONNECTED;
  if (estabaConectada && !conectada && !deNoche()) sonar(SON_WIFI_NO);
  estabaConectada = conectada;
  // Sensor de presencia: sin nadie delante por unos minutos, se apaga; un aviso la prende
  static uint32_t tPresencia = 0; static bool prendida = true;
  bool hayAviso = estado == E_AVISO;
  static bool vioAlguien = false;                  // 2.0: sin sensor conectado nunca llega HIGH: no se apaga
  if (AJ.presencia && PIN_PRESENCIA >= 0) {
    bool mov = digitalRead(PIN_PRESENCIA) == HIGH; if (mov) vioAlguien = true;
    if (mov || hayAviso || !vioAlguien) tPresencia = millis();   // los avisos (sismo, tsunami...) la prenden
    bool debe = millis() - tPresencia < (uint32_t)AJ.ahorroMin * 60000UL;
    if (debe != prendida) { prendida = debe; PANT.encender(debe); }
  } else if (!prendida) { prendida = true; PANT.encender(true); }

  avisoAlMomento();                                // 2.0.18: los avisos no esperan
  if (!horaEnPunto())                              // 2.0.28: la melodía de la hora también interrumpe y luego sigue
  switch (estado) {
    case E_HORA: {
      if (fechaParpadeo) {                             // 1.7: "¡Festivo!" parpadea 3 s
        uint32_t t = millis() - fechaParpadeo;
        bool sigue = fechaCorre ? !PANT.termino() : t < 3000;   // si no cabe, pasa corriendo y parpadeando
        if (sigue) { PANT.encender(t % 650 < 400); break; }
        PANT.encender(true); fechaParpadeo = 0; fechaCorre = false;
      }
      textoHora(hora, sizeof(hora));
      uint32_t pasado = millis() - tEstado;
      if (strcmp(hora, horaMostrada) && pasado < SEG_HORA * 1000UL) mostrarHora(SEG_HORA * 1000UL - pasado);
      // 1.4: las descargas van por detrás (tarea propia); la hora no espera
      if (!PANT.termino()) break;
      bool noche = deNoche();
      // 2.0.28: el villancico de la hora en punto va antes del switch: interrumpe lo que esté pasando
      // 1.7: la fecha con el día de la semana ("Lunes 21 de diciembre"); si es festivo en Colombia,
      // antes parpadea "¡Festivo!" y la fecha lleva su nombre
      if (!noche && fechaPaso < 2) {
        time_t a = time(nullptr);
        if (a > 1700000000) {
          struct tm t; localtime_r(&a, &t);
          const char* fest = festivoColombia(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday);
          const char* espNom = nullptr; const char* esp = fechaEspecial(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, &espNom);   // 2.0.8
          char c[160], m[200];
          if (fechaPaso == 0 && (fest || esp)) {
            // 2.0.8: en una fecha especial parpadea su rótulo ("¡Feliz Navidad!"); en otro festivo, "¡Festivo!"
            const char* rot = esp ? esp : "¡Feliz festivo!";   // 2.0.12: como en el tablero
            aMatriz(rot, m, sizeof(m)); fechaPaso = 1; fechaParpadeo = millis() | 1;
            fechaCorre = PANT.anchoTexto(m) > PANT.columnas();          // si no cabe, pasa corriendo y parpadeando
            if (fechaCorre) { snprintf(c, sizeof(c), "%s   %s", rot, rot); aMatriz(c, m, sizeof(m)); PANT.mostrar(m, EF_CORRER, EF_CORRER, 0, AJ.velocidad); }
            else PANT.fijo(m);
            break;
          }
          textoFecha(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, c, sizeof(c));
          if (fest) { strlcat(c, ", festivo: ", sizeof(c)); strlcat(c, fest, sizeof(c)); }
          if (espNom && (!fest || strcmp(espNom, fest))) { strlcat(c, fest ? " y " : ": ", sizeof(c)); strlcat(c, espNom, sizeof(c)); }
          aMatriz(c, m, sizeof(m)); fechaPaso = 2; PANT.mostrar(m, EF_CORRER, EF_CORRER, 0, AJ.velocidad); break;
        }
        fechaPaso = 2;
      }
      // 1.1: después de la hora, el clima de Tumaco (de día): la temperatura queda quieta y luego
      // pasan corriendo la probabilidad de lluvia y la humedad. Después sigue la rueda.
      // 1.9.2: de noche, cada AJ.nocheMin minutos una ronda corta: temperatura, estado, humedad, luna y un titular
      if (noche && !enRondaNoche && climaHora == 0 && (ultimaRondaNoche == 0 || millis() - ultimaRondaNoche >= (uint32_t)AJ.nocheMin * 60000UL)) {
        enRondaNoche = true; ultimaRondaNoche = millis() | 1;
      }
      if ((!noche || enRondaNoche) && climaHora < 2 && !isnan(temp)) {
        char c[128], m[128];
        // 1.3: la temperatura lleva el ícono del tiempo
        if (climaHora == 0) { snprintf(c, sizeof(c), "%s%.0f" GRADO "C", iconoCielo(codCielo, esDeDia(minutoDelDia())), temp); aMatriz(c, m, sizeof(m)); climaHora = 1; PANT.mostrar(m, EF_CAER, EF_SUBIR, 2500, AJ.velocidad); break; }
        climaHora = 2; c[0] = 0;
        { char e[40]; estadoMayus(codCielo, e, sizeof(e)); if (e[0]) { strlcat(c, e, sizeof(c)); strlcat(c, SEP, sizeof(c)); } }   // 1.9
        if (noche) {                                   // 1.9.2: pocos detalles: estado, humedad y luna
          if (!isnan(humedad)) { char h2[24]; snprintf(h2, sizeof(h2), "Humedad %.0f%%" SEP, humedad); strlcat(c, h2, sizeof(c)); }
          time_t ah = time(nullptr);
          if (ah > 1700000000) { strlcat(c, "Luna: ", sizeof(c)); const char* f = nombreFase(faseLuna(edadLuna((long long)ah)));
            char fl[32]; snprintf(fl, sizeof(fl), "%s", f); if (fl[0] >= 'A' && fl[0] <= 'Z') fl[0] += 32; strlcat(c, fl, sizeof(c)); }
          strlcat(c, " *", sizeof(c)); aMatriz(c, m, sizeof(m)); PANT.mostrar(m, EF_CORRER, EF_CORRER, 0, AJ.velocidad); break;
        }
        else {
        if (!isnan(lluviaProxHora) && lluviaProxHora >= 60) snprintf(c, sizeof(c), "Ojo: lluvia en la próxima hora (%.0f%%)" SEP, lluviaProxHora);   // 1.2
        if (!isnan(lluviaProb)) { char l2[24]; snprintf(l2, sizeof(l2), "Lluvia hoy %.0f%%", lluviaProb); strlcat(c, l2, sizeof(c)); }
        if (!isnan(humedad)) { char h2[24]; snprintf(h2, sizeof(h2), "%sHumedad %.0f%%", c[0] ? SEP : "", humedad); strlcat(c, h2, sizeof(c)); }
        }
        if (c[0]) { strlcat(c, " *", sizeof(c)); aMatriz(c, m, sizeof(m)); PANT.mostrar(m, EF_CORRER, EF_CORRER, 0, AJ.velocidad); break; }
      }
      avisoActual = -1;                                // los avisos pasan primero, tres veces
      {                                                // 1.4: se copia y sale de la lista (las descargas agregan por detrás)
        std::lock_guard<std::mutex> candado(muAvisos);
        avisoActual = elegirAviso(noche);              // 2.0: tsunami primero, luego sismo
        if (avisoActual >= 0) { avisoMostrado = avisos[avisoActual]; quitarAviso(avisoActual); }
      }
      if (avisoActual >= 0) {
        estado = E_AVISO; avisoVeces = 0; pasarAviso();
        if (!noche || avisoMostrado.urgente) sonarAviso();   // antes de que pase el texto (2.0.28: el rótulo parpadea mientras suena)
        break;
      }
      // 1.9.2: de noche: hora, clima de Tumaco y un titular relevante (sin sonido); luego otra vez la hora
      if (noche) {
        bool ronda = enRondaNoche; enRondaNoche = false;
        if (ronda && titularDeNoche()) { estado = E_TEXTO; parteActual = 0; mostrarParte(); } else entrarHora();
        break;
      }
      if (!siguienteMensaje()) { entrarHora(); break; }   // todavía sin datos: sigue la hora
      estado = E_TEXTO; empezarMensaje();              // 2.0.32: el del clima empieza con su escena
    } break;
    case E_TEXTO:
      if (escenaHasta) {                               // 2.0.32: la escena del clima
        if ((int32_t)(millis() - escenaHasta) < 0) {
          if (millis() - animUltimo >= ANIM_CUADRO_MS) { animUltimo = millis(); animCuadro(anim, animCols); PANT.puntos(animCols); }
          break;
        }
        escenaHasta = 0; anim.tipo = AN_NADA; mostrarParte(); break;
      }
      if (parpadeoDesde) {                             // 1.6: parpadea (0,4 s prendido y 0,25 s apagado) y sigue
        uint32_t t = millis() - parpadeoDesde;
        if (t < partes[parteActual].parpadeoMs) { PANT.encender(t % 650 < 400); break; }   // 1.8: según el indicador
        PANT.encender(true); parpadeoDesde = 0;
        // 2.0: sale con un efecto, como lo demás. Antes se quedaba en la matriz y el texto siguiente lo
        // empujaba: se veían pegados ("...0,6%AZUCAR", "13.904CACAO NY").
        PANT.mostrar(partes[parteActual].t, EF_FIJO, SALIDAS[random(sizeof(SALIDAS) / sizeof(SALIDAS[0]))], 0, AJ.velocidad);
        break;
      }
      if (PANT.termino()) {
        if (++parteActual < nPartes) { mostrarParte(); break; }
        // 1.4: ya no se para a bajar datos: la tarea de descargas trabaja mientras se muestra
        if (++mensajesSinHora >= MENSAJES_ENTRE_HORAS || deNoche()) { entrarHora(); break; }
        if (!siguienteMensaje()) { entrarHora(); break; }
        empezarMensaje();                              // 2.0.32
      }
      break;
    case E_AVISO:
      if (rotuloDesde) {                               // 2.0.6: el rótulo parpadea y luego pasa el aviso
        uint32_t t = millis() - rotuloDesde;
        if (t < ROTULO_SEG * 1000UL) { PANT.encender(t % 650 < 400); break; }
        PANT.encender(true); rotuloDesde = 0;
        PANT.mostrar(avisoMostrado.t, EF_CORRER, EF_CORRER, 0, AJ.velocidad); break;
      }
      if (PANT.termino()) {
        if (++avisoVeces < (avisoMostrado.unaVez ? 1 : 3)) pasarAviso();
        else if (volverATexto && parteActual < nPartes) { volverATexto = false; estado = E_TEXTO; mostrarParte(); }   // 2.0.18: sigue donde iba
        else { volverATexto = false; entrarHora(); }
      }
      break;
  }
}
