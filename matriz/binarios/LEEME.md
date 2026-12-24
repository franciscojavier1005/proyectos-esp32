Esta carpeta la llena la tarea automática de GitHub (`.github/workflows/matriz.yml`) cada vez que cambia el código de la matriz:

- `version.txt`: el número de la versión.
- `manifiesto.txt`: `MAX7219_8x32 <tamaño> <MD5>` del binario.
- `matriz_MAX7219_8x32.bin`: el programa.

La matriz lee esta carpeta sola (3 minutos después de conectarse y luego cada 6 horas), comprueba tamaño y MD5 antes de instalar y vuelve sola a la versión anterior si la nueva no funciona. No se editan a mano.
