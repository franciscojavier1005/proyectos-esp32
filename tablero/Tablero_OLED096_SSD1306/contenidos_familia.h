// =====================================================================
//  contenidos_familia.h — textos del día para la familia (1.9, 23-dic-2026)
//  Archivo independiente y compartido con la matriz MAX7219: solo listas de textos en
//  español (UTF-8) y funciones para escoger el del día. No usa pantallas ni librerías.
//  Se elige con el día del año, así cada día sale uno distinto y la lista se repite.
//
//  Fuentes: versículos de la Reina-Valera 1909 (dominio público; ortografía de esa
//  edición, con "á" como preposición), copiados de Blue Letter Bible (rvr09). Las frases
//  van con su autor tal como se les atribuye. Las plantas medicinales llevan su uso
//  tradicional y la nota de que no reemplazan al médico. Consejos de salud en la línea
//  de las recomendaciones del Ministerio de Salud. Todo en tono de recordatorio general,
//  nunca como orden a nadie.
// =====================================================================
#pragma once
#include <stdint.h>
#include <string.h>
#include <stdio.h>

struct TextoFamilia { const char* texto; const char* autor; };   // autor puede ser ""

// 2.0.5 (24-dic): el código va a un repositorio PÚBLICO de GitHub, así que aquí no hay nombres
// de la familia. Los nombres de verdad se escriben en Ajustes (se guardan en la placa) y el
// programa los pone en CASA al arrancar. En los textos, {N} es el niño, {A} quien cocina,
// {M} la mascota y {F} el apellido de la familia. De fábrica, sin nombres: «el niño», «la mascota».
struct NombresCasa { const char* familia; const char* nino; const char* adulto; const char* mascota; };
static NombresCasa CASA = {"", "el niño", "mamá", "la mascota"};
// Copia src en out cambiando {N}, {A}, {M} y {F} por los nombres de CASA
// el nombre con mayúscula inicial (para empezar una frase)
static inline const char* mayusInicial(const char* s) {
  static char b[2][40]; static int i = 0; i ^= 1; snprintf(b[i], sizeof b[i], "%s", s ? s : "");
  if (b[i][0] >= 'a' && b[i][0] <= 'z') b[i][0] = b[i][0] - 'a' + 'A'; return b[i];
}
static inline void conNombres(const char* src, char* out, int n) {
  int k = 0; if (n <= 0) return;
  for (const char* p = src; *p && k < n - 1; p++) {
    const char* r = nullptr;
    if (p[0] == '{' && p[1] && p[2] == '}') {
      if (p[1] == 'N') r = CASA.nino; else if (p[1] == 'A') r = CASA.adulto; else if (p[1] == 'M') r = CASA.mascota; else if (p[1] == 'F') r = CASA.familia;
    }
    if (r) {                                         // al empezar una frase va con mayúscula
      int j = k - 1; while (j >= 0 && out[j] == ' ') j--;
      bool inicio = j < 0 || strchr(".!?:\n", out[j]) || (j >= 1 && (unsigned char)out[j - 1] == 0xC2 && ((unsigned char)out[j] == 0xBF || (unsigned char)out[j] == 0xA1));
      bool primera = true;
      while (*r && k < n - 1) { char c = *r++; if (primera && inicio && c >= 'a' && c <= 'z') c = c - 'a' + 'A'; primera = false; out[k++] = c; }
      p += 2;
    } else out[k++] = *p;
  }
  out[k] = 0;
}

