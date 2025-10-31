#include <stdio.h>      // entrada e saída padrão (printf, scanf, fopen, etc)
#include <stdlib.h>     // funções utilitárias (system, malloc, etc)
#include <string.h>     // manipulação de strings (strcpy, strtok, etc)
#include <locale.h>     // suporte a acentuação (setlocale)
#include <ctype.h>      // funções para caracteres (isspace, toupper)
#include <wchar.h>      // manipulação de wide-char (para UTF-8)
#include <wctype.h>     // funções para caracteres largos (towupper)

/*
Servem para definir tamanhos máximos de buffers:

MAX_LINE: tamanho máximo de uma linha lida do arquivo.

MAX_NOME, MAX_RA, MAX_TURMA: limites para os campos do aluno.
*/
#define MAX_LINE 256
#define MAX_NOME 51
#define MAX_RA 10
#define MAX_TURMA 10

/*
Estrutura de dados principal
Guarda os dados de cada aluno lido do .csv.
*/
typedef struct {
    char nome[MAX_NOME];
    char ra[MAX_RA];
    char turma[MAX_TURMA];
    char nota1[20];
    char nota2[20];
    char media[20];
} Aluno;

/* 
remove espaços em branco no início e fim de uma string
Usada por: safe_strcpy()
Não usada diretamente em outras partes.
*/
void trim(char *s) {
    char *start = s;
    while (*start && isspace((unsigned char)*start)) start++;               // pula espaços iniciais
    if (start != s) memmove(s, start, strlen(start) + 1);                   // move string para o início
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) s[--len] = '\0';  // corta espaços finais  
}

/* 
Função toLowerUTF8(const char *src, char *dst, size_t dst_sz)

Converte string UTF-8 para minúsculas (preservando acentos)
Trabalha com wide chars (wchar_t) para lidar corretamente com UTF-8.

Usada em:

buscaAlunoPorNome() → converte nome do aluno e nome buscado.

menuRelatorio() → converte o termo digitado pelo usuário.
*/
void toLowerUTF8(const char *src, char *dst, size_t dst_sz) {
    if (!src || !dst || dst_sz == 0) return;

    wchar_t wbuf[256];
    mbstate_t st;
    memset(&st, 0, sizeof(st));
    const char *p = src;

    size_t wlen = mbsrtowcs(wbuf, &p, sizeof(wbuf) / sizeof(wchar_t) - 1, &st);
    if (wlen == (size_t)-1) {
        size_t i;
        for (i = 0; i < dst_sz - 1 && src[i]; ++i)
            dst[i] = (char)tolower((unsigned char)src[i]);
        dst[i] = '\0';
        return;
    }

    for (size_t i = 0; i < wlen; ++i) wbuf[i] = towlower(wbuf[i]);
    wbuf[wlen] = L'\0';

    size_t res = wcstombs(dst, wbuf, dst_sz);
    if (res == (size_t)-1) {
        size_t i;
        for (i = 0; i < dst_sz - 1 && src[i]; ++i)
            dst[i] = (char)tolower((unsigned char)src[i]);
        dst[i] = '\0';
    }
}

/* 
Faz uma cópia segura de string, evitando estouro de buffer e removendo espaços extras.

Usada em:

geraRelatorio()

buscaAlunoPorNome()
*/
void safe_strcpy(char *dest, const char *src, size_t dest_sz) {
    if (!dest || !src || dest_sz == 0) return;
    strncpy(dest, src, dest_sz - 1);
    dest[dest_sz - 1] = '\0';
    trim(dest);
}


