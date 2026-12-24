// =====================================================================
//  contenidos.h — 2.0 (22-dic-2026): mensajes del día para la familia (la matriz está en la sala).
//  Francisco, Tumaco. Todo en tono indirecto: recordatorios generales, nunca órdenes a nadie.
//
//  - Dato curioso de ciencia o tecnología (pensado para el niño de la casa) y reto de matemáticas del día
//    (la respuesta sale desde las 6 pm).
//  - Efeméride científica, frase que inspira, historia de Tumaco.
//  - Versículo del día de Proverbios o Salmos (Reina-Valera 1909, dominio público; texto tomado de
//    ebible.com/rv1909, con su ortografía: "á" con tilde como en la edición de 1909).
//  - Frases universales (filósofos, científicos y pensadores de distintas culturas).
//  - Plantas medicinales de la región (uso tradicional; no reemplazan al médico).
//  - Consejos de la casa: salud, energía y agua, residuos, las matas, plantas medicinales en casa.
//  - el perro de la casa (agua, comida, paseo; vacunas y desparasitada cada cierto tiempo), valores, tiempo libre,
//    STEAM y TIC, lectura, arte y música; recordatorio de la noche.
//
//  2.0.1 (23-dic-2026): lo que tiene fuente en internet se baja una vez al día y lo de aquí queda
//  de respaldo sin conexión: el versículo (bible-api.com, Reina-Valera 1909, dominio público; aquí
//  solo va la lista de citas escogidas) y la efeméride (Wikipedia en español, "Un día como hoy",
//  filtrada a ciencia y tecnología). El reto de matemáticas se genera en la placa cada 3 horas.
//  Cada lista va por turnos según el día (un elemento por día, sin repetir hasta dar la vuelta).
//  Para agregar o cambiar frases, se edita este archivo: no hay que tocar nada más.
//  Las mayúsculas se ven sin tilde en la matriz (la letra no las trae); las minúsculas sí la llevan.
// =====================================================================
#pragma once
#include "logica.h"

// ----------------------- efemérides científicas -----------------------
// Fechas verificables; si hoy no hay una, sale la más cercana (con su fecha completa).
struct Efemeride { uint8_t mes, dia; int16_t anio; const char* t; };
static const Efemeride EFEMERIDES[] = {
  {1, 1, 1801, "Giuseppe Piazzi descubre Ceres, el primer asteroide conocido"},
  {1, 4, 1643, "nace Isaac Newton, el de la gravedad y las leyes del movimiento"},
  {1, 7, 1610, "Galileo observa con su telescopio, por primera vez, las lunas de Júpiter"},
  {1, 15, 2001, "nace Wikipedia, la enciclopedia libre que escribe la gente"},
  {1, 31, 1958, "Estados Unidos lanza el Explorer 1, su primer satélite"},
  {2, 8, 1834, "nace Dmitri Mendeléiev, el de la tabla periódica de los elementos"},
  {2, 11, 1847, "nace Thomas Edison, inventor del fonógrafo y de un bombillo práctico"},
  {2, 12, 1809, "nace Charles Darwin, el de la evolución de las especies"},
  {2, 15, 1564, "nace Galileo Galilei, padre de la ciencia experimental"},
  {2, 18, 1930, "Clyde Tombaugh descubre Plutón"},
  {2, 19, 1473, "nace Nicolás Copérnico: el Sol, y no la Tierra, en el centro"},
  {3, 3, 1847, "nace Alexander Graham Bell, inventor del teléfono"},
  {3, 10, 1876, "Bell hace la primera llamada por teléfono"},
  {3, 14, 1879, "nace Albert Einstein. Hoy también es el día del número pi (3,14)"},
  {3, 22, 1993, "primer Día Mundial del Agua de la ONU"},
  {4, 12, 1961, "Yuri Gagarin es el primer ser humano en viajar al espacio"},
  {4, 22, 1970, "se celebra el primer Día de la Tierra"},
  {4, 24, 1990, "sale al espacio el telescopio Hubble"},
  {4, 25, 1953, "Watson y Crick publican la forma de doble hélice del ADN"},
  {6, 5, 1974, "primer Día Mundial del Medio Ambiente"},
  {6, 30, 1908, "un meteoro explota sobre Tunguska, Siberia, y tumba millones de árboles"},
  {7, 4, 2012, "el CERN anuncia el bosón de Higgs, la partícula que da masa"},
  {7, 10, 1856, "nace Nikola Tesla, el de la corriente alterna"},
  {7, 14, 2015, "la sonda New Horizons pasa junto a Plutón y lo fotografía de cerca"},
  {7, 20, 1969, "el Apolo 11 llega a la Luna: Armstrong y Aldrin caminan en ella"},
  {8, 6, 2012, "el robot Curiosity llega a Marte"},
  {8, 20, 1977, "despega la sonda Voyager 2, que visitó Júpiter, Saturno, Urano y Neptuno"},
  {9, 5, 1977, "despega la Voyager 1, hoy el objeto humano más lejano de la Tierra"},
  {9, 9, 1947, "Grace Hopper anota el primer «bug»: una polilla dentro de un computador"},
  {9, 28, 1928, "Alexander Fleming descubre la penicilina"},
  {10, 1, 1958, "empieza a trabajar la NASA"},
  {10, 4, 1957, "la Unión Soviética lanza el Sputnik 1, el primer satélite artificial"},
  {10, 4, 1768, "nace en Popayán Francisco José de Caldas, el sabio de la ciencia colombiana"},
  {10, 29, 1969, "viaja el primer mensaje entre dos computadores de ARPANET, abuela de internet"},
  {11, 3, 1946, "nace Manuel Elkin Patarroyo, científico colombiano de la vacuna contra la malaria"},
  {11, 7, 1867, "nace Marie Curie, la primera persona con dos premios Nobel de ciencia"},
  {11, 12, 2014, "la sonda Philae se posa por primera vez sobre un cometa"},
  {11, 24, 1859, "Darwin publica «El origen de las especies»"},
  {12, 3, 1967, "Christiaan Barnard hace el primer trasplante de corazón"},
  {12, 10, 1901, "se entregan los primeros premios Nobel"},
  {12, 14, 1911, "Roald Amundsen es el primero en llegar al Polo Sur"},
  {12, 16, 1934, "nace Rodolfo Llinás, neurocientífico colombiano"},
  {12, 17, 1903, "los hermanos Wright hacen el primer vuelo en avión con motor"},
  {12, 23, 1947, "en los laboratorios Bell muestran el primer transistor, base de toda la electrónica"},
  {12, 24, 1968, "el Apolo 8 da la vuelta a la Luna y fotografía la Tierra saliendo"},
  {12, 25, 2021, "despega el telescopio espacial James Webb"},
  {12, 27, 1571, "nace Johannes Kepler, el de las órbitas de los planetas"},
};
static const int N_EFEMERIDES = sizeof(EFEMERIDES) / sizeof(EFEMERIDES[0]);

