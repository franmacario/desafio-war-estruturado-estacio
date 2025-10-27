/*
 * =============================================================================
 * Projeto: Jogo War - Nível Aventureiro
 * Descrição: Interatividade com ataque entre territórios (alocação dinâmica,
 *            ponteiros, simulação com dados, modularização e liberação de memória)
 * Autor: [Seu Nome]
 * Data: 2025-10-27
 * =============================================================================
 */

#include <stdio.h>    // Entrada/saída
#include <stdlib.h>   // malloc, calloc, free, rand, srand
#include <string.h>   // strcpy, strlen, strcspn
#include <time.h>     // time para srand

/*
 * Struct Territorio
 * - nome: identificação do território (até 29 chars + '\0')
 * - cor: cor/controle do território (até 9 chars + '\0')
 * - tropas: quantidade de tropas posicionadas
 */
typedef struct {
    char nome[30];
    char cor[10];
    int tropas;
} Territorio;

/* Prototipação das funções (modularização) */
Territorio* alocarMapa(int qtd);
void cadastrarTerritorios(Territorio* mapa, int qtd);
void exibirTerritorios(const Territorio* mapa, int qtd);
int obterIndicePorNome(const Territorio* mapa, int qtd, const char* nomeBuscado);
int escolhaIndice(const Territorio* mapa, int qtd, const char* mensagem);
int podeAtacar(const Territorio* mapa, int idxAtacante, int idxDefensor);
int rolarDado(void);
void atacar(Territorio* atacante, Territorio* defensor);
void liberarMemoria(Territorio* mapa);

/* Limpa newline pendente do buffer de stdin após leituras numéricas */
void limparBufferEntrada(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) { /* descarta */ }
}

/*
 * Aloca dinamicamente o vetor de Territorio.
 * Usa calloc para inicializar a memória com zeros (segurança).
 */
Territorio* alocarMapa(int qtd) {
    Territorio* mapa = (Territorio*) calloc(qtd, sizeof(Territorio));
    if (!mapa) {
        printf("Erro: Nao foi possivel alocar memoria para o mapa.\n");
        exit(EXIT_FAILURE);
    }
    return mapa;
}

/*
 * Cadastra 'qtd' territorios, lendo nome, cor e tropas do usuario.
 * Usa fgets para strings e remove o '\n'.
 */
void cadastrarTerritorios(Territorio* mapa, int qtd) {
    printf("\n=== CADASTRO DE TERRITORIOS (%d) ===\n", qtd);
    for (int i = 0; i < qtd; i++) {
        printf("\n-- Territorio %d --\n", i + 1);

        printf("Nome: ");
        fgets(mapa[i].nome, sizeof(mapa[i].nome), stdin);
        mapa[i].nome[strcspn(mapa[i].nome, "\n")] = '\0';

        printf("Cor do exercito (dono): ");
        fgets(mapa[i].cor, sizeof(mapa[i].cor), stdin);
        mapa[i].cor[strcspn(mapa[i].cor, "\n")] = '\0';

        printf("Quantidade de tropas: ");
        while (scanf("%d", &mapa[i].tropas) != 1 || mapa[i].tropas < 0) {
            printf("Valor invalido. Informe um inteiro >= 0: ");
            limparBufferEntrada();
        }
        limparBufferEntrada(); // limpa \n apos scanf
    }
}

/*
 * Exibe todos os territorios formatados.
 */
void exibirTerritorios(const Territorio* mapa, int qtd) {
    printf("\n=== ESTADO ATUAL DO MAPA ===\n");
    for (int i = 0; i < qtd; i++) {
        printf("[%d] Nome: %s | Cor: %s | Tropas: %d\n",
               i, mapa[i].nome, mapa[i].cor, mapa[i].tropas);
    }
}

/*
 * Busca o indice de um territorio pelo nome. Retorna -1 se nao encontrar.
 */