/* 
Abre o arquivo CSV e imprime todos os alunos.

Etapas:

Abre o arquivo (fopen).
Lê linha por linha (ignorando o cabeçalho).
Divide cada linha com strtok(linha, ";").
Armazena em um Aluno aluno.
Imprime os dados formatados. 
*/
void geraRelatorio(const char *nomeArquivo) {
    FILE *arquivo = fopen(nomeArquivo, "r");
    if (!arquivo) {
        printf("Erro ao abrir o arquivo '%s'.\n", nomeArquivo);
        return;
    }

    char linha[MAX_LINE];
    char *token;

    /* pula cabeçalho (se houver) */
    if (fgets(linha, sizeof(linha), arquivo) == NULL) {
        fclose(arquivo);
        return;
    }

    while (fgets(linha, sizeof(linha), arquivo) != NULL) {
        linha[strcspn(linha, "\n")] = '\0';

        Aluno aluno = {{0}};
        token = strtok(linha, ";"); if (token) safe_strcpy(aluno.nome, token, sizeof(aluno.nome));
        token = strtok(NULL, ";"); if (token) safe_strcpy(aluno.ra, token, sizeof(aluno.ra));
        token = strtok(NULL, ";"); if (token) safe_strcpy(aluno.turma, token, sizeof(aluno.turma));
        token = strtok(NULL, ";"); if (token) safe_strcpy(aluno.nota1, token, sizeof(aluno.nota1));
        token = strtok(NULL, ";"); if (token) safe_strcpy(aluno.nota2, token, sizeof(aluno.nota2));
        token = strtok(NULL, ";"); if (token) safe_strcpy(aluno.media, token, sizeof(aluno.media));

        printf("| %-60s| %-8s| %-8s| %-8s| %-8s| %-8s|\n",
               aluno.nome, aluno.ra, aluno.turma, aluno.nota1, aluno.nota2, aluno.media);
        printf("----------------------------------------------------------------------------------------------------------------\n");
    }

    fclose(arquivo);
}


/* 
Lê o arquivo e procura alunos cujo nome corresponde (ou contém) o nome buscado.

Parâmetros:

nomeArquivo: nome do arquivo CSV.
nomeBuscaLower: nome buscado em maiúsculas.
tipoBusca:
4 → busca parcial (usa strstr para procurar substring)
5 → busca exata (usa strcmp)

Processo:
Abre o arquivo.
Pula o cabeçalho.
Converte nome do aluno para minúscula (toLowerUTF8).
Compara com o nome buscado.
Imprime resultado se houver coincidência.

Variáveis locais:
linha → buffer de leitura.
token → recebe cada campo separado por ;.
encontrado → flag para indicar se achou resultado.
nomeAlunoLower → nome do aluno convertido em minúscula. 
*/
void buscaAlunoPorNome(const char *nomeArquivo, const char *nomeBuscaLower, int tipoBusca) {
    FILE *arquivo = fopen(nomeArquivo, "r");
    if (!arquivo) {
        printf("Erro ao abrir o arquivo '%s'.\n", nomeArquivo);
        return;
    }

    char linha[MAX_LINE];
    char *token;
    int encontrado = 0;
    char nomeAlunoLower[128];

    fgets(linha, sizeof(linha), arquivo); // pula cabeçalho

    printf("|%-60s| %-8s| %-8s| %-8s| %-8s| %-8s|\n", "                       NOME DO ALUNO", "RA", "TURMA", "NOTA 1", "NOTA 2", "MEDIA");
    printf("----------------------------------------------------------------------------------------------------------------\n");


    while (fgets(linha, sizeof(linha), arquivo) != NULL) {
        linha[strcspn(linha, "\n")] = '\0';

        Aluno aluno = {{0}};
        token = strtok(linha, ";"); if (token) safe_strcpy(aluno.nome, token, sizeof(aluno.nome));
        token = strtok(NULL, ";"); if (token) safe_strcpy(aluno.ra, token, sizeof(aluno.ra));
        token = strtok(NULL, ";"); if (token) safe_strcpy(aluno.turma, token, sizeof(aluno.turma));
        token = strtok(NULL, ";"); if (token) safe_strcpy(aluno.nota1, token, sizeof(aluno.nota1));
        token = strtok(NULL, ";"); if (token) safe_strcpy(aluno.nota2, token, sizeof(aluno.nota2));
        token = strtok(NULL, ";"); if (token) safe_strcpy(aluno.media, token, sizeof(aluno.media));

        toLowerUTF8(aluno.nome, nomeAlunoLower, sizeof(nomeAlunoLower));

        if ((tipoBusca == 4 && strstr(nomeAlunoLower, nomeBuscaLower)) ||
            (tipoBusca == 5 && strcmp(nomeAlunoLower, nomeBuscaLower) == 0)) {
               
            printf("| %-60s| %-8s| %-8s| %-8s| %-8s| %-8s|\n",
                   aluno.nome, aluno.ra, aluno.turma, aluno.nota1, aluno.nota2, aluno.media);
            encontrado = 1;
            printf("----------------------------------------------------------------------------------------------------------------\n");
        }
    }

    if (!encontrado) {
        printf("\nNenhum aluno encontrado com o nome ou parte do nome '%s'.\n\n", nomeBuscaLower);
        printf("----------------------------------------------------------------------------------------------------------------\n");
    }

    fclose(arquivo);
}

