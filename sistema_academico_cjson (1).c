/*
  sistema_academico_cjson.c
  Sistema acadêmico com persistência em JSON usando cJSON.

  Requer: cJSON (cJSON.h + cJSON.c)
  Compile (exemplo com GCC):
    gcc sistema_academico_cjson.c cJSON.c -o sistema_academico -std=c99

  (Se usar MSVC/Visual Studio, adicione cJSON.c ao projeto.)
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <locale.h>
#include "cJSON.h"   // certifique-se de ter cJSON.h disponível

#define MAX_CURSOS 10
#define MAX_PROFESSORES 10
#define MAX_ALUNOS 50
#define MAX_CONTEUDOS 20

typedef struct {
    char titulo[100];
    char descricao[500];
} Conteudo;

typedef struct {
    char nome[100];
    int id;
    float nota;
    int faltas;
} Aluno;

typedef struct {
    char nome[100];
    int id;
    Conteudo conteudos[MAX_CONTEUDOS];
    int totalConteudos;
} Professor;

typedef struct {
    char nome[100];
    int id;
    Professor professor;
    Aluno alunos[MAX_ALUNOS];
    int totalAlunos;
} Curso;

/* Dados em memória */
Curso cursos[MAX_CURSOS];
int totalCursos = 0;

/* Nome do arquivo JSON */
const char *DATA_FILE = "data.json";

/* ========== Funções de persistência ========== */

/* Salva todos os dados em data.json */
void salvarDados() {
    cJSON *root = cJSON_CreateArray();

    for (int i = 0; i < totalCursos; ++i) {
        Curso *c = &cursos[i];
        cJSON *cjCurso = cJSON_CreateObject();
        cJSON_AddStringToObject(cjCurso, "nome", c->nome);
        cJSON_AddNumberToObject(cjCurso, "id", c->id);

        /* Professor */
        cJSON *cjProf = cJSON_CreateObject();
        cJSON_AddStringToObject(cjProf, "nome", c->professor.nome);
        cJSON_AddNumberToObject(cjProf, "id", c->professor.id);
        cJSON_AddNumberToObject(cjProf, "totalConteudos", c->professor.totalConteudos);

        /* Conteúdos do professor */
        cJSON *cjConteudos = cJSON_CreateArray();
        for (int k = 0; k < c->professor.totalConteudos; ++k) {
            cJSON *cjCont = cJSON_CreateObject();
            cJSON_AddStringToObject(cjCont, "titulo", c->professor.conteudos[k].titulo);
            cJSON_AddStringToObject(cjCont, "descricao", c->professor.conteudos[k].descricao);
            cJSON_AddItemToArray(cjConteudos, cjCont);
        }
        cJSON_AddItemToObject(cjProf, "conteudos", cjConteudos);
        cJSON_AddItemToObject(cjCurso, "professor", cjProf);

        /* Alunos */
        cJSON *cjAlunos = cJSON_CreateArray();
        for (int a = 0; a < c->totalAlunos; ++a) {
            cJSON *cjAl = cJSON_CreateObject();
            cJSON_AddStringToObject(cjAl, "nome", c->alunos[a].nome);
            cJSON_AddNumberToObject(cjAl, "id", c->alunos[a].id);
            cJSON_AddNumberToObject(cjAl, "nota", c->alunos[a].nota);
            cJSON_AddNumberToObject(cjAl, "faltas", c->alunos[a].faltas);
            cJSON_AddItemToArray(cjAlunos, cjAl);
        }
        cJSON_AddItemToObject(cjCurso, "alunos", cjAlunos);

        cJSON_AddItemToArray(root, cjCurso);
    }

    char *text = cJSON_Print(root); // pretty print
    if (text) {
        FILE *f = fopen(DATA_FILE, "w");
        if (f) {
            fprintf(f, "%s\n", text);
            fclose(f);
            printf("[INFO] Dados salvos em '%s'.\n", DATA_FILE);
        } else {
            printf("[ERRO] Não foi possível abrir '%s' para escrita.\n", DATA_FILE);
        }
        free(text);
    } else {
        printf("[ERRO] Falha ao serializar JSON.\n");
    }

    cJSON_Delete(root);
}

