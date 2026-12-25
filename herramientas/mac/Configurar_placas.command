#!/bin/bash
# =====================================================================
#  Configurar_placas.command — Proyectos ESP32 (tableros y matriz)
#  Doble clic en la Mac. Se conecta, una por una, a la red propia de cada
#  placa (la que abre cuando no tiene Wi-Fi), abre su página de Ajustes
#  para que usted escriba la red de su celular y dé Guardar, revisa si la
#  placa quedó conectada y pasa a la siguiente. Al final, la Mac vuelve a
#  su red de siempre.
#  No guarda ni envía claves: la de su celular la escribe usted en la página
#  de cada placa, y la de la página de Ajustes solo se usa mientras corre.
# =====================================================================
cd "$(dirname "$0")" || exit 1
LISTA="redes_placas.txt"
ENTRADA=${ENTRADA:-/dev/tty}   # el teclado (las pruebas lo cambian)
exec 4<"$ENTRADA"
pausa() { read -r -p "$1" _ <&4; }
pregunta() { local r; read -r -p "$1" r <&4; printf '%s' "$r"; }

IF=$(networksetup -listallhardwareports 2>/dev/null | awk '/Hardware Port: (Wi-Fi|AirPort)/{getline; print $2; exit}')
if [ -z "$IF" ]; then echo "No encontré el Wi-Fi de esta Mac."; pausa "Oprima Enter para cerrar. "; exit 1; fi
[ -f "$LISTA" ] || { echo "Falta el archivo $LISTA junto a este programa."; pausa "Oprima Enter para cerrar. "; exit 1; }

clear
echo "Configurar las placas (tableros y matriz)"
echo "========================================="
echo
echo "Antes de seguir:"
echo "  1. Desconecte y vuelva a conectar cada placa que perdió la red."
echo "  2. Espere unos 2 minutos: en su pantalla debe salir «Red: ...» y «Abra 192.168.4.1»."
echo "  3. Tenga a mano el nombre y la clave de la red de su celular."
echo
echo "La Mac va a dejar su red un momento y vuelve a ella al final."
echo
USU=$(pregunta "Usuario de la página de Ajustes del tablero [admin]: "); USU=${USU:-admin}
read -r -s -p "Clave de la página de Ajustes del tablero [la de fábrica]: " CLV <&4; echo; CLV=${CLV:-cambiar1234}
echo

# 2.0.12: si está su archivo de ajustes en Descargas, se manda solo a cada placa
ARCH=""
for f in "$HOME/Downloads/ajustes_placas.txt" "$HOME/Descargas/ajustes_placas.txt" "./ajustes_placas.txt"; do
  if [ -f "$f" ] && grep -q '^[[:space:]]*red1[[:space:]]*=[[:space:]]*[^[:space:]]' "$f"; then ARCH="$f"; break; fi
done
if [ -n "$ARCH" ]; then echo "Voy a usar su archivo de ajustes: $ARCH"; else
  echo "No encontré ajustes_placas.txt lleno en Descargas: en cada placa le abro la página para escribir a mano."; fi
echo

RESUMEN=""
anotar() { RESUMEN="$RESUMEN
  - $1"; }

unirse() {   # $1 nombre, $2 clave; devuelve 0 si la Mac quedó en la red de la placa
  local out i ip
  out=$(networksetup -setairportnetwork "$IF" "$1" "$2" 2>&1)
  if [ -n "$out" ]; then return 1; fi
  for i in $(seq 1 25); do
    ip=$(ipconfig getifaddr "$IF" 2>/dev/null)
    case "$ip" in 192.168.4.*) return 0;; esac
    sleep 1
  done
  return 1
}