// ----------------- dato curioso (pensado para el niño de la casa) -----------------
static const char* const DATOS_CIENCIA[] = {
  "La luz del Sol tarda unos 8 minutos y 20 segundos en llegar a la Tierra.",
  "Un rayo calienta el aire a unos 30.000 grados: más que la superficie del Sol.",
  "El corazón late unas 100.000 veces al día, sin descansar.",
  "Un adulto tiene 206 huesos; un bebé nace con más, que luego se unen.",
  "Los pulpos tienen tres corazones y sangre azul.",
  "El hielo flota porque el agua, al congelarse, se estira y queda más liviana.",
  "La Luna se aleja de la Tierra unos 3,8 centímetros cada año.",
  "En Venus un día dura más que un año: gira muy despacio sobre sí mismo.",
  "El sonido viaja más de cuatro veces más rápido en el agua que en el aire.",
  "El ESP32 de esta matriz trabaja a 160 millones de ciclos por segundo.",
  "Esta matriz tiene 256 LED: 8 filas por 32 columnas.",
  "El ADN de una sola célula, estirado, mediría unos 2 metros.",
  "Las abejas se cuentan dónde hay flores bailando.",
  "El colibrí puede volar hacia atrás y quedarse quieto en el aire.",
  "Colombia es el país con más especies de aves del mundo: más de 1.900.",
  "Los manglares de Nariño frenan las olas, cuidan la costa y son guardería de peces y piangua.",
  "Las ballenas jorobadas llegan al Pacífico colombiano entre julio y octubre a tener sus crías.",
  "El cacao es de América; su nombre científico, Theobroma, quiere decir «alimento de los dioses».",
  "Un año luz es lo que recorre la luz en un año: casi 9,5 billones de kilómetros.",
  "En Júpiter cabrían más de 1.300 planetas como la Tierra.",
  "Los computadores piensan en binario: solo con ceros y unos.",
  "La primera página web se publicó en 1991.",
  "El agua cubre cerca del 71 % de la Tierra.",
  "Las mareas las mueve sobre todo la Luna: por eso la puja va con luna llena y luna nueva.",
  "La Estación Espacial Internacional le da la vuelta a la Tierra en unos 90 minutos.",
  "La tortuga laúd puede bajar a más de 1.000 metros de profundidad en el mar.",
  "Si se parte un imán en dos, salen dos imanes, cada uno con su norte y su sur.",
  "Un bombillo LED gasta mucho menos energía que uno de los viejos de filamento.",
  "Las plantas fabrican su comida con la luz del Sol y sueltan el oxígeno que respiramos.",
  "Un robot hace tres cosas: siente con sensores, piensa con un programa y actúa con motores.",
  "El cerebro gasta cerca del 20 % de la energía del cuerpo.",
  "Los dinosaurios vivieron en la Tierra más de 160 millones de años.",
  "El primer computador electrónico, ENIAC (1946), pesaba unas 27 toneladas.",
  "Ada Lovelace escribió el primer programa de la historia, en el siglo XIX.",
  "Internet cruza los océanos por cables tendidos en el fondo del mar.",
  "El Pacífico es el océano más grande: cubre casi un tercio del planeta.",
  "El año bisiesto existe porque la Tierra tarda 365 días y casi 6 horas en darle la vuelta al Sol.",
  "La luz blanca trae todos los colores: una gota de lluvia los separa y sale el arcoíris.",
  "Una estrella de neutrones es tan densa que una cucharadita pesaría millones de toneladas.",
  "El agua de la lluvia es la misma que el Sol evaporó del mar: es el ciclo del agua.",
  "Las tortugas marinas suelen volver a poner sus huevos en la playa donde nacieron.",
  "Un colibrí puede batir las alas más de 50 veces por segundo.",
};
static const int N_DATOS = sizeof(DATOS_CIENCIA) / sizeof(DATOS_CIENCIA[0]);

// ----------------------- frases que inspiran -----------------------
// Solo frases de origen conocido; «atribuida» cuando la tradición la da por suya sin documento.
static const char* const FRASES_INSPIRAN[] = {
  "«La imaginación es más importante que el conocimiento.» Albert Einstein",
  "«Si he visto más lejos, es porque estoy sentado sobre hombros de gigantes.» Isaac Newton",
  "«El genio es uno por ciento de inspiración y noventa y nueve por ciento de transpiración.» Thomas Edison",
  "«Todo hombre puede ser, si se lo propone, escultor de su propio cerebro.» Santiago Ramón y Cajal",
  "«La suerte favorece solo a la mente preparada.» Louis Pasteur",
  "«Moral y luces son nuestras primeras necesidades.» Simón Bolívar",
  "«El que lee mucho y anda mucho, ve mucho y sabe mucho.» Miguel de Cervantes",
  "«Caminante, no hay camino: se hace camino al andar.» Antonio Machado",
  "«Cáete siete veces, levántate ocho.» Proverbio japonés",
  "«Si quieres ir rápido, ve solo; si quieres llegar lejos, ve acompañado.» Proverbio africano",
  "«El que pregunta es tonto un minuto; el que no pregunta es tonto toda la vida.» Proverbio chino",
  "«La gota horada la piedra, no por su fuerza sino por su constancia.» Ovidio",
  "«Y sin embargo, se mueve.» Galileo Galilei (atribuida)",
};
static const int N_FRASES = sizeof(FRASES_INSPIRAN) / sizeof(FRASES_INSPIRAN[0]);