int obterIndicePorNome(const Territorio* mapa, int qtd, const char* nomeBuscado) {
    for (int i = 0; i < qtd; i++) {
        if (strcmp(mapa[i].nome, nomeBuscado) == 0) {
            return i;
        }
    }
    return -1;
}

/*
 * Permite escolher um indice valido de territorio por numero (0..qtd-1)
 * ou por nome (digitando um texto). Retorna o indice.
 */
int escolhaIndice(const Territorio* mapa, int qtd, const char* mensagem) {
    char entrada[64];
    int idx;

    while (1) {
        printf("%s (digite o indice ou o nome): ", mensagem);
        if (!fgets(entrada, sizeof(entrada), stdin)) {
            printf("Entrada invalida.\n");
            continue;
        }
        entrada[strcspn(entrada, "\n")] = '\0';

        // Tenta interpretar como indice numerico
        char* endptr = NULL;
        long val = strtol(entrada, &endptr, 10);
        if (endptr != entrada && *endptr == '\0') {
            // Usuario digitou um numero
            if (val >= 0 && val < qtd) {
                return (int)val;
            } else {
                printf("Indice fora do intervalo (0 a %d).\n", qtd - 1);
                continue;
            }
        }

        // Caso contrario, interpreta como nome
        idx = obterIndicePorNome(mapa, qtd, entrada);
        if (idx != -1) return idx;

        printf("Territorio nao encontrado. Tente novamente.\n");
    }
}

/*
 * Valida se um ataque e' permitido:
 * - Atacante e defensor devem ser diferentes
 * - Nao pode atacar territorio da mesma cor
 * - Atacante deve ter pelo menos 2 tropas (regra comum: precisa sobrar 1)
 */
int podeAtacar(const Territorio* mapa, int idxAtacante, int idxDefensor) {
    if (idxAtacante == idxDefensor) {
        printf("O atacante e o defensor nao podem ser o mesmo territorio.\n");
        return 0;
    }
    if (strcmp(mapa[idxAtacante].cor, mapa[idxDefensor].cor) == 0) {
        printf("Voce nao pode atacar um territorio da mesma cor (mesmo dono).\n");
        return 0;
    }
    if (mapa[idxAtacante].tropas < 2) {
        printf("Atacante precisa de pelo menos 2 tropas para atacar.\n");
        return 0;
    }
    if (mapa[idxDefensor].tropas <= 0) {
        printf("Territorio defensor nao possui tropas. Ataque nao faz sentido.\n");
        return 0;
    }
    return 1;
}

/*
 * Rola um "dado" de 1 a 6 (simulacao pseudo-aleatoria).
 */
int rolarDado(void) {
    return (rand() % 6) + 1;
}

/*
 * Simula uma rodada de ataque entre dois territorios via ponteiros.
 *
 * Regras desta implementacao simples:
 * - Cada lado rola um dado (1..6).
 * - Se atacante > defensor: atacante vence, defensor perde metade das tropas (arredondando para baixo).
 *   - Se as tropas do defensor chegarem a 0, o atacante conquista o territorio:
 *       * Cor do defensor vira a cor do atacante.
 *       * Metade (arredondada para cima) das tropas do atacante se movem para o territorio conquistado.
 *         (Mantendo pelo menos 1 no territorio original.)
 * - Se defensor >= atacante: atacante falha e perde 1 tropa.
 */