/* 
Controla o menu principal de relatórios e buscas.

Variáveis:
escolhaRelatorio: opção digitada.
sairRelatorio: controla repetição dos submenus.
nomeBusca, nomeBuscaLower: para busca de alunos.

Casos do menu:
Gera relatório da disciplina “Pensamento Lógico Computacional”.
Gera relatório de “Programação em Python”.
Gera relatório de “Segurança Digital”.
Busca parcial por nome em todos os arquivos.
Busca exata por nome.
Volta ao menu principal.

Cada opção limpa a tela (system("cls")), imprime cabeçalho e chama a função adequada (geraRelatorio ou buscaAlunoPorNome). 
*/
int menuRelatorio() {
    int escolhaRelatorio = 0;
    int sairRelatorio = 0;
    char nomeBusca[128], nomeBuscaLower[128];

    do {
        system("cls");
        printf("=== MENU RELATÓRIO ===\n\n");
        printf("1 - Pensamento Lógico Computacional\n");
        printf("2 - Programação em Python\n");
        printf("3 - Segurança Digital\n");
        printf("4 - Busca por nome (parcial)\n");
        printf("5 - Busca por nome (exata)\n");
        printf("6 - Voltar\n");
        printf("Escolha uma opção: ");
        scanf("%d", &escolhaRelatorio);

        switch (escolhaRelatorio) {
            case 1:
                system("cls");
                do {
                    printf("Relatório: Pensamento Lógico Computacional\n\n");
                    printf("----------------------------------------------------------------------------------------------------------------\n");
                    printf("|%-60s| %-8s| %-8s| %-8s| %-8s| %-8s|\n", "                       NOME DO ALUNO", "RA", "TURMA", "NOTA 1", "NOTA 2", "MEDIA");
                    printf("----------------------------------------------------------------------------------------------------------------\n");
                    geraRelatorio("Pensamento lógico computacional.csv");
                    printf("\nDigite 1 para sair: ");
                    scanf("%d", &sairRelatorio);
                } while (sairRelatorio != 1);
                break;
            case 2:
                system("cls");
                do {
                    printf("Relatório: Programação em Python\n\n");
                    printf("----------------------------------------------------------------------------------------------------------------\n");
                    printf("|%-60s| %-8s| %-8s| %-8s| %-8s| %-8s|\n", "                       NOME DO ALUNO", "RA", "TURMA", "NOTA 1", "NOTA 2", "MEDIA");
                    printf("----------------------------------------------------------------------------------------------------------------\n");
                    geraRelatorio("Programação em python.csv");
                    printf("\nDigite 1 para sair: ");
                    scanf("%d", &sairRelatorio);
                } while (sairRelatorio != 1);
                break;
            case 3:
                system("cls");
                do {
                    printf("Relatório: Segurança Digital\n\n");
                    printf("----------------------------------------------------------------------------------------------------------------\n");
                    printf("|%-60s| %-8s| %-8s| %-8s| %-8s| %-8s|\n", "                       NOME DO ALUNO", "RA", "TURMA", "NOTA 1", "NOTA 2", "MEDIA");
                    printf("----------------------------------------------------------------------------------------------------------------\n");
                    geraRelatorio("Segurança digital.csv");
                    printf("\nDigite 1 para sair: ");
                    scanf("%d", &sairRelatorio);
                } while (sairRelatorio != 1);
                break;
            case 4:
                system("cls");
                do {
                    printf("Digite o nome (parcial): ");
                    while (getchar() != '\n'); // limpa buffer
                    fgets(nomeBusca, sizeof(nomeBusca), stdin);
                    nomeBusca[strcspn(nomeBusca, "\n")] = '\0';
                    trim(nomeBusca);

                    toLowerUTF8(nomeBusca, nomeBuscaLower, sizeof(nomeBuscaLower));

                    printf("\n--- Resultados em Pensamento Lógico Computacional ---\n");
                    printf("----------------------------------------------------------------------------------------------------------------\n");
                    buscaAlunoPorNome("Pensamento lógico computacional.csv", nomeBuscaLower, escolhaRelatorio);

                    printf("\n\n--- Resultados em Programação em Python ---\n");
                    printf("----------------------------------------------------------------------------------------------------------------\n");
                    buscaAlunoPorNome("Programação em python.csv", nomeBuscaLower, escolhaRelatorio);

                    printf("\n\n--- Resultados em Segurança Digital ---\n");
                    printf("----------------------------------------------------------------------------------------------------------------\n");
                    buscaAlunoPorNome("Segurança digital.csv", nomeBuscaLower, escolhaRelatorio);

                    printf("\nDigite 1 para sair da busca: ");
                    scanf("%d", &sairRelatorio);
                } while (sairRelatorio != 1);
                break;
            case 5:
                system("cls");
                do {
                    printf("Digite o nome (completo): ");
                    while (getchar() != '\n'); // limpa buffer
                    fgets(nomeBusca, sizeof(nomeBusca), stdin);
                    nomeBusca[strcspn(nomeBusca, "\n")] = '\0';
                    trim(nomeBusca);

                    toLowerUTF8(nomeBusca, nomeBuscaLower, sizeof(nomeBuscaLower));
                    printf("\n--- Resultados em Pensamento Lógico Computacional ---\n");
                    printf("----------------------------------------------------------------------------------------------------------------\n");
                    buscaAlunoPorNome("Pensamento lógico computacional.csv", nomeBuscaLower, escolhaRelatorio);

                    printf("\n\n--- Resultados em Programação em Python ---\n");
                    printf("----------------------------------------------------------------------------------------------------------------\n");
                    buscaAlunoPorNome("Programação em python.csv", nomeBuscaLower, escolhaRelatorio);

                    printf("\n\n--- Resultados em Segurança Digital ---\n");
                    printf("----------------------------------------------------------------------------------------------------------------\n");
                    buscaAlunoPorNome("Segurança digital.csv", nomeBuscaLower, escolhaRelatorio);

                    printf("\nDigite 1 para sair da busca: ");
                    scanf("%d", &sairRelatorio);
                } while (sairRelatorio != 1);
                break;
            case 6:
                printf("Voltando ao menu principal...\n");
                break;
            default:
                printf("Opção inválida!\n");
                break;
        }
    } while (escolhaRelatorio != 6);

    return escolhaRelatorio;
}


