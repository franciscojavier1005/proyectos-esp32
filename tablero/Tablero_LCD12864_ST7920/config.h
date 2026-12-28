// =====================================================================
//  VERSIÓN 2.0.49 PARA: LCD gráfica 12864 (controlador ST7920)
//  Ya viene lista para esta pantalla: no hay que cambiar ninguna línea de PANTALLA_.
//  Si usa otra pantalla, cargue la carpeta que lleva su nombre.
// =====================================================================
// =====================================================================
//  config.h  —  Tablero informativo ESP32-C3 (Tumaco)
//  Todo lo que se elige ANTES de compilar está aquí.
//  Lo demás (Wi-Fi, ciudades, temas, umbrales de sismo, luz, tiempos)
//  se cambia sin reprogramar en la página web de la placa: http://<IP>/
// =====================================================================
#pragma once

#define VERSION        "2.0.49"
#define VERSION_FECHA  "28-dic-2026"   // 1.7: sale en la pantalla de arranque junto con la versión   // súbala (1.2, 1.3...) cada vez que publique una versión nueva en GitHub

// ---------------------------------------------------------------------
// 1) PANTALLA: deje UNA sola línea sin comentar
// ---------------------------------------------------------------------
//#define PANTALLA_SSD1306_128x64    // OLED 0,96" I2C (SSD1306)
//#define PANTALLA_SH1106_128x64       // OLED 1,3" I2C (SH1106). 1.8: la de fábrica (la de la casa).
                                     // Si la de 1,3" muestra una franja de basura a la derecha, es esta.
#define PANTALLA_ST7920_128x64     // 1.8: LCD gráfica 12864 (ST7920) en modo serie, por un 74HCT245 a 5 V
//#define PANTALLA_ST7735_128x128    // TFT 1,44" SPI (ST7735, pestaña verde)
//#define PANTALLA_ST7789_240x240    // TFT 1,3" / 1,54" SPI (ST7789)
//#define PANTALLA_ST7789_240x280    // TFT 1,69" SPI (ST7789, esquinas redondas)
//#define PANTALLA_ST7789_240x320    // TFT 2,0" SPI (ST7789)
//#define PANTALLA_ILI9341_320x240   // TFT 2,8" SPI (ILI9341, sin táctil). Use ROTACION 1 o 3 (apaisada)

// 2.0.29 (26-dic, pedido suyo): en la OLED 0,96 los textos largos (titulares, noticias, avisos,
// párrafos) van en letra delgada, como prueba: en negrita se veían apeñuscados. En la OLED 1,3 y
// en la LCD 12864 todo va en negrita, también los titulares y avisos que antes se achicaban a delgada.
// 2.0.32 (27-dic, pedido suyo): en la LCD 12864 las líneas de las gráficas van de un punto de grosor;
// en las OLED 0,96 y 1,3 se quedan gruesas (dos puntos), porque en pantalla tan pequeña se ven mejor.
#if defined(PANTALLA_ST7920_128x64)
#define LINEA_DELGADA 1
#else
#define LINEA_DELGADA 0
#endif
// La curva del «Dólar semana» va delgada también en la OLED 0,96, a modo de prueba (27-dic, pedido suyo).
#if defined(PANTALLA_ST7920_128x64) || defined(PANTALLA_SSD1306_128x64)
#define LINEA_SEMANA_DELGADA 1
#else
#define LINEA_SEMANA_DELGADA 0
#endif
#if defined(PANTALLA_SSD1306_128x64)
#define LETRA_PARRAFO_DELGADA 1
#else
#define LETRA_PARRAFO_DELGADA 0
#endif
// 2.0.25: nombre de la pantalla para mostrarlo arriba en Ajustes
#if defined(PANTALLA_SSD1306_128x64)
#define TITULO_TABLERO  "Tablero OLED 0,96"
#define NOMBRE_PANTALLA "OLED 0,96\" (SSD1306)"
#elif defined(PANTALLA_SH1106_128x64)
#define TITULO_TABLERO  "Tablero OLED 1,3"
#define NOMBRE_PANTALLA "OLED 1,3\" (SH1106)"
#elif defined(PANTALLA_ST7920_128x64)
#define TITULO_TABLERO  "Tablero LCD gráfica"
#define NOMBRE_PANTALLA "LCD gráfica 12864 (ST7920)"
#elif defined(PANTALLA_ST7735_128x128)
#define TITULO_TABLERO  "Tablero TFT 1,44"
#define NOMBRE_PANTALLA "TFT 1,44\" (ST7735)"
#elif defined(PANTALLA_ST7789_240x240)
#define TITULO_TABLERO  "Tablero TFT 1,3"
#define NOMBRE_PANTALLA "TFT 1,3\" (ST7789 240x240)"
#elif defined(PANTALLA_ST7789_240x280)
#define TITULO_TABLERO  "Tablero TFT 1,69"
#define NOMBRE_PANTALLA "TFT 1,69\" (ST7789 240x280)"
#elif defined(PANTALLA_ST7789_240x320)
#define TITULO_TABLERO  "Tablero TFT 2,0"
#define NOMBRE_PANTALLA "TFT 2,0\" (ST7789 240x320)"
#elif defined(PANTALLA_ILI9341_320x240)
#define TITULO_TABLERO  "Tablero TFT 2,8"
#define NOMBRE_PANTALLA "TFT 2,8\" (ILI9341)"
#else
#define TITULO_TABLERO  "Tablero ESP32-C3"
#define NOMBRE_PANTALLA "pantalla sin definir"
#endif

