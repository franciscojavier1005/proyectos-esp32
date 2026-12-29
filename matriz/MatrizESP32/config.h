// =====================================================================
//  config.h — Matriz LED MAX7219 8x32 con ESP32. Francisco, Tumaco, 20-dic-2026.
//  Lo que más se cambia está aquí. El Wi-Fi también se puede escribir en Ajustes
//  (página web de la placa), sin volver a cargar el programa.
// =====================================================================
#pragma once

// ---------------- pines (ESP32-C3 Super Mini) ----------------
// Pines del SPI del C3 Super Mini. No usan los de arranque (GPIO 2, 8 y 9) ni el LED
// de la placa (GPIO 8). Si cambia de placa, cambie solo estos tres números.
#define PIN_DIN    6      // DIN del primer módulo (lado IN) -> GPIO 6 (MOSI)
#define PIN_CLK    4      // CLK -> GPIO 4 (SCK)
#define PIN_CS     7      // CS (a veces dice LOAD) -> GPIO 7
// Sensor de presencia opcional (PIR HC-SR501): OUT al GPIO 3, VCC a 5 V, GND a GND.
// Se activa en Ajustes. Sin nadie delante, la matriz se apaga; vuelve al detectar a
// alguien o cuando hay un aviso. -1 = sin sensor.
#define PIN_PRESENCIA 3                 // apagado de fábrica: se activa en Ajustes al conectarlo
#define AHORRO_MIN_DEF 5                // minutos sin nadie para apagar
#define PIN_ZUMBADOR 10   // zumbador (+ al GPIO 10, - a GND): un sonido por aviso; -1 = sin sonido
// 2.0.15: tipo de zumbador. Pasivo (piezo, 0): hace las melodías con tonos. Activo (1): pita solo con
// 3,3 V y suena siempre en el mismo tono, así que las melodías salen como pitidos con su ritmo.
// Se puede cambiar también en Ajustes sin volver a compilar.
#define ZUMBADOR_ACTIVO_DEF 0
// 2.0.25 (26-dic, pedido suyo): los dos zumbadores a la vez. El pasivo sigue en el GPIO 10; el activo va
// en el GPIO 5 (+ al GPIO 5, - a GND). Con "Los dos" en Ajustes, las alarmas fuertes (sismo fuerte cercano
// y tsunami) suenan en los dos: la sirena en el pasivo y pitidos al mismo ritmo en el activo. Las melodías
// de los demás avisos siguen solo en el pasivo. -1 = sin segundo zumbador.
#define PIN_ZUMBADOR2 5
// 2.0.33 (27-dic, pedido suyo): botón BOOT de la placa (GPIO 9, ya trae su resistencia a 3V3). Sostenido
// 2 segundos, pasa por la matriz la red, la IP y la señal. No choca con DIN 6, CLK 4, CS 7, zumbadores 10 y 5,
// PIR 3 ni el LED 0/20/21. Es el pin de arranque: no conectarle nada más.
#define PIN_BOOT 9
#define BOOT_MS  2000
#define BOOT_BUSCAR_MS 4000   // 2.0.38: BOOT sostenido 4 s = buscar versión nueva en GitHub
// 2.0.33: siesta de mediodía (como el tablero): en esa franja la hora en punto suena bajito y relajante
#define SIESTA_DESDE_DEF 810    // 1:30 p. m. (minutos desde medianoche)
#define SIESTA_HASTA_DEF 960    // 4:00 p. m.
#define SIESTA_VOL_PCT   35     // la melodía de la siesta suena al 35 % del volumen elegido
#define ZUMBADOR_MODO_DEF 0   // 0 = pasivo (GPIO 10) | 1 = activo (GPIO 10) | 2 = los dos (pasivo GPIO 10 y activo GPIO 5)
// 2.0.21: LED RGB común de 4 patas (no NeoPixel), como el del tablero: se prende con el color de cada
// aviso. Mismos pines del tablero. Cada color lleva su resistencia en serie (rojo 150 ohm; verde y azul
// 47 ohm). Se puede cambiar en Ajustes sin volver a compilar. -1 en PIN_LUZ_ROJO = sin LED.
#define PIN_LUZ_ROJO   0
#define PIN_LUZ_VERDE  20
#define PIN_LUZ_AZUL   21
#define LUZ_TIPO_DEF   1      // 0 = sin LED | 1 = cátodo común (pata larga a GND) | 2 = ánodo común (pata larga a 3V3)
#define LUZ_SEG_DEF    15     // segundos que parpadea cada aviso (sismo y tsunami, el doble)
#define LUZ_BRILLO_DEF 60     // brillo del LED, en %

