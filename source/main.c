#pragma GCC diagnostic ignored "-Wmisleading-indentation"
#pragma GCC diagnostic ignored "-Wformat"
#pragma GCC diagnostic ignored "-Wformat-extra-args"
#pragma GCC diagnostic ignored "-Wint-conversion"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wunused-variable"
#include <3ds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

/* Paleta Tomodachi Life (tema V4.2 = V1 corrigida + V2).
 * O console do 3DS so aceita as cores ANSI basicas, entao o tema usa
 * os equivalentes mais proximos: azul-ceu (ciano), rosa (magenta),
 * amarelo-sol (amarelo), verde-folha (verde) e branco-nuvem (branco).
 * Contraste mantido: texto claro sobre fundo escuro do console.
 * O tema visual da V2 sao as imagens top.png (400x240) e bottom.png
 * (320x240) e o icon.png/banner.png da V2; o codigo da V2 nao as
 * carregava na tela (so texto), entao elas vao no pacote como tema
 * e o app continua com a interface de texto nesta versao. Carregar
 * as imagens na tela exigiria citro2d e teste no 3DS: pendente. */
#define COL_RESET  "\x1b[0m"
#define COL_RED    "\x1b[31;1m"
#define COL_GREEN  "\x1b[32;1m"
#define COL_YELLOW "\x1b[33;1m"
#define COL_MAGENTA "\x1b[35;1m"
#define COL_CYAN   "\x1b[36;1m"
#define COL_WHITE  "\x1b[37;1m"
#define COL_GRAY   "\x1b[90m"
#define COL_SKY    COL_CYAN
#define COL_PINK   COL_MAGENTA
#define COL_SUN    COL_YELLOW
#define COL_LEAF   COL_GREEN
#define COL_CLOUD  COL_WHITE
#define MAX_SAVES 20
#define MAX_PATH 512
#define MONEY_MAX_CENTS 99999999
/* Se o valor candidato aparecer mais vezes que isso nos ultimos 128 KB,
 * provavelmente nao e o dinheiro (falso positivo) e a edicao e recusada. */
#define MONEY_MAX_COPIES 10
/* Offsets fixos do "Adicionar Tudo" da V2, validos para savedataArc.txt.
 * Dinheiro maximo em 0x1E4BB8 = 99999999 (0x05F5E0FF, little-endian). */
#define ADDALL_MONEY_OFFSET 0x1E4BB8

typedef struct {
    char name[64];
    char folder[MAX_PATH];
    char file[MAX_PATH];
    long size;
    u32 money;
    long moneyOffset;
    int moneyFound;
    int moneyCopies;
    char status[32];
} SaveInfo;

static SaveInfo saves[MAX_SAVES];
static int saveCount = 0;
static int selected = 0;
static char msg[128] = "";
static char msgColor[16] = "\x1b[32;1m";
static int needConfirm = 0;
static int needConfirmAddAll = 0;
static int needRedraw = 1;
static PrintConsole *topConsole = NULL;
static PrintConsole *botConsole = NULL;

static void setMsg(const char *m, const char *color) {
    snprintf(msg, sizeof(msg), "%s", m);
    snprintf(msgColor, sizeof(msgColor), "%s", color);
    needRedraw = 1;
}
static void truncLine(char *dst, const char *src, int max) {
    if ((int)strlen(src) <= max) { strcpy(dst, src); return; }
    strncpy(dst, src, max - 3); dst[max - 3] = '\0'; strcat(dst, "...");
}
static u32 readLE32(unsigned char *p) { return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24); }
static void writeLE32(unsigned char *p, u32 v) { p[0]=(unsigned char)(v&0xFF); p[1]=(unsigned char)((v>>8)&0xFF); p[2]=(unsigned char)((v>>16)&0xFF); p[3]=(unsigned char)((v>>24)&0xFF); }

/* Restaura o arquivo a partir do .bak. Retorna 1 se conseguiu, 0 se nao.
 * Usado tanto pelo Y quanto pelo caminho de falha da edicao, para a
 * mensagem "backup restaurado" so aparecer quando ele realmente foi. */
static int restoreBackupFile(SaveInfo *s) {
    char bak[MAX_PATH + 16]; snprintf(bak, sizeof(bak), "%s.bak", s->file);
    FILE *in = fopen(bak, "rb"); if (!in) { return 0; }
    FILE *out = fopen(s->file, "wb");
    if (!out) { fclose(in); return 0; }
    unsigned char tmp[8192]; size_t n = 0;
    while ((n = fread(tmp, 1, sizeof(tmp), in)) > 0) { fwrite(tmp, 1, n, out); }
    fclose(in); fclose(out); return 1;
}