// ---------------- Dato curioso de ciencia o tecnología (para el niño de la casa) ----------------
static const char* const DATOS_CURIOSOS[] = {
  "La luz del Sol tarda unos 8 minutos en llegar a la Tierra.",
  "Un rayo es unas cinco veces más caliente que la superficie del Sol.",
  "El corazón humano late unas 100.000 veces al día.",
  "Los pulpos tienen tres corazones y la sangre azul.",
  "La Luna se aleja de la Tierra unos 3,8 cm cada año.",
  "Venus gira al revés que casi todos los planetas: allá el Sol sale por el oeste.",
  "El ADN de una sola célula, estirado, mediría unos 2 metros.",
  "Las abejas se avisan dónde están las flores bailando.",
  "El hielo flota porque el agua se expande al congelarse.",
  "El chip de este tablero hace millones de operaciones por segundo: corre a 160 MHz.",
  "El sonido viaja unas cuatro veces más rápido en el agua que en el aire.",
  "Las ballenas jorobadas llegan cada año al Pacífico colombiano a tener sus crías.",
  "El año bisiesto existe porque la Tierra tarda 365 días y casi 6 horas en darle la vuelta al Sol.",
  "El cerebro gasta cerca del 20 % de la energía del cuerpo.",
  "Los dinosaurios vivieron en la Tierra más de 160 millones de años.",
  "El primer computador electrónico, ENIAC (1946), pesaba unas 27 toneladas.",
  "Un colibrí puede batir las alas más de 50 veces por segundo.",
  "El cacao es de América: aquí se usaba hace más de 5.000 años.",
  "Dentro de Júpiter cabrían más de 1.300 Tierras.",
  "El cuerpo de una persona adulta tiene 206 huesos.",
  "Internet cruza los océanos por cables en el fondo del mar.",
  "El Pacífico es el océano más grande: cubre casi un tercio del planeta.",
  "Un algoritmo es una lista de pasos claros: así se le habla a un robot.",
  "La luz blanca trae todos los colores: una gota de lluvia los separa y sale el arcoíris.",
  "Los motores eléctricos funcionan porque electricidad y magnetismo son la misma fuerza.",
  "Ada Lovelace escribió el primer programa de la historia, en el siglo XIX.",
  "Los manglares guardan mucho carbono: ayudan contra el calentamiento global.",
  "Una estrella de neutrones es tan densa que una cucharadita pesaría millones de toneladas.",
  "El agua de la lluvia es la misma que el Sol evaporó del mar: es el ciclo del agua.",
  "Los árboles comparten agua y alimento por hongos que unen sus raíces bajo la tierra.",
  "Las tortugas marinas vuelven a poner sus huevos a la playa donde nacieron.",
};
#define N_DATOS_CURIOSOS ((int)(sizeof(DATOS_CURIOSOS) / sizeof(DATOS_CURIOSOS[0])))

// ---------------- Efemérides de la ciencia (mes, día, texto) ----------------
struct Efemeride { uint8_t mes, dia; const char* texto; };
static const Efemeride EFEMERIDES[] = {
  {1, 1, "1801: Giuseppe Piazzi descubre Ceres, el primer asteroide conocido."},
  {1, 4, "1643: nace Isaac Newton, el de la gravedad y la luz."},
  {1, 7, "1610: Galileo ve por primera vez las lunas de Júpiter."},
  {1, 8, "1942: nace Stephen Hawking, físico de los agujeros negros."},
  {1, 31, "1906: un terremoto de magnitud 8,8 frente a Ecuador y Colombia causa un tsunami que llega a Tumaco."},
  {2, 11, "Día de la Mujer y la Niña en la Ciencia."},
  {2, 12, "1809: nace Charles Darwin, el de la evolución de las especies."},
  {2, 15, "1564: nace Galileo Galilei, padre de la ciencia moderna."},
  {2, 18, "1930: Clyde Tombaugh descubre Plutón."},
  {3, 14, "1879: nace Albert Einstein. Hoy también es el día del número pi (3,14)."},
  {3, 22, "Día Mundial del Agua."},
  {3, 23, "Día Meteorológico Mundial."},
  {4, 7, "Día Mundial de la Salud."},
  {4, 12, "1961: Yuri Gagarin es el primer ser humano en viajar al espacio."},
  {4, 22, "Día de la Tierra."},
  {4, 23, "Día del Idioma y del Libro."},
  {4, 24, "1990: lanzan el telescopio espacial Hubble."},
  {4, 25, "1953: Watson y Crick publican la forma de doble hélice del ADN."},
  {5, 16, "Día Internacional de la Luz."},
  {5, 20, "Día Mundial de las Abejas."},
  {6, 5, "Día Mundial del Medio Ambiente."},
  {6, 8, "Día Mundial de los Océanos."},
  {6, 30, "1908: una roca del espacio estalla sobre Tunguska, en Siberia."},
  {7, 4, "2012: el CERN anuncia el bosón de Higgs."},
  {7, 10, "1856: nace Nikola Tesla, inventor de la corriente alterna que usamos en casa."},
  {7, 20, "1969: el Apolo 11 llega a la Luna."},
  {8, 6, "2012: el robot Curiosity llega a Marte."},
  {8, 25, "2012: la Voyager 1 sale de la burbuja del Sol, hacia el espacio entre estrellas."},
  {9, 5, "1977: lanzan la sonda Voyager 1."},
  {9, 16, "Día Internacional de la Preservación de la Capa de Ozono."},
  {9, 28, "1928: Alexander Fleming descubre la penicilina."},
  {10, 4, "1957: Sputnik 1, el primer satélite artificial, llega a la órbita."},
  {10, 21, "1833: nace Alfred Nobel, el de los premios."},
  {11, 7, "1867: nace Marie Curie, dos veces premio Nobel."},
  {11, 9, "1934: nace Carl Sagan, el de la serie Cosmos."},
  {11, 24, "1859: Darwin publica El origen de las especies."},
  {12, 10, "Se entregan los premios Nobel, en el aniversario de la muerte de Alfred Nobel."},
  {12, 12, "1979: terremoto y tsunami en la costa de Nariño; Tumaco aprendió a prepararse."},
  {12, 17, "1903: los hermanos Wright hacen el primer vuelo en avión con motor."},
  {12, 25, "2021: lanzan el telescopio espacial James Webb."},
};
#define N_EFEMERIDES ((int)(sizeof(EFEMERIDES) / sizeof(EFEMERIDES[0])))

