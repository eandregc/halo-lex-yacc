/*
 * partida.c
 * Modelo de una partida de War Games de Halo 4: spartans, bajas, rachas,
 * puntos por equipo, fichas individuales y marcador.
 *
 * Reglas (configurables desde el lenguaje):
 *   puntos de un spartan = bajas * P_BAJA + asistencias * P_ASISTENCIA
 *                          + tiros a la cabeza * P_CABEZA
 *   puntos de un equipo  = suma de los puntos de sus spartans
 *   KDA                  = (bajas + asistencias) / max(1, muertes)
 *   racha                = bajas seguidas sin morir; a las 5, 10 y 15 se
 *                          anuncia la medalla correspondiente
 *   la partida termina cuando un equipo alcanza la meta de puntos
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "spartan.h"

#define ANCHO 62

int errores = 0;

static const char *NOMBRE_EQUIPO[N_EQUIPOS] = { "ROJO", "AZUL" };

typedef struct {
    int racha;
    const char *nombre;
} Medalla;

static const Medalla MEDALLAS[] = {
    { 5, "Killing Spree" },
    { 10, "Killing Frenzy" },
    { 15, "Running Riot" },
};
#define N_MEDALLAS ((int)(sizeof(MEDALLAS) / sizeof(MEDALLAS[0])))

static char *modo = NULL;
static char *mapa = NULL;
static double meta = 600;
static double puntos[N_PUNTOS] = { 10, 5, 5 };
static int terminada = 0;

static Spartan *spartans = NULL;
static int n_spartans = 0;

/* ---------- Errores ---------- */

static void reportar(const char *tipo, int linea, const char *fmt, va_list ap)
{
    errores++;
    fflush(stdout);
    fprintf(stderr, "Error %s en la linea %d: ", tipo, linea);
    vfprintf(stderr, fmt, ap);
    fputc('\n', stderr);
}

void error_sem(int linea, const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    reportar("semantico", linea, fmt, ap);
    va_end(ap);
}

void error_lex(int linea, const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    reportar("lexico", linea, fmt, ap);
    va_end(ap);
}

/* ---------- Configuracion ---------- */

void fijar_partida(const char *m, const char *mp)
{
    free(modo);
    free(mapa);
    modo = strdup(m);
    mapa = strdup(mp);
}

void fijar_meta(double v)
{
    meta = v;
}

void fijar_puntos(int accion, double v)
{
    puntos[accion] = v;
}

int partida_terminada(void)
{
    return terminada;
}

/* ---------- Spartans ---------- */

Spartan *buscar_spartan(const char *id)
{
    for (int i = 0; i < n_spartans; i++)
        if (strcmp(spartans[i].id, id) == 0)
            return &spartans[i];
    return NULL;
}

Spartan *alta_spartan(const char *id, const char *gamertag, int equipo)
{
    Spartan *s;

    spartans = realloc(spartans, sizeof(Spartan) * (n_spartans + 1));
    s = &spartans[n_spartans++];
    memset(s, 0, sizeof(Spartan));
    s->id = strdup(id);
    s->gamertag = strdup(gamertag);
    s->equipo = equipo;
    return s;
}

double puntos_spartan(const Spartan *s)
{
    return s->bajas * puntos[P_BAJA] + s->asistencias * puntos[P_ASISTENCIA]
           + s->cabezas * puntos[P_CABEZA];
}

double puntos_equipo(int equipo)
{
    double total = 0;

    for (int i = 0; i < n_spartans; i++)
        if (spartans[i].equipo == equipo)
            total += puntos_spartan(&spartans[i]);
    return total;
}

double kda(const Spartan *s)
{
    return (double)(s->bajas + s->asistencias) / (s->muertes > 0 ? s->muertes : 1);
}

/* Suma una baja al arma usada (si ya no caben, se agrupan en "Otras"). */
static void contar_arma(Spartan *s, const char *arma)
{
    for (int i = 0; i < s->n_armas; i++) {
        if (strcmp(s->armas[i].nombre, arma) == 0) {
            s->armas[i].bajas++;
            return;
        }
    }
    if (s->n_armas == MAX_ARMAS) {
        s->armas[MAX_ARMAS - 1].bajas++;
        return;
    }
    if (s->n_armas == MAX_ARMAS - 1)
        arma = "Otras";
    s->armas[s->n_armas].nombre = strdup(arma);
    s->armas[s->n_armas].bajas = 1;
    s->n_armas++;
}

/* Registra una baja ya validada y revisa rachas y fin de la partida. */
void registrar_baja(Spartan *autor, Spartan *victima, const char *arma,
                    int cabeza, Spartan *asistente)
{
    autor->bajas++;
    autor->cabezas += cabeza ? 1 : 0;
    autor->racha++;
    if (autor->racha > autor->mejor_racha)
        autor->mejor_racha = autor->racha;
    contar_arma(autor, arma);

    victima->muertes++;
    victima->racha = 0;
    if (asistente)
        asistente->asistencias++;

    for (int i = 0; i < N_MEDALLAS; i++)
        if (autor->racha == MEDALLAS[i].racha)
            printf(">> Medalla para %s: %s (%d bajas seguidas)\n",
                   autor->id, MEDALLAS[i].nombre, MEDALLAS[i].racha);

    if (puntos_equipo(autor->equipo) >= meta) {
        terminada = 1;
        printf(">> Fin de la partida: el equipo %s alcanzo la meta de %g puntos\n",
               NOMBRE_EQUIPO[autor->equipo], meta);
    }
}