static int findMainFile(const char *folder, char *outFile, long *outSize) {
    DIR *d = opendir(folder); if (!d) { return 0; }
    struct dirent *e = NULL;
    /* Primeira preferencia: arquivo com nome de save. Segunda: maior >50 KB. */
    char bestSave[MAX_PATH] = ""; long bestSaveSize = 0;
    char bestLarge[MAX_PATH] = ""; long bestLargeSize = 0;
    while ((e = readdir(d)) != NULL) {
        if (e->d_name[0] == '.') { continue; }
        char full[MAX_PATH]; snprintf(full, sizeof(full), "%s/%s", folder, e->d_name);
        struct stat st; if (stat(full, &st) != 0) { continue; }
        if (S_ISDIR(st.st_mode)) { continue; }
        int isSave = 0;
        if ((strstr(e->d_name, "savedata") != NULL) || (strstr(e->d_name, "TL.") != NULL) || (strstr(e->d_name, "main") != NULL) || (strstr(e->d_name, "SAVE") != NULL)) { isSave = 1; }
        if (isSave && (st.st_size > bestSaveSize)) { bestSaveSize = st.st_size; snprintf(bestSave, sizeof(bestSave), "%s", full); }
        if ((st.st_size > 50000) && (st.st_size > bestLargeSize)) { bestLargeSize = st.st_size; snprintf(bestLarge, sizeof(bestLarge), "%s", full); }
    }
    closedir(d);
    if (bestSave[0] != '\0') { snprintf(outFile, MAX_PATH, "%s", bestSave); *outSize = bestSaveSize; return 1; }
    if (bestLarge[0] != '\0') { snprintf(outFile, MAX_PATH, "%s", bestLarge); *outSize = bestLargeSize; return 1; }
    return 0;
}
static int addSave(const char *folder, const char *displayName) {
    if (saveCount >= MAX_SAVES) { return 0; }
    for (int i = 0; i < saveCount; i++) { if (strcmp(saves[i].folder, folder) == 0) { return 0; } }
    char mainFile[MAX_PATH]; long sz = 0;
    if (findMainFile(folder, mainFile, &sz) == 0) { return 0; }
    if (sz < 10000) { return 0; }
    SaveInfo *s = &saves[saveCount]; memset(s, 0, sizeof(*s));
    snprintf(s->name, sizeof(s->name), "%s", displayName);
    snprintf(s->folder, sizeof(s->folder), "%s", folder);
    snprintf(s->file, sizeof(s->file), "%s", mainFile);
    s->size = sz; snprintf(s->status, sizeof(s->status), "%s", "OK"); s->moneyOffset = -1; saveCount++; return 1;
}
/* Adiciona um arquivo de save direto, pelo caminho completo.
 * Usado para os 4 caminhos fixos da V2 (savedataArc.txt). */
