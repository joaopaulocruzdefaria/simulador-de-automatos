#include <stdio.h>
#include <string.h>
#include "automato.h"

void inicializar_automato(Automato *a) {
    memset(a, 0, sizeof(Automato));
}

int indice_simbolo(const Automato *a, char simbolo) {
    for (int i = 0; i < a->qtd_simbolos; i++) {
        if (a->alfabeto[i] == simbolo) {
            return i;
        }
    }
    return -1;
}

void limpar_buffer(void) {
    int caractere;
    while ((caractere = getchar()) != '\n' && caractere != EOF) {
    }
}

static void imprimir_nome(const Automato *a, int estado) {
    if (a->nomes[estado][0] == '\0') {
        printf("q%d", estado);
    } else {
        printf("%s", a->nomes[estado]);
    }
}

static void imprimir_conjunto(const Automato *a, const bool *marcados) {
    bool primeiro = true;

    printf("{");
    for (int i = 0; i < a->qtd_estados; i++) {
        if (marcados[i]) {
            if (!primeiro) {
                printf(", ");
            }
            imprimir_nome(a, i);
            primeiro = false;
        }
    }
    printf("}");
}

static void imprimir_nome_estado(const Automato *a, int estado) {
    printf("%s%s", a->eh_inicial[estado] ? "->" : "", a->eh_final[estado] ? "*" : "");
    imprimir_nome(a, estado);
}

void imprimir_automato(const Automato *a) {
    printf("\n===== AUTOMATO =====\n");

    if (a->descricao[0] != '\0') {
        printf("Descricao: %s\n", a->descricao);
    }

    printf("Estados  : {");
    for (int i = 0; i < a->qtd_estados; i++) {
        if (i > 0) {
            printf(", ");
        }
        imprimir_nome(a, i);
    }
    printf("}\n");

    printf("Alfabeto : {");
    for (int i = 0; i < a->qtd_simbolos; i++) {
        printf("%s%c", i > 0 ? ", " : "", a->alfabeto[i]);
    }
    printf("}\n");

    printf("Iniciais : ");
    imprimir_conjunto(a, a->eh_inicial);
    printf("\n");

    printf("Finais   : ");
    imprimir_conjunto(a, a->eh_final);
    printf("\n");

    printf("\nTabela de transicoes (->inicial, *final):\n");
    printf("estado");
    for (int s = 0; s < a->qtd_simbolos; s++) {
        printf(" | %c", a->alfabeto[s]);
    }
    printf(" | &\n");

    for (int i = 0; i < a->qtd_estados; i++) {
        imprimir_nome_estado(a, i);
        for (int s = 0; s < a->qtd_simbolos; s++) {
            printf(" | ");
            imprimir_conjunto(a, a->transicao[i][s]);
        }
        printf(" | ");
        imprimir_conjunto(a, a->transicao_lambda[i]);
        printf("\n");
    }
    printf("====================\n");
}