#include <stdio.h>
#include <string.h>
#include "aceitacao.h"
#include "conversao_lambda.h"

static void adicionar_fecho(const Automato *a, int estado, bool conjunto[]) {
    bool fecho[MAX_ESTADOS];

    calcular_fecho_lambda(a, estado, fecho);
    for (int i = 0; i < a->qtd_estados; i++) {
        if (fecho[i]) {
            conjunto[i] = true;
        }
    }
}

static void calcular_estados_iniciais(const Automato *a, bool atuais[]) {
    for (int q = 0; q < a->qtd_estados; q++) {
        if (a->eh_inicial[q]) {
            adicionar_fecho(a, q, atuais);      //estados iniciais e fecho lambda dos estados inicias
        }
    }
}

static void calcular_proximos(const Automato *a, const bool atuais[], int simbolo, bool proximos[]) {           //vejo para onde ele vai com a letra, junto com o fecho lambda
                                                                                                                //vira novo conjunto                    
    for (int p = 0; p < a->qtd_estados; p++) {
        if (!atuais[p]) {
            continue;
        }
        for (int q = 0; q < a->qtd_estados; q++) {
            if (a->transicao[p][simbolo][q]) {
                adicionar_fecho(a, q, proximos);
            }
        }
    }
}

static bool contem_estado_final(const Automato *a, const bool atuais[]) {       //se tiver estado final = ACEITA
    for (int q = 0; q < a->qtd_estados; q++) {
        if (atuais[q] && a->eh_final[q]) {
            return true;
        }
    }
    return false;
}

bool testar_palavra(const Automato *a, const char *palavra) {       
    bool atuais[MAX_ESTADOS] = {false};
    bool proximos[MAX_ESTADOS];

    calcular_estados_iniciais(a, atuais);       //para cada letra da palavra, procuro o simbolo no alfabeto, se não tiver: REJEITADA

    for (int i = 0; palavra[i] != '\0'; i++) {
        int simbolo = indice_simbolo(a, palavra[i]);
        if (simbolo == -1) {
            return false;
        }
        memset(proximos, 0, sizeof(proximos));
        calcular_proximos(a, atuais, simbolo, proximos);        //2°
        memcpy(atuais, proximos, sizeof(atuais));
    }
    return contem_estado_final(a, atuais);          //3°
}

bool testar_palavras_arquivo(const Automato *a, const char *caminho) {
    FILE *arquivo = fopen(caminho, "r");
    char linha[256];

    if (arquivo == NULL) {
        printf("Erro: nao foi possivel abrir '%s'.\n", caminho);
        return false;
    }

    while (fgets(linha, sizeof(linha), arquivo) != NULL) {
        linha[strcspn(linha, "\r\n")] = '\0';
        if (linha[0] == '\0') {
            continue;
        }
        const char *palavra = strcmp(linha, "&") == 0 ? "" : linha;
        bool aceita = testar_palavra(a, palavra);
        printf("  \"%s\" -> %s\n", linha, aceita ? "ACEITA" : "REJEITADA");
    }

    fclose(arquivo);
    return true;
}