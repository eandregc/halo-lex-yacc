/*
 * spartan.h
 * Definiciones compartidas entre el analizador lexico (spartan.l), el
 * analizador sintactico (spartan.y) y el interprete (ast.c, partida.c).
 */
#ifndef SPARTAN_H
#define SPARTAN_H

#define MAX_ARMAS 16

/* ---------- Arbol de sintaxis abstracta ---------- */

typedef enum {
    /* expresiones */
    N_NUM, N_VAR, N_BIN, N_NEG, N_NO, N_FUNC, N_EQUIPO,
    /* sentencias */
    S_PARTIDA, S_META, S_PUNTOS, S_SPARTAN, S_BAJA, S_ASIGNA, S_MOSTRAR,
    S_FICHA, S_MARCADOR, S_SI
} TipoNodo;

/* operadores que no caben en un solo caracter */
enum { OP_IGUAL = 256, OP_DISTINTO, OP_MENOR_IG, OP_MAYOR_IG, OP_Y, OP_O };

/* funciones de consulta sobre un spartan */
enum { F_BAJAS, F_MUERTES, F_ASISTENCIAS, F_PUNTOS, F_KDA, F_RACHA };
/* acciones que dan puntos y equipos */
enum { P_BAJA, P_ASISTENCIA, P_CABEZA, N_PUNTOS };
enum { ROJO_E, AZUL_E, N_EQUIPOS };

typedef struct Nodo {
    TipoNodo tipo;
    int linea;                  /* linea del fuente, para los mensajes de error */
    int op;                     /* operador, funcion, equipo o bandera          */
    double num;
    char *s1, *s2, *s3, *s4;    /* identificadores y cadenas                    */
    struct Nodo *a, *b, *c;     /* hijos                                        */
    struct Nodo *sig;           /* siguiente sentencia dentro de un bloque      */
} Nodo;

Nodo *nodo(TipoNodo tipo, int linea);
Nodo *nodo_num(double v, int linea);
Nodo *nodo_bin(int op, Nodo *a, Nodo *b, int linea);
Nodo *agregar(Nodo *lista, Nodo *s);
void liberar(Nodo *n);
void ejecutar(Nodo *s);

/* ---------- Modelo de la partida ---------- */

typedef struct {
    char *nombre;
    int bajas;
} Arma;

typedef struct {
    char *id, *gamertag;
    int equipo;
    int bajas, muertes, asistencias, cabezas;
    int racha, mejor_racha;     /* bajas seguidas sin morir */
    Arma armas[MAX_ARMAS];
    int n_armas;
} Spartan;

void fijar_partida(const char *modo, const char *mapa);
void fijar_meta(double v);
void fijar_puntos(int accion, double v);
Spartan *buscar_spartan(const char *id);
Spartan *alta_spartan(const char *id, const char *gamertag, int equipo);
void registrar_baja(Spartan *autor, Spartan *victima, const char *arma,
                    int cabeza, Spartan *asistente);
int partida_terminada(void);
double puntos_spartan(const Spartan *s);
double puntos_equipo(int equipo);
double kda(const Spartan *s);
void imprimir_ficha(const Spartan *s);
void imprimir_fichas_todos(int linea);
void imprimir_marcador(int linea);

/* ---------- Errores ---------- */

extern int errores;
void error_sem(int linea, const char *fmt, ...);
void error_lex(int linea, const char *fmt, ...);

#endif