/* Carrega dados de data.json (se existir) */
void carregarDados() {
    FILE *f = fopen(DATA_FILE, "r");
    if (!f) {
        printf("[INFO] Arquivo '%s' não encontrado — iniciando com dados vazios.\n", DATA_FILE);
        return;
    }

    /* ler todo o arquivo para memória */
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz <= 0) { fclose(f); return; }

    char *buffer = (char*)malloc((size_t)sz + 1);
    if (!buffer) { fclose(f); return; }
    fread(buffer, 1, (size_t)sz, f);
    buffer[sz] = '\0';
    fclose(f);

    cJSON *root = cJSON_Parse(buffer);
    free(buffer);

    if (!root || !cJSON_IsArray(root)) {
        if (root) cJSON_Delete(root);
        printf("[ERRO] JSON inválido em '%s'.\n", DATA_FILE);
        return;
    }

    int nCursos = cJSON_GetArraySize(root);
    totalCursos = 0;

    for (int i = 0; i < nCursos && i < MAX_CURSOS; ++i) {
        cJSON *cjCurso = cJSON_GetArrayItem(root, i);
        cJSON *cjNome = cJSON_GetObjectItemCaseSensitive(cjCurso, "nome");
        cJSON *cjId = cJSON_GetObjectItemCaseSensitive(cjCurso, "id");

        Curso c;
        memset(&c, 0, sizeof(Curso));
        if (cJSON_IsString(cjNome) && (cjNome->valuestring != NULL)) {
            strncpy(c.nome, cjNome->valuestring, sizeof(c.nome)-1);
        }
        c.id = cJSON_IsNumber(cjId) ? cjId->valuedouble : (i+1);

        /* professor */
        cJSON *cjProf = cJSON_GetObjectItemCaseSensitive(cjCurso, "professor");
        if (cjProf) {
            cJSON *pNome = cJSON_GetObjectItemCaseSensitive(cjProf, "nome");
            cJSON *pId = cJSON_GetObjectItemCaseSensitive(cjProf, "id");
            cJSON *pTotalCont = cJSON_GetObjectItemCaseSensitive(cjProf, "totalConteudos");
            if (cJSON_IsString(pNome) && pNome->valuestring) {
                strncpy(c.professor.nome, pNome->valuestring, sizeof(c.professor.nome)-1);
            }
            c.professor.id = cJSON_IsNumber(pId) ? pId->valuedouble : 0;
            c.professor.totalConteudos = cJSON_IsNumber(pTotalCont) ? (int)pTotalCont->valuedouble : 0;

            cJSON *cjConteudos = cJSON_GetObjectItemCaseSensitive(cjProf, "conteudos");
            if (cjConteudos && cJSON_IsArray(cjConteudos)) {
                int nCont = cJSON_GetArraySize(cjConteudos);
                for (int ci = 0; ci < nCont && ci < MAX_CONTEUDOS; ++ci) {
                    cJSON *cjCont = cJSON_GetArrayItem(cjConteudos, ci);
                    cJSON *t = cJSON_GetObjectItemCaseSensitive(cjCont, "titulo");
                    cJSON *d = cJSON_GetObjectItemCaseSensitive(cjCont, "descricao");
                    if (cJSON_IsString(t) && t->valuestring) strncpy(c.professor.conteudos[ci].titulo, t->valuestring, sizeof(c.professor.conteudos[ci].titulo)-1);
                    if (cJSON_IsString(d) && d->valuestring) strncpy(c.professor.conteudos[ci].descricao, d->valuestring, sizeof(c.professor.conteudos[ci].descricao)-1);
                }
                c.professor.totalConteudos = (nCont < MAX_CONTEUDOS) ? nCont : MAX_CONTEUDOS;
            }
        }

        /* alunos */
        cJSON *cjAlunos = cJSON_GetObjectItemCaseSensitive(cjCurso, "alunos");
        if (cjAlunos && cJSON_IsArray(cjAlunos)) {
            int nAl = cJSON_GetArraySize(cjAlunos);
            for (int ai = 0; ai < nAl && ai < MAX_ALUNOS; ++ai) {
                cJSON *cjAl = cJSON_GetArrayItem(cjAlunos, ai);
                cJSON *anome = cJSON_GetObjectItemCaseSensitive(cjAl, "nome");
                cJSON *aid = cJSON_GetObjectItemCaseSensitive(cjAl, "id");
                cJSON *anota = cJSON_GetObjectItemCaseSensitive(cjAl, "nota");
                cJSON *afaltas = cJSON_GetObjectItemCaseSensitive(cjAl, "faltas");

                Aluno al;
                memset(&al, 0, sizeof(Aluno));
                if (cJSON_IsString(anome) && anome->valuestring) strncpy(al.nome, anome->valuestring, sizeof(al.nome)-1);
                al.id = cJSON_IsNumber(aid) ? aid->valuedouble : (ai+1);
                al.nota = cJSON_IsNumber(anota) ? (float)anota->valuedouble : 0.0f;
                al.faltas = cJSON_IsNumber(afaltas) ? afaltas->valuedouble : 0;

                c.alunos[ai] = al;
            }
            c.totalAlunos = (nAl < MAX_ALUNOS) ? nAl : MAX_ALUNOS;
        } else {
            c.totalAlunos = 0;
        }

        cursos[totalCursos++] = c;
    }

    cJSON_Delete(root);
    printf("[INFO] Dados carregados de '%s'. Cursos carregados: %d\n", DATA_FILE, totalCursos);
}

