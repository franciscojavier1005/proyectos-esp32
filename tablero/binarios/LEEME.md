Esta carpeta la llena la tarea automática de GitHub (`.github/workflows/tablero.yml`) cada vez que cambia el código del tablero:

- `version.txt`: el número de la versión.
- `manifiesto.txt`: una línea por pantalla con el tamaño y la huella MD5 de su binario.
- `tablero_<PANTALLA>.bin`: un binario por pantalla.

Las placas leen esta carpeta solas (3 minutos después de encender y luego cada 6 horas). No se editan a mano.