// ---------------- Frase célebre que inspire ----------------
static const TextoFamilia FRASES_INSPIRAN[] = {
  {"La imaginación es más importante que el conocimiento.", "Albert Einstein"},
  {"Si he visto más lejos es porque estoy sentado sobre los hombros de gigantes.", "Isaac Newton"},
  {"Nada en la vida debe ser temido, solamente comprendido.", "Marie Curie"},
  {"La educación es el arma más poderosa que puedes usar para cambiar el mundo.", "Nelson Mandela"},
  {"Todo parece imposible hasta que se hace.", "Nelson Mandela"},
  {"Somos una manera que tiene el cosmos de conocerse a sí mismo.", "Carl Sagan"},
  {"El genio es uno por ciento de inspiración y noventa y nueve por ciento de transpiración.", "Thomas Edison"},
  {"Caminante, no hay camino, se hace camino al andar.", "Antonio Machado"},
  {"Mira a las estrellas y no a tus pies.", "Stephen Hawking"},
  {"El éxito es la suma de pequeños esfuerzos repetidos día tras día.", "Robert Collier"},
  {"La vida no es la que uno vivió, sino la que uno recuerda y cómo la recuerda para contarla.", "Gabriel García Márquez"},
};
#define N_FRASES_INSPIRAN ((int)(sizeof(FRASES_INSPIRAN) / sizeof(FRASES_INSPIRAN[0])))

// ---------------- Frases universales (filósofos y pensadores de distintas culturas) ----------------
static const TextoFamilia FRASES_UNIVERSALES[] = {
  {"Conócete a ti mismo.", "Templo de Delfos, Grecia"},
  {"Solo sé que no sé nada.", "Sócrates"},
  {"Un viaje de mil millas comienza con un solo paso.", "Lao Tse"},
  {"Aprender sin pensar es inútil; pensar sin aprender es peligroso.", "Confucio"},
  {"No es pobre el que tiene poco, sino el que mucho desea.", "Séneca"},
  {"La felicidad de tu vida depende de la calidad de tus pensamientos.", "Marco Aurelio"},
  {"Sé el cambio que quieres ver en el mundo.", "Atribuida a Gandhi"},
  {"Pienso, luego existo.", "René Descartes"},
  {"Nadie se baña dos veces en el mismo río.", "Heráclito"},
  {"Soy porque somos.", "Ubuntu, filosofía africana"},
  {"La tierra no la heredamos de nuestros padres; la tomamos prestada de nuestros hijos.", "Proverbio indígena americano"},
  {"El que pregunta es tonto un minuto; el que no pregunta, toda la vida.", "Proverbio chino"},
  {"Quien quiere hacer algo encuentra un medio; quien no, encuentra una excusa.", "Proverbio árabe"},
  {"La medida del amor es amar sin medida.", "San Agustín"},
};
#define N_FRASES_UNIVERSALES ((int)(sizeof(FRASES_UNIVERSALES) / sizeof(FRASES_UNIVERSALES[0])))

