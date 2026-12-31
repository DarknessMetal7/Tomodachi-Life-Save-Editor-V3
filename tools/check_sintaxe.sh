#!/bin/sh
# Checagens estaticas no PC (stubs em tools/stubs/). NAO compila o
# app de verdade — o build real e o GitHub Actions.
# Uso: sh tools/check_sintaxe.sh
set -e
cd "$(dirname "$0")/.."
echo "== sintaxe (gcc -fsyntax-only, stubs) =="
gcc -fsyntax-only -std=gnu11 -Wall -I tools/stubs -I source source/main.c
echo "  ok source/main.c"
gcc -fsyntax-only -std=gnu11 -Wall -I tools/stubs -I source source/bgm.c
echo "  ok source/bgm.c"
gcc -fsyntax-only -std=gnu11 -Wall -I tools/stubs -I source source/logo_som.c
echo "  ok source/logo_som.c"
echo "== icones do menu (96x96, no atlas) =="
python3 -c "
import struct
t3s=open('gfx/sprites.t3s').read().splitlines()[1:]
esperado=['top.png','bottom.png']+['icon_%s.png'%n for n in
  ['dinheiro','roupas','chapeus','comidas','especiais','interiores','tesouros','itens']]+['logo_team.png']
assert t3s==esperado, t3s
d=open('gfx/logo_team.png','rb').read(24)
assert d[:8]==b'\x89PNG\r\n\x1a\n'
assert struct.unpack('>II', d[16:24])==(400,240), 'logo_team.png tem que ser 400x240'
for p in esperado[2:-1]:
    d=open('gfx/'+p,'rb').read(24)
    assert d[:8]==b'\x89PNG\r\n\x1a\n', p
    w,h=struct.unpack('>II', d[16:24])
    assert (w,h)==(96,96), (p,w,h)
print('  ok 8 icones 96x96 (indices 2..9) + logo_team.png 400x240 no fim (indice 10)')
"
echo "== RSF / arte final intocados =="
python3 -c "
import struct
rsf=open('TomodachiReal.rsf').read()
assert 'UniqueId: 0xFF3FF' in rsf, 'UniqueId mudou!'
assert 'SystemMode: 64MB' in rsf, 'SystemMode tem que ser 64MB'
for path, esperado in [('banner.png',(256,128)), ('icon.png',(48,48)),
                       ('gfx/top.png',(400,240)), ('gfx/bottom.png',(320,240))]:
    d=open(path,'rb').read(24)
    w,h=struct.unpack('>II', d[16:24])
    assert (w,h)==esperado, (path,w,h)
    print('  ok', path, str(w)+'x'+str(h))
print('  ok RSF: UniqueId 0xFF3FF, 64MB')
"
echo "== som: banner.wav stereo 44100 + romfs/bgm.wav mono 22050 (16 bits) =="
python3 -c "
import wave
for path, maxs, canais, taxa in [('banner.wav', 3.0, 2, 44100), ('romfs/bgm.wav', 60.0, 1, 22050)]:
    w = wave.open(path)
    assert (w.getnchannels(), w.getsampwidth(), w.getframerate()) == (canais, 2, taxa), (path, w.getparams())
    dur = w.getnframes() / taxa
    assert 0 < dur <= maxs, (path, dur)
    print('  ok', path, round(dur, 2), 's')
mk = open('Makefile').read(); assert 'ROMFS := romfs' in mk and '--romfs=' in mk
rsf = open('TomodachiReal.rsf').read(); assert 'dsp::DSP' in rsf and 'RootPath: romfs' in rsf
yml = open('.github/workflows/build.yml').read()
assert '-a banner.wav' in yml and 'build/silent.wav' not in yml
print('  ok Makefile/RSF/workflow do som')
"
echo "== regressao (escrita atomica do save) =="
python3 - <<'PYEOF'
main = open("source/main.c").read()
assert main.count("writeBufferAtomic(s->file") == 3
assert "copyFileAtomic(s->file, bak)" in main
assert "copyFileAtomic(bak, s->file)" in main
assert 'fopen(s->file, "wb")' not in main
assert 'strcmp(name + len - 4, ".tmp")' in main
print("  ok tmp+rename nas 3 escritas, backup/restore atomicos, .tmp fora da busca")
PYEOF
# Som oficial da logo (riff aprovado 2026-12-29): embutido
# 22050 Hz, toca na logo, para antes da BGM, falha silenciosa.
python3 -c "
main=open('source/main.c').read(); som=open('source/logo_som.c').read(); dados=open('source/logo_som_data.h').read()
assert 'logo_som_tocar();' in main and 'logo_som_parar();' in main
assert main.index('logo_som_tocar();') < main.index('logo_som_parar();')
assert 'LOGO_SOM_VOLUME 0.55f' in som and 'ndspExit();' in som
assert 'dspfirm.cdc' in som and '22050 Hz' in dados
efeito=open('source/logo_efeito.h').read()
assert 'logo_efeito_escala' in main and 'logo_efeito_alfa' in main and 'logo_efeito_brilho' in main
assert '0.958f' in efeito and 'escala > 1.0f ? 1.0f' in efeito
print('  ok som/efeito da logo: riff, fade/zoom/brilho, parar antes da BGM')
"
echo "OK"

# Intro desenvolvedora (2026-12-30): etapa "Team Darkness Metal
# Apresenta" (90 quadros) antes da logo com riff; intro inteira
# NAO pulavel (botao/toque consumido), HOME via aptMainLoop.
python3 -c "
main=open('source/main.c').read(); efeito=open('source/logo_efeito.h').read()
assert 'LOGO_APRESENTA_QUADROS 90' in efeito and 'logo_apresenta_alfa' in main
assert main.index('\"Apresenta\"') < main.index('logo_som_tocar();')
assert 'hidKeysDown() != 0) break' not in main and 'para pular' not in main
print('  ok intro: Apresenta 90q + logo 144q nao pulavel, riff depois do texto')
"
