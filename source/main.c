#pragma GCC diagnostic ignored "-Wmisleading-indentation"
#pragma GCC diagnostic ignored "-Wformat"
#pragma GCC diagnostic ignored "-Wformat-extra-args"
#pragma GCC diagnostic ignored "-Wint-conversion"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wunused-variable"
#include <3ds.h>
#include <citro2d.h>
#include "sprites_t3x.h" /* Gerada pelo bin2o no build (ver comentario abaixo). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

/* Paleta Tomodachi Life (tema V4.2 = V1 corrigida + V2).
 * Na V4.3 a interface deixou de ser texto de console e passou a ser
 * desenhada com citro2d sobre as imagens de fundo de praia: top.png na
 * tela de cima e bottom.png (praia, sem circulo e sem texto) na tela de
 * baixo. O texto vai sobre um painel escuro semitransparente, por isso
 * as cores do tema sao vivas (claras) de novo, como na V4.2.
 * Cores por funcao (pedido do usuario): instrucoes da tela de cima em
 * AZUL, save selecionado em AMARELO, confirmacoes em VERDE,
 * cancelamentos em VERMELHO. O console de texto da libctru nao serve
 * aqui: cada caractere dele pinta o fundo da celula de preto opaco, o
 * que apagaria as imagens (ver consoleDrawChar/consoleCls em
 * libctru/source/console.c). */
#define COL_RED     C2D_Color32(255, 90, 90, 255)
#define COL_GREEN   C2D_Color32(80, 255, 120, 255)
#define COL_YELLOW  C2D_Color32(255, 220, 0, 255)
#define COL_MAGENTA C2D_Color32(255, 120, 220, 255)
#define COL_CYAN    C2D_Color32(80, 180, 255, 255)
#define COL_WHITE   C2D_Color32(255, 255, 255, 255)
#define COL_GRAY    C2D_Color32(190, 190, 190, 255)
#define COL_SKY     COL_CYAN
#define COL_PINK    COL_MAGENTA
#define COL_SUN     COL_YELLOW
#define COL_LEAF    COL_GREEN
#define COL_CLOUD   COL_WHITE
#define COL_BLUE    COL_CYAN
#define COL_PANEL   C2D_Color32(0, 0, 0, 140)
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
/* Primeira linha de save visivel na janela de rolagem da tela de cima. */
static int saveScroll = 0;
static char msg[128] = "";
static u32 msgColor;
static int needConfirmAddAll = 0;
static int needConfirmExit = 0;
static int needRedraw = 1;

/* --- Interface grafica V4.3 (citro2d) --- */
/* Fundo: top.png (400x240) na tela de cima, bottom.png (320x240) na de
 * baixo. As imagens vao EMBUTIDAS no .3dsx/.cia: o tex3ds converte
 * gfx/sprites.t3s em sprites.t3x durante o build e o bin2o embute o
 * .t3x no executavel. O bin2o gera a header build/sprites_t3x.h, que
 * declara o array (extern const uint8_t sprites_t3x[]) e o tamanho
 * (static const size_t sprites_t3x_size). O .o NAO define um simbolo
 * sprites_t3x_size: quando o bin2o gera a header (opcao -H), o tamanho
 * vai SÓ na header como static const, e o .o so define sprites_t3x e
 * sprites_t3x_end. Por isso NAO se pode declarar
 * "extern const u32 sprites_t3x_size;" — foi o erro do build #6
 * (undefined reference to 'sprites_t3x_size'). O jeito canonico e
 * incluir a header gerada (sprites_t3x.h), como feito no topo deste
 * arquivo. Ordem no .t3s: 0 = top.png, 1 = bottom.png. Se o
 * carregamento falhar (nao deveria, pois os dados estao embutidos), o
 * app desenha um fundo de cor solida e continua funcionando igual.
 * Nada precisa ser copiado para o SD. */
static C3D_RenderTarget *topTarget = NULL;
static C3D_RenderTarget *botTarget = NULL;
static C2D_SpriteSheet sheet = NULL;
static C2D_Image imgTop;
static C2D_Image imgBot;
static int bgOk = 0;
static C2D_TextBuf textBuf = NULL;

/* Texto da interface: montado em linhas (texto + cor) e desenhado com
 * C2D_DrawText, escala 0.5 (letras de ~15 px), sobre um painel escuro
 * semitransparente. Na tela de cima o titulo do app vem como texto (o
 * titulo da imagem fica atras, acima do painel). */
#define UI_MAX_LINES 96
#define UI_MAX_LEN 64
#define UI_TOP_Y 64
#define UI_TOP_STEP 15
#define UI_BOT_Y 10
#define UI_BOT_STEP 16
typedef struct { char text[UI_MAX_LEN]; u32 color; } UiLine;
static UiLine topLines[UI_MAX_LINES];
static int topLineCount = 0;
static UiLine botLines[UI_MAX_LINES];
static int botLineCount = 0;

