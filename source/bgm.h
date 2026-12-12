#pragma once
/* BGM do menu (som, 2026-12-12): musica de fundo em loop via NDSP,
 * lida de romfs:/bgm.wav (22050 Hz, mono, 16 bits, embutida no
 * .3dsx/.cia). Arquivo isolado de proposito: a logica de save da
 * V4.4/V4.5 (main.c + region_data.h) nao e tocada. Se qualquer
 * coisa falhar (sem romfs, sem DSP/dspfirm.cdc, WAV invalido), o
 * app abre e funciona igual, so sem musica. */
void bgmInit(void);   /* chamar depois de romfsInit() */
void bgmPause(void);  /* antes de minimizar (START) */
void bgmResume(void); /* ao voltar do menu HOME */
void bgmExit(void);   /* antes de romfsExit() */
