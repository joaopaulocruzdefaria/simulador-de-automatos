#include <stdio.h>
#include <string.h>
#include "operacoes_afd.h"
#include "minimizacao.h"

static bool tem_transicao_faltando(const Automato *afd) {
    for (int q = 0; q < afd->qtd_estados; q++) {
        for (int s = 0; s < afd->qtd_simbolos; s++) {
            if (obter_destino_afd(afd, q, s) == -1) {
                return true;
            }
        }
    }
    return false;
}

int completar_afd(Automato *afd) {
    if (!eh_afd(afd)) {
        return 0;
    }
    if (!tem_transicao_faltando(afd)) {
        return 1;
    }
    if (afd->qtd_estados >= MAX_ESTADOS) {
        return 0;
    }

    int poco = afd->qtd_estados;
    afd->qtd_estados++;
    afd->eh_inicial[poco] = false;
    afd->eh_final[poco] = false;
    strcpy(afd->nomes[poco], "poco");

    for (int q = 0; q < poco; q++) {
        for (int s = 0; s < afd->qtd_simbolos; s++) {
            if (obter_destino_afd(afd, q, s) == -1) {
                afd->transicao[q][s][poco] = true;
            }
        }
    }
    for (int s = 0; s < afd->qtd_simbolos; s++) {
        afd->transicao[poco][s][poco] = true;
    }
    return 1;
}

int complemento_afd(const Automato *origem, Automato *destino) {
    if (!eh_afd(origem)) {
        return 0;
    }

    *destino = *origem;
    if (!completar_afd(destino)) {
        return 0;
    }

    for (int q = 0; q < destino->qtd_estados; q++) {
        destino->eh_final[q] = !destino->eh_final[q];
    }
    return 1;
}

static int obter_estado_inicial(const Automato *afd) {
    for (int q = 0; q < afd->qtd_estados; q++) {
        if (afd->eh_inicial[q]) {
            return q;
        }
    }
    return -1;
}

static int unificar_alfabeto(const Automato *afd1, const Automato *afd2,
                             char alfabeto[], int *qtd_simbolos) {
    *qtd_simbolos = afd1->qtd_simbolos;
    memcpy(alfabeto, afd1->alfabeto, (size_t)afd1->qtd_simbolos);

    for (int s = 0; s < afd2->qtd_simbolos; s++) {
        if (indice_simbolo(afd1, afd2->alfabeto[s]) == -1) {
            if (*qtd_simbolos >= MAX_SIMBOLOS) {
                return 0;
            }
            alfabeto[*qtd_simbolos] = afd2->alfabeto[s];
            (*qtd_simbolos)++;
        }
    }
    return 1;
}

static void alinhar_alfabeto(const Automato *origem, const char alfabeto[],
                             int qtd_simbolos, Automato *destino) {
    inicializar_automato(destino);
    destino->qtd_estados = origem->qtd_estados;
    destino->qtd_simbolos = qtd_simbolos;
    memcpy(destino->alfabeto, alfabeto, (size_t)qtd_simbolos);

    for (int q = 0; q < origem->qtd_estados; q++) {
        strcpy(destino->nomes[q], origem->nomes[q]);
        destino->eh_inicial[q] = origem->eh_inicial[q];
        destino->eh_final[q] = origem->eh_final[q];

        for (int s = 0; s < qtd_simbolos; s++) {
            int orig_s = indice_simbolo(origem, alfabeto[s]);
            if (orig_s != -1) {
                int dest = obter_destino_afd(origem, q, orig_s);
                if (dest != -1) {
                    destino->transicao[q][s][dest] = true;
                }
            }
        }
    }
}

static bool estado_final_produto(bool final1, bool final2, int tipo_operacao) {
    if (tipo_operacao == OP_UNIAO) {
        return final1 || final2;
    }
    if (tipo_operacao == OP_INTERSECAO) {
        return final1 && final2;
    }
    if (tipo_operacao == OP_SUBTRACAO) {
        return final1 && !final2;
    }
    return false;
}

static void formatar_nome_par(const Automato *a1, int q1, const Automato *a2, int q2, char destino[]) {
    char nome1[TAMANHO_NOME];
    char nome2[TAMANHO_NOME];
    char texto[TAMANHO_NOME * 3];

    if (a1->nomes[q1][0] == '\0') {
        sprintf(nome1, "q%d", q1);
    } else {
        strcpy(nome1, a1->nomes[q1]);
    }
    if (a2->nomes[q2][0] == '\0') {
        sprintf(nome2, "q%d", q2);
    } else {
        strcpy(nome2, a2->nomes[q2]);
    }

    sprintf(texto, "(%s,%s)", nome1, nome2);
    texto[TAMANHO_NOME - 1] = '\0';
    strcpy(destino, texto);
}

int produto_afd(const Automato *afd1, const Automato *afd2, Automato *resultado, int tipo_operacao) {
    if (!eh_afd(afd1) || !eh_afd(afd2)) {
        return 0;
    }
    if (tipo_operacao != OP_UNIAO && tipo_operacao != OP_INTERSECAO && tipo_operacao != OP_SUBTRACAO) {
        return 0;
    }

    char alfabeto[MAX_SIMBOLOS];
    int qtd_simbolos = 0;
    if (!unificar_alfabeto(afd1, afd2, alfabeto, &qtd_simbolos)) {
        return 0;
    }

    Automato m1;
    Automato m2;
    alinhar_alfabeto(afd1, alfabeto, qtd_simbolos, &m1);
    alinhar_alfabeto(afd2, alfabeto, qtd_simbolos, &m2);

    if (!completar_afd(&m1) || !completar_afd(&m2)) {
        return 0;
    }
    if (m1.qtd_estados * m2.qtd_estados > MAX_ESTADOS) {
        return 0;
    }

    inicializar_automato(resultado);
    resultado->qtd_estados = m1.qtd_estados * m2.qtd_estados;
    resultado->qtd_simbolos = qtd_simbolos;
    memcpy(resultado->alfabeto, alfabeto, (size_t)qtd_simbolos);

    int inicial1 = obter_estado_inicial(&m1);
    int inicial2 = obter_estado_inicial(&m2);
    resultado->eh_inicial[inicial1 * m2.qtd_estados + inicial2] = true;

    for (int q1 = 0; q1 < m1.qtd_estados; q1++) {
        for (int q2 = 0; q2 < m2.qtd_estados; q2++) {
            int origem = q1 * m2.qtd_estados + q2;
            formatar_nome_par(&m1, q1, &m2, q2, resultado->nomes[origem]);
            resultado->eh_final[origem] = estado_final_produto(m1.eh_final[q1], m2.eh_final[q2], tipo_operacao);

            for (int s = 0; s < qtd_simbolos; s++) {
                int p1 = obter_destino_afd(&m1, q1, s);
                int p2 = obter_destino_afd(&m2, q2, s);
                int destino = p1 * m2.qtd_estados + p2;
                resultado->transicao[origem][s][destino] = true;
            }
        }
    }
    return 1;
}

int uniao_afd(const Automato *afd1, const Automato *afd2, Automato *resultado) {
    return produto_afd(afd1, afd2, resultado, OP_UNIAO);
}

int intersecao_afd(const Automato *afd1, const Automato *afd2, Automato *resultado) {
    return produto_afd(afd1, afd2, resultado, OP_INTERSECAO);
}

int subtracao_afd(const Automato *afd1, const Automato *afd2, Automato *resultado) {
    return produto_afd(afd1, afd2, resultado, OP_SUBTRACAO);
}
