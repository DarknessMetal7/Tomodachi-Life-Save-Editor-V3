/* BGM do menu em loop (NDSP) — ver bgm.h.
 * A faixa inteira (~21 s, ~900 KB a 22050 Hz mono) vai para a
 * memoria linear e um unico ndspWaveBuf com looping=true toca sem
 * thread e sem streaming: leve no Old 3DS e sem risco de travar a
 * interface. O <3ds.h> ja inclui <3ds/ndsp/ndsp.h> e
 * <3ds/ndsp/channel.h> na libctru atual (o antigo <3ds/ndsp.h> nao
 * existe mais — erro ja visto no build do Pokemon Save Editor). */
#include <3ds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bgm.h"

#define BGM_CHN 0
#define BGM_PATH "romfs:/bgm.wav"
#define BGM_RATE 22050

static ndspWaveBuf bgmWave;
static void *bgmMem = NULL;
static int bgmOn = 0;

static u32 rd32(const unsigned char *p) {
    return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24);
}
static u16 rd16(const unsigned char *p) { return (u16)(p[0] | (p[1] << 8)); }

/* Le o WAV e devolve o PCM (malloc) se for PCM16 mono 22050 Hz. */
static s16 *bgmLoadWav(u32 *outSamples) {
    FILE *f = fopen(BGM_PATH, "rb");
    if (!f) { return NULL; }
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if ((sz < 44) || (sz > 4 * 1024 * 1024)) { fclose(f); return NULL; }
    unsigned char *buf = (unsigned char *)malloc((size_t)sz);
    if (!buf) { fclose(f); return NULL; }
    if (fread(buf, 1, (size_t)sz, f) != (size_t)sz) { free(buf); fclose(f); return NULL; }
    fclose(f);
    if ((memcmp(buf, "RIFF", 4) != 0) || (memcmp(buf + 8, "WAVE", 4) != 0)) { free(buf); return NULL; }
    int fmtOk = 0;
    const unsigned char *data = NULL;
    u32 dataLen = 0;
    long pos = 12;
    while (pos + 8 <= sz) {
        u32 len = rd32(buf + pos + 4);
        if (pos + 8 + (long)len > sz) { break; }
        if (memcmp(buf + pos, "fmt ", 4) == 0) {
            if ((len >= 16) && (rd16(buf + pos + 8) == 1) &&      /* PCM */
                (rd16(buf + pos + 10) == 1) &&                    /* mono */
                (rd32(buf + pos + 12) == BGM_RATE) &&
                (rd16(buf + pos + 22) == 16)) { fmtOk = 1; }
        } else if (memcmp(buf + pos, "data", 4) == 0) {
            data = buf + pos + 8;
            dataLen = len;
        }
        pos += 8 + (long)len + (long)(len & 1);
    }
    if ((fmtOk == 0) || (data == NULL) || (dataLen < 2)) { free(buf); return NULL; }
    u32 samples = dataLen / 2;
    s16 *pcm = (s16 *)malloc(samples * sizeof(s16));
    if (!pcm) { free(buf); return NULL; }
    memcpy(pcm, data, samples * sizeof(s16));
    free(buf);
    *outSamples = samples;
    return pcm;
}

static int dsp_disponivel(void) {
    /* Sem dspfirm.cdc no SD o NDSP pode crashar em titulo instalado
     * (o HBL fornece DSP, por isso no .3dsx funcionava). Sem o
     * arquivo: silencio, app segue normal. */
    FILE *f = fopen("sdmc:/3ds/dspfirm.cdc", "rb");
    if (!f) return 0;
    fclose(f);
    return 1;
}

void bgmInit(void) {
    if (bgmOn != 0) { return; }
    u32 samples = 0;
    s16 *pcm = bgmLoadWav(&samples);
    if (!pcm) { return; } /* sem musica, app normal */
    if (!dsp_disponivel() || ndspInit() != 0) { free(pcm); return; } /* sem DSP: idem */
    bgmMem = linearAlloc(samples * sizeof(s16));
    if (!bgmMem) { free(pcm); ndspExit(); return; }
    memcpy(bgmMem, pcm, samples * sizeof(s16));
    free(pcm);
    DSP_FlushDataCache(bgmMem, samples * sizeof(s16));
    float mix[12] = {1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                     0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    ndspSetOutputMode(NDSP_OUTPUT_STEREO);
    ndspChnReset(BGM_CHN);
    ndspChnSetInterp(BGM_CHN, NDSP_INTERP_LINEAR);
    ndspChnSetRate(BGM_CHN, (float)BGM_RATE);
    ndspChnSetFormat(BGM_CHN, NDSP_FORMAT_MONO_PCM16);
    ndspChnSetMix(BGM_CHN, mix);
    memset(&bgmWave, 0, sizeof(bgmWave));
    bgmWave.data_vaddr = bgmMem;
    bgmWave.nsamples = samples;
    bgmWave.looping = true; /* loop do menu, sem thread */
    bgmWave.status = NDSP_WBUF_FREE;
    ndspChnWaveBufAdd(BGM_CHN, &bgmWave);
    bgmOn = 1;
}

void bgmPause(void) { if (bgmOn != 0) { ndspChnSetPaused(BGM_CHN, true); } }
void bgmResume(void) { if (bgmOn != 0) { ndspChnSetPaused(BGM_CHN, false); } }

void bgmExit(void) {
    if (bgmOn == 0) { return; }
    bgmOn = 0;
    ndspChnSetPaused(BGM_CHN, true);
    ndspChnWaveBufClear(BGM_CHN);
    ndspExit();
    if (bgmMem != NULL) { linearFree(bgmMem); bgmMem = NULL; }
}