// ---------------- Historia de Tumaco ----------------
static const char* const HISTORIA_TUMACO[] = {
  "La cultura Tumaco-La Tolita vivió en esta costa hace más de 2.000 años: hacía figuras de cerámica y joyas de oro.",
  "Tumaco fue fundado como pueblo en 1640 por el misionero jesuita Francisco Rugi.",
  "El 31 de enero de 1906 un terremoto de magnitud 8,8 causó un tsunami que golpeó Tumaco.",
  "El 12 de diciembre de 1979 un terremoto y un tsunami afectaron la costa de Nariño. Desde entonces Tumaco hace simulacros.",
  "Tumaco es el segundo puerto de Colombia sobre el Pacífico, después de Buenaventura.",
  "El Morro, con sus arcos de roca sobre el mar, es uno de los símbolos de Tumaco.",
  "Tumaco es uno de los municipios que más cacao produce en Colombia.",
  "La marimba, el currulao y los cantos del Pacífico sur son Patrimonio Cultural Inmaterial de la Humanidad (UNESCO).",
  "Desde 1969 el oleoducto Transandino trae petróleo desde el Putumayo hasta Tumaco.",
  "Los manglares de Tumaco son casa de peces, conchas y aves, y protegen la costa del oleaje.",
};
#define N_HISTORIA_TUMACO ((int)(sizeof(HISTORIA_TUMACO) / sizeof(HISTORIA_TUMACO[0])))

// ---------------- Versículo del día (Reina-Valera 1909) ----------------
static const TextoFamilia VERSICULOS[] = {
  {"Fíate de Jehová de todo tu corazón, y no estribes en tu prudencia.", "Proverbios 3:5"},
  {"Reconócelo en todos tus caminos, y él enderezará tus veredas.", "Proverbios 3:6"},
  {"No detengas el bien de sus dueños, cuando tuvieres poder para hacerlo.", "Proverbios 3:27"},
  {"Sabiduría ante todo: adquiere sabiduría: y ante toda tu posesión adquiere inteligencia.", "Proverbios 4:7"},
  {"Mas la senda de los justos es como la luz de la aurora, que va en aumento hasta que el día es perfecto.", "Proverbios 4:18"},
  {"Sobre toda cosa guardada guarda tu corazón; porque de él mana la vida.", "Proverbios 4:23"},
  {"Hay quienes hablan como dando estocadas de espada: mas la lengua de los sabios es medicina.", "Proverbios 12:18"},
  {"El cuidado congojoso en el corazón del hombre, lo abate; mas la buena palabra lo alegra.", "Proverbios 12:25"},
  {"La blanda respuesta quita la ira: mas la palabra áspera hace subir el furor.", "Proverbios 15:1"},
  {"El corazón alegre hermosea el rostro: mas por el dolor de corazón el espíritu se abate.", "Proverbios 15:13"},
  {"Los pensamientos son frustrados donde no hay consejo; mas en la multitud de consejeros se afirman.", "Proverbios 15:22"},
  {"El temor de Jehová es enseñanza de sabiduría: y delante de la honra está la humildad.", "Proverbios 15:33"},
  {"Encomienda á Jehová tus obras, y tus pensamientos serán afirmados.", "Proverbios 16:3"},
  {"El corazón del hombre piensa su camino: mas Jehová endereza sus pasos.", "Proverbios 16:9"},
  {"Panal de miel son los dichos suaves: suavidad al alma y medicina á los huesos.", "Proverbios 16:24"},
  {"Mejor es el que tarde se aira que el fuerte; y el que se enseñorea de su espíritu, que el que toma una ciudad.", "Proverbios 16:32"},
  {"En todo tiempo ama el amigo; y el hermano para la angustia es nacido.", "Proverbios 17:17"},
  {"El corazón alegre produce buena disposición: mas el espíritu triste seca los huesos.", "Proverbios 17:22"},
  {"De más estima es la buena fama que las muchas riquezas; y la buena gracia más que la plata y el oro.", "Proverbios 22:1"},
  {"Instruye al niño en su carrera: aun cuando fuere viejo no se apartará de ella.", "Proverbios 22:6"},
  {"Jehová es mi pastor; nada me faltará.", "Salmos 23:1"},
  {"Aunque ande en valle de sombra de muerte, no temeré mal alguno; porque tú estarás conmigo: tu vara y tu cayado me infundirán aliento.", "Salmos 23:4"},
  {"Espera en Jehová, y haz bien; vivirás en la tierra, y en verdad serás alimentado.", "Salmos 37:3"},
  {"Encomienda á Jehová tu camino, y espera en él; y él hará.", "Salmos 37:5"},
  {"Dios es nuestro amparo y fortaleza, nuestro pronto auxilio en las tribulaciones.", "Salmos 46:1"},
  {"Estad quietos, y conoced que yo soy Dios: ensalzado he de ser entre las gentes, ensalzado seré en la tierra.", "Salmos 46:10"},
  {"Enséñanos de tal modo á contar nuestros días, que traigamos al corazón sabiduría.", "Salmos 90:12"},
  {"Alabad á Jehová, porque es bueno; porque para siempre es su misericordia.", "Salmos 118:1"},
  {"Este es el día que hizo Jehová: nos gozaremos y alegraremos en él.", "Salmos 118:24"},
  {"Lámpara es á mis pies tu palabra, y lumbrera á mi camino.", "Salmos 119:105"},
  {"Alzaré mis ojos á los montes, de donde vendrá mi socorro.", "Salmos 121:1"},
  {"Mi socorro viene de Jehová, que hizo los cielos y la tierra.", "Salmos 121:2"},
  {"Jehová guardará tu salida y tu entrada, desde ahora y para siempre.", "Salmos 121:8"},
  {"¡Mirad cuán bueno y cuán delicioso es habitar los hermanos igualmente en uno!", "Salmos 133:1"},
};
#define N_VERSICULOS ((int)(sizeof(VERSICULOS) / sizeof(VERSICULOS[0])))

