/* region_data.h — dados e logica PURA (sem dependencia de 3DS) do
 * Tomodachi Life Save Editor V4.4: offsets por regiao, contagens de
 * cores validas de roupas/chapeus, CRC16-XMODEM de Mii, deteccao do
 * offset do dinheiro por conteudo e preenchimentos seguros.
 *
 * FONTES (lidas via web, sem clonar repositorio):
 * - kiyoshithekidd/TomodachiLife_3DS_SaveEditior, README "Technical
 *   Details" + source/main.cpp + include/mii_data.h (licenca MIT).
 * - Brionjv (editor VB.NET), via os creditos do repo acima.
 *
 * CONFLITOS CONHECIDOS (nao resolvidos — ver relatorio da V4.4):
 * 1. O CODIGO de referencia usa dinheiro 0x1E4BB8 para US e EU
 *    (default em getMoneyOffset) e bases US para comidas/interiores/
 *    goods/tesouros em TODAS as regioes; a TABELA do README do mesmo
 *    repo diz EU: dinheiro 0x1E4BC8, chapeus 0x1010, interiores
 *    0x17A0, comidas 0x1818, goods 0x1920, tesouros 0x1931. Este
 *    arquivo segue a TABELA para as bases de itens da EU.
 *    VERDADE DE CAMPO (save .bak real do usuario, 1.985.688 bytes):
 *    dinheiro 9170 UNICO no arquivo, em 0x1E4BB8; ilha "Tomodachi"
 *    em 0x1E4BCC; em 0x1E4BC8 ha so o valor 2. Ou seja, o offset US
 *    0x1E4BB8 esta CONFIRMADO. O dinheiro NAO e fixo: cada regiao
 *    tem um candidato canonico (US 0x1E4BB8, EU 0x1E4BC8, JP
 *    0x14BCA8, KR 0x1EFF68) confirmado por conteudo (dinheiro
 *    plausivel + nome da ilha legivel); o outro candidato US/EU so
 *    e usado se o canonico falhar na validacao.
 * 2. Bases de itens de JP/KR (roupas/chapeus/interiores/comidas/
 *    goods/tesouros) nao constam da tabela: aqui usam as bases US,
 *    como faz o codigo de referencia. NAO verificado de forma
 *    independente — a validacao de layout e o .bak sao a rede de
 *    seguranca, e a tela avisa para testar num save descartavel.
 * 3. Title ID do JP: o codigo de referencia usa low 0x00035100
 *    (0004000000035100); aceitamos tambem 00040000000EC300.
 * 4. Nao existe checksum de arquivo inteiro no savedataArc. O unico
 *    checksum e o CRC16-XMODEM por Mii (abaixo), que este editor nao
 *    altera — so verifica e repara.
 */
#ifndef TOMODACHI_REGION_DATA_H
#define TOMODACHI_REGION_DATA_H

#include <stddef.h>
#include <stdint.h>

#define TL_REGION_US 0
#define TL_REGION_EU 1
#define TL_REGION_JP 2
#define TL_REGION_KR 3
#define TL_REGION_UNKNOWN 4

#define TL_MAX_MIIS 100
#define TL_MONEY_MAX_CENTS 99999999u

/* Contagem de cores validas por item (1..8). Um item com 0 cores NAO
 * existe nessa regiao (bytes 0xFF no save, nunca escrever). Copiado
 * de source/main.cpp do editor de referencia (tabelas
 * CLOTHES_COLOR_COUNTS_US/EU[447] e HATS_COLOR_COUNTS_US/EU[219]).
 * Regra de seguranca: bytes de cor alem de validColors DEVEM ficar
 * 0x00 — escrever neles cria variantes "???" e congela o jogo. */
static const unsigned char TL_CLOTHES_COLORS_US[447] = {
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 5, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 6, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    6, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 5, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 7, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 7, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 7,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
};

static const unsigned char TL_CLOTHES_COLORS_EU[447] = {
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 5, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 7, 7, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
};