// ---------------- módulo ----------------
// Los módulos de 4 en 1 baratos suelen ser FC16. Si las letras salen al revés,
// en espejo o revueltas, pruebe GENERIC_HW, PAROLA_HW o ICSTATION_HW.
#define TIPO_MODULO   MD_MAX72XX::FC16_HW
#ifndef N_MODULOS
#define N_MODULOS     4          // módulos de 8x8 en la fila: 4 = 8x32; con una matriz más, 8 = 8x64
#endif
// 2.0.15: preparado para crecer a lo alto. Hoy 1 fila. Con las tres matrices nuevas serán 2 filas
// (arriba, despacio, noticias, avisos y textos largos; abajo hora, clima e indicadores), cada una con
// N_MODULOS módulos en cadena (la de arriba sigue a la de abajo). Ese modo se termina cuando lleguen.
#define N_FILAS       1
static_assert(N_FILAS == 1, "Las dos filas se terminan cuando lleguen las matrices nuevas: por ahora N_FILAS = 1");
#define BRILLO_DEF    2          // 0 a 15. Moderado, para la sala (y el USB lo aguanta bien)
#define BRILLO_NOCHE  1          // de noche, más tenue (0 si 1 se ve fuerte)
#define VELOCIDAD_DEF 34         // 1.3.1: punto medio que pidió (1.0-1.1: 40; 1.2-1.3: 28). ms por paso del texto que corre (menos = más rápido)
#define SEG_HORA      6          // segundos que se queda la hora fija entre mensajes
#define HORA12_DEF    true       // 1.2: hora en 12 horas (am/pm); se cambia a 24 en la página de ajustes
#define ALTERNAR_DEF  true       // 1.3: la hora alterna: una vez en 12 horas (5:33 pm) y la siguiente en 24 (17:33)

// ---------------- Wi-Fi (se prueban en orden; vacío = no se usa) ----------------
// No escriba aquí claves reales si va a compartir el archivo: mejor en Ajustes.
#define WIFI_SSID1  ""
#define WIFI_CLAVE1 ""
#define WIFI_SSID2  ""
#define WIFI_CLAVE2 ""
#define WIFI_SSID3  ""
#define WIFI_CLAVE3 ""
#define WIFI_SSID4  ""
#define WIFI_CLAVE4 ""
#define AP_NOMBRE   "Matriz-Config"   // red propia si no logra conectarse
#define AP_CLAVE    "matriz123"       // en 192.168.4.1
// 2.0.2: al encender prueba cada red varias veces, con el reloj de arena y el nombre de la red.
#define INTENTOS_POR_RED   3      // intentos con cada red guardada
// 2.0.3: potencia del Wi-Fi de fábrica, en cuartos de dBm (34 = 8,5 dBm). En muchas ESP32-C3 Super
// Mini la antena de cerámica chiquita no está bien adaptada y a toda potencia (19,5 dBm) la señal se
// distorsiona y conecta PEOR; con 8,5 dBm conectan bien. Se cambia en Ajustes (8,5 a 19,5 dBm).
#define WIFI_POTENCIA_DEF  34
#define WIFI_PAIS          "CO"   // Colombia: canales 1 a 13
#define PAUSA_REDES_S      120    // 2.0.6: si no ve ninguna red guardada (o ninguna deja entrar), espera esto y busca otra vez
#define ROTULO_SEG         4      // 2.0.6: segundos que parpadea "¡PUJA!", "¡LEVA!" u "¡OLAS!" antes de cada pasada
#define SEG_INTENTO        10     // segundos de cada intento (si la red no aparece, pasa antes)
#define MIN_SOLO_NUEVOS    3      // minutos tras conectar en que no se muestra nada guardado: solo datos recién bajados