// 1.9.3 (23-dic): citas que se bajan cada día de bible-api.com (Reina-Valera 1909), las mismas
// 60 de la matriz 2.0.1 y en el mismo orden, para que los dos muestren el mismo versículo.
// "consulta" va en la dirección. Sin Internet, sale un versículo de la lista de arriba.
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
#define N_REFS_VERSOS ((int)(sizeof(REFS_VERSOS) / sizeof(REFS_VERSOS[0])))
// Día local de Colombia (UTC-5) contado desde 1970, igual que la matriz
static inline long diaLocalCol(long long ahoraUTC) { return ahoraUTC < 1700000000LL ? 0 : (long)((ahoraUTC - 5 * 3600) / 86400); }
static inline int refVersoDelDia(long dia) { long k = dia % N_REFS_VERSOS; return (int)(k < 0 ? k + N_REFS_VERSOS : k); }

// ---------------- Plantas medicinales de la región (uso tradicional) ----------------
static const TextoFamilia PLANTAS_MEDICINALES[] = {
  {"Limoncillo: en aromática, se usa tradicionalmente para la digestión y para descansar.", "Limoncillo"},
  {"Albahaca: en el Pacífico se usa en bebidas y baños, tradicionalmente para los cólicos y los nervios.", "Albahaca"},
  {"Hierbabuena: en aromática, se usa tradicionalmente para el dolor de estómago y los gases.", "Hierbabuena"},
  {"Matarratón: sus hojas se usan tradicionalmente en baños para bajar la fiebre.", "Matarratón"},
  {"Sábila: su cristal se usa tradicionalmente en quemaduras leves y para la piel.", "Sábila"},
  {"Toronjil: en aromática, se usa tradicionalmente para calmar los nervios y dormir mejor.", "Toronjil"},
  {"Jengibre: se usa tradicionalmente para el mareo y para la tos.", "Jengibre"},
  {"Orégano de la tierra (orégano orejón): se usa tradicionalmente para la tos y la gripa.", "Orégano orejón"},
  {"Llantén: se usa tradicionalmente para lavar heridas leves y para la garganta.", "Llantén"},
  {"Manzanilla: en aromática, se usa tradicionalmente para el estómago y para calmar.", "Manzanilla"},
};
#define N_PLANTAS_MEDICINALES ((int)(sizeof(PLANTAS_MEDICINALES) / sizeof(PLANTAS_MEDICINALES[0])))
#define NOTA_PLANTAS "Uso tradicional: no reemplaza al médico."

// ---------------- Consejos de la casa (tono de recordatorio, nunca órdenes) ----------------
// tema: 0 salud, 1 energía y agua, 2 residuos, 3 plantas de la casa, 4 la mascota, 5 valores,
//       6 tiempo libre, 7 STEAM y TIC, 8 lectura, 9 arte y música
struct Consejo { uint8_t tema; const char* texto; };
static const char* const TEMAS_CONSEJO[] = {"Salud en casa", "Energía y agua", "Residuos", "Las matas", "{M}",
                                             "Valores", "Tiempo libre", "Ciencia y tecnología", "Lectura", "Arte y música"};
