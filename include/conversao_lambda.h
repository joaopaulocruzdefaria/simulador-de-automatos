#ifndef CONVERSAO_LAMBDA_H
#define CONVERSAO_LAMBDA_H

#include <stdbool.h>
#include "automato.h"

int  converter_multiplos_iniciais_para_lambda(const Automato *afn, Automato *afn_lambda);
void calcular_fecho_lambda(const Automato *automato, int estado_origem, bool fecho[]);
void remover_transicoes_lambda(const Automato *afn_lambda, Automato *afn);

#endif