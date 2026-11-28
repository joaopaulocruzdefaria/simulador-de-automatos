# Simulador de Autômatos Finitos (LFA)

Trabalho prático da disciplina de **Linguagens Formais e Autômatos (LFA)** implementado em **C puro (C99)**.

## Regras do Projeto
- **100% em C puro** (`<stdio.h>`, `<stdlib.h>`, `<string.h>`, `<stdbool.h>`).
- **100% em Português (PT-BR)** (nomes de structs, funções, variáveis e arquivos).
- **Foco Didático:** código simples, direto, usando matrizes estáticas e sem comentários desnecessários, pensado para que cada integrante consiga explicar linha a linha para o professor.

---

## Como Compilar e Executar

Com `make`:
```bash
make            # compila e executa o simulador
make compilar   # apenas compila o executavel
make limpar     # remove executaveis e arquivos objeto
```

Ou diretamente com `gcc`:
```bash
gcc -Wall -Wextra -std=c99 -Iinclude src/*.c -o simulador
./simulador
```

### Exemplos Prontos (`exemplos/entrada.json` e `exemplos/palavras.txt`)
- **`afn`:** AFN sobre `{a, b}` que aceita palavras contendo `"aa"` (ótimo para testar **Opção 6: AFN $\to$ AFD**).
- **`automato 1` e `automato 3`:** AFN-$\lambda$ com transições vazias `&` (ótimos para testar **Opção 4: AFN-$\lambda \to$ AFN**).
- **`automato 2`:** AFN com múltiplos estados iniciais `Q0` e `Q1` (ótimo para testar **Opção 3: Múltiplos iniciais $\to$ AFN-$\lambda$**).
- **`afd 1` e `afd 2`:** AFDs sobre `{a, b}` (ótimos para testar **Opções 8 a 11: União, Interseção, Subtração e Complemento**).
- **`afd 3`:** AFD com 5 estados contendo estados equivalentes (`q1`, `q2`) e estado inalcançável (`q4`) (ótimo para testar **Opção 7: Minimização de AFD**, reduzindo para 3 estados).
- **`exemplos/palavras.txt`:** lista de palavras (incluindo `&` para palavra vazia) para teste em lote na **Opção 5**.

---

## Divisão da Equipe e Checklist de Desenvolvimento

Consulte [`REQUISITOS.md`](REQUISITOS.md) para o passo a passo detalhado de cada algoritmo e [`AGENTS.md`](AGENTS.md) para os padrões de código.

### 1. Otávio — Base + Req. 1 e Req. 4 (`automato.h`, `automato.c`, `conversao_lambda.c`, `aceitacao.c`, `json_automato.c`, `main.c`)
- [x] Definir `struct Automato` em `automato.h`
- [x] Implementar leitura (JSON e teclado) e impressão de autômatos no terminal
- [x] **Req. 1 (Ida):** Converter AFN com múltiplos estados iniciais para AFN-$\lambda$
- [x] **Req. 1 (Volta):** Converter AFN-$\lambda$ para AFN (usando fecho-$\lambda$)
- [x] **Req. 4:** Implementar teste de aceitação de palavras (terminal e arquivo `.txt`)
- [x] Criar menu principal integrando os módulos em `main.c`

### 2. Pedro Galvão — Req. 2 (`conversao_afd.c`)
- [x] Representar subconjuntos de estados e função de busca/criação de subconjunto
- [x] **Req. 2:** Implementar conversão de AFN para AFD (Construção de Subconjuntos)
- [x] Mapear estados iniciais e finais dos subconjuntos gerados

### 3. Bernardo — Req. 3 (`minimizacao.c`)
- [x] Remover estados inalcançáveis a partir do estado inicial
- [x] Construir e propagar a tabela de pares distinguíveis (Myhill-Nerode)
- [x] **Req. 3:** Fundir estados equivalentes gerando o AFD mínimo

### 4. João Paulo — Req. 5, 6, 7 e 8 (`operacoes_afd.c`)
- [x] Implementar `completar_afd` (estado poço/erro para transições indefinidas)
- [x] **Req. 8:** Implementar Complemento de 1 AFD
- [x] Implementar Produto Cartesiano de 2 AFDs
- [x] **Req. 5:** Implementar União de 2 AFDs ($L_1 \cup L_2$)
- [x] **Req. 6:** Implementar Interseção de 2 AFDs ($L_1 \cap L_2$)
- [x] **Req. 7:** Implementar Subtração de 2 AFDs ($L_1 - L_2$)
