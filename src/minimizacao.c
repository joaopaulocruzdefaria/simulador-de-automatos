#include <stdio.h>
#include <string.h>
#include "minimizacao.h"

// +1 para caber o estado poco implicito usado na tabela de distinguiveis
#define TAMANHO_TABELA (MAX_ESTADOS + 1)

// Retorna o estado destino da transicao (estado, simbolo) no AFD, ou -1 se nao houver.
int obter_destino_afd(const Automato *afd, int estado, int simbolo) {
    for (int q = 0; q < afd->qtd_estados; q++) {
        if (afd->transicao[estado][simbolo][q]) {
            return q;
        }
    }
    return -1;
}

// Verifica se o automato e deterministico: um unico inicial, sem lambda e no maximo um destino por simbolo.
bool eh_afd(const Automato *a) {
    int qtd_iniciais = 0;

    for (int p = 0; p < a->qtd_estados; p++) {
        if (a->eh_inicial[p]) {
            qtd_iniciais++;
        }
        for (int q = 0; q < a->qtd_estados; q++) {
            // Qualquer transicao lambda ja faz o automato deixar de ser AFD
            if (a->transicao_lambda[p][q]) {
                return false;
            }
        }
        for (int s = 0; s < a->qtd_simbolos; s++) {
            int qtd_destinos = 0;
            for (int q = 0; q < a->qtd_estados; q++) {
                if (a->transicao[p][s][q]) {
                    qtd_destinos++;
                }
            }
            // Mais de um destino para o mesmo simbolo = nao deterministico
            if (qtd_destinos > 1) {
                return false;
            }
        }
    }
    return qtd_iniciais == 1;
}

// Retorna o indice do estado inicial do AFD, ou -1 se nao houver.
static int obter_estado_inicial(const Automato *afd) {
    for (int q = 0; q < afd->qtd_estados; q++) {
        if (afd->eh_inicial[q]) {
            return q;
        }
    }
    return -1;
}

// Remove os estados inalcancaveis a partir do inicial (BFS) e reindexa o automato.
void remover_inalcancaveis(Automato *afd) {
    bool alcancavel[MAX_ESTADOS] = {false};
    int fila[MAX_ESTADOS];
    int inicio = 0;
    int fim = 0;
    int inicial = obter_estado_inicial(afd);

    // BFS a partir do estado inicial marcando todo estado alcancavel
    alcancavel[inicial] = true;
    fila[fim++] = inicial;

    while (inicio < fim) {
        int atual = fila[inicio++];
        for (int s = 0; s < afd->qtd_simbolos; s++) {
            int destino = obter_destino_afd(afd, atual, s);
            if (destino != -1 && !alcancavel[destino]) {
                alcancavel[destino] = true;
                fila[fim++] = destino;
            }
        }
    }

    // Mapeia indice antigo -> novo indice (-1 se o estado foi removido)
    int novo_indice[MAX_ESTADOS];
    int qtd_alcancaveis = 0;
    for (int q = 0; q < afd->qtd_estados; q++) {
        if (alcancavel[q]) {
            novo_indice[q] = qtd_alcancaveis++;
        } else {
            novo_indice[q] = -1;
        }
    }

    // Reconstroi o automato apenas com os estados alcancaveis, copiando nomes e transicoes
    Automato original = *afd;
    inicializar_automato(afd);
    afd->qtd_estados = qtd_alcancaveis;
    afd->qtd_simbolos = original.qtd_simbolos;
    memcpy(afd->alfabeto, original.alfabeto, sizeof(original.alfabeto));

    for (int q = 0; q < original.qtd_estados; q++) {
        int novo = novo_indice[q];
        if (novo == -1) {
            continue;
        }
        if (original.nomes[q][0] == '\0') {
            sprintf(afd->nomes[novo], "q%d", q);
        } else {
            strcpy(afd->nomes[novo], original.nomes[q]);
        }
        afd->eh_inicial[novo] = original.eh_inicial[q];
        afd->eh_final[novo] = original.eh_final[q];

        for (int s = 0; s < original.qtd_simbolos; s++) {
            int destino = obter_destino_afd(&original, q, s);
            if (destino != -1) {
                afd->transicao[novo][s][novo_indice[destino]] = true;
            }
        }
    }
}

// Retorna o destino da transicao, usando um estado poco implicito quando ela nao existe.
static int destino_com_poco(const Automato *afd, int estado, int simbolo) {
    // O poco e o indice logo apos o ultimo estado real; ele vai para si mesmo com qualquer simbolo
    int poco = afd->qtd_estados;
    if (estado == poco) {
        return poco;
    }
    int destino = obter_destino_afd(afd, estado, simbolo);
    if (destino == -1) {
        return poco;
    }
    return destino;
}

// Indica se o estado e final, considerando o estado poco como nao final.
static bool eh_final_com_poco(const Automato *afd, int estado) {
    return estado < afd->qtd_estados && afd->eh_final[estado];
}

