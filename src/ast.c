/*
 * ast.c
 * Arbol de sintaxis abstracta del lenguaje: construccion de nodos,
 * evaluacion de expresiones y ejecucion de sentencias.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "spartan.h"

/* ---------- Tabla de simbolos (variables numericas) ---------- */

typedef struct {
    char *nombre;
    double valor;
} Variable;

static Variable *variables = NULL;
static int n_variables = 0;

static Variable *buscar_variable(const char *nombre)
{
    for (int i = 0; i < n_variables; i++)
        if (strcmp(variables[i].nombre, nombre) == 0)
            return &variables[i];
    return NULL;
}

static void asignar_variable(const char *nombre, double valor)
{
    Variable *v = buscar_variable(nombre);

    if (!v) {
        variables = realloc(variables, sizeof(Variable) * (n_variables + 1));
        v = &variables[n_variables++];
        v->nombre = strdup(nombre);
    }
    v->valor = valor;
}

/* ---------- Construccion del arbol ---------- */

Nodo *nodo(TipoNodo tipo, int linea)
{
    Nodo *n = calloc(1, sizeof(Nodo));

    n->tipo = tipo;
    n->linea = linea;
    return n;
}

Nodo *nodo_num(double v, int linea)
{
    Nodo *n = nodo(N_NUM, linea);

    n->num = v;
    return n;
}

Nodo *nodo_bin(int op, Nodo *a, Nodo *b, int linea)
{
    Nodo *n = nodo(N_BIN, linea);

    n->op = op;
    n->a = a;
    n->b = b;
    return n;
}

/* Agrega una sentencia al final de un bloque. */
Nodo *agregar(Nodo *lista, Nodo *s)
{
    Nodo *p = lista;

    if (!s)
        return lista;
    if (!lista)
        return s;
    while (p->sig)
        p = p->sig;
    p->sig = s;
    return lista;
}

void liberar(Nodo *n)
{
    while (n) {
        Nodo *sig = n->sig;

        liberar(n->a);
        liberar(n->b);
        liberar(n->c);
        free(n->s1);
        free(n->s2);
        free(n->s3);
        free(n->s4);
        free(n);
        n = sig;
    }
}

/* ---------- Evaluacion de expresiones ---------- */

/* Busca un spartan y reporta el error semantico si no existe. */
static Spartan *spartan_o_error(const char *id, int linea)
{
    Spartan *s = buscar_spartan(id);

    if (!s)
        error_sem(linea, "el spartan '%s' no esta registrado", id);
    return s;
}

static double evaluar_funcion(const Nodo *n)
{
    Spartan *s = spartan_o_error(n->s1, n->linea);

    if (!s)
        return 0;
    switch (n->op) {
    case F_BAJAS:       return s->bajas;
    case F_MUERTES:     return s->muertes;
    case F_ASISTENCIAS: return s->asistencias;
    case F_PUNTOS:      return puntos_spartan(s);
    case F_KDA:         return kda(s);
    case F_RACHA:       return s->mejor_racha;
    }
    return 0;
}

static double evaluar(const Nodo *n)
{
    double a, b;

    switch (n->tipo) {
    case N_NUM:
        return n->num;
    case N_VAR: {
        Variable *v = buscar_variable(n->s1);

        if (!v) {
            error_sem(n->linea, "la variable '%s' no esta definida", n->s1);
            return 0;
        }
        return v->valor;
    }
    case N_FUNC:
        return evaluar_funcion(n);
    case N_EQUIPO:
        return puntos_equipo(n->op);
    case N_NEG:
        return -evaluar(n->a);
    case N_NO:
        return evaluar(n->a) == 0;
    case N_BIN:
        a = evaluar(n->a);
        /* los operadores logicos evaluan en corto circuito */
        if (n->op == OP_Y)
            return a != 0 && evaluar(n->b) != 0;
        if (n->op == OP_O)
            return a != 0 || evaluar(n->b) != 0;
        b = evaluar(n->b);
        switch (n->op) {
        case '+': return a + b;
        case '-': return a - b;
        case '*': return a * b;
        case '/':
        case '%':
            if (b == 0) {
                error_sem(n->linea, "division entre cero");
                return 0;
            }
            return n->op == '/' ? a / b : fmod(a, b);
        case '<':          return a < b;
        case '>':          return a > b;
        case OP_IGUAL:     return a == b;
        case OP_DISTINTO:  return a != b;
        case OP_MENOR_IG:  return a <= b;
        case OP_MAYOR_IG:  return a >= b;
        }
        return 0;
    default:
        return 0;
    }
}