/*
Mostra instruções básicas do sistema.
Serve para exibir texto e voltar ao menu principal.
*/
int menuAjuda() {
    int voltar;
    system("cls");
    printf("=== AJUDA DO SISTEMA ===\n\n");
    printf("1. No menu RELATÓRIO, você pode gerar relatórios por disciplina.\n");
    printf("2. As opções de BUSCA permitem localizar alunos por nome.\n");
    printf("3. O sistema ignora maiúsculas/minúsculas, mas mantém acentos.\n");
    printf("\nDigite 1 para voltar: ");
    scanf("%d", &voltar);
    return voltar;
}


/*
Mostra o menu inicial:

De acordo com a escolha, chama:
menuRelatorio()
menuAjuda()
Encerra o programa.
*/
int menuPrincipal() {
    int escolha = 0;
    do {
        system("cls");
        printf("=== MENU PRINCIPAL ===\n");
        printf("1 - Relatórios\n");
        printf("2 - Ajuda\n");
        printf("3 - Sair\n");
        printf("Escolha uma opção: ");
        scanf("%d", &escolha);

        switch (escolha) {
            case 1: menuRelatorio(); break;
            case 2: menuAjuda(); break;
            case 3: printf("Saindo do sistema...\n"); break;
            default: printf("Opção inválida.\n"); break;
        }
    } while (escolha != 3);
    return escolha;
}


/*
Define o locale para português (para acentuação e minúsculas corretas).
Inicia o programa chamando menuPrincipal().
*/
int main() {
    if (!setlocale(LC_ALL, "pt_BR.UTF-8")) {
        if (!setlocale(LC_ALL, "Portuguese_Brazil.1252")) {
            setlocale(LC_ALL, "");
        }
    }

    menuPrincipal();
    return 0;
}
