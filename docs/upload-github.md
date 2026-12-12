# Roteiro de upload — V4.5 menu ilustrado (Tomodachi Life Save Editor)

Repo: `DarknessMetal7/Tomodachi-Life-Save-Editor-V3`, branch `main`.
Uma pasta por submissão, nesta ordem (`source/` por último — cada
commit dispara build; só o HEAD final importa). Workflow **não muda**
(o atlas novo entra pelo `gfx/sprites.t3s` + PNGs, o `make` já
converte com tex3ds/bin2o).

1. `docs/` — `upload-github.md` (novo)
   Commit: `Tomodachi: roteiro do menu ilustrado V4.5`
2. `tools/` — `gerar_icones.py`, `check_sintaxe.sh` (novos) e
   `tools/stubs/` — `3ds.h`, `citro2d.h`, `sprites_t3x.h` (novos)
   Commit: `Tomodachi: gerador de icones e checagem de sintaxe`
   (se a interface web não aceitar subpasta junto, subir `tools/` e
   `tools/stubs/` em duas submissões com a mesma mensagem)
3. `gfx/` — `sprites.t3s` + `icon_dinheiro.png`, `icon_roupas.png`,
   `icon_chapeus.png`, `icon_comidas.png`, `icon_especiais.png`,
   `icon_interiores.png`, `icon_tesouros.png`, `icon_itens.png` (novos)
   Commit: `Tomodachi: icones ilustrados das categorias no atlas`
4. Raiz — `README.md`
   Commit: `Tomodachi: README do menu ilustrado V4.5`
5. `source/` — `main.c` (só camada visual; `region_data.h` intocado,
   não reenviar)
   Commit: `Tomodachi: menu ilustrado em grade V4.5 (so visual)`

## Não enviar

- `mockups/` (imagens do resultado são para o Guigo aprovar, não vão
  ao repo), `icon-opcoes/`, `banner-antes-*.png`, `icon-v1-antigo.png`
- `banner.png`, `icon.png`, `top.png`, `bottom.png`, `gfx/top.png`,
  `gfx/bottom.png` (finais, inalterados)
- `Makefile`, `TomodachiReal.rsf`, `.github/workflows/build.yml`
  (inalterados)
- Nenhum save/backup — os backups privados nunca vão ao GitHub.

## Depois do upload

Verificar pela API (`actions/runs?per_page=3`) conferindo o
`head_sha` do passo 5; artefato esperado `TomodachiLifeSaveEditor`
(.3dsx/.smdh/.cia). Antes de pedir teste, enviar as imagens do
resultado (`mockups/resultado/resultado_grade.png` e
`resultado_categoria.png`). Teste primeiro em save descartável com
backup do Checkpoint, nunca no save principal.