#if defined(PANTALLA_ILI9341_320x240)
#define ROTACION_PANTALLA  1         // 2,8": apaisada 320x240 (3 = apaisada al revés)
#else
#define ROTACION_PANTALLA  0         // 0..3 (TFT: 1 o 3 si la quiere apaisada)
#endif
#define OLED_DIRECCION_I2C 0x3C      // algunas traen 0x3D

// ---------------------------------------------------------------------
// 2) PINES (ESP32-C3 SuperMini). Ver GUIA.md, tabla de conexión.
// ---------------------------------------------------------------------
// OLED I2C
#define PIN_SDA   5
#define PIN_SCL   6
// 1.8: LCD 12864 ST7920 en modo serie (PSB a GND). Las tres señales pasan por un 74HCT245
// alimentado a 5 V; RST (pata 17) a 5 V. Mismo montaje que le funcionó con PruebaST7920 v1.1.
#define PIN_ST_CS     5   // RS  (pata 4 de la LCD): CS del modo serie
#define PIN_ST_DATOS  6   // R/W (pata 5): datos
#define PIN_ST_RELOJ  7   // E   (pata 6): reloj
#if defined(PANTALLA_ILI9341_320x240)
// TFT 2,8" ILI9341 (1.4): conserva el montaje de la OLED (LED RGB en 0, 20 y 21;
// zumbador pasivo en 10; zumbador activo en 1). La pantalla usa pines libres:
#define PIN_SCK   4       // SCK  (sale por la fila de abajo y pasa a la de arriba por un puente)
#define PIN_MOSI  5       // SDI (MOSI)
#define PIN_DC    6       // DC/RS
#define PIN_RST   7       // RESET
#define PIN_CS    -1      // CS va a GND: es la única pantalla del bus (ver la guía)
#define PIN_BL    -1      // LED (retroiluminación) directo a 3V3. Para que el modo ahorro la apague, pase
                          // ese cable al GPIO 8 y ponga aquí 8 (el LED azul de la placa deja de usarse)
#define SPI_HZ    27000000  // los pines pasan por la matriz del C3: 27 MHz es seguro
#else
// TFT SPI (SPI por hardware del C3: SCK=4, MOSI=6)
#define PIN_SCK   4
#define PIN_MOSI  6
#define PIN_CS    7
#define PIN_DC    10
#define PIN_RST   3
#define PIN_BL    -1      // retroiluminación: -1 = cable directo a 3V3
#define SPI_HZ    40000000
#endif