static int addSaveFile(const char *path, const char *displayName) {
    if (saveCount >= MAX_SAVES) { return 0; }
    for (int i = 0; i < saveCount; i++) { if (strcmp(saves[i].file, path) == 0) { return 0; } }
    struct stat st; if (stat(path, &st) != 0) { return 0; }
    if (S_ISDIR(st.st_mode)) { return 0; }
    if (st.st_size < 10000) { return 0; }
    SaveInfo *s = &saves[saveCount]; memset(s, 0, sizeof(*s));
    snprintf(s->name, sizeof(s->name), "%s", displayName);
    snprintf(s->folder, sizeof(s->folder), "%s", path);
    snprintf(s->file, sizeof(s->file), "%s", path);
    s->size = st.st_size; snprintf(s->status, sizeof(s->status), "%s", "OK"); s->moneyOffset = -1; saveCount++; return 1;
}
static void scanSaves(void) {
    saveCount = 0; selected = 0;
    const char *bases[] = { "sdmc:/3ds/Checkpoint/saves/000400000008C300 Tomodachi Life", "sdmc:/3ds/Checkpoint/saves/000400000008C300", "sdmc:/3ds/Checkpoint/saves/000400000008C400 Tomodachi Life", "sdmc:/3ds/Checkpoint/saves/000400000008C400", "sdmc:/3ds/Checkpoint/saves/00040000000EC300 Tomodachi Life", NULL };
    for (int b = 0; bases[b] != NULL; b++) {
        DIR *d = opendir(bases[b]); if (!d) { continue; }
        struct dirent *e = NULL;
        while ((e = readdir(d)) != NULL) {
            if (e->d_name[0] == '.') { continue; }
            char sub[MAX_PATH]; snprintf(sub, sizeof(sub), "%s/%s", bases[b], e->d_name);
            struct stat st; if ((stat(sub, &st) != 0) || (S_ISDIR(st.st_mode) == 0)) { continue; }
            if (addSave(sub, e->d_name) == 0) {
                DIR *d2 = opendir(sub);
                if (d2) {
                    struct dirent *e2 = NULL;
                    while ((e2 = readdir(d2)) != NULL) {
                        if (e2->d_name[0] == '.') { continue; }
                        char sub2[MAX_PATH]; snprintf(sub2, sizeof(sub2), "%s/%s", sub, e2->d_name);
                        struct stat st2; if ((stat(sub2, &st2) == 0) && (S_ISDIR(st2.st_mode) != 0)) { addSave(sub2, e2->d_name); }
                    }
                    closedir(d2);
                }
            }
        }
        closedir(d);
    }
    DIR *d = opendir("sdmc:/3ds/Checkpoint/saves");
    if (d) {
        struct dirent *e = NULL;
        while ((e = readdir(d)) != NULL) {
            if (e->d_name[0] == '.') { continue; }
            if ((strstr(e->d_name, "Tomodachi") == NULL) && (strstr(e->d_name, "008C3") == NULL) && (strstr(e->d_name, "008C4") == NULL)) { continue; }
            char g[MAX_PATH]; snprintf(g, sizeof(g), "%s/%s", "sdmc:/3ds/Checkpoint/saves", e->d_name);
            DIR *dg = opendir(g); if (!dg) { continue; }
            struct dirent *eb = NULL;
            while ((eb = readdir(dg)) != NULL) {
                if (eb->d_name[0] == '.') { continue; }
                char bk[MAX_PATH]; snprintf(bk, sizeof(bk), "%s/%s", g, eb->d_name);
                struct stat stb; if ((stat(bk, &stb) == 0) && (S_ISDIR(stb.st_mode) != 0)) { addSave(bk, eb->d_name); }
            }
            closedir(dg);
        }
        closedir(d);
    }
    /* Caminhos fixos da V2 (savedataArc.txt), fora do Checkpoint. */
    addSaveFile("sdmc:/3ds/tlse/savedataArc.txt", "savedataArc (tlse)");
    addSaveFile("sdmc:/3ds/Checkpoint/saves/Tomodachi Life/savedataArc.txt", "savedataArc (Checkpoint)");
    addSaveFile("sdmc:/3ds/Checkpoint/saves/TomodachiLife/savedataArc.txt", "savedataArc (Checkpoint 2)");
    addSaveFile("sdmc:/TomodachiLife/savedataArc.txt", "savedataArc (raiz)");
}
static void readMoneyFor(SaveInfo *s) {
    FILE *f = fopen(s->file, "rb"); if (!f) { snprintf(s->status, sizeof(s->status), "%s", "ERRO ABRIR"); return; }
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    if ((sz < 10000) || (sz > 8000000)) { fclose(f); snprintf(s->status, sizeof(s->status), "%s", "TAMANHO ESTRANHO"); return; }
    unsigned char *buf = (unsigned char*)malloc((size_t)sz); if (!buf) { fclose(f); snprintf(s->status, sizeof(s->status), "%s", "SEM MEMORIA"); return; }
    if (fread(buf, 1, (size_t)sz, f) != (size_t)sz) { free(buf); fclose(f); snprintf(s->status, sizeof(s->status), "%s", "ERRO LER"); return; }
    fclose(f);
    long start = (sz > 131072) ? (sz - 131072) : 0; long foundOff = -1; u32 foundVal = 0; int copies = 0;
    /* Varredura byte a byte (antes era de 4 em 4, e podia perder um valor
     * desalinhado). Procura de tras para frente, como na V4. */
    for (long off = sz - 4; off >= start; off--) {
        u32 v = readLE32(buf + off);
        if ((v > 0) && (v <= (u32)MONEY_MAX_CENTS)) {
            u32 nxt = 0; if ((off + 4) < sz) { nxt = readLE32(buf + off + 4); }
            if (nxt == (u32)0xFFFFFFFF) { continue; }
            foundOff = off; foundVal = v; break;
        }
    }
    if (foundOff >= 0) {
        for (long off = start; off + 4 <= sz; off++) { if (readLE32(buf + off) == foundVal) { copies++; } }
        if (copies > MONEY_MAX_COPIES) {
            /* Valor repetido demais: provavel falso positivo, nao editar. */
            s->moneyFound = 0; s->moneyCopies = copies;
            snprintf(s->status, sizeof(s->status), "%s", "DINH. SUSPEITO");
        } else {
            s->money = foundVal; s->moneyOffset = foundOff; s->moneyFound = 1; s->moneyCopies = copies; snprintf(s->status, sizeof(s->status), "%s", "OK");
        }
    } else { s->moneyFound = 0; snprintf(s->status, sizeof(s->status), "%s", "DINH. NAO ACHADO"); }
    free(buf);
}
static void refreshAllMoney(void) { for (int i = 0; i < saveCount; i++) { readMoneyFor(&saves[i]); } }
static int doBackup(SaveInfo *s) {
    char bak[MAX_PATH + 16]; snprintf(bak, sizeof(bak), "%s.bak", s->file);
    FILE *in = fopen(s->file, "rb"); if (!in) { return 0; }
    FILE *out = fopen(bak, "wb"); if (!out) { fclose(in); return 0; }
    unsigned char tmp[8192]; size_t n = 0; while ((n = fread(tmp, 1, sizeof(tmp), in)) > 0) { fwrite(tmp, 1, n, out); }
    fclose(in); fclose(out); return 1;
}
static int editMoney(SaveInfo *s) {
    if (s->moneyFound == 0) { return -2; }
    if (s->money == (u32)MONEY_MAX_CENTS) { return 1; }
    if (doBackup(s) == 0) { return -3; }
    FILE *f = fopen(s->file, "r+b"); if (!f) { return -4; }
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    unsigned char *buf = (unsigned char*)malloc((size_t)sz); if (!buf) { fclose(f); return -5; }
    if (fread(buf, 1, (size_t)sz, f) != (size_t)sz) { free(buf); fclose(f); return -6; }
    u32 old = s->money; int changed = 0; long start = (sz > 131072) ? (sz - 131072) : 0;
    for (long off = start; off + 4 <= sz; off++) { if (readLE32(buf + off) == old) { writeLE32(buf + off, (u32)MONEY_MAX_CENTS); changed++; } }
    if ((changed == 0) && (s->moneyOffset >= 0)) { writeLE32(buf + s->moneyOffset, (u32)MONEY_MAX_CENTS); changed = 1; }
    fseek(f, 0, SEEK_SET);
    if (fwrite(buf, 1, (size_t)sz, f) != (size_t)sz) { free(buf); fclose(f); return -7; }
    fclose(f); free(buf); readMoneyFor(s);
    if (s->money == (u32)MONEY_MAX_CENTS) { return 0; }
    /* A verificacao falhou: restaurar de verdade o .bak antes de avisar.
     * -8 = falhou, mas o backup foi restaurado. -9 = falhou E nao consegui
     * restaurar o backup; o usuario precisa restaurar o .bak a mao. */
    if (restoreBackupFile(s)) { readMoneyFor(s); return -8; }
    return -9;
}
/* --- "Adicionar Tudo" da V2, com as correcoes da revisao da V2 --- */
static void fillRange(unsigned char *data, long size, long start, long end, unsigned char val) {
    if (start < 0) { start = 0; }
    if (end >= size) { end = size - 1; }
    for (long i = start; i <= end; i++) {
        if (data[i] == 0xFD || data[i] == 0x00) { data[i] = val; }
    }
}
/* Retornos: 0 ok; -1 nao e savedataArc.txt; -2 falhou o backup (nao editei);
 * -3 arquivo pequeno/demais, nao abriu ou nao leu; -4 verificacao falhou,
 * backup restaurado; -5 verificacao falhou e nao consegui restaurar. */