static const Consejo CONSEJOS[] = {
  {0, "Lavarse las manos con agua y jabón antes de comer evita muchas enfermedades."},
  {0, "Con este calor, el cuerpo agradece agua durante todo el día."},
  {0, "Frutas y verduras de colores en cada comida: el cuerpo lo nota."},
  {0, "Tapar el agua guardada y vaciar llantas y tarros evita el zancudo del dengue."},
  {0, "Una buena noche de sueño ayuda a aprender y a estar de buen genio."},
  {1, "Un aparato apagado pero enchufado sigue gastando: desconectarlo ahorra."},
  {1, "Una ducha corta ahorra agua y energía."},
  {1, "Aprovechar la luz del día ahorra energía."},
  {1, "Cerrar la llave mientras se cepillan los dientes ahorra muchos litros de agua."},
  {2, "Plástico, papel y vidrio limpios y secos van aparte: así se pueden reciclar."},
  {2, "Las cáscaras y restos de la cocina sirven de abono para las matas."},
  {2, "Las pilas no van a la basura común: hay puntos de recolección."},
  {3, "Podar las ramas secas ayuda a que las matas crezcan con fuerza."},
  {3, "Quitar la maleza deja más agua y alimento para las matas."},
  {3, "Una mata de hierbabuena en casa sirve para una aromática cuando haga falta."},
  {4, "{M} también tiene sed: agua fresca en su plato le alegra el día."},
  {4, "Un paseo con {M} es ejercicio para él y para la familia."},
  {4, "La comida de {M} a su hora lo mantiene sano y tranquilo."},
  {5, "Un buen amigo escucha, ayuda y dice la verdad."},
  {5, "Cumplir lo que se promete también es responsabilidad."},
  {5, "Pedir ayuda también es de valientes."},
  {6, "Un documental de animales o un capítulo de Cosmos enseñan más que horas de videos."},
  {6, "La tablet descansa y la imaginación trabaja: dibujar, armar o leer."},
  {6, "Un rato de juego al aire libre también descansa la mente."},
  {7, "Programar es dar instrucciones claras: ¿qué pasos necesitaría un robot para cruzar la calle?"},
  {7, "Un problema grande se resuelve en pasos pequeños: así piensan los ingenieros."},
  {7, "Este tablero es un pequeño computador: busca datos en Internet y los muestra."},
  {8, "Una página al día también cuenta."},
  {8, "Leer en voz alta mejora la lectura y la memoria."},
  {9, "¿Sabías que el ritmo del currulao nació aquí en el Pacífico?"},
  {9, "Llevar el ritmo con las palmas también es matemática: tiempos y compases."},
  {9, "La marimba de chonta se hace con madera de la palma de chontaduro."},
};
#define N_CONSEJOS ((int)(sizeof(CONSEJOS) / sizeof(CONSEJOS[0])))
// La mascota, de vez en cuando (cada 15 días): vacunas y desparasitada
#define CONSEJO_MASCOTA_VACUNAS "De vez en cuando conviene revisar el carné de {M}: vacunas y desparasitada al día."
// Las matas según la lluvia del día (el tablero mira la lluvia de hoy)
#define CONSEJO_MATAS_SECO   "Hoy no llovió: las matas agradecen agua al final de la tarde."
#define CONSEJO_MATAS_LLUVIA "Hoy llovió: las matas ya tienen agua. Buen día para quitar maleza."
// Recordatorio de la noche (antes del silencio de las 10 p. m.)
// 2.0.5: el texto de la casa se escribe en Ajustes; este es el de fábrica
#define RECORDATORIO_NOCHE "Antes de dormir: agua fresca y comida para {M}, puertas y ventanas cerradas y luces apagadas."

// ---------------- Saludo para la familia ----------------
static inline const char* saludoFamilia(int hora) {
  // 2.0.3: "familia" y el apellido (sin &). 2.0.5: el apellido sale de Ajustes (CASA.familia)
  static char s[72];
  const char* b = (hora >= 5 && hora < 12) ? "¡Buenos días, familia" : ((hora >= 12 && hora < 19) ? "¡Buenas tardes, familia" : "¡Buenas noches, familia");
  if (CASA.familia && CASA.familia[0]) snprintf(s, sizeof s, "%s %s!", b, CASA.familia); else snprintf(s, sizeof s, "%s!", b);
  return s;
}
#define NOMBRE_TABLERO "Tablero informativo Tumaco"