// Avisos
// Dos zumbadores (ver guía). -1 = no hay ese zumbador.
#define PIN_ZUMBADOR   1    // zumbador ACTIVO y fuerte: tsunami y sismo fuerte cercano
#define ZUMBADOR_PASIVO 0   // déjelo en 0 (el del PIN_ZUMBADOR es activo). 1 solo si ahí puso uno pasivo
// Zumbador PASIVO para las melodías cortas (goles, dólar, tormenta, puja, F1, sismo lejano).
// Pin libre según la pantalla: con OLED (I2C) el GPIO 10; con TFT (SPI) el GPIO 5.
#if defined(PANTALLA_SSD1306_128x64) || defined(PANTALLA_SH1106_128x64) || defined(PANTALLA_ST7920_128x64) || defined(PANTALLA_ILI9341_320x240)
#define PIN_MELODIA    10
#else
#define PIN_MELODIA    5
#endif
// 2.0.4 (pedido suyo): volumen del zumbador pasivo, de 0 a 128 (128 = lo más fuerte; es el ancho
// del pulso). Las melodías van a media fuerza y el tono de espera al conectar, bajito.
#define VOLUMEN_MELODIA  48   // 2.0.27: ya no se usa; el volumen se elige en Ajustes (VOLUMEN_PCT_DEF)
#define VOLUMEN_PCT_DEF  38   // 2.0.27: volumen de melodías y avisos de fábrica, en % (38 % = 48 de 128)
// 2.0.32 (27-dic, pedido suyo): siesta de mediodía. En esa franja la hora en punto suena bajito y con
// una melodía relajante. Minutos desde medianoche (13:30 = 810, 16:00 = 960); se cambia en Ajustes.
#define SIESTA_DESDE_DEF 810
#define SIESTA_HASTA_DEF 960
#define SIESTA_VOL_PCT   35   // en la siesta, la melodía suena al 35 % del volumen elegido
#define VOLUMEN_ESPERA   12
#define PIN_LUZ        0    // LED RGB: pin del ROJO | LED rojo simple: su pin
#define PIN_LUZ_VERDE  20   // solo LED RGB de 4 patas
#define PIN_LUZ_AZUL   21   // solo LED RGB de 4 patas
// Luz de aviso (1.4): de fábrica manejan a la vez el NeoPixel y el LED RGB de 4 patas,
// con el mismo color; usted conecta el que quiera (o los dos). Sin cambiar nada aquí.
#define LED_RGB_ANODO_COMUN 0   // 0 = cátodo común (pata larga a GND) | 1 = ánodo común (pata larga a 3V3)
#define LUZ_AMBAS           1   // 1 = NeoPixel y LED RGB a la vez | 0 = solo uno (el de USAR_NEOPIXEL)
#define USAR_NEOPIXEL       0   // (solo si LUZ_AMBAS es 0) 1 = solo NeoPixel, 0 = solo LED RGB
// Pin propio del NeoPixel, libre con cualquier pantalla: OLED -> GPIO 7; TFT y LCD 12864 -> GPIO 2
#if defined(PANTALLA_SSD1306_128x64) || defined(PANTALLA_SH1106_128x64)
#define PIN_NEOPIXEL   7
#else
#define PIN_NEOPIXEL   2
#endif
// (Ajustes en la web también deja elegir la luz; lo guardado allí manda sobre esto.)
#if LUZ_AMBAS
#define LUZ_TIPO_DEF   5
#elif USAR_NEOPIXEL
#define LUZ_TIPO_DEF   1
#elif LED_RGB_ANODO_COMUN
#define LUZ_TIPO_DEF   3
#else
#define LUZ_TIPO_DEF   2
#endif
// Silencio de noche: de esta hora a esta otra no suena ni se enciende nada, salvo
// el tsunami y el sismo fuerte cercano. Mismo número en las dos = sin silencio.
// 1.4: silencio de noche de 10 p. m. a 5 a. m. (pedido del dueño, 19-dic).
// De noche solo suenan y alumbran el tsunami y los sismos.
#define SILENCIO_DESDE_DEF 22
#define SILENCIO_HASTA_DEF 5
#define PIN_BOTON      9    // botón BOOT de la placa: toque corto silencia la alarma y pasa de pantalla; sostenido 2 s muestra la IP (2.0.31; 2.0.34: con interrupción)
#if PIN_BL == 8
#define PIN_LED_PLACA  -1   // el GPIO 8 maneja la luz de fondo de la TFT
#else
#define PIN_LED_PLACA  8    // LED azul de la placa (activo en bajo)
#endif
// 1.4: sensor de presencia (PIR tipo HC-SR501 o AM312, salida a 3,3 V) para el modo ahorro.
// GPIO 3: libre con la OLED y con la 2,8"; no es pin de arranque. Se activa en Ajustes.
// Con las otras TFT no queda pin libre (-1).
#if defined(PANTALLA_SSD1306_128x64) || defined(PANTALLA_SH1106_128x64) || defined(PANTALLA_ST7920_128x64) || defined(PANTALLA_ILI9341_320x240)
#define PIN_PRESENCIA  3
#else
#define PIN_PRESENCIA  -1
#endif
#define AHORRO_MIN_DEF 5    // minutos sin nadie delante para apagar la pantalla