// ---------------- lugar y avisos ----------------
#define CIUDAD      "Tumaco"
// 2.0.16: el código no lleva nombres (el repositorio de GitHub es público). Los nombres se escriben en
// la página de Ajustes de la placa y quedan guardados en ella. Si están vacíos, salen estos generales.
#define SALUDO_DEF   "familia"         // "¡Buenas noches, familia!"
#define NINO_DEF     ""                // vacío: "Reto de matemáticas" y "el niño"
#define COCINA_DEF   "mamá"            // "Si mamá va a hacer 3 tazas de arroz..."
#define PERRO_DEF    "el perro"        // "Un paseo con el perro..."
#define LATITUD     1.807
#define LONGITUD    -78.765
#define MAREA_LAT   1.82             // punto de mar frente a Tumaco para la marea
#define MAREA_LON   -78.80
#define IDEAM_ESTACION "0051039010"   // estación automática TUMACO - AUT del IDEAM (lluvia)
#define PUJA_M      1.9              // pleamar desde esta altura (m) = "mar en puja"
#define SILENCIO_DESDE 22             // de noche: solo la hora y sin sonido; pasan sismo y tsunami
#define SILENCIO_HASTA 5
#define ATENUAR_DESDE  21             // 1.3: desde las 9 pm baja el brillo (sigue mostrando todo hasta las 10)
// En Ajustes las horas aceptan minutos: "21:30".
#define SISMO_MAG   4.5               // avisa sismos de esta magnitud o más...
#define SISMO_KM    500               // ...a menos de estos km
#define SISMOS_MAX  5                 // 2.0: en la rueda, los 5 más fuertes y cercanos de hoy y de ayer
#define TSUNAMI_KM  5000              // boletines de NOAA en este radio
// Equipos para el aviso de gol: liga de ESPN|nombre, uno por línea (máximo 6)
// 2.0.16: el América también en la Copa BetPlay (col.copa) y en las copas internacionales de la Conmebol
// (Libertadores y Sudamericana): sus goles y resultados salen con la fanfarria de gol, como en la liga.
#define EQUIPOS_DEF "col.1|América de Cali\ncol.copa|América de Cali\nconmebol.libertadores|América de Cali\nconmebol.sudamericana|América de Cali\nger.1|Bayern\nuefa.champions|Bayern"
// Cortes de luz y agua: búsquedas de Google Noticias (vacía = apagada)
#define BUSQ_LUZ_DEF  "Cedenar (corte OR suspensión OR apagón OR daño) (Tumaco OR Nariño)"
#define BUSQ_AGUA_DEF "\"Aguas de Tumaco\" (bombeo OR suspensión OR corte OR Ciudadela)"   // su sector: Proyecto Ciudadela

