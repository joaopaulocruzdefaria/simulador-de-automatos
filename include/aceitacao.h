#ifndef ACEITACAO_H
#define ACEITACAO_H

#include <stdbool.h>
#include "automato.h"

bool testar_palavra(const Automato *a, const char *palavra);
bool testar_palavras_arquivo(const Automato *a, const char *caminho);

#endif