/* ========== Funções já implementadas (Admin / Professor / Aluno) ========== */

void criarCurso() {
    if (totalCursos >= MAX_CURSOS) { printf("Limite de cursos atingido!\n"); return; }

    Curso novoCurso;
    memset(&novoCurso, 0, sizeof(Curso));
    novoCurso.id = totalCursos + 1;

    printf("Digite o nome do curso: ");
    getchar(); /* consumir \n pendente */
    fgets(novoCurso.nome, sizeof(novoCurso.nome), stdin);
    novoCurso.nome[strcspn(novoCurso.nome, "\n")] = 0;

    novoCurso.totalAlunos = 0;
    novoCurso.professor.id = 0;
    novoCurso.professor.totalConteudos = 0;

    cursos[totalCursos++] = novoCurso;
    printf("Curso '%s' criado com sucesso (ID=%d)!\n", novoCurso.nome, novoCurso.id);

    salvarDados();
}

void cadastrarProfessor() {
    int idCurso;
    printf("Digite o ID do curso: ");
    scanf("%d", &idCurso);

    if (idCurso < 1 || idCurso > totalCursos) { printf("Curso inválido!\n"); return; }

    Professor p;
    memset(&p, 0, sizeof(Professor));
    p.id = idCurso; // associando

    printf("Digite o nome do professor: ");
    getchar();
    fgets(p.nome, sizeof(p.nome), stdin);
    p.nome[strcspn(p.nome, "\n")] = 0;
    p.totalConteudos = 0;

    cursos[idCurso - 1].professor = p;
    printf("Professor '%s' cadastrado no curso '%s'!\n", p.nome, cursos[idCurso - 1].nome);

    salvarDados();
}

void cadastrarAluno() {
    int idCurso;
    printf("Digite o ID do curso: ");
    scanf("%d", &idCurso);

    if (idCurso < 1 || idCurso > totalCursos) { printf("Curso inválido!\n"); return; }

    Curso *curso = &cursos[idCurso - 1];
    if (curso->totalAlunos >= MAX_ALUNOS) { printf("Limite de alunos atingido!\n"); return; }

    Aluno a;
    memset(&a, 0, sizeof(Aluno));
    a.id = curso->totalAlunos + 1;

    printf("Digite o nome do aluno: ");
    getchar();
    fgets(a.nome, sizeof(a.nome), stdin);
    a.nome[strcspn(a.nome, "\n")] = 0;

    a.nota = 0;
    a.faltas = 0;

    curso->alunos[curso->totalAlunos++] = a;
    printf("Aluno '%s' cadastrado no curso '%s' (ID=%d)!\n", a.nome, curso->nome, a.id);

    salvarDados();
}