// ----------------------- frases universales -----------------------
static const char* const FRASES_UNIVERSALES[] = {
  "«Aprender sin pensar es inútil; pensar sin aprender es peligroso.» Confucio",
  "«Un viaje de mil millas comienza con un solo paso.» Lao Tse",
  "«Solo sé que no sé nada.» Sócrates, según Platón",
  "«Conócete a ti mismo.» Templo de Apolo en Delfos",
  "«Nadie se baña dos veces en el mismo río.» Heráclito",
  "«No es que tengamos poco tiempo, sino que perdemos mucho.» Séneca",
  "«No es pobre el que tiene poco, sino el que mucho desea.» Séneca",
  "«La felicidad de tu vida depende de la calidad de tus pensamientos.» Marco Aurelio",
  "«No nos perturban las cosas, sino las opiniones que tenemos de ellas.» Epicteto",
  "«Pienso, luego existo.» René Descartes",
  "«No reír, no llorar, no detestar, sino comprender.» Baruch Spinoza",
  "«Ningún hombre es una isla.» John Donne",
  "«Yo soy yo y mi circunstancia.» José Ortega y Gasset",
  "«Somos lo que pensamos.» Dhammapada, enseñanzas de Buda",
  "«Soy porque somos.» Filosofía ubuntu, sur de África",
  "«La fe es el pájaro que siente la luz y canta cuando el alba aún está oscura.» Rabindranath Tagore",
  "«El ser humano es por naturaleza un animal social.» Aristóteles",
};
static const int N_UNIVERSALES = sizeof(FRASES_UNIVERSALES) / sizeof(FRASES_UNIVERSALES[0]);

// ----------------------- historia de Tumaco -----------------------
static const char* const HISTORIA_TUMACO[] = {
  "Hace más de 2.000 años vivió aquí la cultura Tumaco-La Tolita, de orfebres y ceramistas de gran arte.",
  "El 30 de noviembre de 1640 es la fecha oficial de la fundación de San Andrés de Tumaco.",
  "En 1861 Tomás Cipriano de Mosquera le dio a Tumaco el título de ciudad.",
  "De 1905 a 1908 existió el Departamento de Tumaco. En 1905 se construyó el Parque Nariño.",
  "El 31 de enero de 1906 un terremoto de magnitud 8,8 frente a Ecuador y Colombia levantó un tsunami en esta costa.",
  "El aeropuerto La Florida de Tumaco se construyó en 1940.",
  "En 1947 una ley ubicó la ciudad sobre tres islas: Tumaco, La Viciosa y El Morro.",
  "En 1951 se construyó el puente del Morro, de 304 metros, que une las islas.",
  "En 1966 se construyó el Oleoducto Trasandino: Tumaco es el principal puerto petrolero del Pacífico colombiano.",
  "El 12 de diciembre de 1979, a las 2:59 de la madrugada, un terremoto con tsunami golpeó la costa de Nariño.",
  "En 1959 la tumaqueña Stella Márquez fue Señorita Colombia y en 1960 Miss Internacional.",
  "En 2010 la UNESCO declaró patrimonio de la humanidad la música de marimba y los cantos del Pacífico Sur.",
  "El Arco del Morro, símbolo de Tumaco, se derrumbó la madrugada del 13 de noviembre de 2022.",
  "En 2018 Tumaco fue declarado Distrito Especial, Industrial, Portuario, Biodiverso y Ecoturístico.",
  "Radio Mira, de Tumaco, se fundó en 1970.",
};
static const int N_HISTORIA = sizeof(HISTORIA_TUMACO) / sizeof(HISTORIA_TUMACO[0]);

