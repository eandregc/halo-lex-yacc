#!/bin/sh
# Ejecuta cada programa de ejemplos/ y compara su salida con tests/esperado/.
# Uso: sh tests/probar.sh            (compara)
#      sh tests/probar.sh --generar  (regenera las salidas esperadas)
fallas=0
for f in ejemplos/*.halo; do
    nombre=$(basename "$f" .halo)
    esperado="tests/esperado/$nombre.txt"
    salida=$(./spartan "$f" 2>&1; echo "codigo de salida: $?")
    if [ "$1" = "--generar" ]; then
        printf '%s\n' "$salida" > "$esperado"
        echo "GENERADO  $nombre"
    elif [ "$salida" = "$(cat "$esperado")" ]; then
        echo "OK        $nombre"
    else
        echo "FALLA     $nombre"
        fallas=$((fallas + 1))
    fi
done
[ "$fallas" -eq 0 ] || { echo "$fallas prueba(s) fallaron"; exit 1; }
echo "Todas las pruebas pasaron"