// ---------------------------------------------------------------------
// 3) Seguridad de la página web y de la actualización por Wi-Fi
//    CAMBIE la clave antes de la primera carga (mínimo 8 caracteres).
//    Luego se puede cambiar desde la página de ajustes.
// ---------------------------------------------------------------------
#define WEB_USUARIO_DEF   "admin"
#define WEB_CLAVE_DEF     "cambiar1234"
#define NOMBRE_RED_PLACA  "tablero-lcd12864"          // http://tablero.local (si su equipo lo admite)
#define AP_NOMBRE         "Tablero-LCD"   // red propia cuando no hay Wi-Fi
#define AP_CLAVE          "tablero123"

// ---------------------------------------------------------------------
// 4) Wi-Fi inicial (opcional: también se puede poner desde la red Tablero-Config)
// ---------------------------------------------------------------------
// Escriba aquí el nombre de su red y su clave, entre las comillas, antes de cargar:
//   #define WIFI_SSID_DEF   "NombreDeSuRed"
//   #define WIFI_CLAVE_DEF  "SuClaveWiFi"
// 1.9.6: si cambia las redes de aquí y carga el código, la placa toma ESTAS, sin borrar la flash
// (antes mandaba lo guardado en la página y había que hacer "Erase All Flash"). Si no las cambia,
// se respetan las que guardó en la página de Ajustes.
#define WIFI_SSID_DEF   ""
#define WIFI_CLAVE_DEF  ""
// 1.4: hasta dos redes más de respaldo. Si una no conecta (señal débil), a los 20 s
// prueba la siguiente, en orden. Vacías = no se usan. También se ponen en Ajustes.
#define WIFI_SSID2_DEF  ""
#define WIFI_CLAVE2_DEF ""
#define WIFI_SSID3_DEF  ""
#define WIFI_CLAVE3_DEF ""
#define WIFI_SSID4_DEF  ""          // 1.4: cuarta red (se llena en Ajustes)
#define WIFI_CLAVE4_DEF ""
// Muchas SuperMini tienen la antena mal ajustada y NO conectan a potencia plena.
// Con 1 se baja a 8,5 dBm, el arreglo conocido para esas placas. 1.9.5: es el valor de fábrica;
// se cambia en Ajustes (8,5 a 19,5 dBm), por ejemplo con una C3 de antena externa.
#define WIFI_POTENCIA_REDUCIDA 1

// ---------------------------------------------------------------------
// 5) Opcional: clave gratuita de CoinGecko (demo). Vacío = sin clave.
// ---------------------------------------------------------------------
#define COINGECKO_CLAVE ""

// ---------------------------------------------------------------------
// 6) Reloj en pantalla: 0 = 14:32   1 = 2:32p
// ---------------------------------------------------------------------
#define RELOJ_12H 0

// ---------------------------------------------------------------------
// 6b) Segundos que dura cada pantalla, contados desde que aparece.
//     Se puede cambiar también en la página de Ajustes (3 a 120).
// ---------------------------------------------------------------------
#define SEG_PANTALLA_DEF 10
#define SEG_CLIMA_DEF    15   // las pantallas del clima se quedan un poco más
#define SEG_LUZ_DEF      15   // 1.4: segundos que la luz de un aviso queda parpadeando despacio
#define TSU_MIN_DEF      60   // 1.4: minutos que dura la alerta de tsunami (luz roja fija y pantalla)
#define SIS_MAG_LUZ_DEF  4.5  // 1.4: sismo desde esta magnitud (en el radio de la lista) deja una luz de recuerdo
#define SIS_HORAS_DEF    8    // 1.4: horas que esa luz se repite (cada 5 min, 15 s ámbar), también de noche
#define TSU_REP_DEF      10   // 1.4: si la silencian o termina, se repite cada tantos minutos mientras el boletín siga vigente (3 h)