// ------------------- versículo del día -------------------
// Reina-Valera 1909 (dominio público), copiado de ebible.com/rv1909 con su ortografía de 1909.
struct Versiculo { const char* t; const char* cita; };
static const Versiculo VERSICULOS[] = {
  {"Fíate de Jehová de todo tu corazón, Y no estribes en tu prudencia.", "Proverbios 3:5"},
  {"Reconócelo en todos tus caminos, Y él enderezará tus veredas.", "Proverbios 3:6"},
  {"Jehová es mi pastor; nada me faltará.", "Salmo 23:1"},
  {"La blanda respuesta quita la ira: Mas la palabra áspera hace subir el furor.", "Proverbios 15:1"},
  {"Alzaré mis ojos á los montes, De donde vendrá mi socorro.", "Salmo 121:1"},
  {"Encomienda á Jehová tus obras, Y tus pensamientos serán afirmados.", "Proverbios 16:3"},
  {"En todo tiempo ama el amigo; Y el hermano para la angustia es nacido.", "Proverbios 17:17"},
  {"Mi socorro viene de Jehová, Que hizo los cielos y la tierra.", "Salmo 121:2"},
  {"El corazón alegre hermosea el rostro: Mas por el dolor de corazón el espíritu se abate.", "Proverbios 15:13"},
  {"Mejor es la comida de legumbres donde hay amor, Que de buey engordado donde hay odio.", "Proverbios 15:17"},
  {"Dios es nuestro amparo y fortaleza, Nuestro pronto auxilio en las tribulaciones.", "Salmo 46:1"},
  {"Mejor es adquirir sabiduría que oro preciado; Y adquirir inteligencia vale más que la plata.", "Proverbios 16:16"},
  {"Jehová es tu guardador: Jehová es tu sombra á tu mano derecha.", "Salmo 121:5"},
  {"El corazón alegre produce buena disposición: Mas el espíritu triste seca los huesos.", "Proverbios 17:22"},
  {"Misericordia y verdad no te desamparen; Atalas á tu cuello, Escríbelas en la tabla de tu corazón.", "Proverbios 3:3"},
  {"Confortará mi alma; Guiárame por sendas de justicia por amor de su nombre.", "Salmo 23:3"},
  {"Panal de miel son los dichos suaves. Suavidad al alma y medicina á los huesos.", "Proverbios 16:24"},
  {"Estad quietos, y conoced que yo soy Dios.", "Salmo 46:10"},
  {"Mejor es el que tarde se aira que el fuerte; Y el que se enseñorea de su espíritu, que el que toma una ciudad.", "Proverbios 16:32"},
  {"Jehová te guardará de todo mal: El guardará tu alma.", "Salmo 121:7"},
  {"Bienaventurado el hombre que halla la sabiduría, Y que obtiene la inteligencia.", "Proverbios 3:13"},
  {"Mejor es lo poco con justicia, Que la muchedumbre de frutos sin derecho.", "Proverbios 16:8"},
  {"Jehová guardará tu salida y tu entrada, Desde ahora y para siempre.", "Salmo 121:8"},
  {"No detengas el bien de sus dueños, Cuando tuvieres poder para hacerlo.", "Proverbios 3:27"},
  {"Ciertamente el bien y la misericordia me seguirán todos los días de mi vida.", "Salmo 23:6"},
  {"Los pensamientos son frustrados donde no hay consejo; Mas en la multitud de consejeros se afirman.", "Proverbios 15:22"},
  {"El corazón del hombre piensa su camino: Mas Jehová endereza sus pasos.", "Proverbios 16:9"},
  {"Aunque ande en valle de sombra de muerte, No temeré mal alguno; porque tú estarás conmigo.", "Salmo 23:4"},
  {"Detiene sus dichos el que tiene sabiduría: De prudente espíritu es el hombre entendido.", "Proverbios 17:27"},
  {"Mejor es lo poco con el temor de Jehová, Que el gran tesoro donde hay turbación.", "Proverbios 15:16"},
};
static const int N_VERSICULOS = sizeof(VERSICULOS) / sizeof(VERSICULOS[0]);
// 2.0.1: citas escogidas de Proverbios y Salmos que se bajan de bible-api.com (Reina-Valera 1909).
// Cada día una; si no hay internet, sale el versículo guardado arriba. "consulta" va en la dirección.
struct RefVerso { const char* consulta; const char* cita; };
static const RefVerso REFS_VERSOS[] = {
  {"proverbs+3:5-6", "Proverbios 3:5-6"}, {"psalms+23:1-3", "Salmo 23:1-3"}, {"proverbs+4:23", "Proverbios 4:23"},
  {"psalms+121:1-2", "Salmo 121:1-2"}, {"proverbs+15:1", "Proverbios 15:1"}, {"psalms+46:1", "Salmo 46:1"},
  {"proverbs+16:3", "Proverbios 16:3"}, {"psalms+118:24", "Salmo 118:24"}, {"proverbs+17:17", "Proverbios 17:17"},
  {"psalms+119:105", "Salmo 119:105"}, {"proverbs+22:1", "Proverbios 22:1"}, {"psalms+37:5", "Salmo 37:5"},
  {"proverbs+22:6", "Proverbios 22:6"}, {"psalms+27:1", "Salmo 27:1"}, {"proverbs+12:25", "Proverbios 12:25"},
  {"psalms+34:8", "Salmo 34:8"}, {"proverbs+15:13", "Proverbios 15:13"}, {"psalms+90:12", "Salmo 90:12"},
  {"proverbs+16:24", "Proverbios 16:24"}, {"psalms+133:1", "Salmo 133:1"}, {"proverbs+17:22", "Proverbios 17:22"},
  {"psalms+103:1-2", "Salmo 103:1-2"}, {"proverbs+3:13", "Proverbios 3:13"}, {"psalms+121:7-8", "Salmo 121:7-8"},
  {"proverbs+4:18", "Proverbios 4:18"}, {"psalms+37:3", "Salmo 37:3"}, {"proverbs+11:25", "Proverbios 11:25"},
  {"psalms+46:10", "Salmo 46:10"}, {"proverbs+16:32", "Proverbios 16:32"}, {"psalms+107:1", "Salmo 107:1"},
  {"proverbs+18:10", "Proverbios 18:10"}, {"psalms+139:14", "Salmo 139:14"}, {"proverbs+19:20", "Proverbios 19:20"},
  {"psalms+147:3", "Salmo 147:3"}, {"proverbs+27:17", "Proverbios 27:17"}, {"psalms+100:4-5", "Salmo 100:4-5"},
  {"proverbs+15:16-17", "Proverbios 15:16-17"}, {"psalms+16:8", "Salmo 16:8"}, {"proverbs+10:12", "Proverbios 10:12"},
  {"psalms+32:8", "Salmo 32:8"}, {"proverbs+14:29", "Proverbios 14:29"}, {"psalms+55:22", "Salmo 55:22"},
  {"proverbs+21:21", "Proverbios 21:21"}, {"psalms+91:1-2", "Salmo 91:1-2"}, {"proverbs+2:6", "Proverbios 2:6"},
  {"psalms+145:18", "Salmo 145:18"}, {"proverbs+16:9", "Proverbios 16:9"}, {"psalms+127:1", "Salmo 127:1"},
  {"proverbs+1:7", "Proverbios 1:7"}, {"psalms+19:1", "Salmo 19:1"}, {"proverbs+3:27", "Proverbios 3:27"},
  {"psalms+62:1", "Salmo 62:1"}, {"proverbs+15:22", "Proverbios 15:22"}, {"psalms+136:1", "Salmo 136:1"},
  {"proverbs+16:8", "Proverbios 16:8"}, {"psalms+30:5", "Salmo 30:5"}, {"proverbs+17:27", "Proverbios 17:27"},
  {"psalms+84:11", "Salmo 84:11"}, {"proverbs+15:33", "Proverbios 15:33"}, {"psalms+28:7", "Salmo 28:7"},
};
static const int N_REFS_VERSOS = sizeof(REFS_VERSOS) / sizeof(REFS_VERSOS[0]);