static void setMsg(const char *m, u32 color) {
    snprintf(msg, sizeof(msg), "%s", m);
    msgColor = color;
    needRedraw = 1;
}
static void addLine(UiLine *lines, int *count, u32 color, const char *fmt, ...) {
    if (*count >= UI_MAX_LINES) { return; }
    va_list ap; va_start(ap, fmt);
    vsnprintf(lines[*count].text, UI_MAX_LEN, fmt, ap);
    va_end(ap);
    lines[*count].color = color;
    (*count)++;
}
static void truncLine(char *dst, const char *src, int max) {
    if ((int)strlen(src) <= max) { strcpy(dst, src); return; }
    strncpy(dst, src, max - 3); dst[max - 3] = '\0'; strcat(dst, "...");
}
static u32 readLE32(unsigned char *p) { return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24); }
static void writeLE32(unsigned char *p, u32 v) { p[0]=(unsigned char)(v&0xFF); p[1]=(unsigned char)((v>>8)&0xFF); p[2]=(unsigned char)((v>>16)&0xFF); p[3]=(unsigned char)((v>>24)&0xFF); }

/* Restaura o arquivo a partir do .bak. Retorna 1 se conseguiu, 0 se nao.
 * Usado tanto pelo Y quanto pelo caminho de falha da edicao, para a
 * mensagem "backup restaurado" so aparecer quando ele realmente foi.
 * A copia verifica o retorno do fwrite e do fclose: um .bak truncado
 * (SD cheio, por exemplo) nao conta como restaurado. */
static int restoreBackupFile(SaveInfo *s) {
    char bak[MAX_PATH + 16]; snprintf(bak, sizeof(bak), "%s.bak", s->file);
    FILE *in = fopen(bak, "rb"); if (!in) { return 0; }
    FILE *out = fopen(s->file, "wb");
    if (!out) { fclose(in); return 0; }
    unsigned char tmp[8192]; size_t n = 0; int ok = 1;
    while ((n = fread(tmp, 1, sizeof(tmp), in)) > 0) {
        if (fwrite(tmp, 1, n, out) != n) { ok = 0; break; }
    }
    if (ferror(in)) { ok = 0; }
    if (fclose(out) != 0) { ok = 0; }
    fclose(in);
    return ok;
}

/* Arquivos .bak sao backups criados pelo proprio app (ou pelo usuario):
 * nunca sao o save principal. Sem este filtro, o teste de nome
 * "savedata" casaria com "savedataArc.bak" e o app editaria o backup
 * em vez do save. */
static int endsWithBak(const char *name) {
    size_t len = strlen(name);
    return (len >= 4) && (strcmp(name + len - 4, ".bak") == 0);
}

