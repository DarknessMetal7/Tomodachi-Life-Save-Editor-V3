#pragma GCC diagnostic ignored "-Wmisleading-indentation"
#pragma GCC diagnostic ignored "-Wformat"
#pragma GCC diagnostic ignored "-Wformat-extra-args"
#pragma GCC diagnostic ignored "-Wint-conversion"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wunused-variable"
#include <3ds.h>
#include <citro2d.h>
#include "sprites_t3x.h" /* Gerada pelo bin2o no build (ver comentario abaixo). */
#include "region_data.h" /* V4.4: offsets por regiao, cores validas, CRC16 de Mii. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include "bgm.h" /* BGM do menu em loop (NDSP, romfs:/bgm.wav) */
#include "logo_som.h"
#include "logo_efeito.h" /* fade/zoom/brilho da logo */ /* riff oficial da logo Team Darkness Metal */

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
/* A V4.3 procurava o dinheiro com uma varredura heuristica nos ultimos
 * 128 KB e escrevia em TODAS as copias do valor achado. Isso foi
 * REMOVIDO na V4.4: a varredura achou "14 cents" num save US cujo
 * dinheiro real e $91.70, e escrever em copias erradas corrompe o
 * save. Agora o dinheiro e lido e escrito num UNICO offset, detectado
 * por conteudo (ver region_data.h: tl_detect_money_offset). Nunca
 * mais offset fixo e nunca mais "todas as copias". */