// 2.0.1: ¿un "Un día como hoy" de Wikipedia es de ciencia o tecnología? (palabras en minúscula)
static const char* const PALABRAS_CIENCIA[] = {
  "científic", "físic", "químic", "matemátic", "astrónom", "astronom", "inventor", "ingenier", "biólog", "naturalista",
  "descubr", "telescopio", "satélite", "espacial", "astronauta", "cosmonauta", "cohete", "vacuna", "computador",
  "ordenador", "internet", "planeta", "cometa", "asteroide", "la luna", "marte", "nasa", "premio nobel", "patente",
  "electricidad", "teléfono", "transistor", "radiotelescopio", "sonda", "genétic", "adn", "penicilina", "microscopio",
  "invento", "tecnolog", "robot", "aviación", "aeronave", "primer vuelo" };
static inline bool esDeCiencia(const char* t) {
  char b[400]; size_t i = 0;
  for (; t[i] && i < sizeof(b) - 1; i++) b[i] = (t[i] >= 'A' && t[i] <= 'Z') ? t[i] + 32 : t[i];
  b[i] = 0;
  for (const char* p : PALABRAS_CIENCIA) if (strstr(b, p)) return true;
  return false;
}

// ------------- plantas medicinales de la región (uso tradicional) -------------
struct Planta { const char* nombre; const char* uso; };
static const Planta PLANTAS[] = {
  {"Limoncillo", "en agua aromática, para la digestión y para calmar"},
  {"Albahaca", "en agua aromática, para los gases y el dolor de estómago"},
  {"Hierbabuena", "en agua aromática, para la digestión y los cólicos"},
  {"Matarratón", "sus hojas, en baños, para ayudar a bajar la fiebre"},
  {"Sábila", "su gel, sobre quemaduras leves y picaduras"},
  {"Toronjil", "en agua aromática, para los nervios y el sueño"},
  {"Llantén", "en gárgaras y lavados, para las inflamaciones"},
  {"Jengibre", "en agua caliente con limón, para la tos y el mareo"},
  {"Cidrón", "en agua aromática, para la digestión y los nervios"},
  {"Manzanilla", "en agua aromática, para el estómago y para calmar"},
  {"Orégano", "en agua aromática, para la tos y los gases"},
  {"Verbena", "en agua aromática, tradicionalmente para la fiebre"},
};
static const int N_PLANTAS = sizeof(PLANTAS) / sizeof(PLANTAS[0]);
#define NOTA_PLANTAS "Uso tradicional: no reemplaza al médico."

// ---------------------- consejos de la casa (tono indirecto) ----------------------
static const char* const CONSEJOS_SALUD[] = {
  "Lavarse las manos con agua y jabón antes de comer y al llegar de la calle evita muchas enfermedades.",
  "El agua quieta en tapas, llantas y floreros cría el zancudo del dengue: mejor vaciarla y taparla.",
  "Un plato con frutas y verduras de colores todos los días es salud para toda la familia.",
  "Con este calor, el cuerpo agradece agua durante todo el día, no solo cuando hay sed.",
  "Al mediodía el sol quema más: gorra, sombra y protector solar cuidan la piel.",
  "Cepillarse los dientes después de cada comida mantiene la boca sana.",
  "Un niño de 6 a 12 años necesita de 9 a 12 horas de sueño para crecer y aprender bien.",
  "El toldillo de noche protege del zancudo y de las enfermedades que trae.",
  "Las frutas lavadas y el agua hervida o filtrada evitan dolores de estómago.",
  "Moverse una hora al día, jugando, en bicicleta o bailando, también es salud.",
};
static const char* const CONSEJOS_ENERGIA[] = {
  "Un bombillo apagado en un cuarto vacío es plata que se queda en la casa.",
  "Cerrar la llave mientras se cepillan los dientes ahorra muchos litros de agua.",
  "Los cargadores y aparatos que no se usan, mejor desconectados: gastan aunque estén quietos.",
  "La nevera abierta mucho rato pierde el frío y gasta más energía.",
  "Una ducha corta ahorra agua y energía.",
  "El agua de lluvia recogida sirve para regar las matas y lavar el patio.",
};
static const char* const CONSEJOS_RESIDUOS[] = {
  "Separar la basura ayuda: plástico, papel y cartón por un lado; lo orgánico por otro.",
  "Las cáscaras de frutas y verduras se vuelven abono para las matas.",
  "Pilas y baterías no van a la basura común: hay puntos de recolección.",
  "Una botella lavada y aplastada ocupa menos y se recicla mejor.",
  "Una bolsa de tela para el mercado evita muchas bolsas plásticas.",
};
static const char* const CONSEJOS_MATAS[] = {
  "Quitar la maleza a las matas les deja más espacio, agua y alimento.",
  "Podar las hojas secas ayuda a que la mata crezca sana.",
  "Las matas agradecen el agua temprano en la mañana o al final de la tarde, no al mediodía.",
};
static const char* const CULTIVAR[] = {
  "Una mata de hierbabuena en casa sirve para un agua aromática cuando se necesite.",
  "El limoncillo crece fácil en una maceta y perfuma el patio.",
  "La sábila casi no pide agua y su gel sirve para quemaduras leves.",
  "Una mata de albahaca cerca de la cocina sirve para cocinar y para las aromáticas.",
  "El toronjil y la manzanilla se dan bien en materas, con sol de la mañana.",
};
static const char* const VALORES[] = {
  "Un buen amigo escucha, ayuda y dice la verdad, aunque cueste.",
  "Cumplir lo prometido, aunque sea algo pequeño, es ser responsable.",
  "Dar las gracias y pedir el favor hacen la casa más amable.",
  "Ayudar en casa sin que lo pidan dice mucho de una persona.",
  "Equivocarse es parte de aprender; lo importante es intentarlo otra vez.",
  "Respetar a los demás, también cuando piensan distinto, es de gente grande.",
  "Reconocer lo que otro hizo bien alegra a dos: al que lo dice y al que lo oye.",
};
static const char* const TIEMPO_LIBRE[] = {
  "Un documental de animales o de naturaleza enseña más que una tarde de videos sin rumbo.",
  "Hoy puede ser buen día para un capítulo de Cosmos: el universo contado para todos.",
  "Menos juegos de tableta y más ratos de dibujo, lectura o música dejan algo que se queda.",
  "Una caminata por la playa también es tiempo libre: conchas, cangrejos, mareas para mirar.",
  "Armar algo con las manos, aunque sea con cartón, también es ingeniería.",
};
static const char* const STEAM[] = {
  "Programar es darle a una máquina instrucciones claras, paso a paso, como una receta.",
  "Esta matriz la programó una persona con un ESP32. ¿Qué te gustaría que mostrara?",
  "Un problema grande se resuelve partiéndolo en problemas pequeños.",
  "Con un sensor de humedad y un microcontrolador se puede regar una huerta solita.",
  "Equivocarse en un programa se llama «bug», y encontrarlo es parte de la diversión.",
  "Los robots usan sensores para ver: luz, distancia, sonido, temperatura.",
  "En Scratch o mBlock se puede programar con bloques, como armar un rompecabezas.",
};
static const char* const LECTURA[] = {
  "Una página al día también cuenta.",
  "Leer un rato antes de dormir ayuda a descansar y a soñar mejor.",
  "Cada libro es un viaje sin salir de la casa.",
  "Leer en voz alta mejora la lectura y la voz.",
  "Una palabra nueva al día hace más grande el mundo.",
};
static const char* const ARTE[] = {
  "¿Sabías que el ritmo del currulao nació aquí, en el Pacífico? La marimba de chonta es su corazón.",
  "Llevar el ritmo con las manos también es matemática: se cuentan tiempos.",
  "La música de marimba y los cantos del Pacífico Sur son patrimonio de la humanidad.",
  "Quien tiene ritmo tiene un tesoro: tocar, cantar o bailar un rato alegra el día.",
  "Una melodía en la flauta, aunque sea corta, entrena el oído y la memoria.",
  "Dibujar lo que se ve, una mata, un barco, una mazorca, también es aprender a mirar.",
};
// 2.0.16: sin nombres en el código (el repositorio es público). {perro}/{Perro} se cambia por el nombre
// escrito en Ajustes (de fábrica "el perro"), {nino} por el del niño y {cocina} por quien cocina.
static const char* const PACO[] = {
  "{Perro} agradece agua fresca y limpia en su plato.",
  "{Perro} crece: comida a sus horas y agua siempre a la mano.",
  "Un paseo con {perro} le gasta la energía y lo deja tranquilo en la casa.",
  "Un rato de juego con {perro} lo hace feliz, y a quien juega con él también.",
  "{Perro} también necesita sombra y un lugar fresco en las horas de más calor.",
};
#define PACO_SALUD "Cada cierto tiempo vale la pena revisar el carné de {perro}: vacunas y desparasitada al día."
#define RECORDATORIO_NOCHE "Hora de alistar la casa: agua fresca y comida para {perro}, puertas cerradas y luces apagadas."

