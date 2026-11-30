#include <stdio.h>
#include <string.h>
#include "json_automato.h"

#define TAMANHO_ARQUIVO 65536

static char texto[TAMANHO_ARQUIVO];
static ListaTextos lista;

static bool eh_abertura(char caractere) {
    return caractere == '[' || caractere == '{';
}

static bool eh_fechamento(char caractere) {
    return caractere == ']' || caractere == '}';
}

static bool ler_arquivo(const char *caminho) {      //lê o json inteiro para um buffer na memória
    FILE *arquivo = fopen(caminho, "r");
    size_t lidos;

    if (arquivo == NULL) {
        printf("Erro: nao foi possivel abrir '%s'.\n", caminho);
        return false;
    }
    lidos = fread(texto, 1, TAMANHO_ARQUIVO - 1, arquivo);
    texto[lidos] = '\0';
    if (fgetc(arquivo) != EOF) {
        printf("Erro: arquivo grande demais.\n");
        fclose(arquivo);
        return false;
    }
    fclose(arquivo);
    return true;
}

static char *encontrar_bloco(char *base, const char *chave, int *tamanho) {     //procura o nome do automato
    char padrao[TAMANHO_TEXTO + 3];
    char *inicio;
    int profundidade = 0;
    int i = 0;

    snprintf(padrao, sizeof(padrao), "\"%s\"", chave);
    inicio = strstr(base, padrao);
    if (inicio == NULL) {
        printf("Erro: chave '%s' nao encontrada no arquivo.\n", chave);
        return NULL;
    }
    inicio = strpbrk(inicio + strlen(padrao), "[{");            //devolver tudo que ta entre [] e {}
    if (inicio == NULL) {
        printf("Erro: formato invalido depois de '%s'.\n", chave);
        return NULL;
    }
    do {
        if (inicio[i] == '"') {
            i++;
            while (inicio[i] != '"' && inicio[i] != '\0') {
                i++;
            }
        } else if (eh_abertura(inicio[i])) {
            profundidade++;
        } else if (eh_fechamento(inicio[i])) {      //conta chave e colchetes para saber onde termina o bloco
            profundidade--;
        }
        if (inicio[i] != '\0') {
            i++;
        }
    } while (profundidade > 0 && inicio[i] != '\0');

    if (profundidade != 0) {
        printf("Erro: '%s' tem colchetes ou chaves sem fechar.\n", chave);
        return NULL;
    }
    *tamanho = i;
    return inicio;
}

static bool guardar_texto(const char *json, int *posicao) {
    char *destino;
    int tamanho = 0;

    if (lista.quantidade >= MAX_ITENS) {
        printf("Erro: itens demais em uma lista.\n");
        return false;
    }
    destino = lista.itens[lista.quantidade];
    (*posicao)++;
    while (json[*posicao] != '"' && json[*posicao] != '\0') {
        if (tamanho >= TAMANHO_TEXTO - 1) {
            printf("Erro: texto com mais de %d caracteres.\n", TAMANHO_TEXTO - 1);
            return false;
        }
        destino[tamanho] = json[*posicao];
        tamanho++;
        (*posicao)++;
    }
    destino[tamanho] = '\0';
    lista.quantidade++;
    return true;
}

static bool ler_lista(char *bloco, const char *chave) {
    int tamanho;
    char *conteudo = encontrar_bloco(bloco, chave, &tamanho);

    if (conteudo == NULL) {
        return false;
    }
    lista.quantidade = 0;
    for (int i = 0; i < tamanho; i++) {
        if (conteudo[i] == '"' && !guardar_texto(conteudo, &i)) {       //guarda texto
            return false;
        }
    }
    return true;
}

static int indice_estado(const Automato *a, const char *nome) {
    for (int i = 0; i < a->qtd_estados; i++) {
        if (strcmp(a->nomes[i], nome) == 0) {
            return i;
        }
    }
    return -1;
}

static bool carregar_alfabeto(char *bloco, Automato *a) {           //lê lista de simbolo
    if (!ler_lista(bloco, "alfabeto")) {    //ler_lista e guardar_texto pega texto dentro das aspas.
        return false;
    }
    if (lista.quantidade < 1 || lista.quantidade > MAX_SIMBOLOS) {              //um caracter de cada , sem repetir, sem &(lambda)
        printf("Erro: o alfabeto deve ter de 1 a %d simbolos.\n", MAX_SIMBOLOS);
        return false;
    }
    for (int i = 0; i < lista.quantidade; i++) {
        char simbolo = lista.itens[i][0];

        if (strlen(lista.itens[i]) != 1 || simbolo == '&') {
            printf("Erro: simbolo '%s' invalido no alfabeto.\n", lista.itens[i]);
            return false;
        }
        if (indice_simbolo(a, simbolo) != -1) {
            printf("Erro: simbolo '%c' repetido no alfabeto.\n", simbolo);
            return false;
        }
        a->alfabeto[a->qtd_simbolos] = simbolo;
        a->qtd_simbolos++;
    }
    return true;
}

