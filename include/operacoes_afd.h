#ifndef OPERACOES_AFD_H
#define OPERACOES_AFD_H

#include "automato.h"

#define OP_UNIAO      1
#define OP_INTERSECAO 2
#define OP_SUBTRACAO  3

int completar_afd(Automato *afd);
int complemento_afd(const Automato *origem, Automato *destino);
int produto_afd(const Automato *afd1, const Automato *afd2, Automato *resultado, int tipo_operacao);
int uniao_afd(const Automato *afd1, const Automato *afd2, Automato *resultado);
int intersecao_afd(const Automato *afd1, const Automato *afd2, Automato *resultado);
int subtracao_afd(const Automato *afd1, const Automato *afd2, Automato *resultado);

#endif