#define N_DE(a) ((int)(sizeof(a) / sizeof((a)[0])))
// 2.0.1: número del reto: uno nuevo cada 3 horas de día (5-9, 9-12, 12-15, 15-18 y 18-22; de noche sigue
// el de las 6 pm). Devuelve el número (para retoDelDia) y "anterior" (el que acaba de pasar).
static inline long retoActual(long dia, int hora, long& anterior) {
  int b = hora < 5 ? -1 : hora < 9 ? 0 : hora < 12 ? 1 : hora < 15 ? 2 : hora < 18 ? 3 : 4;
  long n = b < 0 ? dia * 5 - 1 : dia * 5 + b; anterior = n - 1; return n;
}
// Elemento de hoy de una lista: va por turnos según el día; "corrido" separa las listas entre sí
static inline int delDia(long dia, int n, int corrido) { if (n <= 0) return 0; long k = (dia + corrido) % n; return (int)(k < 0 ? k + n : k); }

// Efeméride de hoy o, si no hay, la más cercana (dif = días de diferencia, 0 si es hoy)
static inline const Efemeride* efemerideCercana(int mes, int dia, int& dif) {
  static const int acum[12] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
  int hoy = acum[(mes - 1) % 12] + dia; const Efemeride* mejor = nullptr; dif = 999; int mejorAbs = 999;
  for (int i = 0; i < N_EFEMERIDES; i++) {
    int d = acum[EFEMERIDES[i].mes - 1] + EFEMERIDES[i].dia - hoy;
    if (d > 182) d -= 365;
    if (d < -182) d += 365;
    int ab = d < 0 ? -d : d;
    if (ab < mejorAbs) { mejorAbs = ab; dif = d; mejor = &EFEMERIDES[i]; }
  }
  return mejor;
}
static const char* const MESES_LARGOS[12] = {"enero", "febrero", "marzo", "abril", "mayo", "junio", "julio",
                                             "agosto", "septiembre", "octubre", "noviembre", "diciembre"};