// ---------------- 1.3 (20-dic-2026): lo del tablero ----------------
// Avisos por búsqueda de Google Noticias (los mismos del tablero): última hora y triunfos colombianos
// 2.0.40: vías Pasto–Tumaco y Cali–Popayán–Pasto. La tabla oficial de la Policía; y las noticias (últimas 24 h)
#define URL_VIAS_POLICIA "https://www.policia.gov.co/estado-de-las-vias"
#define BUSQ_VIAS_DEF "(\"vía Pasto Tumaco\" OR \"vía Tumaco Pasto\" OR \"vía al mar\" OR \"vía Cali Pasto\" OR \"vía Pasto Popayán\" OR \"vía Popayán Pasto\" OR Panamericana) (derrumbe OR deslizamiento OR cierre OR explosión OR atentado OR bloqueo OR \"paso restringido\") (Nariño OR Cauca OR Tumaco)"
#define BUSQ_ULTIMA_DEF "\"última hora\" (terremoto OR tsunami OR huracán OR erupción OR inundación OR guerra OR ataque OR pandemia OR epidemia OR descubrimiento)"
#define BUSQ_GANA_DEF   "(colombiano OR colombiana OR \"Selección Colombia\" OR \"Liga BetPlay\" OR \"fútbol colombiano\") (\"medalla de oro\" OR campeón OR campeona OR ganó OR victoria) (ciclismo OR pesas OR patinaje OR atletismo OR natación OR BMX OR fútbol OR voleibol)"
// CoinGecko (cripto): funciona sin clave; si tiene una clave "demo" gratuita, póngala aquí
#define COINGECKO_CLAVE ""
// Economía de Colombia que no tiene servicio que la placa pueda leer (se cambian en Ajustes).
// Son los mismos valores del tablero. La tasa del Banco de la República y la usura se bajan
// solas de fuentes oficiales; estos dos valores quedan solo de respaldo.
#define TASA_BR_DEF        12.25   // % respaldo (la placa la baja del Banco de la República)
#define INFLACION_DEF      6.62    // % anual a noviembre de 2026 (DANE)
#define INFLACION_ANT_DEF  6.30    // % anual a octubre de 2026 (DANE), para el triangulito
#define INFLACION_MES_DEF  "nov"
#define DESEMPLEO_DEF      8.4     // % a octubre de 2026 (DANE)
#define DESEMPLEO_ANT_DEF  8.2     // % un año antes, para el triangulito
#define DESEMPLEO_MES_DEF  "oct"
#define USURA_DEF          29.27   // % respaldo (la placa la calcula de la Superfinanciera)
#define USURA_MES_DEF      "dic"
// Precio de referencia nacional del cacao seco (Agronet, MinAgricultura), en pesos por kilo.
// No hay servicio que la placa pueda leer: se cambia en Ajustes cuando salga el boletín.
#define CACAO_REF_DEF      15928   // 2.0.8: SOLO RESPALDO. La placa lee el precio semanal de la portada de Agronet;
#define CACAO_REF_MES_DEF  "dic"   //        este es el que mostraba el 23-dic-2026 (diciembre de 2026)
// Noticias por temas, como el tablero: "nombre|búsqueda de Google Noticias", uno por línea.
// Cada tema trae su ventana (when:3d = últimos 3 días). De cada uno sale solo el titular más
// reciente, en corto; si no hay noticias en la ventana, no sale. Deportes van primero.
// Se editan en Ajustes. En cada vuelta salen todos los deportes y NOTICIAS_POR_VUELTA de los demás,
// por turnos, para que la vuelta no se alargue.
#define NOTICIAS_POR_VUELTA 6
// 1.6: Intel, procesadores nuevos para escritorio y portátiles (en español e inglés, últimos 7 días)
// Los temas de tecnología (Intel, Apple, Microchip, ESP32, Raspberry Pi) buscan solo lanzamientos:
// si en la semana no hay productos nuevos, no salen.
#define LANZA "(nuevo OR nueva OR nuevos OR lanza OR lanzamiento OR presenta OR new OR launch)"
#define TEMA_INTEL "Intel (\"Core Ultra\" OR procesador OR procesadores OR processor OR CPU) (portátil OR portátiles OR escritorio OR laptop OR laptops OR desktop OR PC) " LANZA " when:7d"
static const char* TEMAS_DEF =
  "América de Cali|\"América de Cali\" OR \"América femenino\" OR \"Escarlatas\" when:3d\n"
  "Bayern Múnich|Bayern Múnich OR \"Bayern Munich\" when:3d\n"
  "Selección Colombia|\"Selección Colombia\" when:3d\n"
  "Colombianos afuera|\"Luis Díaz\" OR \"James Rodríguez\" OR \"colombianos en el exterior\" when:3d\n"
  "Fútbol colombiano|\"Liga BetPlay\" OR \"fútbol colombiano\" OR \"Liga Femenina\" OR \"Copa BetPlay\" when:2d\n"
  "David Alonso|\"David Alonso\" MotoGP OR Moto2 OR Honda OR LCR when:7d\n"
  "Aprilia|Aprilia MotoGP when:7d\n"
  "MotoGP|MotoGP (carrera OR \"Gran Premio\" OR piloto OR Ducati OR KTM OR Yamaha OR Honda OR test OR fichaje) when:3d\n"
  "Ferrari|Ferrari (\"Fórmula 1\" OR F1 OR Leclerc OR Hamilton OR Scuderia) when:3d\n"
  "Fórmula 1|(\"Fórmula 1\" OR F1) (\"Gran Premio\" OR escudería OR piloto OR McLaren OR \"Red Bull\" OR Mercedes OR Williams OR Alpine) when:3d\n"
  "Ciclismo|\"ciclismo colombiano\" OR \"ciclista colombiano\" OR BMX Colombia when:3d\n"
  "Más deportes|(pesas OR patinaje OR atletismo OR natación OR gimnasia OR voleibol) colombiano OR colombiana medalla when:3d\n"
  "Mundo|noticias internacionales OR mundo when:1d\n"
  "Colombia|Colombia Gobierno OR Congreso noticia nacional when:1d\n"
  "Geopolítica|geopolítica OR Trump OR OTAN OR ONU OR sanciones when:2d\n"
  "Guerras|guerra Ucrania OR Gaza OR Israel OR Irán when:2d\n"
  "Pandemias|pandemia OR epidemia OR \"brote\" OMS when:7d\n"
  "Medio ambiente|\"El Niño\" OR \"Súper Niño\" OR \"capa de ozono\" OR \"calentamiento global\" OR \"cambio climático\" when:7d\n"
  "Claude y Anthropic|Anthropic OR \"Claude AI\" OR \"Claude de Anthropic\" OR \"modelo Claude\" OR \"Claude Opus\" OR \"Claude Sonnet\" OR \"Claude Haiku\" OR \"Claude Code\" OR \"API de Claude\" OR \"Claude API\" when:7d\n"
  "Google IA|Google (Gemini OR DeepMind OR \"inteligencia artificial\" OR \"Google AI\") " LANZA " when:3d\n"
  "OpenAI y ChatGPT|(OpenAI OR ChatGPT) (nuevo OR nueva OR lanza OR presenta OR modelo OR actualización OR new OR launch OR update) when:3d\n"
  "Google|Google (Gmail OR Drive OR Maps OR Android OR Chrome OR YouTube OR Workspace OR Pixel OR Fotos) (novedad OR novedades OR \"nueva función\" OR actualización OR \"new feature\" OR update) when:3d\n"
  "Ciencia|ciencia descubrimiento científicos when:3d\n"
  "Tecnología|tecnología novedades when:3d\n"
  "IA|\"inteligencia artificial\" when:3d\n"
  "Apple|Apple (chip OR chips OR procesador OR procesadores OR \"Apple Silicon\" OR M5 OR M6 OR A19 OR A20) " LANZA " when:7d\n"
  "Procesadores|Nvidia OR Intel OR AMD OR Qualcomm chip OR procesador when:7d\n"
  "Intel|" TEMA_INTEL "\n"
  "Starlink y SpaceX|Starlink OR SpaceX when:7d\n"
  "Spotify|Spotify when:7d\n"                                                   // 2.0.8: él quiere Spotify primero
  "Música en streaming|\"Amazon Music\" OR Tidal OR \"Apple Music\" OR Qobuz OR \"YouTube Music\" OR Deezer when:7d\n"
  "Audio y parlantes|altavoces OR parlantes OR \"alta fidelidad\" when:7d\n"
  "Microchip|(\"Microchip Technology\" OR PIC32 OR dsPIC OR \"Microchip PIC\") " LANZA " when:7d\n"
  "ESP32 y Arduino|(Espressif OR ESP32 OR Arduino) " LANZA " when:7d\n"
  "Raspberry Pi|(\"Raspberry Pi\" OR \"Raspberry Pi Pico\" OR RP2350 OR RP2040) " LANZA " when:7d\n"
  "Robótica educativa|\"robótica educativa\" when:7d\n"
  "Min. Educación|\"Ministerio de Educación\" Colombia when:3d\n"
  "Educación Tumaco|\"Secretaría de Educación\" Tumaco when:7d\n"
  "Cine|taquilla OR estreno película OR Netflix OR \"Disney+\" OR \"Paramount+\" when:3d\n"
  "Hollywood|actor OR actriz Hollywood when:3d\n"
  "Música latina|cantante latino pop OR rap OR reguetón when:3d\n"
  "Pausini y Ramazzotti|\"Laura Pausini\" OR \"Eros Ramazzotti\" when:7d\n"
  "Dua Lipa|\"Dua Lipa\" when:7d\n"
  "Pop rock 80 y 90|banda pop rock \"años 80\" OR \"años 90\" gira OR regreso when:7d\n"
  "Reggae|\"Alpha Blondy\" OR reggae when:7d\n"
  "Cacao y café|precio cacao OR café Colombia when:7d\n"
  // 2.0: mercado del cacao (salen después de los precios del cacao, no con las demás noticias)
  "Cacao: bolsa|(cacao OR cocoa) (precio OR bolsa OR futuros OR \"Nueva York\" OR Londres OR ICE) when:3d\n"
  "Cacao: clima en África|(cacao OR cocoa) (\"Costa de Marfil\" OR Ghana OR África OR Nigeria OR Camerún) (clima OR lluvias OR sequía OR cosecha OR harmattan OR El Niño) when:7d\n"
  "Cacao: norma europea|(cacao OR cocoa) (EUDR OR \"deforestación\" OR \"Unión Europea\" OR \"reglamento europeo\" OR \"ley antideforestación\") when:7d";