// ---------------------------------------------------------------------
// 7) CIUDAD E INDICADORES DE FÁBRICA
//    Formato del lugar: "Nombre;latitud;longitud" (grados decimales,
//    sur y oeste en negativo). Para otra ciudad cambie solo esta línea,
//    por ejemplo "Pasto;1.214;-77.281".
//    OJO: si ya guardó ajustes en la página web, mandan los guardados.
//    Para volver a estos valores use "Restablecer de fábrica" en la web
//    o cambie la ciudad directamente en la página de Ajustes.
// ---------------------------------------------------------------------
#define CIUDAD_PRINCIPAL_DEF "Tumaco;1.807;-78.765"
#define MAREA_DEF            "1.82;-78.80"     // punto de mar frente a la ciudad (latitud;longitud)
// 1.5 (21-dic): 5 de Colombia (con Medellín) y 11 capitales del mundo, rotando en pantallas de 4
// 1.9 (22-dic): + Brasilia, São Paulo y Río de Janeiro, y Sídney para que la última pantalla
// quede llena: 20 ciudades = 5 pantallas completas de 4 en la OLED.
#define CIUDADES_DEF         "Bogotá;4.711;-74.072\nCali;3.452;-76.532\nPasto;1.214;-77.281\nPereira;4.813;-75.696\nMedellín;6.244;-75.581\n" \
                             "Caracas;10.481;-66.904\nLima;-12.046;-77.043\nBrasilia;-15.794;-47.882\nSão Paulo;-23.551;-46.633\n" \
                             "Río de Janeiro;-22.907;-43.173\nBuenos Aires;-34.603;-58.381\nSan José;9.928;-84.091\n" \
                             "Ciudad de México;19.433;-99.133\nLa Habana;23.113;-82.366\nNueva York;40.713;-74.006\n" \
                             "Londres;51.507;-0.128\nParís;48.857;2.352\nMadrid;40.417;-3.704\nMúnich;48.137;11.575\nMoscú;55.756;37.617\n" \
                             "Tokio;35.690;139.692\nPekín;39.904;116.407\nSeúl;37.567;126.978\nSídney;-33.869;151.209"   // 2.0.32: 24, por continentes
// 2.0.32 (27-dic, pedido suyo): ciudades de reserva. Si una de la lista no trae datos en esa
// consulta, entra una de estas en su lugar, para que ninguna pantalla de ciudades quede incompleta.
#define N_RESERVA 6
#define CIUDADES_RESERVA_DEF { {"Nueva Delhi", 28.614f, 77.209f}, {"Tel Aviv", 32.085f, 34.782f}, {"Teherán", 35.689f, 51.389f}, \
                               {"Pretoria", -25.747f, 28.188f}, {"El Cairo", 30.044f, 31.236f}, {"Roma", 41.903f, 12.496f} }
// 1.9 (22-dic): estado del mar (Open-Meteo Marine). Puntos un poco mar adentro frente a cada
// lugar de la costa de Nariño: {nombre, nombre corto para la OLED, latitud, longitud}.
// Son aproximados: si alguno sale sin dato ("--"), muévalo un poco más hacia el mar (oeste).
#define PUNTOS_MAR { {"Bocagrande (Tumaco)", "Tumaco", 1.850f, -78.850f}, {"Cabo Manglares", "Manglar", 1.620f, -79.100f}, \
                     {"Salahonda", "Salahonda", 2.060f, -78.730f}, {"Mosquera", "Mosquera", 2.560f, -78.520f}, \
                     {"La Tola", "La Tola", 2.470f, -78.330f}, {"El Charco", "El Charco", 2.620f, -78.320f}, \
                     {"Iscuandé", "Iscuandé", 2.720f, -78.080f} }
#define MONEDAS_DEF          "EUR,GBP,CNY,KRW,JPY,INR,MXN,BRL,CLP,PEN"   // 1.4: se agrupan solas: Europa, Asia, Latinoamérica
#define ACCIONES_DEF         "MCHP,MSFT,NVDA,AMD,INTC,GOOGL,AAPL,AMZN,META,TSM,005930.KS,6724.T,EC,CIB,AVAL,TGLS,^GSPC,^DJI,^IXIC,688018.SS"   // 2.0.47 (pedido suyo): el COLCAP (sin fuente diaria) sale; en su espacio, Espressif (Shanghái); si no llega, Qualcomm   // Yahoo, hasta 20. 1.4 (20-dic): 12 tecnológicas (3 pantallas), 4 colombianas en Nueva York (EC Ecopetrol, CIB Bancolombia, AVAL Grupo Aval, TGLS Tecnoglass) y 4 índices (los que empiezan con ^)