static bool carregar_estados(char *bloco, Automato *a) {        //guarda nome dos estados
    if (!ler_lista(bloco, "estados")) {
        return false;
    }
    if (lista.quantidade < 1 || lista.quantidade > MAX_ESTADOS) {               //posição na lista vira indice... 0,1...
        printf("Erro: o automato deve ter de 1 a %d estados.\n", MAX_ESTADOS);
        return false;
    }
    for (int i = 0; i < lista.quantidade; i++) {
        if (indice_estado(a, lista.itens[i]) != -1) {
            printf("Erro: estado '%s' repetido.\n", lista.itens[i]);
            return false;
        }
        strcpy(a->nomes[i], lista.itens[i]);
        a->qtd_estados++;
    }
    return true;
}

static bool carregar_conjunto(char *bloco, const char *chave, Automato *a,      //Lê a lista de estados e marca no vetor, guardar estado finais
                              bool *marcados, int minimo) {
    if (!ler_lista(bloco, chave)) {
        return false;
    }
    if (lista.quantidade < minimo) {
        printf("Erro: '%s' precisa ter pelo menos %d estado(s).\n", chave, minimo);
        return false;
    }
    for (int i = 0; i < lista.quantidade; i++) {
        int estado = indice_estado(a, lista.itens[i]);

        if (estado == -1) {
            printf("Erro: estado '%s' (em '%s') nao foi declarado.\n", lista.itens[i], chave);
            return false;
        }
        marcados[estado] = true;
    }
    return true;
}

static bool carregar_transicoes(char *bloco, Automato *a) {         //[origem][simbolo][destino]
    if (!ler_lista(bloco, "transicoes")) {
        return false;
    }
    if (lista.quantidade % 3 != 0) {
        printf("Erro: cada transicao deve ter origem, destino e simbolo.\n");
        return false;
    }
    //nomes de origem simbolo e destino em indices e marco a matriz
    for (int i = 0; i < lista.quantidade; i += 3) {
        int origem = indice_estado(a, lista.itens[i]);
        int destino = indice_estado(a, lista.itens[i + 1]);
        const char *simbolo = lista.itens[i + 2];

        if (origem == -1 || destino == -1) {
            printf("Erro: transicao com estado nao declarado (%s, %s, %s).\n",
                   lista.itens[i], lista.itens[i + 1], simbolo);
            return false;
        }
        //se for & vai para a matriz lambda, se for simbolo do alfabeto vai para a matriz transicao, se for outro simbolo da erro
        if (strcmp(simbolo, "&") == 0) {
            a->transicao_lambda[origem][destino] = true;
            continue;
        }
        int posicao = strlen(simbolo) == 1 ? indice_simbolo(a, simbolo[0]) : -1;
        if (posicao == -1) {
            printf("Erro: simbolo '%s' nao pertence ao alfabeto.\n", simbolo);
            return false;
        }
        a->transicao[origem][posicao][destino] = true;
    }
    return true;
}

static bool carregar_iniciais(char *bloco, Automato *a) {
    if (strstr(bloco, "\"estados-iniciais\"") != NULL) {
        return carregar_conjunto(bloco, "estados-iniciais", a, a->eh_inicial, 1);
    }

    char *pos = strstr(bloco, "\"estado-inicial\"");
    if (pos == NULL) {
        printf("Erro: chave 'estados-iniciais' ou 'estado-inicial' nao encontrada.\n");
        return false;
    }

    pos += strlen("\"estado-inicial\"");
    while (*pos == ' ' || *pos == '\t' || *pos == '\r' || *pos == '\n' || *pos == ':') {
        pos++;
    }

    if (*pos == '[') {
        return carregar_conjunto(bloco, "estado-inicial", a, a->eh_inicial, 1);
    }
    if (*pos == '"') {
        int indice = 0;
        lista.quantidade = 0;
        if (!guardar_texto(pos, &indice)) {
            return false;
        }
        int estado = indice_estado(a, lista.itens[0]);
        if (estado == -1) {
            printf("Erro: estado '%s' (em 'estado-inicial') nao foi declarado.\n", lista.itens[0]);
            return false;
        }
        a->eh_inicial[estado] = true;
        return true;
    }

    printf("Erro: formato invalido em 'estado-inicial'.\n");
    return false;
}

static void carregar_descricao(const char *bloco, Automato *a) {
    const char *pos = strstr(bloco, "\"descricao\"");
    int i = 0;

    if (pos == NULL) {
        return;
    }
    pos += strlen("\"descricao\"");
    while (*pos == ' ' || *pos == '\t' || *pos == '\r' || *pos == '\n' || *pos == ':') {
        pos++;
    }
    if (*pos != '"') {
        return;
    }
    pos++;
    while (pos[i] != '"' && pos[i] != '\0' && i < TAMANHO_DESCRICAO - 1) {
        a->descricao[i] = pos[i];
        i++;
    }
    a->descricao[i] = '\0';
}