// ---------------- Selección del día ----------------
// diaAnio: 0 a 365. desplaza: para que dos listas del mismo largo no salgan siempre juntas.
static inline int delDia(int diaAnio, int n, int desplaza = 0) { return n > 0 ? ((diaAnio + desplaza) % n + n) % n : 0; }
// Efeméride: la de hoy; si no hay, la más cercana de los próximos 7 días o de los 7 anteriores.
// dif = días hasta ella (0 hoy, > 0 viene, < 0 ya pasó). Devuelve -1 si no hay ninguna cerca.
static inline int efemerideCercana(int mes, int dia, int& dif) {
  static const int acum[12] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
  int hoy = acum[(mes - 1) % 12] + dia, mejor = -1, mejorD = 99;
  for (int i = 0; i < N_EFEMERIDES; i++) {
    int d = acum[EFEMERIDES[i].mes - 1] + EFEMERIDES[i].dia - hoy;
    if (d > 182) d -= 365;
    if (d < -182) d += 365;
    int a = d < 0 ? -d * 2 + 1 : d * 2;            // a igual distancia, gana la que viene
    if (d >= -7 && d <= 7 && a < mejorD) { mejorD = a; mejor = i; dif = d; }
  }
  return mejor;
}
// Reto de matemáticas (corto). Escribe la pregunta y la respuesta.
// 2.0.4 (24-dic, pedido suyo): problemas para leer, sobre todo de multiplicación, con cosas de la
// casa (hacer el arroz, el jugo, los huevos), y poco a poco capacidad (litros y mililitros) y
// volumen (cubitos). La placa los arma con números al azar cada vez que sale el reto; la
// respuesta sale varias pantallas después. (No hay en internet una fuente gratuita y confiable
// de problemas en español para niños que la placa pueda leer; si aparece, se suma.)
#define N_TIPOS_RETO 16
static inline void retoMatematico(uint32_t semilla, char* pregunta, int np, char* respuesta, int nr) {
  unsigned s = semilla * 2654435761u + 12345u;
  auto r = [&](int a, int b) { s = s * 1103515245u + 12345u; return a + (int)((s >> 16) % (unsigned)(b - a + 1)); };
  int tipo = (int)(semilla % N_TIPOS_RETO), a, b, c;
  switch (tipo) {
    case 0: a = r(2, 6); snprintf(pregunta, np, "Para hacer el arroz en la casa se usan 2 tazas de agua por cada taza de arroz. Si %s cocina %d tazas de arroz, ¿cuántas tazas de agua necesita?", CASA.adulto, a);
            snprintf(respuesta, nr, "%d tazas de agua (2 × %d)", 2 * a, a); break;
    case 1: a = r(3, 8); b = r(3, 6); snprintf(pregunta, np, "En el almuerzo cada persona come %d cucharadas de arroz. Si en la mesa hay %d personas, ¿cuántas cucharadas hay que servir?", b, a);
            snprintf(respuesta, nr, "%d cucharadas (%d × %d)", a * b, a, b); break;
    case 2: a = r(1, 3); snprintf(pregunta, np, "Una jarra tiene %d litro%s de jugo y cada vaso es de 250 mililitros. Si 1 litro son 1.000 mililitros, ¿cuántos vasos se pueden servir?", a, a > 1 ? "s" : "");
            snprintf(respuesta, nr, "%d vasos (%d × 4)", 4 * a, a); break;
    case 3: a = r(3, 9); b = r(2, 5); snprintf(pregunta, np, "Cada botella de agua tiene %d litros. ¿Cuántos litros hay en %d botellas?", b, a);
            snprintf(respuesta, nr, "%d litros (%d × %d)", a * b, a, b); break;
    case 4: a = r(2, 4); b = r(2, 4); c = r(2, 3); snprintf(pregunta, np, "Una cajita se llena con cubitos de 1 cm: caben %d a lo largo, %d a lo ancho y %d de alto. ¿Cuántos cubitos caben en total?", a, b, c);
            snprintf(respuesta, nr, "%d cubitos (%d × %d × %d)", a * b * c, a, b, c); break;
    case 5: a = r(3, 9); snprintf(pregunta, np, "Un balde tiene 10 litros. Para llenar el tanque de la casa se necesitan %d baldes. ¿Cuántos litros le caben al tanque?", a);
            snprintf(respuesta, nr, "%d litros (%d × 10)", 10 * a, a); break;
    case 6: a = r(3, 6); b = r(6, 12); snprintf(pregunta, np, "Una canoa lleva %d cajas con %d pescados cada una. ¿Cuántos pescados lleva?", a, b);
            snprintf(respuesta, nr, "%d pescados (%d × %d)", a * b, a, b); break;
    case 7: a = r(4, 9); b = r(6, 12); snprintf(pregunta, np, "En la finca, cada árbol de cacao tiene %d mazorcas maduras. ¿Cuántas mazorcas hay en %d árboles?", b, a);
            snprintf(respuesta, nr, "%d mazorcas (%d × %d)", a * b, a, b); break;
    case 8: a = r(2, 6); b = r(3, 9) * 100; snprintf(pregunta, np, "%s compra %d chontaduros a %d pesos cada uno. ¿Cuántos pesos paga?", mayusInicial(CASA.nino), a, b);
            snprintf(respuesta, nr, "%d pesos (%d × %d)", a * b, a, b); break;
    case 9: a = r(2, 5); snprintf(pregunta, np, "Una cubeta trae 30 huevos. ¿Cuántos huevos hay en %d cubetas?", a);
            snprintf(respuesta, nr, "%d huevos (%d × 30)", 30 * a, a); break;
    case 10: a = r(2, 4); snprintf(pregunta, np, "%s come %d veces al día. ¿Cuántas veces come en una semana?", mayusInicial(CASA.mascota), a);
             snprintf(respuesta, nr, "%d veces (%d × 7)", 7 * a, a); break;
    case 11: b = r(2, 6); c = r(3, 8); a = b * c; snprintf(pregunta, np, "Se reparten %d mangos entre %d niños por igual. ¿Cuántos le tocan a cada uno?", a, b);
             snprintf(respuesta, nr, "%d mangos (%d ÷ %d)", c, a, b); break;
    case 12: a = r(2, 5); b = r(3, 9) * 100; snprintf(pregunta, np, "%s compra %d panes a %d pesos cada uno y paga con 5.000 pesos. ¿Cuánto le devuelven?", mayusInicial(CASA.nino), a, b);
             snprintf(respuesta, nr, "%d pesos (5.000 - %d)", 5000 - a * b, a * b); break;
    case 13: a = r(1, 3); snprintf(pregunta, np, "Un vaso de leche tiene 200 mililitros. Si %s toma %d vaso%s al día, ¿cuántos mililitros toma en una semana?", CASA.nino, a, a > 1 ? "s" : "");
             snprintf(respuesta, nr, "%d mililitros (%d × 200 × 7)", a * 200 * 7, a); break;
    case 14: a = r(2, 5); b = r(4, 6); snprintf(pregunta, np, "Con una libra de arroz salen %d platos. ¿Cuántos platos salen con %d libras?", b, a);
             snprintf(respuesta, nr, "%d platos (%d × %d)", a * b, a, b); break;
    default: a = r(5, 9); b = r(1, 3); snprintf(pregunta, np, "Una lancha sale de Tumaco a las %d de la mañana y el viaje dura %d horas. ¿A qué hora llega?", a, b);
             snprintf(respuesta, nr, "a las %d de la mañana", a + b); break;
  }
}