// ---------------------------------------------------------------------
// 8) Respaldo del clima: si Open-Meteo falla se usa MET Norway
//    (Instituto Meteorológico de Noruega, gratis y sin clave). Ellos piden
//    identificarse; puede poner aquí un correo o página suya. Vacío = no se envía.
// ---------------------------------------------------------------------
#define MET_CONTACTO ""

// ---------------------------------------------------------------------
// 9) ECONOMÍA (pantalla "Economía"). No hay una fuente gratuita que la
//    placa pueda leer sola, así que van aquí y se cambian en Ajustes.
//    Tasa de política del Banco de la República y la inflación anual del
//    Dane. Anterior = el valor de la vez pasada (para la flecha).
// ---------------------------------------------------------------------
#define TASA_BR_DEF        12.50   // % RESPALDO: la placa la lee sola del BanRep (vigente desde el 21-dic-2026, según su portada)
#define TASA_BR_ANT_DEF    12.25   // % la de antes (desde el 3-nov-2026)
// 2.0.1 (pedido suyo: nada de datos fijos): la placa lee la inflación anual de la portada del
// Banco de la República (dato del DANE). Los valores de abajo son solo el RESPALDO de la primera vez.
#define INFLACION_URL      "https://www.banrep.gov.co/es"
#define INFLACION_DEF      6.62    // % anual a noviembre de 2026 (Dane)
#define INFLACION_ANT_DEF  6.30    // % anual a octubre de 2026 (Dane)
#define INFLACION_MES_DEF  "nov"
// 1.4 (20-dic): tasa de desempleo nacional del DANE (GEIH). El DANE la publica a fin de
// cada mes en PDF y Excel, sin un servicio que la placa pueda leer: se cambia en Ajustes.
#define DESEMPLEO_DEF      8.4     // % a octubre de 2026 (DANE, publicado el 30-nov-2026)
#define DESEMPLEO_ANT_DEF  8.2     // % un año antes, octubre de 2025, para la flecha
#define DESEMPLEO_MES_DEF  "oct"
// Precio semanal del cacao seco de Agronet (MinAgricultura). 2.0.1 (pedido suyo): la placa lo
// lee sola de la portada de Agronet cada 6 horas y guarda el último que logró leer. Este valor
// es solo el RESPALDO para la primera vez (el que mostraba Agronet el 23-dic-2026).
#define CACAO_URL          "https://www.agronet.gov.co/"
// 2.0.5 (24-dic): actualización sola desde GitHub. Carpeta pública del repositorio proyectos-esp32
// donde la tarea automática de GitHub deja version.txt, manifiesto.txt y un .bin por pantalla.
// Se puede cambiar en Ajustes. La placa revisa 3 minutos después de arrancar y luego cada 6 horas.
#define AUTO_GITHUB_DEF    false   // 2.0.19: buscar versión nueva sola. Apagada mientras se revisa la pérdida de ajustes en las OLED
#define URL_GITHUB_DEF     "https://raw.githubusercontent.com/franciscojavier1005/proyectos-esp32/main/tablero/binarios/"
#define HORAS_REVISAR_GITHUB 6
// 2.0.5 (24-dic, pedido suyo): aviso de fichajes del América de Cali (titulares de Google Noticias)
// en la pretemporada de cada semestre, todos los años: se enciende y se apaga solo. Liga I: del 1 de
// diciembre al arranque (la Dimayor anunció la 2027-I para el 23 y 24 de enero). Liga II: del 10 de
// junio a mediados de julio (fecha aproximada: cámbiela en Ajustes cuando la Dimayor la anuncie).
#define FICHAJES_VENTANAS_DEF "01-12 al 23-01, 10-06 al 12-07"
// 2.0.44 (28-dic-2026, pedido suyo): las vías Pasto–Tumaco y Cali–Popayán–Pasto. Fuente oficial: la tabla
// "Estado de las vías" de la Policía Nacional; y las noticias de las últimas 24 h (con asterisco), que
// avisan lo que la tabla todavía no trae. La pantalla Vías sale solo si hay alguna novedad.
#define URL_VIAS_POLICIA   "https://www.policia.gov.co/estado-de-las-vias"
#define BUSQ_VIAS          "(\"vía Pasto Tumaco\" OR \"vía Tumaco Pasto\" OR \"vía al mar\" OR \"vía Cali Pasto\" OR \"vía Pasto Popayán\" OR \"vía Popayán Pasto\" OR Panamericana) (derrumbe OR deslizamiento OR cierre OR explosión OR atentado OR bloqueo OR \"paso restringido\") (Nariño OR Cauca OR Tumaco)"
#define FICHAJES_BUSQ      "\"América de Cali\" (fichaje OR refuerzo OR contratación OR \"nuevo jugador\" OR firmó OR \"llega al América\" OR \"nuevo técnico\")"
// 2.0.5: nombres de la casa. El repositorio es PÚBLICO: el código no lleva nombres de nadie; el saludo
// es «¡Buenos días, familia!» y los textos dicen «el niño» y «la mascota». Si un día se quieren
// nombres, se escriben en Ajustes → La casa (se guardan solo en la placa y no se pierden con las
// actualizaciones). Opcional: un datos_privados.h junto al .ino (no se sube a GitHub).
#if __has_include("datos_privados.h")
  #include "datos_privados.h"
  #define PRIV_HAY 1