static int addAllForSave(SaveInfo *s) {
    if (strstr(s->file, "savedataArc") == NULL) { return -1; }
    if (doBackup(s) == 0) { return -2; }
    FILE *f = fopen(s->file, "r+b"); if (!f) { return -3; }
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    if (sz <= (long)(ADDALL_MONEY_OFFSET + 4)) { fclose(f); return -3; }
    unsigned char *data = (unsigned char*)malloc((size_t)sz); if (!data) { fclose(f); return -3; }
    if (fread(data, 1, (size_t)sz, f) != (size_t)sz) { free(data); fclose(f); return -3; }
    /* Dinheiro maximo no offset fixo da V2, e o valor em 0x1C da V2. */
    data[ADDALL_MONEY_OFFSET] = 0xFF; data[ADDALL_MONEY_OFFSET + 1] = 0xE0;
    data[ADDALL_MONEY_OFFSET + 2] = 0xF5; data[ADDALL_MONEY_OFFSET + 3] = 0x05;
    data[0x1C] = 0x7F; data[0x1D] = 0x96; data[0x1E] = 0x98; data[0x1F] = 0x00;
    /* Faixas da V2 (pesquisa GBAtemp/Brion, citada no codigo da V2). */
    fillRange(data, sz, 0x30, 0xE27, 0x63);   /* Roupas / Conjuntos / Acessorios = 99 */
    fillRange(data, sz, 0x17F0, 0x18D6, 0x63); /* Comidas = 99 */
    fillRange(data, sz, 0x1A14, 0x1A44, 0x63); /* Comidas Especiais = 99 */
    fillRange(data, sz, 0x1760, 0x17E0, 0x55); /* Interiores = 85 */
    fillRange(data, sz, 0x18F0, 0x19A7, 0x55); /* Tesouros / Presentes = 85 */
    fillRange(data, sz, 0x00, 0x2F, 0x63);     /* Itens = 99 */
    fseek(f, 0, SEEK_SET);
    if (fwrite(data, 1, (size_t)sz, f) != (size_t)sz) { free(data); fclose(f); return -3; }
    fclose(f); free(data);
    /* Verificacao (a V2 nao verificava nada): reler o dinheiro no offset
     * fixo; se nao estiver no maximo, restaurar o .bak de verdade. */
    FILE *vf = fopen(s->file, "rb"); if (!vf) { return -5; }
    unsigned char chk[4] = {0, 0, 0, 0};
    int ok = 0;
    if (fseek(vf, (long)ADDALL_MONEY_OFFSET, SEEK_SET) == 0 && fread(chk, 1, 4, vf) == 4) {
        ok = (chk[0] == 0xFF && chk[1] == 0xE0 && chk[2] == 0xF5 && chk[3] == 0x05);
    }
    fclose(vf);
    if (ok) { readMoneyFor(s); return 0; }
    if (restoreBackupFile(s)) { readMoneyFor(s); return -4; }
    return -5;
}
static void drawUI(void) {
    if (topConsole) { consoleSelect(topConsole); }
    printf("%s", "\x1b[2J"); printf("%s", COL_SKY); printf("%s", "Tomodachi Life - Save Editor V4.2\n");
    printf("%s", COL_PINK); printf("%s", "por Darkness Metal\n");
    printf("%s", COL_GRAY); printf("%s", "----------------------------------------\n");
    if (saveCount == 0) {
        printf("%s", COL_RED); printf("%s", "NENHUM SAVE ACHADO!\n");
        printf("%s", COL_CLOUD); printf("%s", "1. Abra o Checkpoint\n"); printf("%s", "2. Faca backup do Tomodachi\n"); printf("%s", "3. Aperte X pra atualizar\n");
        printf("%s", COL_GRAY); printf("%s", "Procurado em:\n"); printf("%s", "3ds/Checkpoint/saves/...\n");
    } else {
        printf("%s", COL_CLOUD); printf("%s", "Saves encontrados: "); printf("%s", COL_LEAF); printf("%d\n", (int)saveCount);
        printf("%s", COL_GRAY); printf("%s", "----------------------------------------\n");
        for (int i = 0; i < saveCount; i++) {
            SaveInfo *s = &saves[i]; char nameT[44]; truncLine(nameT, s->name, 40);
            char mark = ' '; if (i == selected) { mark = '>'; }
            const char *selCol = COL_CLOUD; if (i == selected) { selCol = COL_LEAF; }
            printf("%s%c [%d] %s\n", selCol, (int)mark, (int)(i + 1), nameT);
            if (s->moneyFound != 0) {
                printf("%s", COL_CLOUD); printf("%s", "    Tamanho: "); printf("%s", COL_SKY); printf("%ld KB ", (long)(s->size / 1024));
                printf("%s", COL_CLOUD); printf("%s", "| "); printf("%s", COL_SUN); printf("%s", "[$] "); printf("%s", COL_SUN);
                printf("%u", (unsigned int)s->money); printf("%s", COL_CLOUD); printf("%s", " cents\n");
                printf("%s", COL_CLOUD); printf("%s", "    Copias: "); printf("%s", COL_SKY); printf("%d ", (int)s->moneyCopies);
                printf("%s", COL_CLOUD); printf("%s", "| Status: ");
                if (s->money == (u32)MONEY_MAX_CENTS) { printf("%s", COL_LEAF); printf("%s", "JA NO MAX!\n"); } else { printf("%s", COL_LEAF); printf("%s\n", s->status); }
            } else {
                printf("%s", COL_CLOUD); printf("%s", "    Tamanho: "); printf("%s", COL_SKY); printf("%ld KB\n", (long)(s->size / 1024));
                printf("%s", COL_RED); printf("%s", "    Status: "); printf("%s\n", s->status);
            }
            char fileT[40]; truncLine(fileT, s->file, 36); printf("%s", COL_GRAY); printf("%s", "    Arq: "); printf("%s\n", fileT);
        }
    }
    printf("%s", COL_GRAY); printf("%s", "----------------------------------------\n");
    if (needConfirm != 0) { printf("%s", COL_SUN); printf("%s", "Aperte A DE NOVO pra confirmar!\n"); } else if (needConfirmAddAll != 0) { printf("%s", COL_SUN); printf("%s", "SELECT de novo p/ Adicionar Tudo!\n"); } else { printf("%s", COL_CLOUD); printf("%s", "Use "); printf("%s", COL_SKY); printf("%s", "Cima/Baixo"); printf("%s", COL_CLOUD); printf("%s", " pra escolher\n"); }
    if (botConsole) { consoleSelect(botConsole); }
    printf("%s", "\x1b[2J"); printf("%s", COL_SKY); printf("%s", "--- CONTROLES ---\n");
    printf("%s", COL_LEAF); printf("%s", "A"); printf("%s", COL_CLOUD); printf("%s", " - Editar dinheiro pra "); printf("%s", COL_SUN); printf("%s", "[$] 999.999\n");
    printf("%s", COL_SKY); printf("%s", "B"); printf("%s", COL_CLOUD); printf("%s", " - Fazer backup .bak\n");
    printf("%s", COL_SUN); printf("%s", "X"); printf("%s", COL_CLOUD); printf("%s", " - Atualizar lista\n");
    printf("%s", COL_PINK); printf("%s", "Y"); printf("%s", COL_CLOUD); printf("%s", " - Restaurar backup\n");
    printf("%s", COL_PINK); printf("%s", "SELECT"); printf("%s", COL_CLOUD); printf("%s", " - Adicionar Tudo\n");
    printf("%s", COL_RED); printf("%s", "START"); printf("%s", COL_CLOUD); printf("%s", " - Sair\n");
    printf("%s", COL_GRAY); printf("%s", "--------------------------------------\n");
    printf("%s", COL_SUN); printf("%s", "Aviso: sem recalculo de checksum.\n");
    printf("%s", COL_SUN); printf("%s", "Se o jogo recusar, Y restaura .bak\n");
    printf("%s", COL_CLOUD); printf("%s", "Selecionado: ");
    if (saveCount > 0) { printf("%s", COL_LEAF); printf("%s\n", saves[selected].name); } else { printf("%s", COL_RED); printf("%s", "nenhum\n"); }
    printf("%s%s\n", msgColor, msg); printf("%s", COL_RESET);
    gfxFlushBuffers(); gspWaitForVBlank();
}
int main(int argc, char **argv) {
    (void)argc; (void)argv;
    gfxInitDefault();
    topConsole = consoleInit(GFX_TOP, NULL);
    botConsole = consoleInit(GFX_BOTTOM, NULL);
    scanSaves(); refreshAllMoney();
    if (saveCount == 0) { setMsg("Nenhum save. Abra Checkpoint e faca backup.", COL_RED); } else { setMsg("V4.2 pronta. Escolha um save.", COL_LEAF); }
    drawUI();
    while (aptMainLoop()) {
        hidScanInput(); u32 kDown = hidKeysDown(); int acted = 0;
        if ((kDown & KEY_DUP) != 0) { if (saveCount > 0) { selected = (selected + saveCount - 1) % saveCount; } needConfirm = 0; needConfirmAddAll = 0; acted = 1; }
        if ((kDown & KEY_DDOWN) != 0) { if (saveCount > 0) { selected = (selected + 1) % saveCount; } needConfirm = 0; needConfirmAddAll = 0; acted = 1; }
        if ((kDown & KEY_X) != 0) { scanSaves(); refreshAllMoney(); setMsg("Lista atualizada.", COL_SKY); needConfirm = 0; needConfirmAddAll = 0; acted = 1; }
        if ((kDown & KEY_A) != 0) {
            needConfirmAddAll = 0;
            if (saveCount == 0) { setMsg("Sem save pra editar.", COL_RED); acted = 1; }
            else if (needConfirm == 0) { needConfirm = 1; setMsg("Aperte A de novo pra confirmar!", COL_SUN); acted = 1; }
            else {
                needConfirm = 0; SaveInfo *s = &saves[selected]; setMsg("Editando, aguarde...", COL_SUN); drawUI(); int r = editMoney(s);
                if (r == 0) { setMsg("OK! Dinheiro no MAX! Restaure no Checkpoint.", COL_LEAF); }
                else if (r == 1) { setMsg("Ja estava no MAX!", COL_LEAF); }
                else if (r == -2) { setMsg("Dinheiro nao achado nesse save.", COL_RED); }
                else if (r == -3) { setMsg("Falha no backup. Nao editei.", COL_RED); }
                else if (r == -4) { setMsg("Arquivo travado. Feche o jogo.", COL_RED); }
                else if (r == -8) { setMsg("Verificacao falhou. Backup restaurado.", COL_RED); }
                else if (r == -9) { setMsg("Falhou e NAO restaurei o .bak!", COL_RED); }
                else { setMsg("Erro ao editar. Veja backup .bak", COL_RED); }
                acted = 1;
            }
        }
        if ((kDown & KEY_B) != 0) {
            needConfirmAddAll = 0;
            if (saveCount > 0) { if (doBackup(&saves[selected]) != 0) { setMsg("Backup .bak criado!", COL_LEAF); } else { setMsg("Falha no backup.", COL_RED); } } else { setMsg("Sem save.", COL_RED); }
            needConfirm = 0; acted = 1;
        }
        if ((kDown & KEY_Y) != 0) {
            needConfirmAddAll = 0;
            if (saveCount > 0) {
                SaveInfo *s = &saves[selected];
                if (restoreBackupFile(s)) { refreshAllMoney(); setMsg("Backup restaurado!", COL_LEAF); }
                else { setMsg("Sem backup .bak pra restaurar.", COL_RED); }
            }
            needConfirm = 0; acted = 1;
        }
        if ((kDown & KEY_SELECT) != 0) {
            needConfirm = 0;
            if (saveCount == 0) { setMsg("Sem save pra Adicionar Tudo.", COL_RED); acted = 1; }
            else if (needConfirmAddAll == 0) { needConfirmAddAll = 1; setMsg("SELECT de novo p/ Adicionar Tudo!", COL_SUN); acted = 1; }
            else {
                needConfirmAddAll = 0; SaveInfo *s = &saves[selected]; setMsg("Adicionando tudo, aguarde...", COL_SUN); drawUI(); int r = addAllForSave(s);
                if (r == 0) { setMsg("OK! Tudo adicionado! Restaure no Checkpoint.", COL_LEAF); }
                else if (r == -1) { setMsg("So funciona em savedataArc.txt.", COL_RED); }
                else if (r == -2) { setMsg("Falha no backup. Nao editei.", COL_RED); }
                else if (r == -3) { setMsg("Save invalido ou travado.", COL_RED); }
                else if (r == -4) { setMsg("Verificacao falhou. Backup restaurado.", COL_RED); }
                else if (r == -5) { setMsg("Falhou e NAO restaurei o .bak!", COL_RED); }
                else { setMsg("Erro em Adicionar Tudo. Veja .bak", COL_RED); }
                acted = 1;
            }
        }
        if ((kDown & KEY_START) != 0) { break; }
        if ((acted != 0) || (needRedraw != 0)) { drawUI(); needRedraw = 0; }
        gspWaitForVBlank();
    }
    gfxExit(); return 0;
}