void atacar(Territorio* atacante, Territorio* defensor) {
    printf("\n--- ATAQUE ---\n");
    printf("Atacante: %s (Cor: %s, Tropas: %d)\n", atacante->nome, atacante->cor, atacante->tropas);
    printf("Defensor: %s (Cor: %s, Tropas: %d)\n", defensor->nome, defensor->cor, defensor->tropas);

    int dadoAtacante = rolarDado();
    int dadoDefensor = rolarDado();

    printf("Dado Atacante: %d | Dado Defensor: %d\n", dadoAtacante, dadoDefensor);

    if (dadoAtacante > dadoDefensor) {
        // Atacante venceu a rolagem
        int perdas = defensor->tropas / 2; // metade arredondando para baixo
        if (perdas < 1) perdas = 1;        // pelo menos 1 tropa perdida
        defensor->tropas -= perdas;
        if (defensor->tropas < 0) defensor->tropas = 0;

        printf("Atacante venceu a rodada! Defensor perdeu %d tropas (restam %d).\n", perdas, defensor->tropas);

        // Checa conquista do territorio
        if (defensor->tropas == 0) {
            printf("Territorio %s foi conquistado!\n", defensor->nome);

            // Transfere cor
            strcpy(defensor->cor, atacante->cor);

            // Move metade das tropas do atacante para o novo territorio
            // (garantindo que reste ao menos 1 no atacante)
            int mover = atacante->tropas / 2;
            if (mover < 1) mover = 1;
            if (mover >= atacante->tropas) mover = atacante->tropas - 1; // garante 1 restante
            atacante->tropas -= mover;
            defensor->tropas += mover;

            printf("Movidas %d tropas para o territorio conquistado.\n", mover);
        }
    } else {
        // Defensor venceu ou empatou: atacante perde 1 tropa
        if (atacante->tropas > 1) {
            atacante->tropas -= 1;
            printf("Defensor resistiu! Atacante perdeu 1 tropa (restam %d).\n", atacante->tropas);
        } else {
            // Se so tem 1 tropa, nao pode reduzir abaixo de 1 (mantem 1 no territorio)
            printf("Defensor resistiu! Atacante nao pode perder abaixo de 1 tropa.\n");
        }
    }
}

/*
 * Libera a memoria alocada dinamicamente.
 */
void liberarMemoria(Territorio* mapa) {
    free(mapa);
}

/*
 * Programa principal:
 * - Le a quantidade de territorios
 * - Aloca dinamicamente
 * - Cadastra e exibe
 * - Permite que o usuario realize ataques ate escolher sair
 * - Libera memoria
 */
int main(void) {
    // Inicializa aleatoriedade
    srand((unsigned int)time(NULL));

    printf("=============================================\n");
    printf("   WAR ESTRUTURADO - NIVEL AVENTUREIRO\n");
    printf("   ATAQUE ENTRE TERRITORIOS (C + Ponteiros)\n");
    printf("=============================================\n\n");

    int qtd;
    printf("Informe a quantidade de territorios: ");
    while (scanf("%d", &qtd) != 1 || qtd <= 0) {
        printf("Valor invalido. Informe um inteiro > 0: ");
        limparBufferEntrada();
    }
    limparBufferEntrada();

    Territorio* mapa = alocarMapa(qtd);
    cadastrarTerritorios(mapa, qtd);
    exibirTerritorios(mapa, qtd);

    // Loop de interacao para ataques
    while (1) {
        printf("\nMenu:\n");
        printf(" 1 - Exibir territorios\n");
        printf(" 2 - Realizar ataque\n");
        printf(" 0 - Sair\n");
        printf("Escolha: ");

        int opcao;
        if (scanf("%d", &opcao) != 1) {
            printf("Entrada invalida.\n");
            limparBufferEntrada();
            continue;
        }
        limparBufferEntrada();

        if (opcao == 0) {
            break;
        } else if (opcao == 1) {
            exibirTerritorios(mapa, qtd);
        } else if (opcao == 2) {
            exibirTerritorios(mapa, qtd);

            int idxAtacante = escolhaIndice(mapa, qtd, "Escolha o territorio ATACANTE");
            int idxDefensor  = escolhaIndice(mapa, qtd, "Escolha o territorio DEFENSOR");

            if (!podeAtacar(mapa, idxAtacante, idxDefensor)) {
                continue;
            }

            atacar(&mapa[idxAtacante], &mapa[idxDefensor]);

            // Exibe estado atualizado apos o ataque
            exibirTerritorios(mapa, qtd);
        } else {
            printf("Opcao invalida.\n");
        }
    }

    liberarMemoria(mapa);
    printf("\nRecursos liberados. Encerrando o programa.\n");
    return 0;
}