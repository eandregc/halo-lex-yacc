# Intérprete de partidas de Halo 4 con Lex y Yacc

Intérprete de un lenguaje pequeño para registrar una partida de War Games de **Halo 4**: se dan de alta los spartans de cada equipo, se registran las bajas con su arma y el intérprete lleva los puntos, las rachas y las medallas, imprime la ficha de cada spartan y el marcador, y avisa cuando un equipo alcanza la meta.

El analizador léxico está hecho con **Lex (Flex)** y el sintáctico con **Yacc (Bison)**. El resto del intérprete está en C.

> Proyecto escolar sin fines de lucro. Halo es una marca registrada de Microsoft; aquí solo se usa como tema del lenguaje.

## El lenguaje

```
# comentario hasta el fin de línea
partida "Infinity Slayer" mapa "Haven";
meta 200;                       # puntos para ganar
puntos baja 10;                 # también: asistencia, cabeza

spartan Jefe "Sierra117" equipo rojo;
spartan Hoya "AnthonyH"  equipo azul;

baja Jefe Hoya arma "Rifle de batalla" cabeza asiste Palmer;

ventaja = puntos(rojo) - puntos(azul);
si (ventaja >= 50 y kda(Jefe) > 2) {
    mostrar "El rojo domina. Ventaja:", ventaja;
} sino {
    mostrar "Partida cerrada.";
}

ficha Jefe;      # o: ficha todos;
marcador;
```

| Sentencia | Qué hace |
|---|---|
| `partida "modo" mapa "mapa";` | Nombre del modo y del mapa |
| `meta expr;` | Puntos que debe alcanzar un equipo para ganar (por omisión 600) |
| `puntos baja\|asistencia\|cabeza expr;` | Puntos que da cada acción (por omisión 10, 5 y 5) |
| `spartan ID "gamertag" equipo rojo\|azul;` | Da de alta a un spartan |
| `baja ID ID arma "arma" [cabeza] [asiste ID];` | El primero da de baja al segundo |
| `ID = expr;` | Asigna una variable numérica |
| `mostrar expr;` `mostrar "texto";` `mostrar "texto", expr;` | Imprime |
| `ficha ID;` `ficha todos;` | Ficha individual: bajas, muertes, KDA, racha, armas, medallas |
| `marcador;` | Tabla por equipo ordenada por puntos y resultado |
| `si (expr) { ... } sino { ... }` | Condicional; el `sino` es opcional |

Expresiones: números, variables, `+ - * / %`, `== != < > <= >=`, `y`, `o`, `no`, paréntesis y las funciones `bajas(ID)`, `muertes(ID)`, `asistencias(ID)`, `puntos(ID)`, `kda(ID)`, `racha(ID)`, `puntos(rojo)` y `puntos(azul)`.

Reglas de la partida:

* Puntos de un spartan = bajas × puntos de baja + asistencias × puntos de asistencia + tiros a la cabeza × puntos de cabeza. Los puntos del equipo son la suma de sus spartans.
* KDA = (bajas + asistencias) / max(1, muertes).
* La racha son las bajas seguidas sin morir. A las 5, 10 y 15 se anuncia la medalla (Killing Spree, Killing Frenzy, Running Riot).
* Cuando un equipo llega a la meta la partida termina y ya no acepta bajas.

El intérprete detecta errores léxicos, sintácticos y semánticos (spartan repetido o no registrado, fuego amigo, baja a sí mismo, asistente inválido, variable no definida, división entre cero, bajas después del fin de la partida), los reporta con su número de línea y sigue con la siguiente sentencia. Termina con código 0 si no hubo errores y 1 si los hubo.

## Estructura

```
Lex y Yacc Halo/
├── src/
│   ├── spartan.l    # analizador léxico (Lex)
│   ├── spartan.y    # gramática y acciones (Yacc), función main
│   ├── spartan.h    # nodos del árbol y modelo de la partida
│   ├── ast.c        # árbol de sintaxis, evaluación y ejecución
│   └── partida.c    # spartans, puntos, rachas, ficha y marcador
├── ejemplos/        # basico, slayer, reglas y errores (.halo)
├── tests/           # probar.sh y las salidas esperadas
├── Makefile
├── Dockerfile
└── README.md
```

## Uso con Docker

```
docker build -t halo-lex-yacc .

docker run --rm halo-lex-yacc                          # corre ejemplos/slayer.halo
docker run --rm halo-lex-yacc ejemplos/reglas.halo     # otro ejemplo incluido
docker run --rm -v "$PWD/ejemplos:/datos" halo-lex-yacc /datos/basico.halo   # un archivo propio
docker run --rm -i halo-lex-yacc - < mi_partida.halo   # desde la entrada estándar
```

La imagen se construye en dos etapas: en la primera se instalan Flex, Bison y GCC, se compila y se corren las pruebas (si una falla, la imagen no se construye); la segunda solo lleva el ejecutable y los ejemplos.

## Uso sin Docker

Requiere `flex`, `bison`, `gcc` y `make`.

```
make            # genera ./spartan
make test       # compara la salida de los ejemplos con tests/esperado/
./spartan ejemplos/slayer.halo
```