bool carregar_automato_json(const char *caminho, const char *nome_automato, Automato *a) {          //em ordem
    int tamanho;
    char *bloco;

    if (!ler_arquivo(caminho)) {        //1°
        return false;
    }
    bloco = encontrar_bloco(texto, nome_automato, &tamanho);        //2°
    if (bloco == NULL) {
        return false;
    }
    bloco[tamanho] = '\0';

    inicializar_automato(a);
    carregar_descricao(bloco, a);           //3° (ligadas por && se uma falhar, nao carrega as outras)
    return carregar_alfabeto(bloco, a)
        && carregar_estados(bloco, a)
        && carregar_iniciais(bloco, a)
        && carregar_conjunto(bloco, "estados-finais", a, a->eh_final, 0)
        && carregar_transicoes(bloco, a);
}

static void obter_nome_estado(const Automato *a, int estado, char destino[]) {
    if (a->nomes[estado][0] == '\0') {
        sprintf(destino, "q%d", estado);
    } else {
        strcpy(destino, a->nomes[estado]);
    }
}

static void escrever_conjunto_json(FILE *arquivo, const Automato *a, const bool *marcados) {
    bool primeiro = true;
    char nome[TAMANHO_NOME];

    fprintf(arquivo, "[");
    for (int i = 0; i < a->qtd_estados; i++) {
        if (marcados[i]) {
            obter_nome_estado(a, i, nome);
            fprintf(arquivo, "%s\"%s\"", primeiro ? "" : ", ", nome);
            primeiro = false;
        }
    }
    fprintf(arquivo, "]");
}

static void escrever_transicoes_json(FILE *arquivo, const Automato *a) {
    bool primeira = true;
    char origem[TAMANHO_NOME];
    char destino[TAMANHO_NOME];

    fprintf(arquivo, "    \"transicoes\": [");
    for (int i = 0; i < a->qtd_estados; i++) {
        obter_nome_estado(a, i, origem);
        for (int s = 0; s < a->qtd_simbolos; s++) {
            for (int j = 0; j < a->qtd_estados; j++) {
                if (a->transicao[i][s][j]) {
                    obter_nome_estado(a, j, destino);
                    fprintf(arquivo, "%s\n      [\"%s\", \"%s\", \"%c\"]",
                            primeira ? "" : ",", origem, destino, a->alfabeto[s]);
                    primeira = false;
                }
            }
        }
        for (int j = 0; j < a->qtd_estados; j++) {
            if (a->transicao_lambda[i][j]) {
                obter_nome_estado(a, j, destino);
                fprintf(arquivo, "%s\n      [\"%s\", \"%s\", \"&\"]",
                        primeira ? "" : ",", origem, destino);
                primeira = false;
            }
        }
    }
    if (!primeira) {
        fprintf(arquivo, "\n    ");
    }
    fprintf(arquivo, "]\n");
}

bool salvar_automato_json(const char *caminho, const char *nome_automato, const Automato *a) {
    FILE *arquivo = fopen(caminho, "w");
    char nome[TAMANHO_NOME];

    if (arquivo == NULL) {
        printf("Erro: nao foi possivel criar '%s'.\n", caminho);
        return false;
    }

    fprintf(arquivo, "{\n  \"%s\": {\n", nome_automato);

    if (a->descricao[0] != '\0') {
        fprintf(arquivo, "    \"descricao\": \"%s\",\n", a->descricao);
    }

    fprintf(arquivo, "    \"alfabeto\": [");
    for (int i = 0; i < a->qtd_simbolos; i++) {
        fprintf(arquivo, "%s\"%c\"", i > 0 ? ", " : "", a->alfabeto[i]);
    }
    fprintf(arquivo, "],\n");

    fprintf(arquivo, "    \"estados\": [");
    for (int i = 0; i < a->qtd_estados; i++) {
        obter_nome_estado(a, i, nome);
        fprintf(arquivo, "%s\"%s\"", i > 0 ? ", " : "", nome);
    }
    fprintf(arquivo, "],\n");

    fprintf(arquivo, "    \"estados-iniciais\": ");
    escrever_conjunto_json(arquivo, a, a->eh_inicial);
    fprintf(arquivo, ",\n");

    fprintf(arquivo, "    \"estados-finais\": ");
    escrever_conjunto_json(arquivo, a, a->eh_final);
    fprintf(arquivo, ",\n");

    escrever_transicoes_json(arquivo, a);

    fprintf(arquivo, "  }\n}\n");
    fclose(arquivo);
    return true;
}