static int findMainFile(const char *folder, char *outFile, long *outSize) {
    DIR *d = opendir(folder); if (!d) { return 0; }
    struct dirent *e = NULL;
    /* Primeira preferencia: arquivo com nome de save. Segunda: maior >50 KB. */
    char bestSave[MAX_PATH] = ""; long bestSaveSize = 0;
    char bestLarge[MAX_PATH] = ""; long bestLargeSize = 0;
    while ((e = readdir(d)) != NULL) {
        if (e->d_name[0] == '.') { continue; }
        if (endsWithBak(e->d_name)) { continue; }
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
    /* O mesmo arquivo pode ser achado por dois caminhos (pasta varrida e
     * caminho fixo): dedup tambem pelo arquivo, nao so pela pasta. */
    for (int i = 0; i < saveCount; i++) { if (strcmp(saves[i].file, mainFile) == 0) { return 0; } }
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
    saveCount = 0; selected = 0; saveScroll = 0;
    const char *bases[] = { "sdmc:/3ds/Checkpoint/saves/000400000008C300 Tomodachi Life", "sdmc:/3ds/Checkpoint/saves/000400000008C300", "sdmc:/3ds/Checkpoint/saves/000400000008C400 Tomodachi Life", "sdmc:/3ds/Checkpoint/saves/000400000008C400", "sdmc:/3ds/Checkpoint/saves/00040000000EC300 Tomodachi Life", "sdmc:/3ds/Checkpoint/saves/00040000000EC300", NULL };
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
            if ((strstr(e->d_name, "Tomodachi") == NULL) && (strstr(e->d_name, "008C3") == NULL) && (strstr(e->d_name, "008C4") == NULL) && (strstr(e->d_name, "EC300") == NULL)) { continue; }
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
    unsigned char tmp[8192]; size_t n = 0; int ok = 1;
    while ((n = fread(tmp, 1, sizeof(tmp), in)) > 0) {
        if (fwrite(tmp, 1, n, out) != n) { ok = 0; break; }
    }
    if (ferror(in)) { ok = 0; }
    if (fclose(out) != 0) { ok = 0; }
    fclose(in);
    return ok;
}
/* alreadyBackedUp = 1 quando o chamador ja fez o backup desta operacao
 * (o doAddAll faz UM unico backup no inicio e repassa a flag, para o
 * .bak original nao ser sobrescrito no meio do "Adicionar Tudo").
 * Retornos: 0 ok; 1 dinheiro ja estava no MAX; -2 dinheiro nao achado;
 * -3 falhou o backup (so quando alreadyBackedUp == 0); -4 nao abriu;
 * -5 sem memoria; -6 erro ao ler; -7 erro ao escrever; -8 verificacao
 * falhou, backup restaurado; -9 falhou E nao consegui restaurar. */
static int editMoney(SaveInfo *s, int alreadyBackedUp) {
    if (s->moneyFound == 0) { return -2; }
    if (s->money == (u32)MONEY_MAX_CENTS) { return 1; }
    if (alreadyBackedUp == 0) { if (doBackup(s) == 0) { return -3; } }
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
/* Preenche a faixa [start, end] com val, mas so nos bytes que sao 0xFD
 * (item nao obtido) ou 0x00 (vazio). Retorna quantos bytes foram
 * alterados. Essa regra e o que torna a escrita conservadora: ela nunca
 * sobrescreve um dado que ja tenha outro valor. */
static int fillRange(unsigned char *data, long size, long start, long end, unsigned char val) {
    if (start < 0) { start = 0; }
    if (end >= size) { end = size - 1; }
    int changed = 0;
    for (long i = start; i <= end; i++) {
        if (data[i] == 0xFD || data[i] == 0x00) { data[i] = val; changed++; }
    }
    return changed;
}
static long countValueInRange(unsigned char *data, long size, long start, long end, unsigned char val) {
    if (start < 0) { start = 0; }
    if (end >= size) { end = size - 1; }
    long n = 0;
    for (long i = start; i <= end; i++) { if (data[i] == val) { n++; } }
    return n;
}
/* Retornos: 0 ok; 1 nada a preencher (ja estava tudo no maximo);
 * -1 nao e savedataArc.txt; -2 falhou o backup (nao editei);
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
    /* Dinheiro maximo no offset fixo da V2.
     * A escrita que a V2 fazia em 0x1C (4 bytes 0x7F 0x96 0x98 0x00 =
     * 9.999.999) foi REMOVIDA na revisao da V4.3: nenhum material
     * consultado (GBAtemp/Brion, guias de save) confirma o que e o campo
     * em 0x1C, e 0x1C fica DENTRO da faixa de itens (0x00-0x2F), onde
     * valores acima de 0x63 fazem o jogo considerar o save corrompido
     * (o 0x7F ja passaria disso). O valor 9.999.999 e o teto de ouro do
     * jogo novo de Switch ("Living the Dream"), nao do Tomodachi de 3DS,
     * cujo dinheiro maximo e 99.999.999 cents no offset 0x1E4BB8. */
    data[ADDALL_MONEY_OFFSET] = 0xFF; data[ADDALL_MONEY_OFFSET + 1] = 0xE0;
    data[ADDALL_MONEY_OFFSET + 2] = 0xF5; data[ADDALL_MONEY_OFFSET + 3] = 0x05;
    /* Faixas da V2 (pesquisa GBAtemp/Brion, citada no codigo da V2). */
    int changed = 0;
    changed += fillRange(data, sz, 0x30, 0xE27, 0x63);   /* Roupas / Conjuntos / Acessorios = 99 */
    changed += fillRange(data, sz, 0x17F0, 0x18D6, 0x63); /* Comidas = 99 */
    changed += fillRange(data, sz, 0x1A14, 0x1A44, 0x63); /* Comidas Especiais = 99 */
    changed += fillRange(data, sz, 0x1760, 0x17E0, 0x55); /* Interiores = 85 */
    changed += fillRange(data, sz, 0x18F0, 0x19A7, 0x55); /* Tesouros / Presentes = 85 */
    changed += fillRange(data, sz, 0x00, 0x2F, 0x63);     /* Itens = 99 */
    fseek(f, 0, SEEK_SET);
    if (fwrite(data, 1, (size_t)sz, f) != (size_t)sz) { free(data); fclose(f); return -3; }
    fclose(f); free(data);
    /* Verificacao: reler o dinheiro no offset fixo E conferir as faixas
     * de itens (0x63 nas faixas de 99, 0x55 nas de 85). Antes so o
     * dinheiro era conferido. Se nada foi preenchido (changed == 0), a
     * verificacao passa do mesmo jeito: nao havia nada para adicionar. */
    FILE *vf = fopen(s->file, "rb"); if (!vf) { return -5; }
    unsigned char *chk = (unsigned char*)malloc((size_t)sz); if (!chk) { fclose(vf); return -5; }
    int ok = 0;
    if (fread(chk, 1, (size_t)sz, vf) == (size_t)sz) {
        ok = (chk[ADDALL_MONEY_OFFSET] == 0xFF && chk[ADDALL_MONEY_OFFSET + 1] == 0xE0 &&
              chk[ADDALL_MONEY_OFFSET + 2] == 0xF5 && chk[ADDALL_MONEY_OFFSET + 3] == 0x05);
        if (ok != 0) {
            long got = 0;
            got += countValueInRange(chk, sz, 0x30, 0xE27, 0x63);
            got += countValueInRange(chk, sz, 0x17F0, 0x18D6, 0x63);
            got += countValueInRange(chk, sz, 0x1A14, 0x1A44, 0x63);
            got += countValueInRange(chk, sz, 0x1760, 0x17E0, 0x55);
            got += countValueInRange(chk, sz, 0x18F0, 0x19A7, 0x55);
            got += countValueInRange(chk, sz, 0x00, 0x2F, 0x63);
            ok = (changed == 0) || (got > 0);
        }
    }
    free(chk); fclose(vf);
    if (ok) { readMoneyFor(s); return (changed == 0) ? 1 : 0; }
    if (restoreBackupFile(s)) { readMoneyFor(s); return -4; }
    return -5;
}
/* --- "Adicionar Tudo" em saves do Checkpoint que NAO sao savedataArc --- */
/* As faixas e o offset fixo da V2 foram feitos para o savedataArc.txt.
 * Num save do Checkpoint com outro nome, o layout PODE ser o mesmo (o
 * arquivo principal do save tem o mesmo formato), mas nao ha garantia.
 * Por isso, antes de escrever qualquer coisa, este teste verifica se o
 * arquivo "parece" um savedataArc: o dinheiro no offset fixo tem que
 * ser um valor plausivel, e as faixas de itens tem que ser, em boa
 * parte, bytes 0xFD/0x00 (num arquivo de formato diferente esses
 * offsets teriam dados aleatorios, e 0xFD/0x00 seriam rarissimos:
 * ~0,8% ao acaso, contra 5% exigidos aqui). Se o teste falhar, NADA
 * e escrito. Mesmo assim, nao ha garantia de 100%: teste primeiro num
 * save descartavel, com backup do Checkpoint.
 * O limite de 5% (antes 10%) e um meio-termo: dados aleatorios tem
 * ~0,8% de bytes 0xFD/0x00, entao 5% ainda da ~6x de margem contra um
 * arquivo de formato errado, mas um save quase completo (95% dos itens
 * ja obtidos) ainda passa. Um save 100% completo pode recusar — nesse
 * caso nao ha nada para adicionar mesmo, e a recusa e segura (o app
 * avisa em vez de escrever). */
static int layoutLooksLikeSavedataArc(unsigned char *data, long size) {
    if (size <= (long)(ADDALL_MONEY_OFFSET + 4)) { return 0; }
    u32 v = readLE32(data + ADDALL_MONEY_OFFSET);
    if ((v == 0) || (v > (u32)MONEY_MAX_CENTS)) { return 0; }
    static const long ranges[][2] = { {0x30, 0xE27}, {0x17F0, 0x18D6}, {0x1A14, 0x1A44}, {0x1760, 0x17E0}, {0x18F0, 0x19A7}, {0x00, 0x2F} };
    long total = 0, good = 0;
    for (int k = 0; k < 6; k++) {
        for (long i = ranges[k][0]; i <= ranges[k][1] && i < size; i++) {
            total++;
            if (data[i] == 0xFD || data[i] == 0x00) { good++; }
        }
    }
    if (total == 0) { return 0; }
    return (good >= 50) && (good * 20 >= total);
}
/* Aplica so as faixas de itens da V2 (roupas/conjuntos/acessorios,
 * comidas, comidas especiais, interiores, tesouros/presentes, itens) num
 * save que nao e savedataArc. O dinheiro ja foi tratado antes por
 * editMoney. Retornos: 0 ok; 1 nada a preencher (ja estava tudo no
 * maximo); -10 layout nao confere (nao editei nada);
 * -2 falhou o backup (nao editei, so quando alreadyBackedUp == 0);
 * -3 nao abriu/nao leu (nao editei); -11 verificacao falhou, backup
 * restaurado; -12 verificacao falhou e nao consegui restaurar.
 * alreadyBackedUp = 1 quando o chamador (doAddAll) ja fez o backup. */
static int addItemsGeneric(SaveInfo *s, int alreadyBackedUp) {
    if (alreadyBackedUp == 0) { if (doBackup(s) == 0) { return -2; } }
    FILE *f = fopen(s->file, "r+b"); if (!f) { return -3; }
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    if (sz <= (long)(ADDALL_MONEY_OFFSET + 4)) { fclose(f); return -3; }
    unsigned char *data = (unsigned char*)malloc((size_t)sz); if (!data) { fclose(f); return -3; }
    if (fread(data, 1, (size_t)sz, f) != (size_t)sz) { free(data); fclose(f); return -3; }
    if (layoutLooksLikeSavedataArc(data, sz) == 0) { free(data); fclose(f); return -10; }
    int changed = 0;
    changed += fillRange(data, sz, 0x30, 0xE27, 0x63);   /* Roupas / Conjuntos / Acessorios = 99 */
    changed += fillRange(data, sz, 0x17F0, 0x18D6, 0x63); /* Comidas = 99 */
    changed += fillRange(data, sz, 0x1A14, 0x1A44, 0x63); /* Comidas Especiais = 99 */
    changed += fillRange(data, sz, 0x1760, 0x17E0, 0x55); /* Interiores = 85 */
    changed += fillRange(data, sz, 0x18F0, 0x19A7, 0x55); /* Tesouros / Presentes = 85 */
    changed += fillRange(data, sz, 0x00, 0x2F, 0x63);     /* Itens = 99 */
    fseek(f, 0, SEEK_SET);
    if (fwrite(data, 1, (size_t)sz, f) != (size_t)sz) { free(data); fclose(f); return -3; }
    fclose(f); free(data);
    /* Verificacao: reler e conferir se as faixas ficaram com os valores
     * esperados (0x63 nas faixas de 99, 0x55 nas de 85). Se nenhuma faixa
     * mudou, a escrita nao pegou e o .bak e restaurado. */
    FILE *vf = fopen(s->file, "rb"); if (!vf) { return -12; }
    unsigned char *chk = (unsigned char*)malloc((size_t)sz); if (!chk) { fclose(vf); return -12; }
    int ok = 0;
    if (fread(chk, 1, (size_t)sz, vf) == (size_t)sz) {
        long got = 0;
        got += countValueInRange(chk, sz, 0x30, 0xE27, 0x63);
        got += countValueInRange(chk, sz, 0x17F0, 0x18D6, 0x63);
        got += countValueInRange(chk, sz, 0x1A14, 0x1A44, 0x63);
        got += countValueInRange(chk, sz, 0x1760, 0x17E0, 0x55);
        got += countValueInRange(chk, sz, 0x18F0, 0x19A7, 0x55);
        got += countValueInRange(chk, sz, 0x00, 0x2F, 0x63);
        ok = (changed == 0) || (got > 0);
    }
    free(chk); fclose(vf);
    if (ok) { readMoneyFor(s); return (changed == 0) ? 1 : 0; }
    if (restoreBackupFile(s)) { readMoneyFor(s); return -11; }
    return -12;
}
/* "Adicionar Tudo" da tecla A (e do SELECT, que continua como atalho).
 * savedataArc.txt: usa os offsets fixos da V2 (addAllForSave, como na
 * V4.2). Outro save do Checkpoint: dinheiro pela busca (editMoney) e
 * itens pelos offsets da V2 com verificacao de layout
 * (addItemsGeneric). O backup e feito UMA UNICA VEZ no inicio deste
 * caminho (as duas funcoes recebem alreadyBackedUp=1 e nao fazem backup
 * proprio): antes, cada uma fazia o seu, e o segundo backup
 * sobrescrevia o .bak original com o arquivo ja editado. Retornos:
 * 0 tudo ok; 1 dinheiro ja estava no MAX e itens ok; 2 dinheiro ok,
 * itens nao aplicados (layout nao confere); 3 nada a preencher (ja
 * estava tudo no maximo); -2 dinheiro nao achado; -3 falha no backup;
 * -4 arquivo travado ou invalido; -8 verificacao falhou, backup
 * restaurado; -9 falhou e NAO restaurou o .bak; -11 itens falharam,
 * backup restaurado; -12 itens falharam e NAO restaurou o .bak;
 * -13 sem memoria ao editar o dinheiro; -14 erro ao ler o save
 * (dinheiro); -15 erro ao escrever o save (dinheiro). */
static int doAddAll(SaveInfo *s) {
    if (strstr(s->file, "savedataArc") != NULL) {
        int r = addAllForSave(s);
        if (r == 0) { return 0; }
        if (r == 1) { return 3; }
        if (r == -1) { return -1; }
        if (r == -2) { return -3; }
        if (r == -3) { return -4; }
        if (r == -4) { return -8; }
        if (r == -5) { return -9; }
        return -4;
    }
    if (doBackup(s) == 0) { return -3; }
    int r = editMoney(s, 1);
    if ((r != 0) && (r != 1)) {
        if (r == -2) { return -2; }
        if (r == -3) { return -3; }
        if (r == -4) { return -4; }
        if (r == -5) { return -13; }
        if (r == -6) { return -14; }
        if (r == -7) { return -15; }
        if (r == -8) { return -8; }
        if (r == -9) { return -9; }
        return -4;
    }
    int ri = addItemsGeneric(s, 1);
    if (ri == 0) { return (r == 1) ? 1 : 0; }
    if (ri == 1) { return (r == 1) ? 3 : 0; }
    if (ri == -10) { return 2; }
    if (ri == -2) { return -3; }
    if (ri == -3) { return -4; }
    if (ri == -11) { return -11; }
    if (ri == -12) { return -12; }
    return -4;
}
/* Desenha uma linha de texto (C2D_DrawText usa o Y como linha de base
 * da fonte, nao o topo: o chamador passa a base = topo + 13, na
 * escala 0.5). O painel escuro atras do texto e desenhado em drawUI. */
static void drawTextLine(const char *text, float x, float y, u32 color) {
    C2D_Text t;
    if (textBuf == NULL) { return; }
    C2D_TextBufClear(textBuf);
    C2D_TextParse(&t, textBuf, text);
    C2D_TextOptimize(&t);
    C2D_DrawText(&t, C2D_WithColor, x, y, 0.5f, 0.5f, 0.5f, color);
}
/* Tela de cima: instrucoes em AZUL + lista de saves (selecionado em
 * AMARELO, os outros em branco). O titulo da imagem fica visivel acima
 * do painel. */
static void buildTopLines(void) {
    topLineCount = 0;
    addLine(topLines, &topLineCount, COL_BLUE, "Tomodachi Life - Save Editor V4.3");
    addLine(topLines, &topLineCount, COL_BLUE, "Aperte A pra adicionar tudo no save selecionado.");
    addLine(topLines, &topLineCount, COL_BLUE, "Cima/Baixo: escolher o save");
    addLine(topLines, &topLineCount, COL_BLUE, "A (2x): Adicionar Tudo | Y: restaurar .bak");
    addLine(topLines, &topLineCount, COL_BLUE, "B (2x): sair | START: voltar ao menu HOME");
    addLine(topLines, &topLineCount, COL_BLUE, "Backup .bak automatico antes de editar.");
    addLine(topLines, &topLineCount, COL_GRAY, "----------------------------------------");
    if (saveCount == 0) {
        addLine(topLines, &topLineCount, COL_RED, "NENHUM SAVE ACHADO!");
        addLine(topLines, &topLineCount, COL_BLUE, "1. Abra o Checkpoint");
        addLine(topLines, &topLineCount, COL_BLUE, "2. Faca backup do Tomodachi");
        addLine(topLines, &topLineCount, COL_BLUE, "3. Aperte X pra atualizar");
        addLine(topLines, &topLineCount, COL_GRAY, "Procurado em: 3ds/Checkpoint/saves/...");
    } else {
        /* Janela de rolagem: as linhas 0..7 sao instrucoes + "Saves:",
         * e as linhas de save comecam no indice 8. Com UI_TOP_Y=64 e
         * passo 15, a base da linha i e 77+15*i; na tela de 240 px cabem
         * as linhas ate o indice 10 (base 227). Ou seja, cabem 3 saves
         * (indices 8, 9 e 10); o 4o. ficaria com a base em 242, fora da
         * tela. O selected fica sempre visivel e o cabecalho mostra a
         * posicao (n/total) e as setas ^/v quando ha saves fora da
         * janela. (ASCII ^/v de proposito: a interface usa so ASCII.) */
        if (saveScroll > selected) { saveScroll = selected; }
        if (saveScroll + 3 <= selected) { saveScroll = selected - 2; }
        if (saveScroll < 0) { saveScroll = 0; }
        int maxScroll = (saveCount > 3) ? (saveCount - 3) : 0;
        if (saveScroll > maxScroll) { saveScroll = maxScroll; }
        char hdr[64];
        if (saveCount > 3) {
            snprintf(hdr, sizeof(hdr), "Saves: %d/%d%s%s", selected + 1, saveCount,
                     (saveScroll > 0) ? " ^" : "", (saveScroll + 3 < saveCount) ? " v" : "");
        } else {
            snprintf(hdr, sizeof(hdr), "Saves:");
        }
        addLine(topLines, &topLineCount, COL_BLUE, "%s", hdr);
        for (int i = saveScroll; i < saveCount && i < saveScroll + 3; i++) {
            SaveInfo *s = &saves[i]; char nameT[44]; truncLine(nameT, s->name, 40);
            char mark = ' '; if (i == selected) { mark = '>'; }
            addLine(topLines, &topLineCount, (i == selected) ? COL_YELLOW : COL_CLOUD, "%c [%d] %s", (int)mark, i + 1, nameT);
        }
    }
}
/* Tela de baixo: detalhes do save selecionado, status, mensagens de
 * operacao e avisos. */
static void buildBotLines(void) {
    botLineCount = 0;
    addLine(botLines, &botLineCount, COL_CLOUD, "--- Save selecionado ---");
    if (saveCount == 0) {
        addLine(botLines, &botLineCount, COL_CLOUD, "Nenhum save selecionado.");
        addLine(botLines, &botLineCount, COL_CLOUD, "Faca backup no Checkpoint e aperte X.");
    } else {
        SaveInfo *s = &saves[selected];
        char nameT[36]; truncLine(nameT, s->name, 32);
        addLine(botLines, &botLineCount, COL_CLOUD, "Nome: %s", nameT);
        addLine(botLines, &botLineCount, COL_CLOUD, "Tamanho: %ld KB", (long)(s->size / 1024));
        if (s->moneyFound != 0) {
            addLine(botLines, &botLineCount, COL_CLOUD, "Dinheiro: %u cents", (unsigned int)s->money);
            if (s->money == (u32)MONEY_MAX_CENTS) {
                addLine(botLines, &botLineCount, COL_GREEN, "Copias: %d | Status: JA NO MAX!", (int)s->moneyCopies);
            } else {
                addLine(botLines, &botLineCount, COL_CLOUD, "Copias: %d | Status: %s", (int)s->moneyCopies, s->status);
            }
        } else {
            addLine(botLines, &botLineCount, COL_RED, "Dinheiro: nao achado");
            addLine(botLines, &botLineCount, COL_RED, "Status: %s", s->status);
        }
        char fileT[40]; truncLine(fileT, s->file, 30);
        addLine(botLines, &botLineCount, COL_GRAY, "Arq: %s", fileT);
    }
    addLine(botLines, &botLineCount, COL_GRAY, "--------------------------------------");
    /* Perguntas de confirmacao/saida e mensagens de operacao. */
    if (needConfirmExit != 0) {
        addLine(botLines, &botLineCount, COL_RED, "Aperte B de novo pra sair");
        addLine(botLines, &botLineCount, COL_RED, "ou A pra continuar no Homebrew.");
    } else if (needConfirmAddAll != 0) {
        addLine(botLines, &botLineCount, COL_GREEN, "Aperte A de novo pra confirmar!");
    } else {
        /* A mensagem pode ter 2 linhas separadas por '\n'. */
        char msgCopy[128]; snprintf(msgCopy, sizeof(msgCopy), "%s", msg);
        char *line = msgCopy;
        for (char *p = msgCopy; ; p++) {
            if ((*p == '\n') || (*p == '\0')) {
                char end = *p; *p = '\0';
                if (line[0] != '\0') { addLine(botLines, &botLineCount, msgColor, "%s", line); }
                if (end == '\0') { break; }
                line = p + 1;
            }
        }
    }
    addLine(botLines, &botLineCount, COL_SUN, "Aviso: sem recalculo de checksum.");
    addLine(botLines, &botLineCount, COL_SUN, "Se o jogo recusar, Y restaura .bak");
}
static void drawUI(void) {
    buildTopLines();
    buildBotLines();
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
    /* Tela de cima: fundo top.png + painel + texto. */
    C2D_TargetClear(topTarget, C2D_Color32(0, 0, 0, 255));
    C2D_SceneBegin(topTarget);
    if (bgOk != 0) { C2D_DrawImageAt(imgTop, 0.0f, 0.0f, 0.0f, NULL, 1.0f, 1.0f); }
    else { C2D_DrawRectSolid(0.0f, 0.0f, 0.0f, 400.0f, 240.0f, C2D_Color32(0, 40, 80, 255)); }
    C2D_DrawRectSolid(0.0f, 56.0f, 0.1f, 400.0f, 184.0f, COL_PANEL);
    for (int i = 0; i < topLineCount; i++) {
        drawTextLine(topLines[i].text, 8.0f, (float)(UI_TOP_Y + 13 + i * UI_TOP_STEP), topLines[i].color);
    }
    /* Tela de baixo: fundo bottom.png (praia) + painel + texto. */
    C2D_TargetClear(botTarget, C2D_Color32(0, 0, 0, 255));
    C2D_SceneBegin(botTarget);
    if (bgOk != 0) { C2D_DrawImageAt(imgBot, 0.0f, 0.0f, 0.0f, NULL, 1.0f, 1.0f); }
    else { C2D_DrawRectSolid(0.0f, 0.0f, 0.0f, 320.0f, 240.0f, C2D_Color32(0, 40, 80, 255)); }
    C2D_DrawRectSolid(0.0f, 0.0f, 0.1f, 320.0f, 240.0f, COL_PANEL);
    for (int i = 0; i < botLineCount; i++) {
        drawTextLine(botLines[i].text, 8.0f, (float)(UI_BOT_Y + 13 + i * UI_BOT_STEP), botLines[i].color);
    }
    C3D_FrameEnd(0);
}
/* Tecla A (e SELECT): "Adicionar Tudo" com confirmacao dupla. Se a
 * pergunta de saida do B estiver aberta, o A cancela a saida em vez
 * de editar. */
static void pressAddAll(void) {
    if (needConfirmExit != 0) {
        needConfirmExit = 0; needConfirmAddAll = 0;
        setMsg("Continuando no Homebrew.", COL_LEAF);
        return;
    }
    if (saveCount == 0) { setMsg("Sem save pra Adicionar Tudo.", COL_RED); return; }
    if (needConfirmAddAll == 0) { needConfirmAddAll = 1; setMsg("Aperte A de novo pra confirmar!", COL_LEAF); return; }
    needConfirmAddAll = 0;
    SaveInfo *s = &saves[selected];
    setMsg("Adicionando tudo, aguarde...", COL_SUN); drawUI();
    int r = doAddAll(s);
    if (r == 0) { setMsg("OK! Tudo adicionado!\nRestaure no Checkpoint.", COL_LEAF); }
    else if (r == 1) { setMsg("Dinheiro ja no MAX!\nItens adicionados!", COL_LEAF); }
    else if (r == 2) { setMsg("Dinheiro no MAX!\nItens nao aplicados aqui.", COL_SUN); }
    else if (r == 3) { setMsg("Ja estava tudo no maximo!", COL_LEAF); }
    else if (r == -1) { setMsg("So funciona em savedataArc.txt.", COL_RED); }
    else if (r == -2) { setMsg("Dinheiro nao achado nesse save.", COL_RED); }
    else if (r == -3) { setMsg("Falha no backup. Nao editei.", COL_RED); }
    else if (r == -4) { setMsg("Arquivo travado. Feche o jogo.", COL_RED); }
    else if (r == -8) { setMsg("Verificacao falhou!\nBackup restaurado.", COL_RED); }
    else if (r == -9) { setMsg("Falhou e NAO restaurei o .bak!", COL_RED); }
    else if (r == -11) { setMsg("Itens falharam. Backup restaurado.", COL_RED); }
    else if (r == -12) { setMsg("Itens falharam e NAO restaurei o .bak!", COL_RED); }
    else if (r == -13) { setMsg("Sem memoria pra editar.", COL_RED); }
    else if (r == -14) { setMsg("Erro ao ler o save.", COL_RED); }
    else if (r == -15) { setMsg("Erro ao escrever no save.", COL_RED); }
    else { setMsg("Erro em Adicionar Tudo. Veja .bak", COL_RED); }
}
int main(int argc, char **argv) {
    (void)argc; (void)argv;
    gfxInitDefault();
    /* Interface V4.3 (citro2d): fundos top.png/bottom.png embutidos nas
     * telas e texto por cima. Sem consoleInit: o console de texto da
     * libctru pintaria o fundo de cada celula de preto opaco e
     * apagaria as imagens. */
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();
    topTarget = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    botTarget = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    textBuf = C2D_TextBufNew(UI_MAX_LINES * 64);
    sheet = C2D_SpriteSheetLoadFromMem(sprites_t3x, sprites_t3x_size);
    if (sheet != NULL) {
        imgTop = C2D_SpriteSheetGetImage(sheet, 0);
        imgBot = C2D_SpriteSheetGetImage(sheet, 1);
        bgOk = 1;
    }
    /* msgColor nao pode ser inicializado na declaracao (C2D_Color32 nao
     * e expressao constante): atribui aqui, antes do primeiro uso. */
    msgColor = COL_GREEN;
    scanSaves(); refreshAllMoney();
    if (saveCount == 0) { setMsg("Nenhum save. Abra o Checkpoint\ne faca backup.", COL_RED); } else { setMsg("V4.3 pronta. Escolha um save.", COL_LEAF); }
    drawUI();
    while (aptMainLoop()) {
        hidScanInput(); u32 kDown = hidKeysDown(); int acted = 0;
        if ((kDown & KEY_DUP) != 0) { if (saveCount > 0) { selected = (selected + saveCount - 1) % saveCount; } needConfirmAddAll = 0; needConfirmExit = 0; acted = 1; }
        if ((kDown & KEY_DDOWN) != 0) { if (saveCount > 0) { selected = (selected + 1) % saveCount; } needConfirmAddAll = 0; needConfirmExit = 0; acted = 1; }
        if ((kDown & KEY_X) != 0) { scanSaves(); refreshAllMoney(); setMsg("Lista atualizada.", COL_SKY); needConfirmAddAll = 0; needConfirmExit = 0; acted = 1; }
        if ((kDown & KEY_A) != 0) { pressAddAll(); acted = 1; }
        else if ((kDown & KEY_SELECT) != 0) { pressAddAll(); acted = 1; }
        if ((kDown & KEY_B) != 0) {
            /* B nao faz mais backup (ele e automatico antes de editar).
             * B agora pergunta se quer sair do app. */
            needConfirmAddAll = 0;
            if (needConfirmExit == 0) { needConfirmExit = 1; setMsg("Aperte B de novo pra sair", COL_RED); }
            else { break; }
            acted = 1;
        }
        if ((kDown & KEY_Y) != 0) {
            needConfirmAddAll = 0; needConfirmExit = 0;
            if (saveCount > 0) {
                SaveInfo *s = &saves[selected];
                if (restoreBackupFile(s)) { refreshAllMoney(); setMsg("Backup restaurado!", COL_LEAF); }
                else { setMsg("Sem backup .bak pra restaurar.", COL_RED); }
            }
            acted = 1;
        }
        if ((kDown & KEY_START) != 0) {
            /* START minimiza: aptJumpToHomeMenu() volta ao menu HOME e
             * so retorna quando o app e reaberto (libctru apt.c), ou
             * seja, o app fica suspenso no menu HOME ate o usuario
             * fecha-lo com X. Depois de voltar, redesenha a tela. */
            needConfirmAddAll = 0; needConfirmExit = 0;
            setMsg("Voltando ao menu HOME...", COL_SKY); drawUI();
            aptJumpToHomeMenu();
            needRedraw = 1;
            setMsg("De volta! Escolha um save.", COL_LEAF);
            acted = 1;
        }
        if ((acted != 0) || (needRedraw != 0)) { drawUI(); needRedraw = 0; }
        gspWaitForVBlank();
    }
    if (sheet != NULL) { C2D_SpriteSheetFree(sheet); }
    if (textBuf != NULL) { C2D_TextBufDelete(textBuf); }
    C2D_Fini();
    C3D_Fini();
    gfxExit(); return 0;
}
