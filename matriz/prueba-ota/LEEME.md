# Prueba de actualización por GitHub (solo la matriz)

Carpeta aparte para probar si la matriz conserva redes y datos al actualizarse desde GitHub.
El binario se compila igual que la carga por cable de Francisco: Flash Mode DIO, partición
Minimal SPIFFS, 4 MB, núcleo esp32 3.3.12. La carpeta normal (matriz/binarios) sigue frenada
en 0.0.0: ninguna otra placa baja nada de aquí.

Para probar: en Ajustes de la matriz, en "Carpeta de binarios en GitHub", pegar
https://raw.githubusercontent.com/franciscojavier1005/proyectos-esp32/main/matriz/prueba-ota/
dejar apagada la casilla de actualizarse sola y tocar "Buscar versión nueva ahora" una vez.