static const unsigned char TL_HATS_COLORS_US[219] = {
    8, 8, 8, 8, 8, 8, 0, 8, 6, 8, 0, 0, 6, 6, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0,
    0, 8, 8, 0, 0, 0, 0, 0, 8, 0, 8, 0, 0, 0, 8, 0, 8, 8, 8, 6, 5, 6, 4, 6,
    8, 8, 8, 8, 8, 0, 8, 8, 8, 8, 7, 8, 8, 7, 7, 8, 5, 8, 7, 6, 8, 8, 8, 8,
    0, 8, 8, 8, 6, 1, 8, 8, 8, 8, 8, 7, 6, 8, 7, 8, 8, 8, 8, 8, 8, 8, 8, 7,
    7, 8, 8, 8, 6, 7, 8, 8, 8, 8, 8, 7, 7, 8, 5, 8, 6, 0, 0, 6, 8, 8, 8, 7,
    8, 6, 8, 8, 8, 7, 7, 6, 8, 7, 0, 5, 5, 8, 0, 8, 5, 4, 8, 4, 7, 6, 8, 0,
    0, 0, 0, 8, 8, 8, 8, 8, 8, 0, 0, 8, 0, 8, 4, 6, 6, 0, 7, 7, 6, 0, 0, 8,
    1, 0, 0, 8, 8, 6, 6, 8, 7, 5, 7, 0, 5, 0, 0, 8, 0, 7, 7, 0, 8, 8, 0, 0,
    8, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 6, 0, 0, 7, 6, 6, 6, 6, 0, 6, 5, 5, 0,
    7, 0, 8,
};

static const unsigned char TL_HATS_COLORS_EU[219] = {
    8, 8, 8, 8, 7, 8, 0, 8, 6, 8, 0, 0, 6, 6, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0,
    0, 0, 8, 8, 0, 0, 0, 8, 0, 8, 0, 0, 0, 8, 0, 8, 8, 8, 6, 5, 6, 4, 6, 8,
    6, 8, 8, 8, 8, 0, 8, 8, 8, 8, 7, 8, 8, 7, 7, 8, 5, 8, 7, 6, 8, 8, 8, 8,
    0, 8, 8, 8, 6, 1, 8, 8, 8, 8, 8, 7, 6, 8, 7, 8, 8, 8, 8, 8, 8, 8, 8, 7,
    7, 8, 8, 8, 6, 7, 8, 8, 8, 8, 8, 7, 7, 8, 5, 8, 6, 0, 0, 6, 8, 8, 8, 7,
    8, 6, 8, 8, 8, 7, 7, 6, 8, 7, 0, 5, 5, 8, 0, 8, 5, 4, 8, 4, 6, 6, 8, 0,
    0, 0, 0, 8, 8, 8, 8, 8, 8, 0, 0, 8, 0, 8, 4, 6, 6, 0, 7, 7, 6, 0, 0, 8,
    1, 0, 0, 8, 8, 6, 6, 5, 7, 5, 7, 0, 5, 0, 0, 8, 0, 7, 7, 0, 8, 8, 0, 0,
    8, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 6, 0, 0, 7, 6, 6, 6, 6, 0, 6, 5, 5, 0,
    7, 0, 8,
};

/* Tabela de offsets por regiao. Bases de itens da EU seguem a tabela do
 * README do editor de referencia (ver conflito 1 no topo). Bases de
 * itens de JP/KR usam as bases US, como o codigo de referencia (ver
 * conflito 2). Dinheiro/ilha NAO sao fixos aqui: sao candidatos para
 * deteccao por conteudo (tl_detect_money_offset). Tamanhos: JP
 * 1.360.488 (0x14BD68), KR 2.031.176 (0x1F0048), US/EU ~1.986.560. */
typedef struct {
    int id;
    const char *name;        /* "US" / "EU" / "JP" / "KR" */
    const char *titleId;     /* Title ID completo do Checkpoint */
    const char *titleIdAlt;  /* alias aceito (JP), ou NULL */
    long sizeApprox;
    long clothesBase; int clothesCount;
    long hatsBase; int hatsSlots;
    long interiorsBase; int interiorsCount;
    long foodsBase; int foodsCount;
    long goodsBase; int goodsCount;
    long treasuresBase; int treasuresCount;
    long specialBase; int specialSlots; /* 48 slots, janela de 49 bytes */
    long miiBase; long miiStride;
    long moneyCand[2]; long islandCand[2]; int moneyCandCount;
    const unsigned char *clothesColors;
    const unsigned char *hatsColors;
} TlRegionInfo;