#else
  #define PRIV_HAY 0
#endif
#ifndef PRIV_FAMILIA
  #define PRIV_FAMILIA      ""
#endif
#ifndef PRIV_NINO
  #define PRIV_NINO         "el niño"
#endif
#ifndef PRIV_ADULTO
  #define PRIV_ADULTO       "mamá"
#endif
#ifndef PRIV_MASCOTA
  #define PRIV_MASCOTA      "la mascota"
#endif
#ifndef PRIV_RECORDATORIO
  #define PRIV_RECORDATORIO ""
#endif
#define CACAO_REF_DEF      15928   // COP por kg, "Precio Semanal Cacao, Diciembre 2026" (respaldo)
#define CACAO_REF_FECHA_DEF "dic"
// 2.0.1 (pedido suyo): en Tumaco se paga un poco más que la referencia nacional. El kilo que
// muestra el tablero es Agronet + esto (se cambia en Ajustes).
#define CACAO_SUMA_DEF     500     // COP por kg
// 1.4 (20-dic): estación automática del IDEAM para la lluvia de los últimos días
// (TUMACO - AUT, código 0051039010, en datos.gov.co). Otra: CCCP DEL PACÍFICO 0051035020.
#define IDEAM_ESTACION     "0051039010"
// Tasa de usura (tope de crédito de consumo y tarjetas) que certifica la
// Superfinanciera cada mes: 29,27 % efectivo anual para diciembre de 2026.
#define USURA_DEF          29.27
#define USURA_MES_DEF      "dic"
// Banco Popular: libranza y CDT (% efectivo anual). Desde el 20-dic-2026 el tablero
// las trae de la Superfinanciera (datos.gov.co); estos valores son solo respaldo.
#define POP_LIBRANZA_DEF   0
#define POP_CDT_DEF        0

// ---------------------------------------------------------------------
// 10) ALERTAS QUE INTERRUMPEN LA ROTACIÓN (se encienden y ajustan en la web)
// ---------------------------------------------------------------------
#define TSUNAMI_RADIO_DEF   5000          // km: boletines de amenaza de tsunami de NOAA en este radio
#define PUJA_UMBRAL_DEF     1.9           // m: pleamar del modelo por encima de esto = "puja muy alta"
#define DOLAR_UMBRAL_DEF    1.5           // %: movimiento del dólar en el día que dispara la alerta
#define SENSACION_TITILA    35.0          // 2.0.42 (pedido suyo): la sensación térmica titila cuando pasa de 35 °C
#define UV_ALERTA_DEF       8             // 2.0.42: índice UV desde el que sale el aviso animado (8 = muy alto, OMS)
#define PARPADEO_UMBRAL_DEF 1.0           // 2.0.41: % de cambio en el día desde el que el dólar y la TRM titilan en la lista de divisas
// Equipos para la alerta de gol: "liga|nombre" por línea. Liga = código de ESPN:
// col.1 Liga BetPlay, col.copa Copa BetPlay, ger.1 Bundesliga, uefa.champions Champions,
// conmebol.libertadores Libertadores, conmebol.sudamericana Sudamericana
// Lista de 1.4: sus equipos y los clubes de los colombianos de la Selección
// (convocatoria de la FCF de noviembre de 2026). Cambie la lista en Ajustes
// cuando un jugador cambie de club. Hasta 14 líneas.
#define EQUIPOS_DEF         "col.1|América de Cali\n" \
                            "col.copa|América de Cali\n"              /* 2.0.5: Copa BetPlay */ \
                            "conmebol.libertadores|América de Cali\n" /* 2.0.5: torneos internacionales */ \
                            "conmebol.sudamericana|América de Cali\n" \
                            "ger.1|Bayern\n"            /* Luis Díaz */ \
                            "uefa.champions|Bayern\n" \
                            "ita.1|Juventus\n"          /* Jhon Lucumí, Juan Cabal */ \
                            "eng.1|Nottingham Forest\n" /* Daniel Muñoz */ \
                            "eng.1|Crystal Palace\n"    /* Jefferson Lerma */ \
                            "esp.1|Betis\n"             /* Nelson Deossa */ \
                            "esp.1|Girona\n"            /* Yáser Asprilla */ \
                            "por.1|Sporting\n"          /* Luis Suárez */ \
                            "tur.1|Galatasaray\n"       /* Dávinson Sánchez */ \
                            "bra.1|Palmeiras"            /* Jhon Arias */
