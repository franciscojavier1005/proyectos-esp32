# Proyectos ESP32

Código de los tableros informativos con ESP32-C3. Repositorio público: aquí no van claves de Wi-Fi, claves de la página ni nombres de nadie. Esos datos se escriben en la página de Ajustes de cada placa y se guardan solo en ella.

## tablero/

Tablero rotativo con pantalla de 128x64 (OLED 1,3" SH1106, OLED 0,96" SSD1306 o LCD 12864 ST7920): clima, mareas, sismos, mercados, economía de Colombia y noticias.

- Una carpeta por pantalla, lista para abrir en el Arduino IDE.
- `binarios/`: lo deja la tarea automática de GitHub. Las placas se actualizan solas desde ahí.
- La primera carga es por cable con el esquema de particiones **Minimal SPIFFS (1.9MB APP with OTA)**.

## matriz/

Matriz de LED MAX7219 de 8x32 con ESP32-C3: hora, fecha, clima, mareas, mercados, noticias, goles y mensajes para la familia.

- `MatrizESP32/`: el programa, listo para abrir en el Arduino IDE (librerías MD_Parola, MD_MAX72XX y ArduinoJson 7).
- `binarios/`: lo deja la tarea automática de GitHub. La matriz se actualiza sola desde ahí.
- La primera carga es por cable con el esquema de particiones **Minimal SPIFFS (1.9MB APP with OTA)**.
- Los nombres de la casa (saludo, niño de los retos, quien cocina, perro) se escriben en la página de Ajustes de la placa.