static const TlRegionInfo TL_REGIONS[4] = {
    { TL_REGION_US, "US", "000400000008C300", NULL, 1986560,
      0x0030, 447, 0x0FF8, 219, 0x1778, 102, 0x17F0, 231, 0x18F0, 18,
      0x1902, 152, 0x19E2, 48, 0x1C70, 0x660,
      { 0x1E4BB8, 0x1E4BC8 }, { 0x1E4BCC, 0x1E4BD4 }, 2,
      TL_CLOTHES_COLORS_US, TL_HATS_COLORS_US },
    { TL_REGION_EU, "EU", "000400000008C400", NULL, 1986560,
      0x0030, 447, 0x1010, 219, 0x17A0, 102, 0x1818, 252, 0x1920, 17,
      0x1931, 155, 0x1A14, 48, 0x1C70, 0x660,
      { 0x1E4BC8, 0x1E4BB8 }, { 0x1E4BD4, 0x1E4BCC }, 2,
      TL_CLOTHES_COLORS_EU, TL_HATS_COLORS_EU },
    { TL_REGION_JP, "JP", "0004000000035100", "00040000000EC300", 1360488,
      0x0030, 447, 0x0FF8, 219, 0x1778, 102, 0x17F0, 231, 0x18F0, 18,
      0x1902, 152, 0x19B0, 48, 0x1C40, 0x590,
      { 0x14BCA8, 0 }, { 0x14BCBC, 0 }, 1,
      TL_CLOTHES_COLORS_US, TL_HATS_COLORS_US },
    { TL_REGION_KR, "KR", "000400000008C500", NULL, 2031176,
      0x0030, 447, 0x0FF8, 219, 0x1778, 102, 0x17F0, 231, 0x18F0, 18,
      0x1902, 152, 0x1A46, 48, 0x1C70, 0x660,
      { 0x1EFF68, 0 }, { 0x1EFF7C, 0 }, 1,
      TL_CLOTHES_COLORS_US, TL_HATS_COLORS_US },
};

static inline const TlRegionInfo *tl_region_info(int region) {
    if (region < 0 || region > 3) return NULL;
    return &TL_REGIONS[region];
}

/* Tamanho compativel com a regiao (JP/KR tem tamanho exato proprio;
 * US/EU compartilham ~1.986.560). Tolerancia de 2 KB para variacoes
 * de exportacao do Checkpoint. */
static inline int tl_size_matches_region(long size, int region) {
    if (region == TL_REGION_JP) return (size >= 1360488 - 2048) && (size <= 1360488 + 2048);
    if (region == TL_REGION_KR) return (size >= 2031176 - 2048) && (size <= 2031176 + 2048);
    if (region == TL_REGION_US || region == TL_REGION_EU) return (size >= 1986560 - 4096) && (size <= 1986560 + 2048);
    return 0;
}

/* --- CRC16-XMODEM de Mii (unico checksum do savedataArc) --- */
/* polinomio 0x1021, init 0x0000, MSB-first, sem reflexao, sem XOR
 * final. Fica 2 bytes big-endian em slotBase+0x5E e cobre os
 * primeiros 0x5E (94) bytes do slot. Transcrito de
 * include/mii_data.h do editor de referencia. */
static inline uint16_t tl_crc16_xmodem(const unsigned char *data, size_t len) {
    uint16_t crc = 0x0000;
    for (size_t idx = 0; idx < len; idx++) {
        unsigned char b = data[idx];
        for (int i = 0; i < 8; i++) {
            int bit = ((b >> (7 - i)) & 1) != 0;
            int c15 = ((crc >> 15) & 1) != 0;
            crc = (uint16_t)(crc << 1);
            if (c15 ^ bit) crc ^= 0x1021;
        }
    }
    return crc;
}

/* Offset do flag "Mii registrado" dentro do slot: slotBase+0x658
 * (US/EU/KR) ou slotBase+0x588 (JP). */
static inline long tl_mii_regflag_off(const TlRegionInfo *reg, int slot) {
    long slotBase = reg->miiBase + (long)slot * reg->miiStride;
    return slotBase + ((reg->id == TL_REGION_JP) ? 0x588 : 0x658);
}

/* Conta (sem escrever) quantos Miis registrados tem CRC quebrado.
 * Retorna o numero de quebrados; outChecked recebe os registrados
 * conferidos (0 se a regiao/tamanho nao permitir conferir). */
static inline int tl_count_mii_crc_broken(const unsigned char *data, long size,
                                          const TlRegionInfo *reg,
                                          int *outChecked) {
    int checked = 0, broken = 0;
    for (int slot = 0; slot < TL_MAX_MIIS; slot++) {
        long slotBase = reg->miiBase + (long)slot * reg->miiStride;
        if (slotBase + 0x60 > size) break;
        long regOff = tl_mii_regflag_off(reg, slot);
        if (regOff >= size) break;
        if (data[regOff] != 1) continue;
        uint16_t crc = tl_crc16_xmodem(data + slotBase, 0x5E);
        unsigned int stored = ((unsigned int)data[slotBase + 0x5E] << 8)
                            | (unsigned int)data[slotBase + 0x5F];
        checked++;
        if (stored != crc) broken++;
    }
    if (outChecked) *outChecked = checked;
    return broken;
}

