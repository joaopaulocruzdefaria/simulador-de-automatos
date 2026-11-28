#include <string.h>
#include "conversao_lambda.h"

int converter_multiplos_iniciais_para_lambda(const Automato *afn, Automato *afn_lambda) {
    // Verifica se cabe mais um estado
    if (afn->qtd_estados >= MAX_ESTADOS) {
        return 0;
    }

    *afn_lambda = *afn;

    // Criamos o estado novo
    int estado_novo = afn->qtd_estados;
    afn_lambda->qtd_estados = afn->qtd_estados + 1;

    // Passamos pelos estados iniciais do automato original
    for (int q = 0; q < afn->qtd_estados; q++) {
        // Se for inicial adicionamos uma transição lambda do estado novo para ele
        if (afn->eh_inicial[q]) {
            afn_lambda->eh_inicial[q] = false;
            afn_lambda->transicao_lambda[estado_novo][q] = true;
        }
    }

    // Marcamos o estado novo como inicial e renomeamos
    afn_lambda->eh_inicial[estado_novo] = true;
    strcpy(afn_lambda->nomes[estado_novo], "q_novo");
    return 1;
}

// Recebe um estado de origem e procura quais outros estado consigo ir com lambda
void calcular_fecho_lambda(const Automato *automato, int estado_origem, bool fecho[]) {
    bool mudou = true;

    // Zera nossa variável que guarda onde podemos ir com lambda
    for (int i = 0; i < MAX_ESTADOS; i++) {
        fecho[i] = false;
    }
    fecho[estado_origem] = true;

    while (mudou) {
        mudou = false;
        // Passo por cada estado
        for (int atual = 0; atual < automato->qtd_estados; atual++) {
            if (fecho[atual] == true) {
                // Percorro os estados procurando os alcançaveis pelo estado atual por lambda
                for (int proximo = 0; proximo < automato->qtd_estados; proximo++) {
                    if (automato->transicao_lambda[atual][proximo] && fecho[proximo] == false) {
                        fecho[proximo] = true;
                        mudou = true;
                    }
                }
            }
        }
    }
}

void remover_transicoes_lambda(const Automato *afn_lambda, Automato *afn) {
    bool fechos[MAX_ESTADOS][MAX_ESTADOS];

    // inicio o afn de saída e copio os parâmetros que não mudam
    inicializar_automato(afn);
    afn->qtd_estados = afn_lambda->qtd_estados;
    afn->qtd_simbolos = afn_lambda->qtd_simbolos;
    memcpy(afn->alfabeto, afn_lambda->alfabeto, sizeof(afn_lambda->alfabeto));
    memcpy(afn->nomes, afn_lambda->nomes, sizeof(afn_lambda->nomes));
    memcpy(afn->eh_inicial, afn_lambda->eh_inicial, sizeof(afn_lambda->eh_inicial));

    // Calcula o fecho-lambda de cada estado
    for (int estado = 0; estado < afn_lambda->qtd_estados; estado++) {
        calcular_fecho_lambda(afn_lambda, estado, fechos[estado]);
    }

    // Atualiza estados finais: se o estado alcanca algum final por lambda, ele vira final
    for (int estado = 0; estado < afn_lambda->qtd_estados; estado++) {
        for (int alcancavel = 0; alcancavel < afn_lambda->qtd_estados; alcancavel++) {
            // Se o estado original alcança algum estado final por lambda, ele vira final
            if (fechos[estado][alcancavel] && afn_lambda->eh_final[alcancavel]) {
                afn->eh_final[estado] = true;
                break;
            }
        }
    }

    // Passo por cada estado do afn lambda analisando cada simbolo
    for (int estado = 0; estado < afn_lambda->qtd_estados; estado++) {
        for (int simbolo = 0; simbolo < afn_lambda->qtd_simbolos; simbolo++) {
            // Guarda os estados que consigo chegar com um simbolo após passar ler os lambdas
            bool apos_simbolo[MAX_ESTADOS] = {false};

            // Passo por cada estado procurando quem posso alcançar com lambda
            for (int alcancavel = 0; alcancavel < afn_lambda->qtd_estados; alcancavel++) {
                // Se for alcançavel com lambda
                if (fechos[estado][alcancavel] == true) {
                    for (int destino = 0; destino < afn_lambda->qtd_estados; destino++) {
                        // Capturo os destinos alcancaveis por cada simbolo
                        if (afn_lambda->transicao[alcancavel][simbolo][destino]) {
                            apos_simbolo[destino] = true;
                        }
                    }
                }
            }

            // Percorro os estados
            for (int r = 0; r < afn_lambda->qtd_estados; r++) {
                // Se consigo chegar nesse estado com o simbolo após ler lambdas
                if (apos_simbolo[r] == true) {
                    // Procuro os estados que consigo chegar após ler lambdas -> simbolo -> lambdas
                    for (int destino_final = 0; destino_final < afn_lambda->qtd_estados; destino_final++) {
                        if (fechos[r][destino_final]) {
                            afn->transicao[estado][simbolo][destino_final] = true;
                        }
                    }
                }
            }
        }
    }
}