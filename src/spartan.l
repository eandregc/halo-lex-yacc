%{
/*
 * spartan.l
 * Analizador lexico del lenguaje de partidas de Halo 4. Convierte el texto
 * fuente en tokens para el analizador sintactico generado por Yacc.
 */
#include <stdlib.h>
#include <string.h>
#include "spartan.h"
#include "spartan.tab.h"
%}

%option noyywrap nounput noinput yylineno

DIGITO  [0-9]
LETRA   [A-Za-z_]

%%

[ \t\r\n]+              { /* se ignoran los espacios */ }
"#".*                   { /* comentario hasta el fin de linea */ }

"partida"               { return PARTIDA; }
"mapa"                  { return MAPA; }
"meta"                  { return META; }
"puntos"                { return PUNTOS; }
"spartan"               { return SPARTAN; }
"equipo"                { return EQUIPO; }
"rojo"                  { return ROJO; }
"azul"                  { return AZUL; }
"baja"                  { return BAJA; }
"arma"                  { return ARMA; }
"cabeza"                { return CABEZA; }
"asiste"                { return ASISTE; }
"asistencia"            { return ASISTENCIA; }
"bajas"                 { return BAJAS; }
"muertes"               { return MUERTES; }
"asistencias"           { return ASISTENCIAS; }
"kda"                   { return KDA; }
"racha"                 { return RACHA; }
"ficha"                 { return FICHA; }
"todos"                 { return TODOS; }
"marcador"              { return MARCADOR; }
"mostrar"               { return MOSTRAR; }
"si"                    { return SI; }
"sino"                  { return SINO; }
"y"                     { return Y; }
"o"                     { return O; }
"no"                    { return NO; }

{DIGITO}+("."{DIGITO}+)? { yylval.num = atof(yytext); return NUMERO; }

{LETRA}({LETRA}|{DIGITO})* { yylval.cad = strdup(yytext); return ID; }

\"[^"\n]*\"             {
                          yylval.cad = strdup(yytext + 1);
                          yylval.cad[yyleng - 2] = '\0';
                          return CADENA;
                        }
\"[^"\n]*               { error_lex(yylineno, "cadena sin cerrar: %s", yytext); }

"=="                    { return IGUAL; }
"!="                    { return DISTINTO; }
"<="                    { return MENOR_IG; }
">="                    { return MAYOR_IG; }

[-+*/%<>=(){};,]        { return yytext[0]; }

.                       { error_lex(yylineno, "caracter no reconocido '%s'", yytext); }

%%