void revisarNotasEFaltas() {
    for (int i = 0; i < totalCursos; i++) {
        Curso c = cursos[i];
        printf("\nCurso (ID %d): %s\n", c.id, c.nome);
        for (int j = 0; j < c.totalAlunos; j++) {
            printf("  Aluno ID %d - %s | Nota: %.2f | Faltas: %d\n",
                   c.alunos[j].id, c.alunos[j].nome, c.alunos[j].nota, c.alunos[j].faltas);
        }
    }
}

/* Professor */
void adicionarConteudo() {
    int idCurso;
    printf("Digite o ID do curso: ");
    scanf("%d", &idCurso);
    if (idCurso < 1 || idCurso > totalCursos) { printf("Curso inválido!\n"); return; }

    Curso *curso = &cursos[idCurso - 1];
    if (curso->professor.id == 0 && strlen(curso->professor.nome)==0) {
        printf("Nenhum professor cadastrado nesse curso!\n");
        return;
    }
    if (curso->professor.totalConteudos >= MAX_CONTEUDOS) {
        printf("Limite de conteúdos atingido para este professor!\n");
        return;
    }

    Conteudo conteudo;
    memset(&conteudo, 0, sizeof(Conteudo));
    printf("Digite o título do conteúdo: ");
    getchar();
    fgets(conteudo.titulo, sizeof(conteudo.titulo), stdin);
    conteudo.titulo[strcspn(conteudo.titulo, "\n")] = 0;

    printf("Digite a descrição: ");
    fgets(conteudo.descricao, sizeof(conteudo.descricao), stdin);
    conteudo.descricao[strcspn(conteudo.descricao, "\n")] = 0;

    curso->professor.conteudos[curso->professor.totalConteudos++] = conteudo;
    printf("Conteúdo adicionado com sucesso!\n");

    salvarDados();
}

void adicionarNotasEFaltas() {
    int idCurso;
    printf("Digite o ID do curso: ");
    scanf("%d", &idCurso);
    if (idCurso < 1 || idCurso > totalCursos) { printf("Curso inválido!\n"); return; }

    Curso *curso = &cursos[idCurso - 1];
    printf("Digite o ID do aluno: ");
    int idAluno;
    scanf("%d", &idAluno);
    if (idAluno < 1 || idAluno > curso->totalAlunos) { printf("Aluno inválido!\n"); return; }

    Aluno *aluno = &curso->alunos[idAluno - 1];
    printf("Digite a nota (0-10): ");
    scanf("%f", &aluno->nota);
    printf("Digite o número de faltas: ");
    scanf("%d", &aluno->faltas);

    printf("Dados atualizados com sucesso!\n");
    salvarDados();
}

void gerarGrafico() {
    int idCurso;
    printf("Digite o ID do curso: ");
    scanf("%d", &idCurso);
    if (idCurso < 1 || idCurso > totalCursos) { printf("Curso inválido!\n"); return; }

    Curso curso = cursos[idCurso - 1];
    printf("\n--- Gráfico de Notas e Faltas (%s) ---\n", curso.nome);

    for (int i = 0; i < curso.totalAlunos; i++) {
        printf("%s\nNota: ", curso.alunos[i].nome);
        int barras = (int)curso.alunos[i].nota; // convertendo nota para barras
        for (int n = 0; n < barras; n++) printf("#");
        printf(" (%.1f)\nFaltas: ", curso.alunos[i].nota);
        for (int f = 0; f < curso.alunos[i].faltas; f++) printf("*");
        printf(" (%d)\n\n", curso.alunos[i].faltas);
    }
}