// Umbrales (como el tablero). Dólar de mercado: aviso si baja de DOLAR_MIN o sube de DOLAR_MAX.
#define DOLAR_MIN_DEF      3200    // COP
#define DOLAR_MAX_DEF      4500    // COP
// Cacao (bolsa de Nueva York en pesos por kilo): la referencia es el precio del primer día que la
// placa lo lee (queda guardado; en Ajustes se cambia o se pone 0 para tomar el de hoy). Aviso con
// sonido de cacao si se aleja más de CACAO_PCT_DEF % arriba o abajo de esa referencia.
#define CACAO_PCT_DEF      5.0
// 2.0 (22-dic-2026): siempre se detienen y parpadean el dólar (TRM y USD/COP), el euro, el bitcoin,
// el petróleo Brent, el cacao de Colombia, la tasa del Banco de la República, la inflación y el café.
// Todos los demás indicadores (divisas, índices, acciones, materias primas, cripto, cacao de Nueva
// York, desempleo) salen solo si cambian más de este % en el día. Se cambia en Ajustes.
#define UMBRAL_BRUSCO_DEF  5.0
// 2.0: estado del mar (Open-Meteo Marine, no oficial; la DIMAR no tiene un servicio que la placa
// pueda leer). Olas en metros; "mar de leva" = mar de fondo alto, aunque no haya puja.
#define ST_ALERTA_DEF      35.0      // 2.0.39: la sensación térmica titila cuando pasa de esto (°C), pedido suyo
#define UV_ALERTA_DEF      8.0       // 2.0.39: índice UV desde el que sale la gorra y el bloqueador (8 = muy alto, OMS)
#define OLEAJE_FUERTE_M    1.5       // olas desde esta altura = oleaje fuerte
#define MAR_LEVA_M         1.8       // mar de fondo desde esta altura = mar de leva
#define MAR_LEVA_FONDO_M   1.2       // ...o desde esta altura si las olas son muy largas:
#define MAR_LEVA_PERIODO_S 16        //    periodo de este número de segundos o más
// 2.0: recordatorio de la noche (cerrar la casa, el perro): estos minutos antes de la hora de la noche
#define RECORDATORIO_NOCHE_MIN 30
// 2.0: mensajes para la familia (dato curioso, reto, consejos, el perro, versículo...): cuántos por tanda
#define FAMILIA_POR_TANDA 2
// Banco Popular, respaldo si la Superfinanciera no responde (0 = no se muestra)
#define POP_LIBRANZA_DEF   0
#define POP_CDT_DEF        0