// ============ 1.9.2 (23-dic): efeméride del día desde Wikipedia en español ============
// Entre los hechos del día, se prefiere uno de ciencia o tecnología (por palabras clave);
// si no hay, cualquiera, variando con la fecha. Solo textos que caben en la pantalla.
static inline int puntajeCiencia(const char* t) {
  static const char* const C[] = {"cient", "ciencia", "descubr", "astr", "planeta", "satélite", "espacial", "nave", "cohete", "telescop",
    "física", "químic", "invent", "patent", "vacuna", "medic", "médic", "computa", "tecnolog", "electr", "radio", "televis", "internet",
    "avión", "vuelo", "Nobel", "teorema", "matemát", "biolog", "genét", "ADN", "Luna", "Marte", "NASA", "energía", "volcán", "terremoto", "sismo", "tsunami"};
  int p = 0; for (const char* c : C) if (strstr(t, c)) p++;
  return p;
}
// n textos; devuelve el índice elegido o -1. maxLargo: largo máximo del texto (en bytes).
static inline int elegirEfemerideWiki(const char* const* textos, int n, int semilla, int maxLargo) {
  int mejor = -1, mejorP = -1, cand = 0;
  for (int i = 0; i < n; i++) { if (!textos[i] || !textos[i][0] || (int)strlen(textos[i]) > maxLargo) continue;
    int p = puntajeCiencia(textos[i]); if (p > mejorP) { mejorP = p; cand = 0; } if (p == mejorP) cand++; }
  if (mejorP < 0) return -1;
  int cual = ((semilla % cand) + cand) % cand;
  for (int i = 0; i < n; i++) { if (!textos[i] || !textos[i][0] || (int)strlen(textos[i]) > maxLargo) continue;
    if (puntajeCiencia(textos[i]) == mejorP && cual-- == 0) { mejor = i; break; } }
  return mejor;
}