leerRedes() {   # muestra las redes guardadas en la placa (tablero 2.0.10 o posterior)
  local j
  j=$(curl -s -m 5 -u "$USU:$CLV" http://192.168.4.1/redes.json 2>/dev/null)
  case "$j" in
    \{*\"redes\"*)
      echo "$j" | tr '{' '\n' | grep '"nombre"' | while IFS= read -r l; do
        n=$(printf '%s' "$l" | sed -n 's/.*"nombre":"\(.*\)","guardada".*/\1/p' | sed 's/\\"/"/g')
        [ -z "$n" ] && continue
        if printf '%s' "$l" | grep -q '"guardada":true'; then
          if printf '%s' "$l" | grep -q '"con_clave":true'; then echo "     ✓ $n (guardada en la placa, con clave)"; else echo "     ✓ $n (guardada en la placa, sin clave)"; fi
        else echo "     ⚠ $n (NO está guardada en la placa)"; fi
      done
      return 0;;
  esac
  return 1
}

configurar() {   # $1 nombre de la red de la placa, $2 clave, $3 página
  local nombre="$1" clave="$2" pag="$3" codigo r
  while true; do
    echo "Buscando la red «$nombre»..."
    if unirse "$nombre" "$clave"; then break; fi
    r=$(pregunta "   No la encontré. [r] reintentar  [s] saltar esta: ")
    case "$r" in r|R) continue;; *) anotar "$nombre: no apareció (saltada)"; return 1;; esac
  done
  echo "   Conectado a «$nombre»."
  if [ "$pag" = "/ajustes" ]; then
    codigo=$(curl -s -m 5 -o /dev/null -w '%{http_code}' -u "$USU:$CLV" "http://192.168.4.1$pag")
    if [ "$codigo" = "401" ]; then
      echo "   La clave de la página de Ajustes no coincide. El navegador se la pedirá."
    fi
    echo "   Redes que tiene ahora:"
    leerRedes || echo "     (esta placa tiene una versión anterior a la 2.0.10: no las puedo leer)"
  fi
  local hecho=""
  if [ -n "$ARCH" ]; then                          # 2.0.12: manda el archivo solo
    local resp
    resp=$(curl -s -m 20 -u "$USU:$CLV" --data-urlencode "archivo@$ARCH" -d json=1 -d reiniciar=1 http://192.168.4.1/cargar-ajustes 2>/dev/null)
    case "$resp" in
      \{*\"guardados\"*)
        g=$(printf '%s' "$resp" | sed -n 's/.*"guardados":\([0-9]*\).*/\1/p'); fl=$(printf '%s' "$resp" | sed -n 's/.*"fallos":\([0-9]*\).*/\1/p')
        echo "   Archivo enviado: $g datos guardados."
        rd=$(printf '%s' "$resp" | sed -n 's/.*"redes":\[\(.*\)\],"reinicia".*/\1/p' | sed 's/","/\n/g; s/^"//; s/"$//; s/\\"/"/g')
        if [ -n "$rd" ]; then echo "   Redes guardadas en la placa (leídas de su memoria):"; printf '%s\n' "$rd" | sed 's/^/     ✓ /'; fi
        if [ "${fl:-0}" != "0" ]; then
          echo "   ⚠ La placa no aceptó $fl dato(s): su memoria de ajustes está llena."
          echo "     Le abro la página: baje al final, marque «Sí, borrar todos los ajustes» y toque «Borrar la memoria»."
          echo "     Después de que reinicie, vuelva a correr este programa."
          open "http://192.168.4.1/ajustes#memoria"; anotar "$nombre: memoria llena (borre la memoria y repita)"; pausa "   Oprima Enter para seguir. "; return 1
        fi
        hecho=1;;
      *) echo "   Esta placa tiene una versión anterior (no recibe el archivo): le abro la página para escribir a mano.";;
    esac
  fi
  if [ -z "$hecho" ]; then
    open "http://192.168.4.1$pag"
    echo
    echo "   En el navegador: escriba la red de su celular y su clave, y dé Guardar (abajo)."
    r=$(pregunta "   Cuando la página diga «Guardado», oprima Enter (o escriba s para saltar): ")
    case "$r" in s|S) anotar "$nombre: saltada"; return 1;; esac
  fi
  if [ -z "$hecho" ] && [ "$pag" = "/ajustes" ] && leerRedes >/tmp/redes_placa.$$ 2>/dev/null; then
    echo "   Lo que quedó guardado en la placa:"; cat /tmp/redes_placa.$$; rm -f /tmp/redes_placa.$$
  fi
  echo "   La placa se reinicia y busca su celular. Espero 90 segundos para revisar..."
  sleep 90
  if unirse "$nombre" "$clave"; then
    echo "   ⚠ La placa volvió a abrir su red: no logró conectarse a su celular."
    echo "     Revise el nombre y la clave (mayúsculas y espacios cuentan) y que el celular esté compartiendo."
    leerRedes && true
    r=$(pregunta "   [r] volver a abrir sus Ajustes  [s] seguir con la siguiente: ")
    case "$r" in r|R) configurar "$nombre" "$clave" "$pag"; return;; esac
    anotar "$nombre: NO se conectó a su celular"
  else
    echo "   ✓ Su red propia ya no aparece: se conectó a su celular."
    anotar "$nombre: conectada a su celular"
  fi
}

grep -v '^[[:space:]]*#' "$LISTA" | grep '|' > /tmp/lista_placas.$$
while IFS='|' read -r NOMBRE CLAVE PAG <&3; do
  [ -z "$NOMBRE" ] && continue
  PAG=${PAG:-/ajustes}
  echo
  echo "----- $NOMBRE -----"
  if configurar "$NOMBRE" "$CLAVE" "$PAG"; then
    # dos placas con versión vieja pueden abrir la misma red (Tablero-Config): una a la vez
    while [ "$NOMBRE" = "Tablero-Config" ] || [ "$NOMBRE" = "Matriz-Config" ]; do
      r=$(pregunta "   ¿Hay otra placa con la red «$NOMBRE»? [s/N]: ")
      case "$r" in s|S) configurar "$NOMBRE" "$CLAVE" "$PAG" || break;; *) break;; esac
    done
  fi
done 3< /tmp/lista_placas.$$
rm -f /tmp/lista_placas.$$

echo
echo "Devolviendo la Mac a su red de siempre..."
networksetup -setairportpower "$IF" off; sleep 3; networksetup -setairportpower "$IF" on
r=$(pregunta "¿Quitar de esta Mac las redes de las placas, para que no se conecte sola a ellas? (pide la clave de la Mac) [s/N]: ")
case "$r" in s|S)
  grep -v '^[[:space:]]*#' "$LISTA" | grep '|' | cut -d'|' -f1 | while IFS= read -r n; do
    [ -n "$n" ] && sudo networksetup -removepreferredwirelessnetwork "$IF" "$n" >/dev/null 2>&1
  done; echo "Listo.";;
esac
echo
echo "Resumen:$RESUMEN"
echo
pausa "Oprima Enter para cerrar. "
