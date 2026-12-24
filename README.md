# Proyectos ESP32

Código de los tableros informativos con ESP32-C3. Repositorio público: aquí no van claves de Wi-Fi, claves de la página ni nombres de nadie. Esos datos se escriben en la página de Ajustes de cada placa y se guardan solo en ella.

## tablero/

Tablero rotativo con pantalla de 128x64 (OLED 1,3" SH1106, OLED 0,96" SSD1306 o LCD 12864 ST7920): clima, mareas, sismos, mercados, economía de Colombia y noticias.

- Una carpeta por pantalla, lista para abrir en el Arduino IDE.
- `binarios/`: lo deja la tarea automática de GitHub. Las placas se actualizan solas desde ahí.
- La primera carga es por cable con el esquema de particiones **Minimal SPIFFS (1.9MB APP with OTA)**.

## matriz/

Reservada para la matriz de LED MAX7219.