// Preenche a tabela de pares de estados distinguiveis pelo algoritmo de marcacao de pares.
static void construir_tabela_distinguiveis(const Automato *afd,
                                           bool distinguivel[TAMANHO_TABELA][TAMANHO_TABELA]) {
    // Total de estados considerando o poco
    int total = afd->qtd_estados + 1;

    for (int p = 0; p < total; p++) {
        for (int q = 0; q < total; q++) {
            // Passo base: um estado final e um nao final sao sempre distinguiveis
            distinguivel[p][q] = eh_final_com_poco(afd, p) != eh_final_com_poco(afd, q);
        }
    }

    // Repete ate nenhum par novo ser marcado (ponto fixo)
    bool mudou = true;
    while (mudou) {
        mudou = false;
        for (int p = 0; p < total; p++) {
            for (int q = p + 1; q < total; q++) {
                if (distinguivel[p][q]) {
                    continue;
                }
                for (int s = 0; s < afd->qtd_simbolos; s++) {
                    int destino_p = destino_com_poco(afd, p, s);
                    int destino_q = destino_com_poco(afd, q, s);
                    // Se os destinos por um simbolo ja sao distinguiveis, entao p e q tambem sao
                    if (distinguivel[destino_p][destino_q]) {
                        distinguivel[p][q] = true;
                        distinguivel[q][p] = true;
                        mudou = true;
                        break;
                    }
                }
            }
        }
    }
}

// Agrupa os estados equivalentes (nao distinguiveis) e retorna a quantidade de grupos.
static int agrupar_equivalentes(const Automato *afd,
                                bool distinguivel[TAMANHO_TABELA][TAMANHO_TABELA],
                                int grupo[]) {
    int qtd_grupos = 0;

    for (int q = 0; q < afd->qtd_estados; q++) {
        grupo[q] = -1;
    }
    for (int p = 0; p < afd->qtd_estados; p++) {
        if (grupo[p] != -1) {
            continue;
        }
        // p ainda nao tem grupo: abre um novo grupo e coloca nele todos os equivalentes a p
        grupo[p] = qtd_grupos;
        for (int q = p + 1; q < afd->qtd_estados; q++) {
            if (grupo[q] == -1 && !distinguivel[p][q]) {
                grupo[q] = qtd_grupos;
            }
        }
        qtd_grupos++;
    }
    return qtd_grupos;
}

// Gera o nome de um grupo no formato {q0,q1,...} a partir dos estados que o compoem.
static void nomear_grupo(const Automato *afd, const int grupo[], int numero_grupo, char nome[]) {
    char texto[TAMANHO_NOME * TAMANHO_TABELA];
    bool primeiro = true;

    strcpy(texto, "{");
    for (int q = 0; q < afd->qtd_estados; q++) {
        if (grupo[q] == numero_grupo) {
            if (!primeiro) {
                strcat(texto, ",");
            }
            strcat(texto, afd->nomes[q]);
            primeiro = false;
        }
    }
    strcat(texto, "}");

    // Trunca o nome para caber no tamanho maximo permitido
    texto[TAMANHO_NOME - 1] = '\0';
    strcpy(nome, texto);
}

// Minimiza o AFD: remove inalcancaveis, une estados equivalentes e monta o automato minimo.
int minimizar_afd(const Automato *afd, Automato *minimo) {
    if (!eh_afd(afd)) {
        return 0;
    }

    // Passo 1: trabalha numa copia sem os estados inalcancaveis
    Automato alcancaveis = *afd;
    remover_inalcancaveis(&alcancaveis);

    // Passo 2: descobre quais pares de estados sao distinguiveis
    bool distinguivel[TAMANHO_TABELA][TAMANHO_TABELA];
    construir_tabela_distinguiveis(&alcancaveis, distinguivel);

    // Passo 3: cada grupo de estados equivalentes vira um estado do AFD minimo
    int grupo[MAX_ESTADOS];
    int qtd_grupos = agrupar_equivalentes(&alcancaveis, distinguivel, grupo);

    // Passo 4: monta o AFD minimo, levando inicial, finais e transicoes de cada estado para o seu grupo
    inicializar_automato(minimo);
    minimo->qtd_estados = qtd_grupos;
    minimo->qtd_simbolos = alcancaveis.qtd_simbolos;
    memcpy(minimo->alfabeto, alcancaveis.alfabeto, sizeof(alcancaveis.alfabeto));

    for (int q = 0; q < alcancaveis.qtd_estados; q++) {
        int g = grupo[q];
        if (alcancaveis.eh_inicial[q]) {
            minimo->eh_inicial[g] = true;
        }
        if (alcancaveis.eh_final[q]) {
            minimo->eh_final[g] = true;
        }
        for (int s = 0; s < alcancaveis.qtd_simbolos; s++) {
            int destino = obter_destino_afd(&alcancaveis, q, s);
            if (destino != -1) {
                minimo->transicao[g][s][grupo[destino]] = true;
            }
        }
    }

    // Passo 5: da nome a cada novo estado com base nos estados originais do grupo
    for (int g = 0; g < qtd_grupos; g++) {
        nomear_grupo(&alcancaveis, grupo, g, minimo->nomes[g]);
    }
    return 1;
}
