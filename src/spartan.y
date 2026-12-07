%{
/*
 * spartan.y
 * Analizador sintactico (Yacc/Bison) del lenguaje de partidas de Halo 4.
 * Cada sentencia se convierte en un arbol de sintaxis abstracta y se ejecuta
 * en cuanto se reconoce, por lo que el programa funciona como interprete.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "spartan.h"

int yylex(void);
void yyerror(const char *msg);
extern int yylineno;
extern char *yytext;
extern FILE *yyin;
%}

%define parse.error verbose

%union {
    double num;
    char *cad;
    int op;
    struct Nodo *nodo;
}

%token <num> NUMERO "numero"
%token <cad> ID "identificador" CADENA "cadena"
%token PARTIDA "partida" MAPA "mapa" META "meta" PUNTOS "puntos"
%token SPARTAN "spartan" EQUIPO "equipo" ROJO "rojo" AZUL "azul"
%token BAJA "baja" ARMA "arma" CABEZA "cabeza" ASISTE "asiste"
%token ASISTENCIA "asistencia" BAJAS "bajas" MUERTES "muertes" ASISTENCIAS "asistencias"
%token KDA "kda" RACHA "racha" FICHA "ficha" TODOS "todos"
%token MARCADOR "marcador" MOSTRAR "mostrar" SI "si" SINO "sino"
%token Y "y" O "o" NO "no"
%token IGUAL "==" DISTINTO "!=" MENOR_IG "<=" MAYOR_IG ">="

%left O
%left Y
%precedence NO
%nonassoc IGUAL DISTINTO '<' '>' MENOR_IG MAYOR_IG
%left '+' '-'
%left '*' '/' '%'
%precedence UMENOS

%type <nodo> sentencia lista bloque expr opciones
%type <op> accion equipo funcion

%%

programa
    : %empty
    | programa sentencia        { if ($2) { ejecutar($2); liberar($2); } }
    ;

sentencia
    : PARTIDA CADENA MAPA CADENA ';'
                                { $$ = nodo(S_PARTIDA, yylineno); $$->s1 = $2; $$->s2 = $4; }
    | META expr ';'             { $$ = nodo(S_META, yylineno); $$->a = $2; }
    | PUNTOS accion expr ';'    { $$ = nodo(S_PUNTOS, yylineno); $$->op = $2; $$->a = $3; }
    | SPARTAN ID CADENA EQUIPO equipo ';'
                                {
                                  $$ = nodo(S_SPARTAN, yylineno);
                                  $$->s1 = $2; $$->s2 = $3; $$->op = $5;
                                }
    | BAJA ID ID ARMA CADENA opciones ';'
                                { $$ = $6; $$->s1 = $2; $$->s2 = $3; $$->s3 = $5; }
    | ID '=' expr ';'           { $$ = nodo(S_ASIGNA, yylineno); $$->s1 = $1; $$->a = $3; }
    | MOSTRAR expr ';'          { $$ = nodo(S_MOSTRAR, yylineno); $$->a = $2; }
    | MOSTRAR CADENA ';'        { $$ = nodo(S_MOSTRAR, yylineno); $$->s1 = $2; }
    | MOSTRAR CADENA ',' expr ';'
                                { $$ = nodo(S_MOSTRAR, yylineno); $$->s1 = $2; $$->a = $4; }
    | FICHA ID ';'              { $$ = nodo(S_FICHA, yylineno); $$->s1 = $2; }
    | FICHA TODOS ';'           { $$ = nodo(S_FICHA, yylineno); }
    | MARCADOR ';'              { $$ = nodo(S_MARCADOR, yylineno); }
    | SI '(' expr ')' bloque    { $$ = nodo(S_SI, yylineno); $$->a = $3; $$->b = $5; }
    | SI '(' expr ')' bloque SINO bloque
                                { $$ = nodo(S_SI, yylineno); $$->a = $3; $$->b = $5; $$->c = $7; }
    | error ';'                 { $$ = NULL; yyerrok; }
    ;

 /* Detalles opcionales de una baja: tiro a la cabeza y quien asistio. */
opciones
    : %empty                    { $$ = nodo(S_BAJA, yylineno); }
    | opciones CABEZA           { $$ = $1; $$->op = 1; }
    | opciones ASISTE ID        { $$ = $1; free($$->s4); $$->s4 = $3; }
    ;

accion
    : BAJA                      { $$ = P_BAJA; }
    | ASISTENCIA                { $$ = P_ASISTENCIA; }
    | CABEZA                    { $$ = P_CABEZA; }
    ;

equipo
    : ROJO                      { $$ = ROJO_E; }
    | AZUL                      { $$ = AZUL_E; }
    ;

bloque
    : '{' lista '}'             { $$ = $2; }
    ;

lista
    : %empty                    { $$ = NULL; }
    | lista sentencia           { $$ = agregar($1, $2); }
    ;

expr
    : NUMERO                    { $$ = nodo_num($1, yylineno); }
    | ID                        { $$ = nodo(N_VAR, yylineno); $$->s1 = $1; }
    | funcion '(' ID ')'        { $$ = nodo(N_FUNC, yylineno); $$->op = $1; $$->s1 = $3; }
    | PUNTOS '(' ID ')'         { $$ = nodo(N_FUNC, yylineno); $$->op = F_PUNTOS; $$->s1 = $3; }
    | PUNTOS '(' equipo ')'     { $$ = nodo(N_EQUIPO, yylineno); $$->op = $3; }
    | expr '+' expr             { $$ = nodo_bin('+', $1, $3, yylineno); }
    | expr '-' expr             { $$ = nodo_bin('-', $1, $3, yylineno); }
    | expr '*' expr             { $$ = nodo_bin('*', $1, $3, yylineno); }
    | expr '/' expr             { $$ = nodo_bin('/', $1, $3, yylineno); }
    | expr '%' expr             { $$ = nodo_bin('%', $1, $3, yylineno); }
    | expr '<' expr             { $$ = nodo_bin('<', $1, $3, yylineno); }
    | expr '>' expr             { $$ = nodo_bin('>', $1, $3, yylineno); }
    | expr IGUAL expr           { $$ = nodo_bin(OP_IGUAL, $1, $3, yylineno); }
    | expr DISTINTO expr        { $$ = nodo_bin(OP_DISTINTO, $1, $3, yylineno); }
    | expr MENOR_IG expr        { $$ = nodo_bin(OP_MENOR_IG, $1, $3, yylineno); }
    | expr MAYOR_IG expr        { $$ = nodo_bin(OP_MAYOR_IG, $1, $3, yylineno); }
    | expr Y expr               { $$ = nodo_bin(OP_Y, $1, $3, yylineno); }
    | expr O expr               { $$ = nodo_bin(OP_O, $1, $3, yylineno); }
    | NO expr                   { $$ = nodo(N_NO, yylineno); $$->a = $2; }
    | '-' expr %prec UMENOS     { $$ = nodo(N_NEG, yylineno); $$->a = $2; }
    | '(' expr ')'              { $$ = $2; }
    ;

funcion
    : BAJAS                     { $$ = F_BAJAS; }
    | MUERTES                   { $$ = F_MUERTES; }
    | ASISTENCIAS               { $$ = F_ASISTENCIAS; }
    | KDA                       { $$ = F_KDA; }
    | RACHA                     { $$ = F_RACHA; }
    ;

%%

void yyerror(const char *msg)
{
    errores++;
    fflush(stdout);
    fprintf(stderr, "Error sintactico en la linea %d: %s (cerca de '%s')\n",
            yylineno, msg, yytext);
}

static void uso(const char *prog)
{
    printf("Interprete de partidas de Halo 4 hecho con Lex y Yacc\n\n"
           "Uso:\n"
           "  %s archivo.halo    ejecuta un programa\n"
           "  %s -               lee el programa de la entrada estandar\n"
           "  %s -h              muestra esta ayuda\n", prog, prog, prog);
}

int main(int argc, char **argv)
{
    if (argc > 1 && (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0)) {
        uso(argv[0]);
        return 0;
    }
    if (argc > 1 && strcmp(argv[1], "-") != 0) {
        yyin = fopen(argv[1], "r");
        if (!yyin) {
            fprintf(stderr, "No se pudo abrir el archivo '%s'\n", argv[1]);
            return 2;
        }
    }
    yyparse();
    if (errores > 0) {
        fprintf(stderr, "\nSe encontraron %d error(es).\n", errores);
        return 1;
    }
    return 0;
}