#define F1_EQUIPO_DEF       "ferrari"     // escudería (código de Jolpica/Ergast)

// Alertas por búsqueda de noticias (1.4). No rotan: solo avisan (pantalla, sonido y
// luz) cuando aparece un titular nuevo de esa búsqueda en Google Noticias en las
// últimas horas. La placa no sabe qué es grave de verdad; por eso cada búsqueda va
// filtrada y hay un tope de avisos por día. Todo se cambia en Ajustes.
#define BUSQ1_DEF  "ÚLTIMA HORA|\"última hora\" (terremoto OR tsunami OR huracán OR erupción OR inundación OR guerra OR ataque OR pandemia OR epidemia OR descubrimiento)"
#define BUSQ2_DEF  "ENERGÍA|Cedenar (corte OR suspensión OR racionamiento OR torre OR atentado OR daño OR apagón) (Tumaco OR Nariño OR Cauca)"
// 1.4 (20-dic): un deportista colombiano o la Selección gana o anota, en cualquier deporte
#define BUSQ4_DEF  "COLOMBIA GANA|(colombiano OR colombiana OR \"Selección Colombia\" OR \"Liga BetPlay\") (\"medalla de oro\" OR campeón OR campeona OR ganó OR victoria OR gol) (ciclismo OR pesas OR patinaje OR atletismo OR natación OR BMX OR fútbol OR voleibol)"
#ifndef PRIV_BUSQ3
  #define PRIV_BUSQ3 "AGUA|\"Aguas de Tumaco\" (bombeo OR suspensión OR corte)"
#endif
#define BUSQ3_DEF  PRIV_BUSQ3
#define ULTIMA_MAX_DEF      4             // avisos por día como máximo, para cada búsqueda
#define DOLAR_BAJO_DEF      3200          // COP: aviso si el dólar baja de esto (0 = sin aviso)
#define DOLAR_ALTO_DEF      4500          // COP: aviso si el dólar sube de esto (0 = sin aviso)

// Materias primas: el quinto renglón (donde antes salía el oro en pesos).
// Carbón térmico (futuro de Róterdam en Yahoo). Si lo prefiere de cobre, cambie a
// "HG=F" y "Cobre USD/lb".
#define CARBON_SIMBOLO      "MTF=F"
#define CARBON_NOMBRE       "Carbón US$/t"
// 1.4: cobre (USD por libra), azúcar n.º 11 (centavos de USD por libra) y arroz
// en cáscara (USD por quintal de 100 lb; si Yahoo lo da en centavos, se divide)
#define COBRE_SIMBOLO       "HG=F"
#define AZUCAR_SIMBOLO      "SB=F"
#define ARROZ_SIMBOLO       "ZR=F"
#define MAIZ_SIMBOLO        "ZC=F"   // maíz, centavos de USD por bushel (25,4 kg)
#define SISMO_LEJANO_MAG    7.0f   // 1.4 (20-dic): sismos lejanos del Pacífico que se muestran (pueden causar tsunami)
#define GAS_SIMBOLO         "NG=F"   // 1.4 (20-dic): gas natural Henry Hub, USD por millón de BTU
#define TRIGO_SIMBOLO       "ZW=F"   // trigo, centavos de USD por bushel (27,2 kg)
#define SOYA_SIMBOLO        "ZS=F"   // soya, centavos de USD por bushel (27,2 kg)
#define PROPANO_SIMBOLO     "B0=F"   // propano Mont Belvieu (gas de cilindro), USD por galón (1,92 kg)