// 2.0.13 (pedidos de Francisco por llamada, 24-dic)
#define RETO_PANTALLAS_RESPUESTA 8    // la respuesta del reto sale sola, 8 pantallas después de la pregunta
#define NOTICIA_VIEJA_H 24            // un titular que sigue igual después de 24 horas...
#define NOTICIA_VIEJA_CADA_H 6        // ...sale como mucho una vez cada 6 horas
#define GANA_DIAS 7                   // "COLOMBIA GANA": no repetir la misma noticia en 7 días (y máximo uno al día)
#define ULTIMA_DIAS 2                 // "ÚLTIMA HORA": no repetir la misma noticia en 2 días

// 2.0.14/2.0.17: actualización por internet (OTA). Carpeta pública con los binarios que deja la tarea
// automática del repositorio (mismo esquema que el tablero). Se puede cambiar en la página de Ajustes.
#define URL_ACTUALIZA_DEF "https://raw.githubusercontent.com/franciscojavier1005/proyectos-esp32/main/matriz/binarios/"
#define ACT_ARCHIVO_VERSION    "version.txt"
// 2.0.23 (26-dic): solo se instala una versión compilada con el mismo núcleo que esta (el manifiesto lo dice
// al final de la línea) y con la misma versión de ESP-IDF (se lee de la imagen bajada, antes de instalarla).
// Un núcleo distinto puede dejar la memoria de ajustes en otro formato y el siguiente arranque la borra.
#define NUCLEO_TXT_(a, b, c) #a "." #b "." #c
#define NUCLEO_TXT(a, b, c)  NUCLEO_TXT_(a, b, c)
#define NUCLEO_PLACA NUCLEO_TXT(ESP_ARDUINO_VERSION_MAJOR, ESP_ARDUINO_VERSION_MINOR, ESP_ARDUINO_VERSION_PATCH)
#define ACT_ARCHIVO_MANIFIESTO "manifiesto.txt"
#define ACT_ARCHIVO_BIN        "matriz_MAX7219_8x32.bin"
#define ACT_MIN_TRAS_ARRANQUE 3       // revisa 3 minutos después de conectarse...
#define ACT_CADA_H 6                  // ...y luego cada 6 horas (como el tablero)
#define ACT_PRUEBA_MIN 10             // la versión nueva tiene 10 minutos para conectarse y funcionar 3; si veía sus redes y no entró, vuelve la anterior (2.0.45)
// 2.0.15/2.0.16: contrataciones del América de Cali, de repente, en la pretemporada de cada liga:
// desde FICHAJES_DIAS_DEF días antes de que arranque la Liga I y la Liga II, cada año, hasta el arranque.
// Liga I 2027: fin de semana del 23 y 24 de enero (Dimayor, vía Noticias RCN, consultado el 24-dic-2026).
// Liga II: la Dimayor aún no la anuncia; de fábrica 10 de julio (suele empezar a mediados de julio).
// Las fechas cambian un poco cada año: se corrigen en Ajustes (MM-DD).
#define LIGA1_DEF "01-23"
#define LIGA2_DEF "07-10"
#define FICHAJES_DIAS_DEF 60
#define BUSQ_AMERICA_DEF "\"América de Cali\" (fichaje OR contratación OR refuerzo OR \"nuevo jugador\" OR \"nuevo refuerzo\" OR incorporación OR firmó OR llega)"
#define ROTULO_AMERICA "¡FICHA!"          // cabe quieto (31 columnas); "¡AMÉRICA!" ocupa 43 y no cabe