/* Aluno */
void visualizarConteudo() {
    int idCurso;
    printf("Digite o ID do curso: ");
    scanf("%d", &idCurso);
    if (idCurso < 1 || idCurso > totalCursos) { printf("Curso inválido!\n"); return; }

    Curso curso = cursos[idCurso - 1];
    printf("\nConteúdos do curso %s:\n", curso.nome);
    for (int i = 0; i < curso.professor.totalConteudos; i++) {
        printf(" - %s: %s\n", curso.professor.conteudos[i].titulo, curso.professor.conteudos[i].descricao);
    }
}

void visualizarNotasEFaltas() {
    int idCurso, idAluno;
    printf("Digite o ID do curso: ");
    scanf("%d", &idCurso);
    printf("Digite o ID do aluno: ");
    scanf("%d", &idAluno);
    if (idCurso < 1 || idCurso > totalCursos) { printf("Curso inválido!\n"); return; }

    Curso curso = cursos[idCurso - 1];
    if (idAluno < 1 || idAluno > curso.totalAlunos) { printf("Aluno inválido!\n"); return; }

    Aluno aluno = curso.alunos[idAluno - 1];
    printf("Aluno: %s | Nota: %.2f | Faltas: %d\n", aluno.nome, aluno.nota, aluno.faltas);
}

/* Menus */
void menuAdministrador() {
    int opcao;
    do {
        printf("\n--- MENU ADMINISTRADOR ---\n");
        printf("1. Criar curso\n");
        printf("2. Cadastrar professor\n");
        printf("3. Cadastrar aluno\n");
        printf("4. Revisar notas e faltas\n");
        printf("0. Voltar\n");
        printf("Escolha: ");
        scanf("%d", &opcao);
        switch (opcao) {
            case 1: criarCurso(); break;
            case 2: cadastrarProfessor(); break;
            case 3: cadastrarAluno(); break;
            case 4: revisarNotasEFaltas(); break;
            case 0: break;
            default: printf("Opção inválida!\n");
        }
    } while (opcao != 0);
}

void menuProfessor() {
    int opcao;
    do {
        printf("\n--- MENU PROFESSOR ---\n");
        printf("1. Adicionar conteudo\n");
        printf("2. Adicionar notas e faltas\n");
        printf("3. Gerar grafico\n");
        printf("0. Voltar\n");
        printf("Escolha: ");
        scanf("%d", &opcao);
        switch (opcao) {
            case 1: adicionarConteudo(); break;
            case 2: adicionarNotasEFaltas(); break;
            case 3: gerarGrafico(); break;
            case 0: break;
            default: printf("Opcao invalida!\n");
        }
    } while (opcao != 0);
}

void menuAluno() {
    int opcao;
    do {
        printf("\n--- MENU ALUNO ---\n");
        printf("1. Visualizar conteudos\n");
        printf("2. Visualizar notas e faltas\n");
        printf("0. Voltar\n");
        printf("Escolha: ");
        scanf("%d", &opcao);
        switch (opcao) {
            case 1: visualizarConteudo(); break;
            case 2: visualizarNotasEFaltas(); break;
            case 0: break;
            default: printf("Opção invalida!\n");
        }
    } while (opcao != 0);
}

/* main */
int main() {
    
    carregarDados(); /* carrega ao iniciar */
    setlocale(LC_ALL, "pt_BR.UTF-8");
    int opcao;
    do {
        printf("\n===== SISTEMA ACADEMICO =====\n");
        printf("1. Administrador\n");
        printf("2. Professor\n");
        printf("3. Aluno\n");
        printf("0. Sair\n");
        printf("Escolha: ");
        scanf("%d", &opcao);
        switch (opcao) {
            case 1: menuAdministrador(); break;
            case 2: menuProfessor(); break;
            case 3: menuAluno(); break;
            case 0: printf("Saindo...\n"); salvarDados(); break;
            default: printf("Opção invalida!\n");
        }
    } while (opcao != 0);

    return 0;
}