/* ---------- Ejecucion de sentencias ---------- */

/* Valida las reglas de una baja antes de registrarla en la partida. */
static void ejecutar_baja(const Nodo *s)
{
    Spartan *autor = spartan_o_error(s->s1, s->linea);
    Spartan *victima = spartan_o_error(s->s2, s->linea);
    Spartan *asistente = s->s4 ? spartan_o_error(s->s4, s->linea) : NULL;

    if (!autor || !victima || (s->s4 && !asistente))
        return;
    if (partida_terminada())
        error_sem(s->linea, "la partida ya termino, no se pueden registrar mas bajas");
    else if (autor == victima)
        error_sem(s->linea, "el spartan '%s' no puede darse de baja a si mismo", autor->id);
    else if (autor->equipo == victima->equipo)
        error_sem(s->linea, "fuego amigo: '%s' y '%s' son del mismo equipo",
                  autor->id, victima->id);
    else if (asistente && (asistente == autor || asistente == victima))
        error_sem(s->linea, "'%s' no puede asistir en una baja donde ya participa",
                  asistente->id);
    else if (asistente && asistente->equipo != autor->equipo)
        error_sem(s->linea, "'%s' no puede asistir a '%s' porque es del equipo rival",
                  asistente->id, autor->id);
    else
        registrar_baja(autor, victima, s->s3, s->op, asistente);
}

static void ejecutar_una(const Nodo *s)
{
    int antes = errores;
    double v = s->a ? evaluar(s->a) : 0;

    /* si la expresion tuvo un error la sentencia no se ejecuta */
    if (errores != antes)
        return;

    switch (s->tipo) {
    case S_PARTIDA:
        fijar_partida(s->s1, s->s2);
        break;
    case S_META:
        if (v <= 0)
            error_sem(s->linea, "la meta de puntos debe ser mayor que cero (%g)", v);
        else
            fijar_meta(v);
        break;
    case S_PUNTOS:
        if (v < 0)
            error_sem(s->linea, "los puntos de una accion no pueden ser negativos (%g)", v);
        else
            fijar_puntos(s->op, v);
        break;
    case S_SPARTAN:
        if (buscar_spartan(s->s1))
            error_sem(s->linea, "el spartan '%s' ya esta registrado", s->s1);
        else
            alta_spartan(s->s1, s->s2, s->op);
        break;
    case S_BAJA:
        ejecutar_baja(s);
        break;
    case S_ASIGNA:
        asignar_variable(s->s1, v);
        break;
    case S_MOSTRAR:
        if (s->s1 && s->a)
            printf("%s %.2f\n", s->s1, v);
        else if (s->s1)
            printf("%s\n", s->s1);
        else
            printf("%.2f\n", v);
        break;
    case S_FICHA:
        if (!s->s1) {
            imprimir_fichas_todos(s->linea);
        } else {
            Spartan *sp = spartan_o_error(s->s1, s->linea);

            if (sp)
                imprimir_ficha(sp);
        }
        break;
    case S_MARCADOR:
        imprimir_marcador(s->linea);
        break;
    case S_SI:
        ejecutar(v != 0 ? s->b : s->c);
        break;
    default:
        break;
    }
}

/* Ejecuta una sentencia o un bloque de sentencias encadenadas. */
void ejecutar(Nodo *s)
{
    for (; s; s = s->sig)
        ejecutar_una(s);
}