/* Repara no buffer os CRCs quebrados dos Miis registrados. Retorna
 * quantos foram reparados. Nao toca em slots nao registrados. */
static inline int tl_repair_mii_crc(unsigned char *data, long size,
                                    const TlRegionInfo *reg) {
    int fixed = 0;
    for (int slot = 0; slot < TL_MAX_MIIS; slot++) {
        long slotBase = reg->miiBase + (long)slot * reg->miiStride;
        if (slotBase + 0x60 > size) break;
        long regOff = tl_mii_regflag_off(reg, slot);
        if (regOff >= size) break;
        if (data[regOff] != 1) continue;
        uint16_t crc = tl_crc16_xmodem(data + slotBase, 0x5E);
        unsigned int stored = ((unsigned int)data[slotBase + 0x5E] << 8)
                            | (unsigned int)data[slotBase + 0x5F];
        if (stored != crc) {
            data[slotBase + 0x5E] = (unsigned char)((crc >> 8) & 0xFF);
            data[slotBase + 0x5F] = (unsigned char)(crc & 0xFF);
            fixed++;
        }
    }
    return fixed;
}

/* --- Deteccao do dinheiro / nome da ilha por conteudo --- */
/* Nome da ilha: 10 caracteres UTF-16LE. Legivel = pelo menos 1
 * caractere, todos imprimiveis (sem controles, sem 0xFFFE/0xFFFF,
 * sem surrogate solto). Aceita ASCII e kana/kanji (JP). */
static inline int tl_island_name_legible(const unsigned char *data, long size,
                                         long islandOff) {
    if (islandOff < 0 || islandOff + 20 > size) return 0;
    int seen = 0;
    for (int i = 0; i < 10; i++) {
        unsigned int ch = (unsigned int)data[islandOff + i * 2]
                        | ((unsigned int)data[islandOff + i * 2 + 1] << 8);
        if (ch == 0) break;
        if (ch < 0x20 || ch == 0xFFFE || ch == 0xFFFF) return 0;
        if (ch >= 0xD800 && ch <= 0xDFFF) return 0;
        seen++;
    }
    return seen > 0;
}

static inline void tl_island_name_to_ascii(const unsigned char *data, long size,
                                           long islandOff, char *out, size_t outSz) {
    if (outSz == 0) return;
    out[0] = '\0';
    if (islandOff < 0 || islandOff + 20 > size) return;
    size_t pos = 0;
    for (int i = 0; i < 10 && pos + 1 < outSz; i++) {
        unsigned int ch = (unsigned int)data[islandOff + i * 2]
                        | ((unsigned int)data[islandOff + i * 2 + 1] << 8);
        if (ch == 0) break;
        out[pos++] = (ch < 0x80) ? (char)ch : '?';
    }
    out[pos] = '\0';
}

/* Pontuacao de um candidato (dinheiro, ilha): dinheiro plausivel
 * (0 < v <= 99.999.999) vale 2, ilha legivel vale 2. Empate se
 * resolve pela ordem dos candidatos (o canonico primeiro). */
static inline int tl_score_money_candidate(const unsigned char *data, long size,
                                           long moneyOff, long islandOff) {
    if (moneyOff < 0 || islandOff < 0) return 0;
    if (moneyOff + 4 > size) return 0;
    if (islandOff + 20 > size) return 0;
    int score = 0;
    uint32_t m = (uint32_t)data[moneyOff]
               | ((uint32_t)data[moneyOff + 1] << 8)
               | ((uint32_t)data[moneyOff + 2] << 16)
               | ((uint32_t)data[moneyOff + 3] << 24);
    if (m > 0 && m <= TL_MONEY_MAX_CENTS) score += 2;
    if (tl_island_name_legible(data, size, islandOff)) score += 2;
    return score;
}

/* Escolhe o melhor candidato de dinheiro/ilha da regiao. Retorna o
 * indice do candidato (0..) ou -1 se nenhum pontuar >= 2. */
static inline int tl_detect_money_offset(const unsigned char *data, long size,
                                         const TlRegionInfo *reg,
                                         long *outMoneyOff, long *outIslandOff) {
    int best = -1, bestScore = 0;
    for (int i = 0; i < reg->moneyCandCount; i++) {
        int s = tl_score_money_candidate(data, size, reg->moneyCand[i], reg->islandCand[i]);
        if (s > bestScore) { bestScore = s; best = i; }
    }
    if (best < 0 || bestScore < 2) return -1;
    if (outMoneyOff) *outMoneyOff = reg->moneyCand[best];
    if (outIslandOff) *outIslandOff = reg->islandCand[best];
    return best;
}