// ------------------------- reto de matemáticas del día -------------------------
// Para un niño que pasa a sexto: operaciones, fracciones, porcentajes, medidas, pesos colombianos.
// Se genera con el día (sale el mismo todo el día) y la respuesta se calcula, no se escribe a mano.
static inline uint32_t mezclar32(uint32_t x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16; return x; }
static inline void retoDelDia(long dia, char* p, size_t np, char* r, size_t nr, char* tema = nullptr, size_t nt = 0) {
  // 2.0.1: "dia" es el número del reto (cambia cada 3 horas, ver retoActual).
  // 2.0.13: como pidió Francisco el 24-dic: problemas redactados con cosas de la casa (el arroz, el botellón,
  // la leche, el sancocho, la huerta), sobre todo de multiplicar, y de capacidad y volumen "poco a poco":
  // el nivel sube cada 2 semanas desde el 24-dic-2026 (0 a 3): números más grandes, mililitros, metros cúbicos.
  // "tema" es el nombre corto del reto para la respuesta, que sale aparte varias pantallas después.
  uint32_t h = mezclar32((uint32_t)dia * 2654435761u + 977u);
  auto rnd = [&](int a, int b) { h = mezclar32(h + 0x9e3779b9u); return a + (int)(h % (uint32_t)(b - a + 1)); };
  long d0 = dia / 5 - 20811; int L = d0 < 0 ? 0 : d0 / 14 > 3 ? 3 : (int)(d0 / 14);      // nivel
  char x1[24], x2[24], x3[24]; const char* tm = "";
  switch ((int)(((dia % 24) + 24) % 24)) {
    case 0: { int t = rnd(2, 3 + L); tm = "del arroz";
      snprintf(p, np, "Para hacer arroz en la casa se usan 2 tazas de agua por cada taza de arroz. Si {cocina} va a hacer %d tazas de arroz, ¿cuántas tazas de agua necesita?", t);
      snprintf(r, nr, "%d tazas de agua", 2 * t); break; }
    case 1: { static const int cs[] = {2, 4, 5}; int c = cs[rnd(0, 2)]; tm = "del botellón";
      snprintf(p, np, "Un botellón trae 20 litros de agua. Si en la casa se toman %d litros al día, ¿para cuántos días alcanza?", c);
      snprintf(r, nr, "%d días", 20 / c); break; }
    case 2: { int p1 = rnd(25, 60) * 100, p2 = rnd(8, 20) * 100, n1 = rnd(2, 4), n2 = rnd(2, 5); tm = "de los cuadernos";
      fmtNum(p1, 0, x1, sizeof x1); fmtNum(p2, 0, x2, sizeof x2); fmtNum(n1 * p1 + n2 * p2, 0, x3, sizeof x3);
      snprintf(p, np, "Un cuaderno cuesta %s COP y un lápiz %s COP. ¿Cuánto cuestan %d cuadernos y %d lápices?", x1, x2, n1, n2);
      snprintf(r, nr, "%s COP", x3); break; }
    case 3: { static const int vs[] = {200, 250, 500}; int v = vs[rnd(0, 2)], j = L == 0 ? 1 : rnd(1, 3); tm = "del jugo";
      snprintf(p, np, "Una jarra tiene %d litro%s de jugo. ¿Cuántos vasos de %d mililitros se pueden servir? (1 litro = 1.000 mililitros)", j, j > 1 ? "s" : "", v);
      snprintf(r, nr, "%d vasos", j * 1000 / v); break; }
    case 4: { int c = rnd(2, 4 + 2 * L); tm = "de los huevos";
      snprintf(p, np, "Una cubeta trae 30 huevos. Si compran %d cubetas, ¿cuántos huevos son en total?", c); snprintf(r, nr, "%d huevos", 30 * c); break; }
    case 5: { if (L >= 2) { int l = rnd(1, 3), w = rnd(1, 2), a = rnd(1, 2); tm = "del tanque"; fmtNum(l * w * a * 1000, 0, x1, sizeof x1);
                snprintf(p, np, "El tanque de agua mide %d m de largo, %d m de ancho y %d m de alto. ¿Cuántos litros le caben? (1 metro cúbico = 1.000 litros)", l, w, a);
                snprintf(r, nr, "%s litros", x1); }
              else { int l = rnd(3, 6 + 4 * L), w = rnd(2, 5 + 2 * L), a = rnd(2, 5 + 2 * L); tm = "de la caja";
                snprintf(p, np, "Una caja mide %d cm de largo, %d cm de ancho y %d cm de alto. ¿Cuál es su volumen? (largo x ancho x alto)", l, w, a);
                snprintf(r, nr, "%d centímetros cúbicos", l * w * a); }
              break; }
    case 6: { int t = rnd(2, 3), s = rnd(2, 4); tm = "del perro";
      snprintf(p, np, "{Perro} come %d tazas de concentrado al día. ¿Cuántas tazas come en %d semanas?", t, s); snprintf(r, nr, "%d tazas", t * 7 * s); break; }
    case 7: { static const int pagos[] = {5000, 10000, 20000}; int pg = pagos[rnd(0, 2)], pr = rnd(pg / 100 * 3 / 10, pg / 100 * 95 / 100) * 100; tm = "del vuelto";
      fmtNum(pg, 0, x1, sizeof x1); fmtNum(pr, 0, x2, sizeof x2); fmtNum(pg - pr, 0, x3, sizeof x3);
      snprintf(p, np, "Pagas con %s COP algo que cuesta %s COP. ¿Cuánto te devuelven?", x1, x2); snprintf(r, nr, "%s COP", x3); break; }
    case 8: { int kg = rnd(5, 10 + 10 * L), pr = rnd(30, 35) * 500; tm = "del cacao"; fmtNum(pr, 0, x1, sizeof x1); fmtNum((double)kg * pr, 0, x2, sizeof x2);
      snprintf(p, np, "En la finca se vendieron %d kilos de cacao seco a %s COP el kilo. ¿Cuánto se recibió?", kg, x1); snprintf(r, nr, "%s COP", x2); break; }
    case 9: { int v = rnd(20, 45), hh = rnd(2, 5); tm = "de la lancha";
      snprintf(p, np, "Una lancha a Salahonda va a %d km por hora. ¿Cuántos km recorre en %d horas?", v, hh); snprintf(r, nr, "%d km", v * hh); break; }
    case 10: { static const int dens[] = {6, 8, 10, 12}; int den = dens[rnd(0, 3)], com = rnd(1, den - 1), q = den - com, g = den; tm = "de la pizza";
      for (int a = q, b = den; b; ) { int t2 = a % b; a = b; b = t2; g = a; }
      snprintf(p, np, "Una pizza tiene %d tajadas y se comen %d. ¿Qué fracción de la pizza queda?", den, com); snprintf(r, nr, "%d/%d", q / g, den / g); break; }
    case 11: { int u = rnd(5, 20) * 100, n1 = rnd(2, 5), n2 = rnd(6, 12); tm = "de los mangos"; fmtNum(u * n1, 0, x1, sizeof x1); fmtNum(u * n2, 0, x2, sizeof x2);
      snprintf(p, np, "Si %d mangos cuestan %s COP, ¿cuánto cuestan %d mangos?", n1, x1, n2); snprintf(r, nr, "%s COP", x2); break; }
    case 12: { static const int gs[] = {250, 500}; int g = gs[rnd(0, 1)], dd = 7 * rnd(1, 2 + L / 2); tm = "del arroz de la semana";
      fmtNum(g * dd, 0, x1, sizeof x1); fmtNum(g * dd / 1000.0, (g * dd) % 1000 ? ((g * dd) % 100 ? 2 : 1) : 0, x2, sizeof x2);
      snprintf(p, np, "En la casa se cocinan %d gramos de arroz cada día. ¿Cuántos kilos se gastan en %d días? (1 kilo = 1.000 gramos)", g, dd);
      snprintf(r, nr, "%s kilos (%s gramos)", x2, x1); break; }
    case 13: { static const int vs[] = {200, 250}; int v = vs[rnd(0, 1)], dd = rnd(5, 7 + 3 * L); tm = "de la leche"; fmtNum(v * dd, 0, x1, sizeof x1);
      snprintf(p, np, "Cada mañana {nino} toma un vaso de %d mililitros de leche. ¿Cuántos mililitros toma en %d días?", v, dd); snprintf(r, nr, "%s mililitros", x1); break; }
    case 14: { int f = rnd(4, 8), u = rnd(5, 9); tm = "del salón";
      snprintf(p, np, "En un salón hay %d filas con %d pupitres cada una. ¿Cuántos pupitres hay?", f, u); snprintf(r, nr, "%d pupitres", f * u); break; }
    case 15: { int o = rnd(4, 10); bool cuarto = L >= 2; tm = "del sancocho";
      snprintf(p, np, "Una olla de sancocho tiene %d litros. Si cada plato lleva %s, ¿cuántos platos salen?", o, cuarto ? "250 mililitros" : "medio litro");
      snprintf(r, nr, "%d platos", o * (cuarto ? 4 : 2)); break; }
    case 16: { int hh = rnd(1, 9), mm = rnd(0, 11) * 5, dd = rnd(3, 30) * 5; int t = hh * 60 + mm + dd, h2 = (t / 60 - 1) % 12 + 1; tm = "de la hora";
      snprintf(p, np, "Son las %d:%02d y faltan %d minutos para salir. ¿A qué hora sales?", hh, mm, dd); snprintf(r, nr, "a las %d:%02d", h2, t % 60); break; }
    case 17: { int pr = rnd(15, 40), d1 = rnd(-6, 6), d2 = rnd(-6, 6), a = pr + d1, b = pr + d2, c = pr - d1 - d2; tm = "del promedio";
      snprintf(p, np, "En tres partidos, el equipo del colegio hizo %d, %d y %d puntos. ¿Cuál es el promedio de puntos por partido?", a, b, c); snprintf(r, nr, "%d puntos", pr); break; }
    case 18: { int lim = rnd(6, 12), bol = rnd(3, 8); tm = "de los limones";
      if (L == 0) { snprintf(p, np, "Una bolsa trae %d limones. ¿Cuántos limones hay en %d bolsas?", lim, bol); snprintf(r, nr, "%d limones", lim * bol); }
      else { int cos = rnd(2, 4); snprintf(p, np, "Un costal trae %d bolsas y cada bolsa %d limones. ¿Cuántos limones hay en %d costales?", bol, lim, cos);
             snprintf(r, nr, "%d limones", cos * bol * lim); }
      break; }
    case 19: { int m = rnd(4, 10), v = rnd(2, 3); int ml = m * v * 250; tm = "de la huerta"; fmtNum(ml, 0, x1, sizeof x1); fmtNum(ml / 1000.0, ml % 1000 ? (ml % 100 ? 2 : 1) : 0, x2, sizeof x2);
      snprintf(p, np, "En la huerta cada mata se riega con %d vasos de 250 mililitros al día. Si hay %d matas, ¿cuántos litros se gastan al día?", v, m);
      snprintf(r, nr, "%s litros (%s mililitros)", x2, x1); break; }
    case 20: { int c = rnd(60, 120) * 1000, ms = rnd(3, 6 + 2 * L); tm = "del internet"; fmtNum(c, 0, x1, sizeof x1); fmtNum((double)c * ms, 0, x2, sizeof x2);
      snprintf(p, np, "El internet de la casa cuesta %s COP al mes. ¿Cuánto se paga en %d meses?", x1, ms); snprintf(r, nr, "%s COP", x2); break; }
    case 21: { int a = rnd(30, 80), b = rnd(20, 150 - a); tm = "del triángulo";
      snprintf(p, np, "Un triángulo tiene dos ángulos de %d y %d grados. ¿Cuánto mide el tercero? (los tres suman 180)", a, b); snprintf(r, nr, "%d grados", 180 - a - b); break; }
    case 22: { int l = rnd(2, 4 + 2 * L), w = rnd(2, 3 + L); tm = "de las baldosas";
      snprintf(p, np, "El piso de la cocina mide %d m de largo y %d m de ancho. ¿Cuántas baldosas de 1 metro cuadrado se necesitan?", l, w);
      snprintf(r, nr, "%d baldosas", l * w); break; }
    default: { static const int pa[][2] = {{2, 3}, {3, 4}, {4, 6}, {2, 5}, {3, 6}, {2, 6}}; int k = rnd(0, 5), a = pa[k][0], b = pa[k][1]; tm = "de las lanchas";
      int g = a, t2 = b; while (t2) { int z = g % t2; g = t2; t2 = z; } int mcm = a / g * b, hr = 6 + mcm;
      snprintf(p, np, "Una lancha sale del muelle cada %d horas y otra cada %d horas. Si salen juntas a las 6 de la mañana, ¿a qué hora vuelven a salir juntas?", a, b);
      snprintf(r, nr, "a las %d %s", hr > 12 ? hr - 12 : hr, hr < 12 ? "de la mañana" : hr == 12 ? "del mediodía" : "de la tarde"); break; }
  }
  if (tema && nt) snprintf(tema, nt, "%s", tm);
}