typedef struct {
    char name[64];
    char folder[MAX_PATH];
    char file[MAX_PATH];
    long size;
    u32 money;
    long moneyOffset;
    int moneyFound;
    int moneyCand;      /* indice do candidato de dinheiro/ilha detectado */
    int region;         /* TL_REGION_US/EU/JP/KR ou TL_REGION_UNKNOWN */
    int regionManual;   /* 1 quando o usuario trocou a regiao com L/R */
    char regionSrc[12]; /* "titulo", "tamanho", "conteudo" ou "manual" */
    char islandName[24];/* nome da ilha em ASCII ('?' p/ nao-ASCII) */
    int miiChecked;     /* Miis registrados com CRC conferido */
    int miiBroken;      /* deles, quantos tem CRC quebrado */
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
static C2D_Image imgLogo; /* logo Team Darkness Metal: ultimo indice do atlas (10) */
static int bgOk = 0;
static int logoOk = 0;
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

/* Grava via temporario + rename, checando fwrite/fclose e o tamanho
 * final — mesmo padrao do Editor/Cloner Pokemon (auditoria
 * 2026-12-20: o Tomodachi ainda gravava direto no save com fclose
 * sem conferir; falha no meio deixava arquivo misto/truncado e so o
 * .bak salvava). Se qualquer passo falhar, o destino fica intacto. */
static long fileSizeOf(const char *path) {
    FILE *f = fopen(path, "rb"); if (!f) { return -1; }
    fseek(f, 0, SEEK_END); long sz = ftell(f); fclose(f);
    return sz;
}
static int writeBufferAtomic(const char *path, const unsigned char *buf, long size) {
    char tmp[MAX_PATH + 16]; snprintf(tmp, sizeof(tmp), "%s.tmp", path);
    if (!path || !buf || size <= 0) { return 0; }
    FILE *f = fopen(tmp, "wb"); if (!f) { return 0; }
    if (fwrite(buf, 1, (size_t)size, f) != (size_t)size) { fclose(f); remove(tmp); return 0; }
    if (fclose(f) != 0) { remove(tmp); return 0; }
    if (fileSizeOf(tmp) != size) { remove(tmp); return 0; }
    if (rename(tmp, path) != 0) { remove(tmp); return 0; }
    return fileSizeOf(path) == size;
}
static int copyFileAtomic(const char *src, const char *dst) {
    char tmp[MAX_PATH + 16]; snprintf(tmp, sizeof(tmp), "%s.tmp", dst);
    FILE *in = fopen(src, "rb"); if (!in) { return 0; }
    FILE *out = fopen(tmp, "wb");
    if (!out) { fclose(in); return 0; }
    unsigned char buf[8192]; size_t n = 0; int ok = 1;
    while ((n = fread(buf, 1, sizeof(buf), in)) > 0) {
        if (fwrite(buf, 1, n, out) != n) { ok = 0; break; }
    }
    if (ferror(in)) { ok = 0; }
    if (fclose(out) != 0) { ok = 0; }
    fclose(in);
    if (!ok || fileSizeOf(tmp) != fileSizeOf(src)) { remove(tmp); return 0; }
    if (rename(tmp, dst) != 0) { remove(tmp); return 0; }
    return fileSizeOf(dst) == fileSizeOf(src);
}

/* Restaura o arquivo a partir do .bak. Retorna 1 se conseguiu, 0 se nao.
 * Usado tanto pelo Y quanto pelo caminho de falha da edicao, para a
 * mensagem "backup restaurado" so aparecer quando ele realmente foi.
 * Copia atomica (tmp+rename) com tamanho conferido: um .bak truncado
 * (SD cheio, por exemplo) nao conta como restaurado e nao destroi o
 * arquivo atual no caminho. */
static int restoreBackupFile(SaveInfo *s) {
    char bak[MAX_PATH + 16]; snprintf(bak, sizeof(bak), "%s.bak", s->file);
    return copyFileAtomic(bak, s->file);
}

/* Arquivos .bak sao backups criados pelo proprio app (ou pelo usuario):
 * nunca sao o save principal. Sem este filtro, o teste de nome
 * "savedata" casaria com "savedataArc.bak" e o app editaria o backup
 * em vez do save. */
static int endsWithBak(const char *name) {
    size_t len = strlen(name);
    return (len >= 4) && ((strcmp(name + len - 4, ".bak") == 0) ||
                          (strcmp(name + len - 4, ".tmp") == 0));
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
    s->size = sz; snprintf(s->status, sizeof(s->status), "%s", "OK"); s->moneyOffset = -1; s->region = TL_REGION_UNKNOWN; saveCount++; return 1;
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
    s->size = st.st_size; snprintf(s->status, sizeof(s->status), "%s", "OK"); s->moneyOffset = -1; s->region = TL_REGION_UNKNOWN; saveCount++; return 1;
}
static void scanSaves(void) {
    saveCount = 0; selected = 0; saveScroll = 0;
    const char *bases[] = { "sdmc:/3ds/Checkpoint/saves/000400000008C300 Tomodachi Life", "sdmc:/3ds/Checkpoint/saves/000400000008C300", "sdmc:/3ds/Checkpoint/saves/000400000008C400 Tomodachi Life", "sdmc:/3ds/Checkpoint/saves/000400000008C400", "sdmc:/3ds/Checkpoint/saves/00040000000EC300 Tomodachi Life", "sdmc:/3ds/Checkpoint/saves/00040000000EC300", "sdmc:/3ds/Checkpoint/saves/0004000000035100 Tomodachi Life", "sdmc:/3ds/Checkpoint/saves/0004000000035100", "sdmc:/3ds/Checkpoint/saves/000400000008C500 Tomodachi Life", "sdmc:/3ds/Checkpoint/saves/000400000008C500", NULL };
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
            if ((strstr(e->d_name, "Tomodachi") == NULL) && (strstr(e->d_name, "008C3") == NULL) && (strstr(e->d_name, "008C4") == NULL) && (strstr(e->d_name, "008C5") == NULL) && (strstr(e->d_name, "EC300") == NULL) && (strstr(e->d_name, "0035100") == NULL)) { continue; }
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
/* --- Deteccao de regiao + dinheiro (V4.4) --- */
/* Ordem dos sinais: 1) Title ID no caminho do Checkpoint (primario);
 * 2) tamanho do arquivo (JP/KR tem tamanho proprio); 3) conteudo
 * (dinheiro plausivel + nome da ilha legivel no offset da regiao).
 * O dinheiro NUNCA e procurado por varredura: ele e lido do offset
 * canonico da regiao detectada (US 0x1E4BB8, EU 0x1E4BC8, JP
 * 0x14BCA8, KR 0x1EFF68), e o outro candidato US/EU so e usado se o
 * canonico falhar na validacao. Verdade de campo (.bak real, 23:27):
 * dinheiro 9170 UNICO no arquivo, em 0x1E4BB8; ilha "Tomodachi" em
 * 0x1E4BCC; em 0x1E4BC8 ha so o valor 2. O "14 cents" da V4.3 era a
 * heuristica achando um u32==14 em 0x1E4C83 — nunca mais varredura. */
static int regionFromTitleId(const char *path) {
    if (path == NULL) { return TL_REGION_UNKNOWN; }
    if ((strstr(path, "000400000008C300") != NULL) || (strstr(path, "0008C300") != NULL)) { return TL_REGION_US; }
    if ((strstr(path, "000400000008C400") != NULL) || (strstr(path, "0008C400") != NULL)) { return TL_REGION_EU; }
    if ((strstr(path, "0004000000035100") != NULL) || (strstr(path, "00035100") != NULL) || (strstr(path, "00040000000EC300") != NULL)) { return TL_REGION_JP; }
    if ((strstr(path, "000400000008C500") != NULL) || (strstr(path, "0008C500") != NULL)) { return TL_REGION_KR; }
    return TL_REGION_UNKNOWN;
}
static int detectRegionFor(SaveInfo *s, unsigned char *buf, long sz) {
    int region = TL_REGION_UNKNOWN;
    const char *src = "?";
    int manualMode = (s->regionManual != 0) && (s->region != TL_REGION_UNKNOWN);
    if (manualMode != 0) {
        region = s->region; src = "manual";
    } else {
        region = regionFromTitleId(s->folder);
        if (region == TL_REGION_UNKNOWN) { region = regionFromTitleId(s->file); }
        if (region != TL_REGION_UNKNOWN) { src = "titulo"; }
        else if (tl_size_matches_region(sz, TL_REGION_JP)) { region = TL_REGION_JP; src = "tamanho"; }
        else if (tl_size_matches_region(sz, TL_REGION_KR)) { region = TL_REGION_KR; src = "tamanho"; }
    }
    long moneyOff = -1, islandOff = -1;
    int cand = -1;
    if (region != TL_REGION_UNKNOWN) {
        const TlRegionInfo *ri = tl_region_info(region);
        cand = tl_detect_money_offset(buf, sz, ri, &moneyOff, &islandOff);
    }
    if ((cand < 0) && (manualMode == 0)) {
        /* Canonico nao validou (ou nao ha pista de regiao): busca
         * global por conteudo. No modo manual NAO ha busca global:
         * a regiao escolhida pelo usuario vale, e a falha aparece
         * como dinheiro nao confirmado em vez de trocar a regiao
         * por baixo dos panos. */
        int gRegion = TL_REGION_UNKNOWN; long gMO = -1, gIO = -1;
        if (tl_detect_money_offset_global(buf, sz, &gRegion, &gMO, &gIO) != 0) {
            region = gRegion; moneyOff = gMO; islandOff = gIO; src = "conteudo";
            cand = (gMO == tl_region_info(gRegion)->moneyCand[0]) ? 0 : 1;
        }
    }
    if ((cand < 0) || (region == TL_REGION_UNKNOWN)) { return 0; }
    s->region = region; s->moneyOffset = moneyOff; s->moneyCand = cand;
    snprintf(s->regionSrc, sizeof(s->regionSrc), "%s", src);
    tl_island_name_to_ascii(buf, sz, islandOff, s->islandName, sizeof(s->islandName));
    s->money = readLE32(buf + moneyOff);
    s->moneyFound = 1;
    return 1;
}
static void readMoneyFor(SaveInfo *s) {
    FILE *f = fopen(s->file, "rb"); if (!f) { snprintf(s->status, sizeof(s->status), "%s", "ERRO ABRIR"); return; }
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    if ((sz < 10000) || (sz > 8000000)) { fclose(f); snprintf(s->status, sizeof(s->status), "%s", "TAMANHO ESTRANHO"); return; }
    unsigned char *buf = (unsigned char*)malloc((size_t)sz); if (!buf) { fclose(f); snprintf(s->status, sizeof(s->status), "%s", "SEM MEMORIA"); return; }
    if (fread(buf, 1, (size_t)sz, f) != (size_t)sz) { free(buf); fclose(f); snprintf(s->status, sizeof(s->status), "%s", "ERRO LER"); return; }
    fclose(f);
    s->moneyFound = 0; s->moneyOffset = -1; s->moneyCand = -1;
    if (s->regionManual == 0) { s->region = TL_REGION_UNKNOWN; }
    s->islandName[0] = '\0'; s->miiChecked = 0; s->miiBroken = 0;
    if (detectRegionFor(s, buf, sz) == 0) {
        if (s->regionManual != 0) { snprintf(s->status, sizeof(s->status), "%s", "DINH. NAO CONFIRMADO"); }
        else { snprintf(s->status, sizeof(s->status), "%s", "REGIAO NAO DETECTADA"); }
        free(buf); return;
    }
    /* CRC16-XMODEM dos Miis: so CONFERENCIA aqui. O reparo acontece
     * dentro do Adicionar Tudo, depois do backup (nunca editamos
     * Miis, entao um CRC quebrado aqui significa que o save ja veio
     * quebrado de outro lugar). Verdade de campo: 2/2 Miis do .bak
     * real batem. */
    const TlRegionInfo *ri = tl_region_info(s->region);
    s->miiBroken = tl_count_mii_crc_broken(buf, sz, ri, &s->miiChecked);
    if (s->money == (u32)MONEY_MAX_CENTS) { snprintf(s->status, sizeof(s->status), "%s", "JA NO MAX"); }
    else { snprintf(s->status, sizeof(s->status), "%s", "OK"); }
    free(buf);
}
static void refreshAllMoney(void) { for (int i = 0; i < saveCount; i++) { readMoneyFor(&saves[i]); } }
static int doBackup(SaveInfo *s) {
    char bak[MAX_PATH + 16]; snprintf(bak, sizeof(bak), "%s.bak", s->file);
    /* Atomico: nao trunca o .bak anterior antes de o novo estar
     * completo e com o tamanho conferido. */
    return copyFileAtomic(s->file, bak);
}
/* alreadyBackedUp = 1 quando o chamador ja fez o backup desta operacao
 * (o doAddAll faz UM unico backup no inicio e repassa a flag, para o
 * .bak original nao ser sobrescrito no meio do "Adicionar Tudo").
 * V4.4: escreve o dinheiro MAX num UNICO lugar — o offset detectado
 * por regiao/conteudo (s->moneyOffset). A V4.3 escrevia em TODAS as
 * copias do valor achado nos ultimos 128 KB: com o valor errado (14)
 * isso nukearia 0x1E4C83 com 99.999.999. Nunca mais.
 * Retornos: 0 ok; 1 dinheiro ja estava no MAX; -2 dinheiro nao achado;
 * -3 falhou o backup (so quando alreadyBackedUp == 0); -4 nao abriu;
 * -5 sem memoria; -6 erro ao ler; -7 erro ao escrever; -8 verificacao
 * falhou, backup restaurado; -9 falhou E nao consegui restaurar. */
static int editMoney(SaveInfo *s, int alreadyBackedUp) {
    if ((s->moneyFound == 0) || (s->moneyOffset < 0)) { return -2; }
    if (s->money == (u32)MONEY_MAX_CENTS) { return 1; }
    if (alreadyBackedUp == 0) { if (doBackup(s) == 0) { return -3; } }
    FILE *f = fopen(s->file, "r+b"); if (!f) { return -4; }
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    if (s->moneyOffset + 4 > sz) { fclose(f); return -2; }
    unsigned char *buf = (unsigned char*)malloc((size_t)sz); if (!buf) { fclose(f); return -5; }
    if (fread(buf, 1, (size_t)sz, f) != (size_t)sz) { free(buf); fclose(f); return -6; }
    writeLE32(buf + s->moneyOffset, (u32)MONEY_MAX_CENTS);
    fclose(f);
    if (!writeBufferAtomic(s->file, buf, sz)) { free(buf); return -7; }
    free(buf); readMoneyFor(s);
    if (s->money == (u32)MONEY_MAX_CENTS) { return 0; }
    /* A verificacao falhou: restaurar de verdade o .bak antes de avisar.
     * -8 = falhou, mas o backup foi restaurado. -9 = falhou E nao consegui
     * restaurar o backup; o usuario precisa restaurar o .bak a mao. */
    if (restoreBackupFile(s)) { readMoneyFor(s); return -8; }
    return -9;
}
/* --- "Adicionar Tudo" da V2, com as correcoes da revisao da V2 e da V4.4 --- */
static long countValueInRange(unsigned char *data, long size, long start, long end, unsigned char val);
/* Aplica todas as escritas do "Adicionar Tudo" no buffer, usando a
 * tabela da regiao detectada. Retorna quantos bytes mudaram. Regras:
 * - roupas/chapeus: so cores validas da tabela (tl_fill_colors);
 * - comidas/goods: 99; interiores/tesouros: 85;
 * - comidas especiais: janela de 49 bytes pulando o byte +1;
 * - NUNCA escreve 0xFF, nunca sai da tabela exata, nunca toca no
 *   cabecalho 0x00-0x2F (a V2 escrevia la — uma das causas da
 *   corrupcao no teste real de 23:08; o cabecalho tem bytes 0x00 e
 *   ate um possivel checksum/timestamp em 0x10-0x13). */
static int applyAddAllToBuffer(unsigned char *data, long size, const TlRegionInfo *reg) {
    int changed = 0;
    changed += tl_fill_colors(data, size, reg->clothesBase, reg->clothesCount, reg->clothesColors, 0x63);
    changed += tl_fill_colors(data, size, reg->hatsBase, reg->hatsSlots, reg->hatsColors, 0x63);
    changed += tl_fill_range_1byte(data, size, reg->interiorsBase, reg->interiorsCount, 0x55);
    changed += tl_fill_range_1byte(data, size, reg->foodsBase, reg->foodsCount, 0x63);
    changed += tl_fill_range_1byte(data, size, reg->goodsBase, reg->goodsCount, 0x63);
    changed += tl_fill_range_1byte(data, size, reg->treasuresBase, reg->treasuresCount, 0x55);
    changed += tl_fill_special_foods(data, size, reg->specialBase, 0x63);
    return changed;
}
/* Conta quantos bytes das faixas da regiao ja estao com os valores
 * esperados do Adicionar Tudo (0x63 nas faixas de 99, 0x55 nas de
 * 85). Usado na verificacao pos-escrita. */
static long countAddAllValues(unsigned char *data, long size, const TlRegionInfo *reg) {
    long got = 0;
    for (int item = 0; item < reg->clothesCount; item++) {
        int valid = (reg->clothesColors != NULL) ? (int)reg->clothesColors[item] : 8;
        if (valid <= 0) { continue; }
        if (valid > 8) { valid = 8; }
        for (int c = 0; c < valid; c++) {
            long off = reg->clothesBase + (long)item * 8 + c;
            if ((off >= 0) && (off < size) && (data[off] == 0x63)) { got++; }
        }
    }
    for (int item = 0; item < reg->hatsSlots; item++) {
        int valid = (reg->hatsColors != NULL) ? (int)reg->hatsColors[item] : 8;
        if (valid <= 0) { continue; }
        if (valid > 8) { valid = 8; }
        for (int c = 0; c < valid; c++) {
            long off = reg->hatsBase + (long)item * 8 + c;
            if ((off >= 0) && (off < size) && (data[off] == 0x63)) { got++; }
        }
    }
    got += countValueInRange(data, size, reg->interiorsBase, reg->interiorsBase + reg->interiorsCount - 1, 0x55);
    got += countValueInRange(data, size, reg->foodsBase, reg->foodsBase + reg->foodsCount - 1, 0x63);
    got += countValueInRange(data, size, reg->goodsBase, reg->goodsBase + reg->goodsCount - 1, 0x63);
    got += countValueInRange(data, size, reg->treasuresBase, reg->treasuresBase + reg->treasuresCount - 1, 0x55);
    for (long i = 0; i < 49; i++) {
        if (i == 1) { continue; }
        long off = reg->specialBase + i;
        if ((off >= 0) && (off < size) && (data[off] == 0x63)) { got++; }
    }
    return got;
}
/* Validacao pre-escrita (vale para savedataArc E para saves genericos
 * do Checkpoint): o dinheiro no offset detectado tem que ser plausivel
 * e as faixas de itens da regiao tem que ser, em boa parte, bytes
 * 0xFD/0x00. Num arquivo de formato diferente esses offsets teriam
 * dados aleatorios (~0,8% de 0xFD/0x00 ao acaso, contra 5% exigidos
 * aqui). Se falhar, NADA e escrito. */
static int layoutLooksLikeRegion(unsigned char *data, long size, const TlRegionInfo *reg, long moneyOff) {
    if ((moneyOff < 0) || (moneyOff + 4 > size)) { return 0; }
    u32 v = readLE32(data + moneyOff);
    if ((v == 0) || (v > (u32)MONEY_MAX_CENTS)) { return 0; }
    long total = 0, good = 0;
    const long ones[][2] = {
        { reg->interiorsBase, reg->interiorsCount },
        { reg->foodsBase, reg->foodsCount },
        { reg->goodsBase, reg->goodsCount },
        { reg->treasuresBase, reg->treasuresCount },
    };
    for (int k = 0; k < 4; k++) {
        for (long i = 0; i < ones[k][1]; i++) {
            long off = ones[k][0] + i;
            if ((off < 0) || (off >= size)) { continue; }
            total++;
            if ((data[off] == 0xFD) || (data[off] == 0x00)) { good++; }
        }
    }
    const long spans[][2] = {
        { reg->clothesBase, (long)reg->clothesCount * 8 },
        { reg->hatsBase, (long)reg->hatsSlots * 8 },
    };
    for (int k = 0; k < 2; k++) {
        for (long i = 0; i < spans[k][1]; i++) {
            long off = spans[k][0] + i;
            if ((off < 0) || (off >= size)) { continue; }
            total++;
            if ((data[off] == 0xFD) || (data[off] == 0x00)) { good++; }
        }
    }
    for (long i = 0; i < 49; i++) {
        if (i == 1) { continue; }
        long off = reg->specialBase + i;
        if ((off < 0) || (off >= size)) { continue; }
        total++;
        if ((data[off] == 0xFD) || (data[off] == 0x00)) { good++; }
    }
    if (total == 0) { return 0; }
    return (good >= 50) && (good * 20 >= total);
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
 * backup restaurado; -5 verificacao falhou e nao consegui restaurar;
 * -10 regiao/offset nao confirmado ou layout nao confere (nao editei). */
static int addAllForSave(SaveInfo *s) {
    if (strstr(s->file, "savedataArc") == NULL) { return -1; }
    if ((s->region == TL_REGION_UNKNOWN) || (s->moneyFound == 0) || (s->moneyOffset < 0)) { return -10; }
    const TlRegionInfo *reg = tl_region_info(s->region);
    if (doBackup(s) == 0) { return -2; }
    FILE *f = fopen(s->file, "r+b"); if (!f) { return -3; }
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    if (s->moneyOffset + 4 > sz) { fclose(f); return -3; }
    unsigned char *data = (unsigned char*)malloc((size_t)sz); if (!data) { fclose(f); return -3; }
    if (fread(data, 1, (size_t)sz, f) != (size_t)sz) { free(data); fclose(f); return -3; }
    /* Validacao de layout ANTES de escrever qualquer coisa. A V4.3 so
     * validava no caminho generico; o caminho savedataArc escrevia
     * direto — foi assim que o save US foi corrompido em 23:08. */
    if (layoutLooksLikeRegion(data, sz, reg, s->moneyOffset) == 0) { free(data); fclose(f); return -10; }
    /* Dinheiro maximo no offset DETECTADO (US 0x1E4BB8 — confirmado no
     * .bak real: 9170 unico no arquivo). A escrita que a V2 fazia em
     * 0x1C continua REMOVIDA (ver comentario antigo: 0x1C fica dentro
     * da faixa de itens e 0x7F > 0x63 corrompe). */
    writeLE32(data + s->moneyOffset, (u32)MONEY_MAX_CENTS);
    int changed = applyAddAllToBuffer(data, sz, reg);
    /* CRC16-XMODEM dos Miis: nosso editor nao toca em Miis, mas se
     * algum CRC ja estava quebrado, repara aqui (depois do backup, no
     * mesmo buffer). */
    tl_repair_mii_crc(data, sz, reg);
    fclose(f);
    if (!writeBufferAtomic(s->file, data, sz)) { free(data); return -3; }
    free(data);
    /* Verificacao: reler o dinheiro no offset detectado E conferir as
     * faixas de itens da regiao (0x63 nas faixas de 99, 0x55 nas de
     * 85). Se nada foi preenchido (changed == 0), a verificacao passa
     * do mesmo jeito: nao havia nada para adicionar. */
    FILE *vf = fopen(s->file, "rb"); if (!vf) { return -5; }
    unsigned char *chk = (unsigned char*)malloc((size_t)sz); if (!chk) { fclose(vf); return -5; }
    int ok = 0;
    if (fread(chk, 1, (size_t)sz, vf) == (size_t)sz) {
        ok = (readLE32(chk + s->moneyOffset) == (u32)MONEY_MAX_CENTS);
        if (ok != 0) {
            long got = countAddAllValues(chk, sz, reg);
            ok = (changed == 0) || (got > 0);
        }
    }
    free(chk); fclose(vf);
    if (ok) { readMoneyFor(s); return (changed == 0) ? 1 : 0; }
    if (restoreBackupFile(s)) { readMoneyFor(s); return -4; }
    return -5;
}
/* --- "Adicionar Tudo" em saves do Checkpoint que NAO sao savedataArc --- */
/* Aplica so as faixas de itens da regiao detectada num save que nao e
 * savedataArc. O dinheiro ja foi tratado antes por editMoney. As
 * faixas e o offset da V2 foram feitos para o savedataArc.txt; num
 * save do Checkpoint com outro nome, o layout PODE ser o mesmo (o
 * arquivo principal do save tem o mesmo formato), mas nao ha garantia.
 * Por isso, antes de escrever qualquer coisa, a validacao de layout
 * (layoutLooksLikeRegion) verifica se o arquivo "parece" um save da
 * regiao detectada. Se falhar, NADA e escrito. Mesmo assim, nao ha
 * garantia de 100%: teste primeiro num save descartavel, com backup
 * do Checkpoint. Retornos: 0 ok; 1 nada a preencher (ja estava tudo
 * no maximo); -10 layout/regiao nao confere (nao editei nada);
 * -2 falhou o backup (nao editei, so quando alreadyBackedUp == 0);
 * -3 nao abriu/nao leu (nao editei); -11 verificacao falhou, backup
 * restaurado; -12 verificacao falhou e nao consegui restaurar.
 * alreadyBackedUp = 1 quando o chamador (doAddAll) ja fez o backup. */
static int addItemsGeneric(SaveInfo *s, int alreadyBackedUp) {
    if ((s->region == TL_REGION_UNKNOWN) || (s->moneyFound == 0) || (s->moneyOffset < 0)) { return -10; }
    const TlRegionInfo *reg = tl_region_info(s->region);
    if (alreadyBackedUp == 0) { if (doBackup(s) == 0) { return -2; } }
    FILE *f = fopen(s->file, "r+b"); if (!f) { return -3; }
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    if (s->moneyOffset + 4 > sz) { fclose(f); return -3; }
    unsigned char *data = (unsigned char*)malloc((size_t)sz); if (!data) { fclose(f); return -3; }
    if (fread(data, 1, (size_t)sz, f) != (size_t)sz) { free(data); fclose(f); return -3; }
    if (layoutLooksLikeRegion(data, sz, reg, s->moneyOffset) == 0) { free(data); fclose(f); return -10; }
    int changed = applyAddAllToBuffer(data, sz, reg);
    tl_repair_mii_crc(data, sz, reg);
    fclose(f);
    if (!writeBufferAtomic(s->file, data, sz)) { free(data); return -3; }
    free(data);
    /* Verificacao: reler e conferir se as faixas ficaram com os valores
     * esperados (0x63 nas faixas de 99, 0x55 nas de 85). Se nenhuma faixa
     * mudou, a escrita nao pegou e o .bak e restaurado. */
    FILE *vf = fopen(s->file, "rb"); if (!vf) { return -12; }
    unsigned char *chk = (unsigned char*)malloc((size_t)sz); if (!chk) { fclose(vf); return -12; }
    int ok = 0;
    if (fread(chk, 1, (size_t)sz, vf) == (size_t)sz) {
        long got = countAddAllValues(chk, sz, reg);
        ok = (changed == 0) || (got > 0);
    }
    free(chk); fclose(vf);
    if (ok) { readMoneyFor(s); return (changed == 0) ? 1 : 0; }
    if (restoreBackupFile(s)) { readMoneyFor(s); return -11; }
    return -12;
}
/* "Adicionar Tudo" da tecla A (e do SELECT, que continua como atalho).
 * savedataArc.txt: usa os offsets da regiao detectada (addAllForSave).
 * Outro save do Checkpoint: dinheiro no offset detectado (editMoney)
 * e itens pelos offsets da regiao com verificacao de layout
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
 * (dinheiro); -15 erro ao escrever o save (dinheiro);
 * -16 regiao/offset nao confirmado ou layout nao confere (nao editei). */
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
        if (r == -10) { return -16; }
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
/* --- Menu ilustrado V4.5 (grade de categorias, modelo Opcao A) ---
 * SO a camada visual mudou: a logica de save da V4.4 (deteccao de
 * regiao, offsets, cores validas, CRC16, backup .bak, Adicionar Tudo)
 * continua exatamente a mesma. O editor nao edita item a item: a
 * grade mostra as 8 categorias reais que o "Adicionar Tudo" preenche,
 * com icone ilustrado desenhado por nos (gfx/icon_*.png, embutidos no
 * atlas), categoria grande na tela de cima e botoes tocaveis embaixo.
 * Controles preservados: Cima/Baixo escolhe o save, L/R troca a
 * regiao (seguranca!), A/SELECT Adicionar Tudo com confirmacao dupla,
 * Y restaura .bak, X atualiza, B sai, START minimiza. Novo: Esq/Dir
 * navega na grade e a tela de baixo responde ao toque (categorias,
 * setas de save e botoes). Sem busca/lupa: nao ha nomes de itens para
 * buscar, as categorias sao os botoes. */
#define CAT_COUNT 8
static int catSel = 0;
static C2D_Image imgCat[CAT_COUNT];
static int catImgOk = 0;
typedef struct { const char *name; const char *desc1; const char *desc2; } CatInfo;
static const CatInfo CATS[CAT_COUNT] = {
    { "Dinheiro",    "Dinheiro da ilha",        "no maximo." },
    { "Roupas",      "Roupas e conjuntos,",     "so cores validas." },
    { "Chapeus",     "Chapeus e acessorios",    "de cabeca." },
    { "Comidas",     "Comidas da ilha",         "para os Miis." },
    { "Especiais",   "Comidas especiais",       "da ilha." },
    { "Interiores",  "Interiores dos",          "apartamentos." },
    { "Tesouros",    "Tesouros e presentes",    "da ilha." },
    { "Itens",       "Itens e goods",           "da ilha." },
};
/* Layout da tela de baixo (compartilhado com as imagens do resultado):
 * barra de save y6..36, grade 4x2 em y58 (celula 72x62, vao 6),
 * botoes y194..234. */
#define TILE_X0 8
#define TILE_Y0 58
#define TILE_W 72
#define TILE_H 62
#define TILE_GAP 6
static void drawTextS(const char *text, float x, float y, float scale, u32 color) {
    C2D_Text t;
    if (textBuf == NULL) { return; }
    C2D_TextBufClear(textBuf);
    C2D_TextParse(&t, textBuf, text);
    C2D_TextOptimize(&t);
    C2D_DrawText(&t, C2D_WithColor, x, y, 0.5f, scale, scale, color);
}
static float textWidthS(const char *text, float scale) {
    C2D_Text t; float w = 0.0f, h = 0.0f;
    if (textBuf == NULL) { return 0.0f; }
    C2D_TextBufClear(textBuf);
    C2D_TextParse(&t, textBuf, text);
    C2D_TextGetDimensions(&t, scale, scale, &w, &h);
    return w;
}
static void drawTextCenter(const char *text, float cx, float y, float scale, u32 color) {
    drawTextS(text, cx - textWidthS(text, scale) / 2.0f, y, scale, color);
}
static void drawFrame(float x, float y, float w, float h, u32 color, float th) {
    C2D_DrawRectSolid(x, y, 0.4f, w, th, color);
    C2D_DrawRectSolid(x, y + h - th, 0.4f, w, th, color);
    C2D_DrawRectSolid(x, y, 0.4f, th, h, color);
    C2D_DrawRectSolid(x + w - th, y, 0.4f, th, h, color);
}
#define COL_TILE     C2D_Color32(42, 24, 80, 215)
#define COL_TILE_SEL C2D_Color32(95, 55, 170, 235)
#define COL_BTN      C2D_Color32(42, 24, 80, 230)
#define COL_BTN_OK   C2D_Color32(20, 130, 60, 240)
#define COL_BTN_RED  C2D_Color32(150, 40, 50, 240)
/* Linha de quantidade da categoria, com as contagens reais da regiao
 * do save selecionado (US como referencia sem save/regiao). */
static void catCountLine(int cat, char *out, int outSz) {
    int region = TL_REGION_US;
    if ((saveCount > 0) && (saves[selected].region != TL_REGION_UNKNOWN)) { region = saves[selected].region; }
    const TlRegionInfo *ri = tl_region_info(region);
    switch (cat) {
        case 0: snprintf(out, outSz, "Maximo: $999,999.99"); break;
        case 1: snprintf(out, outSz, "%d itens x 99", ri->clothesCount); break;
        case 2: snprintf(out, outSz, "%d espacos x 99", ri->hatsSlots); break;
        case 3: snprintf(out, outSz, "%d itens x 99", ri->foodsCount); break;
        case 4: snprintf(out, outSz, "%d itens x 99", ri->specialSlots); break;
        case 5: snprintf(out, outSz, "%d itens x 85", ri->interiorsCount); break;
        case 6: snprintf(out, outSz, "%d itens x 85", ri->treasuresCount); break;
        default: snprintf(out, outSz, "%d itens x 99", ri->goodsCount); break;
    }
}

/* Logo Team Darkness Metal (2026-12-29): splash de abertura, antes da
 * interface e da BGM. A imagem 400x240 e o ULTIMO item do atlas
 * (gfx/sprites.t3s), pra nao deslocar os indices que ja existiam.
 * Fica ~2,4 s (144 quadros a 60 fps) na tela de cima inteira, sem
 * corte, com a tela de baixo preta; botao/toque nao pula.
 * Retorna 1 pra abrir o app e 0 se o aptMainLoop() pediu pra sair
 * (HOME/fechar durante a logo): nesse caso o main vai direto pra
 * limpeza e sai limpo, sem travar. Se a logo nao carregar
 * (logoOk == 0), retorna 1 na hora: falha da logo nunca impede o
 * app de abrir. Efeito: fade-in/out, zoom sutil centrado ate 100%
 * (sem cortar) e leve pulso de brilho, junto do riff. */
static int mostrarLogoTeam(void) {
    int quadro;
    /* Etapa 1 da intro da desenvolvedora (2026-12-30): texto
     * "Team Darkness Metal Apresenta" por 90 quadros (1,5 s),
     * fade de entrada/saida, fundo preto (sem branco), ANTES
     * da logo com o riff (etapa 2, logo abaixo). NAO pulavel:
     * botao/toque e consumido e ignorado (nao vaza pra UI);
     * so o HOME do sistema fecha: aptMainLoop falso devolve o
     * retorno de saida e o main vai pra limpeza, sem UI/BGM. */
    if (topTarget != NULL && botTarget != NULL) {
        int qa;
        for (qa = 0; qa < LOGO_APRESENTA_QUADROS; qa++) {
            int alfa;
            if (!aptMainLoop()) return 0; /* HOME */
            hidScanInput();
            (void)hidKeysDown(); /* consome: nao pula */
            alfa = logo_apresenta_alfa(qa);
            C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
            C2D_TargetClear(topTarget, C2D_Color32(0, 0, 0, 255));
            C2D_SceneBegin(topTarget);
            drawTextCenter("Team Darkness Metal", 200.0f, 96.0f, 0.70f, COL_WHITE);
            drawTextCenter("Apresenta", 200.0f, 132.0f, 0.52f, COL_MAGENTA);
            if (alfa > 0)
                C2D_DrawRectSolid(0.0f, 0.0f, 0.99f, 400.0f, 240.0f,
                                  C2D_Color32(0, 0, 0, (u8)alfa));
            C2D_TargetClear(botTarget, C2D_Color32(0, 0, 0, 255));
            C2D_SceneBegin(botTarget);
            C3D_FrameEnd(0);
        }
    }
    if (logoOk == 0 || topTarget == NULL || botTarget == NULL) return 1;
    logo_som_tocar(); /* riff junto da logo, antes da UI/BGM */
    for (quadro = 0; quadro < 144; quadro++) {
        if (!aptMainLoop()) { logo_som_parar(); return 0; }
        hidScanInput();
        (void)hidKeysDown(); /* nao pulavel: consome o botao */
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(topTarget, C2D_Color32(0, 0, 0, 255));
        C2D_SceneBegin(topTarget);
        {
            float escala = logo_efeito_escala(quadro);
            int alfa = logo_efeito_alfa(quadro);
            int brilho = logo_efeito_brilho(quadro);
            C2D_DrawImageAt(imgLogo, (400.0f - 400.0f * escala) / 2.0f,
                            (240.0f - 240.0f * escala) / 2.0f, 0.0f, NULL,
                            escala, escala);
            if (brilho > 0)
                C2D_DrawRectSolid(0.0f, 0.0f, 0.85f, 400.0f, 240.0f,
                                  C2D_Color32(255, 255, 255, (u8)brilho));
            if (alfa > 0)
                C2D_DrawRectSolid(0.0f, 0.0f, 0.9f, 400.0f, 240.0f,
                                  C2D_Color32(0, 0, 0, (u8)alfa));
        }
        C2D_TargetClear(botTarget, C2D_Color32(0, 0, 0, 255));
        C2D_SceneBegin(botTarget);
        C3D_FrameEnd(0);
    }
    logo_som_parar(); /* fim/HOME corta o riff antes da BGM */
    return 1;
}

static void drawUI(void) {
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
    /* ---------- Tela de cima: categoria grande + save ---------- */
    C2D_TargetClear(topTarget, C2D_Color32(0, 0, 0, 255));
    C2D_SceneBegin(topTarget);
    if (bgOk != 0) { C2D_DrawImageAt(imgTop, 0.0f, 0.0f, 0.0f, NULL, 1.0f, 1.0f); }
    else { C2D_DrawRectSolid(0.0f, 0.0f, 0.0f, 400.0f, 240.0f, C2D_Color32(30, 16, 60, 255)); }
    C2D_DrawRectSolid(0.0f, 0.0f, 0.1f, 400.0f, 54.0f, COL_PANEL);
    drawTextS("Tomodachi Life - Save Editor", 10.0f, 6.0f, 0.58f, COL_WHITE);
    if (saveCount == 0) {
        drawTextS("NENHUM SAVE ACHADO! Backup no Checkpoint e aperte X.", 10.0f, 30.0f, 0.46f, COL_RED);
    } else {
        SaveInfo *s = &saves[selected];
        char line[96]; char nameT[30]; truncLine(nameT, s->name, 26);
        if (s->region != TL_REGION_UNKNOWN) {
            const TlRegionInfo *ri = tl_region_info(s->region);
            snprintf(line, sizeof(line), "Save %d/%d: %s | Ilha: %s | %s (%s)",
                     selected + 1, saveCount, nameT,
                     (s->islandName[0] != '\0') ? s->islandName : "?",
                     ri->name, s->regionSrc);
        } else {
            snprintf(line, sizeof(line), "Save %d/%d: %s | Regiao nao detectada",
                     selected + 1, saveCount, nameT);
        }
        drawTextS(line, 10.0f, 30.0f, 0.46f, COL_YELLOW);
    }
    /* Painel da categoria selecionada. */
    C2D_DrawRectSolid(8.0f, 60.0f, 0.1f, 384.0f, 128.0f, COL_PANEL);
    C2D_DrawRectSolid(20.0f, 72.0f, 0.2f, 104.0f, 104.0f, COL_TILE);
    drawFrame(20.0f, 72.0f, 104.0f, 104.0f, COL_CYAN, 2.0f);
    if (catImgOk != 0) { C2D_DrawImageAt(imgCat[catSel], 24.0f, 76.0f, 0.3f, NULL, 1.0f, 1.0f); }
    drawTextS(CATS[catSel].name, 140.0f, 72.0f, 0.85f, COL_WHITE);
    drawTextS(CATS[catSel].desc1, 140.0f, 108.0f, 0.52f, COL_GRAY);
    drawTextS(CATS[catSel].desc2, 140.0f, 126.0f, 0.52f, COL_GRAY);
    char cnt[48]; catCountLine(catSel, cnt, sizeof(cnt));
    drawTextS(cnt, 140.0f, 150.0f, 0.55f, COL_YELLOW);
    if ((saveCount > 0) && (saves[selected].moneyFound != 0)) {
        char mline[64];
        snprintf(mline, sizeof(mline), "Dinheiro atual: $%u.%02u",
                 (unsigned int)(saves[selected].money / 100),
                 (unsigned int)(saves[selected].money % 100));
        drawTextS(mline, 140.0f, 168.0f, 0.46f, COL_GREEN);
    }
    /* Mensagem / confirmacao. */
    C2D_DrawRectSolid(8.0f, 194.0f, 0.1f, 384.0f, 40.0f, COL_PANEL);
    if (needConfirmExit != 0) {
        drawTextCenter("Aperte B de novo pra sair, ou A pra continuar.", 200.0f, 206.0f, 0.5f, COL_RED);
    } else if (needConfirmAddAll != 0) {
        drawTextCenter("Aperte A de novo pra confirmar o Adicionar Tudo!", 200.0f, 206.0f, 0.5f, COL_GREEN);
    } else {
        char msgCopy[128]; snprintf(msgCopy, sizeof(msgCopy), "%s", msg);
        char *nl = strchr(msgCopy, '\n');
        if (nl != NULL) {
            *nl = '\0';
            drawTextCenter(msgCopy, 200.0f, 198.0f, 0.48f, msgColor);
            drawTextCenter(nl + 1, 200.0f, 214.0f, 0.48f, msgColor);
        } else {
            drawTextCenter(msgCopy, 200.0f, 206.0f, 0.5f, msgColor);
        }
    }
    /* ---------- Tela de baixo: grade + botoes ---------- */
    C2D_TargetClear(botTarget, C2D_Color32(0, 0, 0, 255));
    C2D_SceneBegin(botTarget);
    if (bgOk != 0) { C2D_DrawImageAt(imgBot, 0.0f, 0.0f, 0.0f, NULL, 1.0f, 1.0f); }
    else { C2D_DrawRectSolid(0.0f, 0.0f, 0.0f, 320.0f, 240.0f, C2D_Color32(30, 16, 60, 255)); }
    C2D_DrawRectSolid(0.0f, 0.0f, 0.1f, 320.0f, 240.0f, C2D_Color32(0, 0, 0, 120));
    /* Barra do save com setas tocaveis. */
    C2D_DrawRectSolid(6.0f, 6.0f, 0.2f, 34.0f, 30.0f, COL_BTN);
    drawTextCenter("<", 23.0f, 12.0f, 0.6f, COL_WHITE);
    C2D_DrawRectSolid(280.0f, 6.0f, 0.2f, 34.0f, 30.0f, COL_BTN);
    drawTextCenter(">", 297.0f, 12.0f, 0.6f, COL_WHITE);
    if (saveCount == 0) {
        drawTextCenter("Nenhum save", 160.0f, 13.0f, 0.52f, COL_RED);
    } else {
        char nameT[34]; truncLine(nameT, saves[selected].name, 30);
        drawTextCenter(nameT, 160.0f, 13.0f, 0.52f, COL_YELLOW);
    }
    drawTextCenter("Cima/Baixo: save   L/R: regiao   Esq/Dir: categoria", 160.0f, 40.0f, 0.4f, COL_GRAY);
    /* Grade 4x2 de categorias. */
    for (int i = 0; i < CAT_COUNT; i++) {
        float x = (float)(TILE_X0 + (i % 4) * (TILE_W + TILE_GAP));
        float y = (float)(TILE_Y0 + (i / 4) * (TILE_H + TILE_GAP));
        C2D_DrawRectSolid(x, y, 0.2f, (float)TILE_W, (float)TILE_H,
                          (i == catSel) ? COL_TILE_SEL : COL_TILE);
        if (i == catSel) { drawFrame(x, y, (float)TILE_W, (float)TILE_H, COL_CYAN, 2.0f); }
        if (catImgOk != 0) {
            C2D_DrawImageAt(imgCat[i], x + 16.0f, y + 3.0f, 0.3f, NULL, 0.42f, 0.42f);
        }
        drawTextCenter(CATS[i].name, x + TILE_W / 2.0f, y + 45.0f, 0.42f,
                       (i == catSel) ? COL_WHITE : COL_GRAY);
    }
    /* Botoes de acao tocaveis (mesmas acoes das teclas A/Y/X). */
    C2D_DrawRectSolid(8.0f, 194.0f, 0.2f, 150.0f, 40.0f,
                      (needConfirmAddAll != 0) ? COL_BTN_OK : COL_BTN);
    if (needConfirmAddAll != 0) { drawFrame(8.0f, 194.0f, 150.0f, 40.0f, COL_GREEN, 2.0f); }
    drawTextCenter((needConfirmAddAll != 0) ? "Confirmar!" : "Adicionar Tudo",
                   83.0f, 205.0f, 0.52f, COL_WHITE);
    C2D_DrawRectSolid(164.0f, 194.0f, 0.2f, 72.0f, 40.0f, COL_BTN);
    drawTextCenter("Restaurar", 200.0f, 205.0f, 0.46f, COL_WHITE);
    C2D_DrawRectSolid(242.0f, 194.0f, 0.2f, 70.0f, 40.0f, COL_BTN);
    drawTextCenter("Atualizar", 277.0f, 205.0f, 0.46f, COL_WHITE);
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
    else if (r == -16) { setMsg("Regiao/layout nao confere.\nNao editei.", COL_RED); }
    else { setMsg("Erro em Adicionar Tudo. Veja .bak", COL_RED); }
}
/* L/R: troca manual da regiao do save selecionado (US -> EU -> JP ->
 * KR -> US). A deteccao automatica (titulo/tamanho/conteudo) continua
 * valendo para os outros saves; o manual so vale para este save ate
 * a lista ser atualizada com X. Depois de trocar, o dinheiro e lido
 * de novo no offset da nova regiao. */
static void cycleRegion(int dir) {
    if (saveCount == 0) { setMsg("Sem save pra trocar regiao.", COL_RED); return; }
    SaveInfo *s = &saves[selected];
    int r = (s->region == TL_REGION_UNKNOWN) ? TL_REGION_US : s->region;
    r = (r + dir + 4) % 4;
    s->region = r; s->regionManual = 1;
    needConfirmAddAll = 0; needConfirmExit = 0;
    readMoneyFor(s);
    const TlRegionInfo *ri = tl_region_info(r);
    char tmp[128];
    if (s->moneyFound != 0) {
        snprintf(tmp, sizeof(tmp), "Regiao manual: %s. Dinheiro %u cents.", ri->name, (unsigned int)s->money);
        setMsg(tmp, COL_LEAF);
    } else {
        snprintf(tmp, sizeof(tmp), "Regiao manual: %s. Nao confirmei offset!", ri->name);
        setMsg(tmp, COL_RED);
    }
}
int main(int argc, char **argv) {
    (void)argc; (void)argv;
    gfxInitDefault();
    int romfsOk = 0;
    /* Interface V4.3 (citro2d): fundos top.png/bottom.png embutidos nas
     * telas e texto por cima. Sem consoleInit: o console de texto da
     * libctru pintaria o fundo de cada celula de preto opaco e
     * apagaria as imagens. A folha de sprites carrega antes da
     * interface e da BGM pra logo Team Darkness Metal abrir o app. */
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
        /* V4.5: icones das categorias (indices 2..9 do atlas). */
        if (C2D_SpriteSheetCount(sheet) >= 2 + CAT_COUNT) {
            for (int i = 0; i < CAT_COUNT; i++) { imgCat[i] = C2D_SpriteSheetGetImage(sheet, 2 + i); }
            catImgOk = 1;
        }
        /* V4.6: logo Team Darkness Metal, ultimo indice do atlas
         * (10 = 2 + CAT_COUNT), sem deslocar os anteriores. */
        if (C2D_SpriteSheetCount(sheet) > 2 + CAT_COUNT) {
            imgLogo = C2D_SpriteSheetGetImage(sheet, 2 + CAT_COUNT);
            logoOk = (imgLogo.tex != NULL) ? 1 : 0;
        }
    }
    /* Logo Team Darkness Metal. Se o HOME/fechar pedir pra sair
     * durante a logo, pula BGM/interface e vai pra limpeza. */
    if (mostrarLogoTeam()) {
    romfsOk = (romfsInit() == 0); /* romfs embutido: so a BGM (bgm.c); falha = sem musica */
    bgmInit();
    /* msgColor nao pode ser inicializado na declaracao (C2D_Color32 nao
     * e expressao constante): atribui aqui, antes do primeiro uso. */
    msgColor = COL_GREEN;
    scanSaves(); refreshAllMoney();
    if (saveCount == 0) { setMsg("Nenhum save. Abra o Checkpoint\ne faca backup.", COL_RED); } else { setMsg("V4.6 pronta. Escolha um save.", COL_LEAF); }
    drawUI();
    while (aptMainLoop()) {
        hidScanInput(); u32 kDown = hidKeysDown(); int acted = 0;
        if ((kDown & KEY_DUP) != 0) { if (saveCount > 0) { selected = (selected + saveCount - 1) % saveCount; } needConfirmAddAll = 0; needConfirmExit = 0; acted = 1; }
        if ((kDown & KEY_DDOWN) != 0) { if (saveCount > 0) { selected = (selected + 1) % saveCount; } needConfirmAddAll = 0; needConfirmExit = 0; acted = 1; }
        if ((kDown & KEY_DLEFT) != 0) { catSel = (catSel + CAT_COUNT - 1) % CAT_COUNT; acted = 1; }
        if ((kDown & KEY_DRIGHT) != 0) { catSel = (catSel + 1) % CAT_COUNT; acted = 1; }
        if ((kDown & KEY_X) != 0) { scanSaves(); refreshAllMoney(); setMsg("Lista atualizada.", COL_SKY); needConfirmAddAll = 0; needConfirmExit = 0; acted = 1; }
        if ((kDown & KEY_TOUCH) != 0) {
            touchPosition tp; hidTouchRead(&tp);
            int tx = tp.px, ty = tp.py;
            if ((ty >= 6) && (ty < 36) && (tx >= 6) && (tx < 40)) {
                if (saveCount > 0) { selected = (selected + saveCount - 1) % saveCount; }
                needConfirmAddAll = 0; needConfirmExit = 0; acted = 1;
            } else if ((ty >= 6) && (ty < 36) && (tx >= 280) && (tx < 314)) {
                if (saveCount > 0) { selected = (selected + 1) % saveCount; }
                needConfirmAddAll = 0; needConfirmExit = 0; acted = 1;
            } else if ((ty >= 194) && (ty < 234) && (tx >= 8) && (tx < 158)) {
                pressAddAll(); acted = 1;
            } else if ((ty >= 194) && (ty < 234) && (tx >= 164) && (tx < 236)) {
                needConfirmAddAll = 0; needConfirmExit = 0;
                if (saveCount > 0) {
                    if (restoreBackupFile(&saves[selected])) { refreshAllMoney(); setMsg("Backup restaurado!", COL_LEAF); }
                    else { setMsg("Sem backup .bak pra restaurar.", COL_RED); }
                }
                acted = 1;
            } else if ((ty >= 194) && (ty < 234) && (tx >= 242) && (tx < 312)) {
                scanSaves(); refreshAllMoney(); setMsg("Lista atualizada.", COL_SKY);
                needConfirmAddAll = 0; needConfirmExit = 0; acted = 1;
            } else {
                for (int i = 0; i < CAT_COUNT; i++) {
                    int x = TILE_X0 + (i % 4) * (TILE_W + TILE_GAP);
                    int y = TILE_Y0 + (i / 4) * (TILE_H + TILE_GAP);
                    if ((tx >= x) && (tx < x + TILE_W) && (ty >= y) && (ty < y + TILE_H)) {
                        catSel = i; acted = 1; break;
                    }
                }
            }
        }
        if ((kDown & KEY_L) != 0) { cycleRegion(-1); acted = 1; }
        if ((kDown & KEY_R) != 0) { cycleRegion(1); acted = 1; }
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
            /* START minimiza no .cia instalado: aptJumpToHomeMenu()
             * volta ao menu HOME e so retorna quando o app e
             * reaberto (libctru apt.c). No .3dsx do Homebrew
             * Launcher nao ha titulo pra suspender e o salto pode
             * crashar (mesma familia do crash de START do Editor,
             * 2026-12-15): la o START sai limpo, igual ao B/B. */
            needConfirmAddAll = 0; needConfirmExit = 0;
            if (envIsHomebrew()) {
                break;
            }
            setMsg("Voltando ao menu HOME...", COL_SKY); drawUI();
            bgmPause();
            aptJumpToHomeMenu();
            bgmResume();
            needRedraw = 1;
            setMsg("De volta! Escolha um save.", COL_LEAF);
            acted = 1;
        }
        if ((acted != 0) || (needRedraw != 0)) { drawUI(); needRedraw = 0; }
        gspWaitForVBlank();
        svcSleepThread(2 * 1000 * 1000LL); /* cede CPU p/ NDSP/BGM: sem desenhar, o vblank retorna na hora e o laco (prioridade 16) sufocava a musica */
    }
    } /* fim do if (mostrarLogoTeam()) */
    /* Saida sem crash (2026-12-22, mesmo defeito do Editor):
     * sincronizar a GPU antes de apagar textura/target. */
    C3D_FrameSync();
    if (sheet != NULL) { C2D_SpriteSheetFree(sheet); }
    if (textBuf != NULL) { C2D_TextBufDelete(textBuf); }
    bgmExit();
    if (romfsOk) romfsExit();
    C2D_Fini();
    if (topTarget != NULL) { C3D_RenderTargetDelete(topTarget); topTarget = NULL; }
    if (botTarget != NULL) { C3D_RenderTargetDelete(botTarget); botTarget = NULL; }
    C3D_Fini();
    gfxExit(); return 0;
}