// La imagen nueva queda "por verificar" hasta que confirmarVersion() (en el .ino) la apruebe o la devuelva.
// 2.0.26: estilo oscuro de las páginas de Ajustes
#define CSS_AJ "<style>body{font-family:sans-serif;max-width:560px;margin:auto;padding:12px;background:#15171c;color:#e4e6eb}" \
  "h1{color:#9ec5ff;margin-bottom:2px}h2,h3{color:#c9b6f2}a{color:#9ec5ff}small,.sub{color:#a3a9b5}" \
  "label{display:block;margin-top:10px;font-size:.9em}input,textarea,select{width:100%;padding:8px;border:1px solid #3a3f4a;border-radius:8px;box-sizing:border-box;background:#23262d;color:#eef0f3}" \
  "button{margin-top:14px;padding:10px 18px;border:0;border-radius:10px;background:#9ec5ff;color:#11151c;font-weight:bold}" \
  ".ok{color:#8fe3a1;font-size:.85em;margin:3px 0 0}.av{color:#ffd27a;font-size:.85em;margin:3px 0 0}" \
  ".caja{background:#1d2027;border:1px solid #2e333d;border-radius:12px;padding:10px 12px;margin:12px 0}" \
  ".pr button{width:auto;margin:6px 6px 0 0;padding:8px 12px;background:#2b3a55;color:#e4e6eb;font-weight:normal}</style>"

extern "C" bool verifyRollbackLater() { return true; }
// 2.0.42 (28-dic, pedido suyo): volumen de fábrica 70 % (antes 100). Sismo y tsunami siempre a todo volumen.
#define VOL_DEF 70
// 2.0.43 (28-dic, pedido suyo): las noticias de cada tema rotan: sale la más nueva que no haya salido
// (y que no diga lo mismo que la anterior). Se recuerdan las últimas VISTOS_TEMA de cada tema.
#define VISTOS_TEMA 6
// 2.0.45 (28-dic): para instalar por internet hacen falta la conexión segura (unos 40 KB) y un búfer de 4 KB.
// Si la RAM está más baja que esto, o ya falló un intento, la matriz reinicia y la instala apenas se conecta.
#define OTA_BLOQUE_MIN 40000
#define OTA_RAM_MIN 70000
// 2.0.46 (29-dic, pedido suyo por llamada: "dejemos más bien las 5"): el historial guarda las últimas 5 actualizaciones (y el arranque más reciente)
#define HIST_ACTUALIZACIONES 5