/* Busca global por conteudo em todas as regioes (fallback quando nao ha
 * Title ID nem tamanho proprio). Devolve 1 e preenche *regionOut,
 * *moneyOffOut e *islandOffOut; 0 se nada pontuar >= 2. Desempates:
 * maior pontuacao; depois maior valor de dinheiro; depois o candidato
 * CANONICO da regiao (o offset 0x1E4BC8 e canonico da EU e alternativo
 * da US — sem Title ID, um save com o dinheiro la e tratado como EU;
 * um save US tem o dinheiro no canonico US 0x1E4BB8, confirmado no
 * .bak real, entao o empate 9170 vs 2 nao chega a acontecer la). */
static inline int tl_detect_money_offset_global(const unsigned char *data, long size, int *regionOut, long *moneyOffOut, long *islandOffOut) {
    int bestScore = 0; int bestRegion = TL_REGION_UNKNOWN;
    long bestMO = -1, bestIO = -1; int bestCand = -1; uint32_t bestMoney = 0;
    for (int r = 0; r < 4; r++) {
        const TlRegionInfo *reg = tl_region_info(r);
        for (int i = 0; i < reg->moneyCandCount; i++) {
            int s = tl_score_money_candidate(data, size, reg->moneyCand[i], reg->islandCand[i]);
            if (s < 2) { continue; }
            uint32_t m = (uint32_t)data[reg->moneyCand[i]]
                       | ((uint32_t)data[reg->moneyCand[i] + 1] << 8)
                       | ((uint32_t)data[reg->moneyCand[i] + 2] << 16)
                       | ((uint32_t)data[reg->moneyCand[i] + 3] << 24);
            if ((s > bestScore) || ((s == bestScore) && (m > bestMoney)) ||
                ((s == bestScore) && (m == bestMoney) && (i == 0) && (bestCand != 0))) {
                bestScore = s; bestRegion = r; bestMO = reg->moneyCand[i];
                bestIO = reg->islandCand[i]; bestCand = i; bestMoney = m;
            }
        }
    }
    if (bestRegion == TL_REGION_UNKNOWN) { return 0; }
    *regionOut = bestRegion; *moneyOffOut = bestMO; *islandOffOut = bestIO;
    return 1;
}

/* --- Preenchimentos seguros (nunca escrevem 0xFF) --- */
/* Regra conservadora (a mesma da V4.3): so bytes 0xFD (travado) ou
 * 0x00 (vazio) viram val. Bytes com outro valor (item ja obtido,
 * 0xFE = qtd 0, 0xFF = nao existe) nunca sao tocados. */
static inline int tl_fill_range_1byte(unsigned char *data, long size,
                                      long start, long count, unsigned char val) {
    int changed = 0;
    if (count <= 0) return 0;
    if (start < 0) { count += start; start = 0; }
    if (count <= 0) return 0;
    long end = start + count;
    if (end > size) end = size;
    for (long i = start; i < end; i++) {
        if (data[i] == 0xFD || data[i] == 0x00) { data[i] = val; changed++; }
    }
    return changed;
}

/* Roupas/chapeus: cada item tem 8 bytes (1 por cor), mas so os bytes
 * 0..validColors-1 podem ser escritos; os demais DEVEM ficar 0x00.
 * Itens com 0 cores nao existem na regiao e sao pulados. */
static inline int tl_fill_colors(unsigned char *data, long size,
                                 long base, int itemCount,
                                 const unsigned char *colorCounts,
                                 unsigned char val) {
    int changed = 0;
    for (int item = 0; item < itemCount; item++) {
        int valid = (colorCounts != NULL) ? (int)colorCounts[item] : 8;
        if (valid <= 0) continue;
        if (valid > 8) valid = 8;
        for (int c = 0; c < valid; c++) {
            long off = base + (long)item * 8 + c;
            if (off < 0 || off >= size) continue;
            if (data[off] == 0xFD || data[off] == 0x00) { data[off] = val; changed++; }
        }
    }
    return changed;
}

/* Comidas especiais: janela de 49 bytes a partir da base regional,
 * PULANDO o byte +1 (campo desconhecido — escrever nele corrompe,
 * segundo o editor de referencia). */
static inline int tl_fill_special_foods(unsigned char *data, long size,
                                        long base, unsigned char val) {
    int changed = 0;
    for (long i = 0; i < 49; i++) {
        if (i == 1) continue;
        long off = base + i;
        if (off < 0 || off >= size) continue;
        if (data[off] == 0xFD || data[off] == 0x00) { data[off] = val; changed++; }
    }
    return changed;
}

#endif /* TOMODACHI_REGION_DATA_H */