/* ---------- Impresion ---------- */

/* Cuenta caracteres visibles de una cadena UTF-8 (no bytes). */
static int ancho_visible(const char *s)
{
    int n = 0;

    for (; *s; s++)
        if (((unsigned char)*s & 0xC0) != 0x80)
            n++;
    return n;
}

/* Imprime una cadena rellenando con espacios hasta `ancho` columnas. */
static void imprimir_relleno(const char *s, int ancho)
{
    int falta = ancho - ancho_visible(s);

    fputs(s, stdout);
    for (; falta > 0; falta--)
        putchar(' ');
}

static void raya(char c)
{
    for (int i = 0; i < ANCHO; i++)
        putchar(c);
    putchar('\n');
}

static void encabezado(const char *titulo)
{
    raya('=');
    printf(" %s\n", titulo);
    printf(" Partida:  %s\n", modo ? modo : "(sin modo)");
    printf(" Mapa:     %s\n", mapa ? mapa : "(sin mapa)");
}

void imprimir_ficha(const Spartan *s)
{
    int medallas = 0;

    encabezado("FICHA DE SPARTAN");
    raya('-');
    printf(" Spartan:  %s  \"%s\"\n", s->id, s->gamertag);
    printf(" Equipo:   %s\n", NOMBRE_EQUIPO[s->equipo]);
    raya('-');
    printf("   %-24s%8d   (%d a la cabeza)\n", "Bajas", s->bajas, s->cabezas);
    printf("   %-24s%8d\n", "Muertes", s->muertes);
    printf("   %-24s%8d\n", "Asistencias", s->asistencias);
    printf("   %-24s%8.2f\n", "KDA", kda(s));
    printf("   %-24s%8d\n", "Mejor racha", s->mejor_racha);
    printf("   %-24s%8g\n", "Puntos", puntos_spartan(s));

    printf(" ARMAS\n");
    if (s->n_armas == 0)
        printf("   (sin bajas)\n");
    for (int i = 0; i < s->n_armas; i++) {
        printf("   ");
        imprimir_relleno(s->armas[i].nombre, 24);
        printf("%8d\n", s->armas[i].bajas);
    }

    printf(" MEDALLAS\n");
    for (int i = 0; i < N_MEDALLAS; i++) {
        if (s->mejor_racha >= MEDALLAS[i].racha) {
            printf("   %s (%d bajas seguidas)\n", MEDALLAS[i].nombre, MEDALLAS[i].racha);
            medallas++;
        }
    }
    if (medallas == 0)
        printf("   (ninguna)\n");
    raya('=');
    putchar('\n');
}

void imprimir_fichas_todos(int linea)
{
    if (n_spartans == 0) {
        error_sem(linea, "no hay spartans registrados");
        return;
    }
    for (int i = 0; i < n_spartans; i++)
        imprimir_ficha(&spartans[i]);
}

/* Ordena de mayor a menor puntaje; en empate conserva el orden de alta. */
static int comparar_puntos(const void *a, const void *b)
{
    const Spartan *x = *(const Spartan *const *)a;
    const Spartan *y = *(const Spartan *const *)b;
    double px = puntos_spartan(x), py = puntos_spartan(y);

    if (px != py)
        return px < py ? 1 : -1;
    return x < y ? -1 : 1;
}

static void imprimir_equipo(int equipo)
{
    const Spartan **orden = malloc(sizeof(Spartan *) * (n_spartans + 1));
    int n = 0;

    for (int i = 0; i < n_spartans; i++)
        if (spartans[i].equipo == equipo)
            orden[n++] = &spartans[i];
    qsort(orden, n, sizeof(Spartan *), comparar_puntos);

    printf(" EQUIPO %-36s Puntos: %8g\n", NOMBRE_EQUIPO[equipo], puntos_equipo(equipo));
    printf("   %-9s%-20s%5s%5s%5s%7s%7s\n", "Spartan", "Gamertag", "B", "M", "A", "KDA", "Pts");
    for (int i = 0; i < n; i++) {
        const Spartan *s = orden[i];

        printf("   ");
        imprimir_relleno(s->id, 9);
        imprimir_relleno(s->gamertag, 20);
        printf("%5d%5d%5d%7.2f%7g\n", s->bajas, s->muertes, s->asistencias,
               kda(s), puntos_spartan(s));
    }
    if (n == 0)
        printf("   (sin spartans)\n");
    free(orden);
}

void imprimir_marcador(int linea)
{
    double rojo = puntos_equipo(ROJO_E), azul = puntos_equipo(AZUL_E);
    int lider = rojo >= azul ? ROJO_E : AZUL_E;
    double ventaja = rojo >= azul ? rojo - azul : azul - rojo;

    if (n_spartans == 0) {
        error_sem(linea, "no hay spartans registrados");
        return;
    }
    encabezado("MARCADOR");
    printf(" Meta:     %g puntos\n", meta);
    raya('-');
    imprimir_equipo(ROJO_E);
    raya('-');
    imprimir_equipo(AZUL_E);
    raya('-');
    if (terminada)
        printf(" Resultado: gana el equipo %s por %g puntos\n", NOMBRE_EQUIPO[lider], ventaja);
    else if (ventaja == 0)
        printf(" Partida en curso: los equipos van empatados\n");
    else
        printf(" Partida en curso: va ganando el equipo %s por %g puntos\n",
               NOMBRE_EQUIPO[lider], ventaja);
    raya('=');
    putchar('\n');
}
