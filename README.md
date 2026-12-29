# Tomodachi Life - Save Editor (V4.6)

Editor de save do **Tomodachi Life** de Nintendo 3DS, por **Darkness Metal**.

> **Som da logo (2026-12-29):** a logo Team Darkness Metal entra com fade-in suave, zoom sutil centrado sem cortar, leve pulso de brilho e fade-out; junto dela toca o riff de guitarra metal oficial aprovado pelo Guigo, embutido em 22050 Hz e volume seguro; pular a logo corta o som, a BGM só começa depois e falha de áudio nunca impede o app de abrir. No teste em aparelho, confira efeito e som na logo, corte ao pular/HOME e BGM sem sobreposição.

Esta versão é a **V4.4 — detecção de região e correção da corrupção do teste real**: mantém o tema de praia e a interface da V4.3, mas o "Adicionar Tudo" agora usa os offsets da **região detectada** do save (US/EU/JP/KR), só escreve o que o jogo aceita e se recusa a editar quando a região não é confirmada.

## V4.6 — logo Team Darkness Metal (2026-12-29)

- **Logo de abertura:** ao abrir, aparece a logo **Team Darkness Metal** (`gfx/logo_team.png`, 400×240) inteira na tela de cima, com a tela de baixo preta, por ~2,4 segundos, antes da interface e da música. Qualquer botão ou toque pula a logo. Se a logo falhar ao carregar, o app abre normalmente, sem ela. A logo é o último item do atlas (`gfx/sprites.t3s`, índice 10), sem deslocar fundos nem ícones das categorias.
- **Correção do crash ao sair mantida:** a saída sincroniza a GPU (`C3D_FrameSync()`) antes de liberar texturas/folha de sprites, como já estava — sair pelo B/B, pelo START (no Homebrew Launcher) ou fechando pelo HOME não deve crashar. Apertar HOME durante a logo também sai limpo.
- **Lógica de save intocada:** nenhuma função de edição mudou em relação à V4.5/V4.4 (região detectada, backup `.bak`, só o que o jogo aceita). **A V4.3 continua proibida** — ela corrompeu save no teste real; não use.
- **Teste no 3DS:** desinstale o `.cia` antigo e instale o novo (não instale por cima), primeiro num **save descartável** com backup do Checkpoint. Confira: a logo aparece ao abrir, um botão/toque pula, a música só começa depois da logo, e sair pelo **START** e pelo **HOME** não trava nem crasha.

## V4.5 — menu ilustrado em grade (só visual)

Nova versão visual no modelo da Pokédex/Terraria (Opção A): **grade de toque na tela de baixo** com as 8 categorias reais do "Adicionar Tudo" — Dinheiro, Roupas, Chapéus, Comidas, Especiais, Interiores, Tesouros e Itens — com **ícones ilustrados desenhados por nós** (o mais parecidos possível com as coisas do jogo, sem nenhum asset da Nintendo), categoria selecionada **grande na tela de cima** com nome, descrição e quantidade real da região do save, barra de save com setas tocáveis e botões tocáveis **Adicionar Tudo / Restaurar / Atualizar** (o botão vira verde "Confirmar!" na confirmação dupla).

**A lógica de save é exatamente a da V4.4, sem nenhuma mudança**: detecção de região por Title ID, tabelas de offsets por região, só cores de roupa válidas, nenhuma escrita em header, CRC16 por Mii, backup `.bak` único, quantidades máximas aceitas (itens 99, interiores/tesouros 85, dinheiro máximo). Mudou só a camada visual/menu. O editor continua não editando item a item — a grade mostra as categorias que o "Adicionar Tudo" preenche; por isso não há busca/lupa (não há nomes de itens para buscar) nem barrinha de rolagem (as 8 categorias cabem na tela).

Controles novos: **Esquerda/Direita** navega na grade e a **tela de baixo responde ao toque**. Todo o resto foi preservado: **Cima/Baixo** escolhe o save, **L/R** troca a região (segurança — não virou rolagem de grade), **A/SELECT** Adicionar Tudo com confirmação dupla, **Y** restaura o `.bak`, **X** atualiza, **B** sai, **START** minimiza. Tema: fundos de praia da ilha mantidos, com painéis e grade no preto+roxo da família; banner/ícone finais intocados. Ícones gerados por `tools/gerar_icones.py` e embutidos no atlas `gfx/sprites.t3s` (índices 2..9) — nada para copiar ao SD.

## Som — BGM do menu + som do banner (2026-12-12)

- **Música de fundo no menu:** praia havaiana criada por nós (`romfs/bgm.wav`, 22050 Hz mono, ~21 s) em **loop via NDSP** (`source/bgm.c`), embutida no `.3dsx`/`.cia` pelo romfs — nada para copiar ao SD. Pausa ao minimizar com START e volta ao reabrir. Se o DSP não estiver disponível (ex.: sem `dspfirm.cdc`), o app abre normal, só sem música.
- **Som do banner:** `banner.wav` na raiz (22050 Hz mono, 2,8 s) entra no `bannertool makebanner` do build — toca no menu HOME com o `.cia` instalado (não pelo `.3dsx`).
- **Lógica de save intocada:** nenhuma função de edição mudou; `region_data.h` byte a byte igual e o `main.c` só ganhou as chamadas de ligar/pausar/desligar a música.

## V4.3 — fundos personalizados e nova interface

- **Tema de praia:** a `top.png` da V2 (cena de praia com os personagens) é o fundo da **tela de cima**; a `bottom.png` nova é um fundo de **praia** (céu, sol, mar, areia e palmeiras) na **tela de baixo** — **sem o círculo branco e sem nenhum texto** (o círculo com "Adicionar Tudo" era desenhado dentro da `bottom.png` da V2 e foi removido).
- **As imagens vão embutidas no app:** o build converte `gfx/sprites.t3s` (que lista `top.png` e `bottom.png`) em um atlas `.t3x` com o `tex3ds`, e o `bin2o` embute o atlas no `.3dsx`/`.cia`. **Você não precisa copiar nenhum PNG para o cartão SD.** Se o carregamento do fundo falhar por algum motivo, o app usa um fundo de cor sólida e continua funcionando.
- **Texto colorido, legível sobre as imagens:** o texto vai sobre um painel escuro semitransparente. Instruções da tela de cima em **azul**, save selecionado em **amarelo**, confirmações em **verde**, cancelamentos em **vermelho**.
- **A agora é o "Adicionar Tudo":** apertou A uma vez, pede confirmação; apertou A de novo, executa (roupas, dinheiro, interiores, chapéus e itens). Em `savedataArc.txt` usa os offsets da região detectada (V4.4). Em **outro save do Checkpoint**, o app aplica as mesmas escritas (dinheiro no máximo + faixas de roupas/comidas/interiores/tesouros/itens), sempre com **um único backup `.bak` no início da operação**, verificação depois e restauração do `.bak` em caso de falha — **mas só depois de um teste de layout**: o dinheiro no offset detectado tem que ser um valor plausível e pelo menos 5% dos bytes das faixas de itens têm que ser `0xFD`/`0x00` (dados aleatórios teriam ~0,8%). Se o teste falhar, **nada é editado** e aparece um erro em vermelho. Mesmo assim, esse teste é uma heurística: **teste primeiro num save descartável**, com backup do Checkpoint. Um save quase completo (95% dos itens já obtidos) ainda passa; um save 100% completo pode recusar — nesse caso não há nada para adicionar mesmo, e a recusa é segura.
- **SELECT continua como atalho do "Adicionar Tudo"** (mesma confirmação dupla do A), por compatibilidade com a V4.2.
- **B não faz mais backup:** o backup `.bak` é **automático** antes de qualquer edição, e o **Y** continua restaurando o backup. O B agora pergunta se você quer **sair do app**: "Aperte B de novo pra sair ou A pra continuar no Homebrew." B de novo sai; A cancela a saída.
- **START minimiza:** volta ao **menu HOME sem fechar o app** — o app fica suspenso até você fechar ele mesmo pelo menu HOME (apertando X ou tocando no botão de fechar na tela tátil). Isso usa `aptJumpToHomeMenu()` da libctru, o mesmo mecanismo do botão HOME do console. **Observação:** a minimização foi pensada para a versão `.cia` (título instalado, com ícone no menu HOME). Na versão `.3dsx`, quem ocupa o slot de aplicativo é o Homebrew Launcher, então o comportamento pode ser diferente — prefira o `.cia` para usar o minimizar.
- **Lista de saves com rolagem:** na tela de cima cabem 3 saves por vez; com mais saves, a lista rola e o save selecionado fica sempre visível. O cabeçalho mostra a posição (`Saves: 4/7`) e as setas `^`/`v` quando há saves fora da janela. Use Cima/Baixo para navegar.

## V4.4 — detecção de região e correção da corrupção

**O que aconteceu:** no teste real no 3DS (2026-12-04), o "Adicionar Tudo" da V4.3 corrompeu o save — o jogo mostrou "Save data is corrupted" depois do restore no Checkpoint. O save original foi recuperado pelo `.bak`. A causa **não** foi checksum (não existe checksum de arquivo inteiro no `savedataArc`) e **não** foi o dinheiro: o `.bak` original, analisado byte a byte, provou que o dinheiro (9170 cents = $91.70) está **único** no arquivo, no offset US `0x1E4BB8`, com a ilha "Tomodachi" em `0x1E4BCC`. As causas foram as **faixas de itens** do `addAllForSave`:
- Escrevia `0x63` no **cabeçalho** `0x00–0x2F` (não é tabela de itens — tem até um possível checksum/timestamp em `0x10–0x13`).
- Comidas especiais usavam a base **EU** `0x1A14` (US é `0x19E2`, pulando o byte `+1`).
- Interiores começavam 24 bytes antes (`0x1760` em vez de `0x1778`) e terminavam 3 depois.
- Tesouros cobriam a tabela de **goods** (`0x18F0–0x1901`) + 14 bytes de gap depois dos tesouros.
- Roupas eram preenchidas por sentinela `0xFD`/`0x00` — mas no save real **3555 de 3560 bytes são `0xFD` e zero são `0x00`**, então não dá para saber quais bytes são cores inválidas sem a tabela de contagem de cores.

**Regra da V4.4 — só o que o jogo aceita:** nada fora do que existe de verdade no jogo e nada impossível de obter de forma legítima. Só quantidades máximas aceitas (itens 99, interiores/tesouros 85, dinheiro 99.999.999), só itens que existem na região do save, só cores válidas de cada roupa/chapéu, nunca escrever em bytes que não são itens. Se algum valor ou item estiver em dúvida (sem confirmação de que o jogo aceita), o app **não escreve** — deixa de fora ou recusa a edição.

**O que mudou:**
- **Detecção de região ao carregar:** Title ID da pasta do Checkpoint (primário: `000400000008C300` = US, `000400000008C400` = EU, `00040000000EC300`/`0004000000035100` = JP, `000400000008C500` = KR) + tamanho do arquivo (JP/KR) + confirmação por conteúdo (dinheiro plausível + nome da ilha legível no offset da região). A região, a ilha e o offset do dinheiro aparecem na **tela de baixo** antes de qualquer edição. **L/R** troca a região manualmente (US → EU → JP → KR).
- **Dinheiro sem varredura:** o "14 cents" da V4.3 era a heurística achando um `u32==14` em `0x1E4C83` e exibindo como se fosse o dinheiro. O dinheiro agora é lido **sempre** do offset da região detectada (US `0x1E4BB8`, EU `0x1E4BC8`, JP `0x14BCA8`, KR `0x1EFF68`), e o editor escreve **só** nesse offset — nunca mais em todas as cópias do valor.
- **Tabelas de offsets por região** (`source/region_data.h`): roupas, chapéus, interiores, comidas, goods, tesouros e comidas especiais, com as contagens exatas de cada região. A faixa `0x00–0x2F` foi **removida**. Goods virou categoria própria (antes era invadida pela faixa de tesouros).
- **Cores válidas de roupas/chapéus:** as tabelas `CLOTHES_COLOR_COUNTS`/`HATS_COLOR_COUNTS` por região (do editor de referência, kiyoshithekidd) estão embutidas — só os bytes `0..cores válidas-1` de cada item são escritos. Bytes de cor inválida nunca são tocados.
- **Comidas especiais pulando o byte `+1`** (janela de 49 bytes a partir da base regional).
- **Nunca escrever sobre `0xFF`** (item que não existe na região) e nunca sair da tabela exata (`nº de itens × bytes por item` a partir da base regional).
- **Validação de layout antes de escrever, em todos os caminhos** (antes só no caminho genérico): dinheiro plausível no offset detectado + pelo menos 5% de bytes `0xFD`/`0x00` nas faixas da região. Se falhar, **nada é editado** (erro `-16`).
- **CRC16-XMODEM de Mii:** o único checksum real do `savedataArc` (polinômio `0x1021`, 2 bytes big-endian em `slotBase+0x5E`, base `0x1C70` stride `0x660`). O app **confere** os CRCs ao carregar (mostra "Mii CRC: X ok" na tela de baixo) e **repara** os que estiverem quebrados dentro do "Adicionar Tudo" (depois do backup). Confirmado no save real: 2/2 Miis batiam. O aviso enganoso de "sem recalculo de checksum" foi trocado por **"Confira a regiao! Errada corrompe o save."**
- **Fonte:** offsets e tabelas de cores do editor open-source de kiyoshithekidd (README "Technical Details" + código). O que ficou **não confirmado** está na seção "Aviso de risco".

## Correções da revisão da V4.3

Revisão completa do código feita em 2026-12-04; estes problemas foram encontrados e corrigidos aqui:

- **Backup único (grave):** antes, no caminho de save do Checkpoint, o "Adicionar Tudo" fazia backup duas vezes — o segundo backup sobrescrevia o `.bak` original com o arquivo já editado, então um "restaurar backup" depois de uma falha devolveria o arquivo com o dinheiro já no máximo. Agora o backup é feito **uma única vez** no início da operação.
- **Escrita em `0x1C` removida:** a V2 escrevia 4 bytes (`0x7F 0x96 0x98 0x00` = 9.999.999) no offset `0x1C`, sem nenhuma fonte confirmando o que é esse campo. O `0x1C` fica dentro da faixa de itens (`0x00`–`0x2F`), onde valores acima de `0x63` fazem o jogo considerar o save corrompido, e 9.999.999 é o teto de ouro do jogo novo de Switch ("Living the Dream"), não do Tomodachi de 3DS. A escrita foi removida; o dinheiro máximo continua sendo 99.999.999 cents, no offset detectado da região (US `0x1E4BB8`, confirmado no save real na V4.4).
- **Arquivos `.bak` ignorados na busca:** o app podia escolher o `savedataArc.bak` como se fosse o save (o nome casa com "savedata") e editar o backup em vez do save. Arquivos `.bak` nunca mais são escolhidos.
- **Erros de escrita verificados:** `doBackup()` e a restauração do `.bak` agora checam o retorno do `fwrite` e do `fclose` — um backup truncado (SD cheio, por exemplo) não conta como sucesso.
- **Mensagens de erro exatas:** cada falha do editor de dinheiro tem sua mensagem (sem memória, erro ao ler, erro ao escrever, arquivo travado). Quando não há nada para preencher, o app avisa "Ja estava tudo no maximo!" em vez de "OK! Tudo adicionado!".
- **Verificação do "Adicionar Tudo" em `savedataArc.txt`:** além do dinheiro no offset detectado, o app agora confere também as faixas de itens depois de escrever.
- **Pasta japonesa (JPN):** além de `00040000000EC300 Tomodachi Life`, o app agora varre também a pasta `00040000000EC300` sem sufixo.
- **Mensagens longas:** as mensagens da tela de baixo foram encurtadas/quebradas em duas linhas para não cortarem na borda de 320 px.
- **Sem saves duplicados:** a lista não mostra mais o mesmo arquivo duas vezes.
- **Build do `.cia` com cache:** o `bannertool` e o `makerom` agora ficam em cache entre execuções do workflow (a chave muda se o workflow mudar); se o cache não existir, eles são baixados/compilados como antes.

## O que o app faz

- Procura os saves do Tomodachi Life feitos pelo **Checkpoint** no cartão SD, e também os arquivos `savedataArc.txt` nos caminhos fixos da V2.
- Mostra o dinheiro atual de cada save.
- **Adicionar Tudo (tecla A, duas vezes):** em um arquivo `savedataArc.txt`, coloca no máximo roupas/conjuntos/acessórios (99), comidas (99), comidas especiais (99), interiores (85), tesouros/presentes (85) e itens (99), além do dinheiro no máximo no offset detectado da região do save (V4.4). Em outro save do Checkpoint, aplica as mesmas escritas com o teste de layout descrito acima.
- Cria um backup **`.bak`** do arquivo do save antes de editar.
- Permite restaurar o backup.

> **Versão corrigida (V4.2):** corrige o bug em que a mensagem dizia que o backup tinha sido restaurado quando a verificação falhava, mas ele não era restaurado de fato. Agora a restauração realmente acontece nesse caso — e se ela também falhar, a mensagem avisa honestamente. Isso vale para o editor de dinheiro e para o "Adicionar Tudo" (A/SELECT na V4.3). Na V4.4, a busca pelo dinheiro por varredura foi removida: o dinheiro é lido do offset da região detectada (veja a seção V4.4).

## Requisitos

- Nintendo 3DS com **custom firmware** (por exemplo, **Luma3DS**).
- Jogo **Tomodachi Life** (regiões atendidas pelo app: EUA `000400000008C300`, Europa `000400000008C400`, Japão `00040000000EC300`).
- **Checkpoint** instalado no 3DS.
- Cartão SD com espaço para o backup.

## Antes de começar: faça backup

1. Abra o **Checkpoint** no 3DS.
2. Selecione o **Tomodachi Life** e faça backup do save.
3. Só depois abra este editor.
4. O editor também cria um arquivo `.bak` ao lado do save antes de editar, mas o backup do Checkpoint é a sua segurança principal.

## Como instalar

### Versão `.cia` (recomendada)
1. Baixe o arquivo `TomodachiLifeSaveEditor.cia` (veja "Como baixar" abaixo).
2. Copie para o cartão SD.
3. No 3DS, abra o **FBI** → instale o `.cia`.
4. O app aparece no menu HOME com o ícone da V2.

### Versão `.3dsx`
1. Baixe os arquivos `TomodachiLifeSaveEditor.3dsx` e `TomodachiLifeSaveEditor.smdh`.
2. Copie os dois para a pasta `3ds/` do cartão SD (por exemplo, `3ds/TomodachiLifeSaveEditor/`).
3. Abra o **Homebrew Launcher** e execute o app.

## Como usar

| Botão | Ação |
|---|---|
| Cima / Baixo | Escolher o save |
| Esquerda / Direita | Navegar na grade de categorias (V4.5) |
| Toque (tela de baixo) | Categoria, setas de save e botões Adicionar Tudo/Restaurar/Atualizar (V4.5) |
| **A** (duas vezes) | **Adicionar Tudo** no save selecionado — a primeira vez pede confirmação |
| **B** (duas vezes) | Sair do app — a primeira vez pergunta; **A** cancela a saída e continua no Homebrew |
| **X** | Atualizar a lista de saves |
| **L / R** | Trocar manualmente a região do save selecionado (US → EU → JP → KR) |
| **Y** | Restaurar o backup `.bak` |
| **SELECT** (duas vezes) | Atalho do **Adicionar Tudo** (mesmo que o A) |
| **START** | Minimizar para o menu HOME sem fechar o app (prefira a versão `.cia`) |

Depois de editar, volte ao **Checkpoint** e restaure o save editado para o jogo.

## Aviso de risco — leia antes de editar

- **Região errada corrompe o save.** Confira a região detectada na tela de baixo antes de apertar A (use **L/R** para trocar se estiver errada). Se a região não for confirmada, o app se recusa a editar.
- **Não existe checksum de arquivo inteiro no `savedataArc`.** O único checksum real é o CRC16-XMODEM por Mii, que o app confere ao carregar e repara dentro do "Adicionar Tudo" (depois do backup). Se o jogo recusar o save editado, aperte **Y** no app para restaurar o `.bak`, ou restaure o backup que você fez no Checkpoint.
- O "Adicionar Tudo" (A/SELECT) usa as **tabelas de offsets por região** (`source/region_data.h`), com validação de layout antes de escrever em todos os caminhos. **Não confirmado (sem save real para testar):** as bases de itens da **EU** (interiores `0x17A0`, comidas `0x1818`, goods `0x1920`, tesouros `0x1931`, chapéus `0x1010`) vêm da tabela do README do editor de referência, mas o **código** do mesmo editor usa as bases US para todas as regiões — se as bases EU estiverem erradas, a validação de layout é a rede de segurança, mas **teste a EU primeiro num save descartável**. O mesmo vale para **JP/KR** (bases de itens = bases US, segundo o código de referência, sem verificação independente) e para o dinheiro EU (`0x1E4BC8` — tabela e código discordam; o US `0x1E4BB8` **foi confirmado** no save real). Teste primeiro com um save que você possa perder, e só depois use no seu save principal.
- **Nunca edite o único save que você tem.** Faça backup no Checkpoint antes, sempre.
- Editar saves é por sua conta e risco; o autor não se responsabiliza por saves corrompidos ou perdidos.

## Como baixar os arquivos

1. Suba os arquivos desta pasta para o repositório no GitHub (branch `main`).
2. Abra a aba **Actions** do repositório e aguarde o workflow **Build 3DS** terminar.
3. Na execução do workflow, baixe o artefato **TomodachiLifeSaveEditor**, que contém:
   - `TomodachiLifeSaveEditor.cia`
   - `TomodachiLifeSaveEditor.3dsx`
   - `TomodachiLifeSaveEditor.smdh`

## Tema, ícone e banner — da V2

Tudo nesta seção veio do segundo repositório do usuário, a **V2** (`Tomodachi-Life-Save-Editor-V2`), e **não** foi criado do zero aqui:

| Arquivo | Origem | Tamanho | O que é |
|---|---|---|---|
| `icon.png` | V2 (`icon.png`) | 48x48 | Ícone do app (SMDH) |
| `banner.png` | V2 (`banner.png`) | 256x128 | Banner do `.cia`, com o título e os personagens do usuário |
| `top.png` | V2 (`top.png`) | 400x240 | Imagem da tela de cima do 3DS, com o título e os personagens — **fundo da tela de cima na V4.4** |
| `bottom.png` | **Nova na V4.3** (praia, gerada aqui) | 320x240 | Fundo de praia da tela de baixo, **sem o círculo e sem texto** — substitui a `bottom.png` da V2, que tinha o círculo branco com "Adicionar Tudo" |

O ícone e o banner gerados anteriormente neste trabalho foram **descartados** e substituídos pelos da V2.

A interface do app usa a paleta Tomodachi Life (azul-céu, rosa, amarelo-sol, verde-folha e branco). **Na V4.3, `top.png` e `bottom.png` deixaram de ser só tema e passaram a ser o fundo das telas** (veja a seção "V4.3 — fundos personalizados e nova interface"): elas são embutidas no app pelo `tex3ds`/`bin2o` e o texto é desenhado por cima com citro2d, sobre um painel escuro semitransparente. Nada precisa ser copiado para o cartão SD.

## O que foi mesclado da V2 para a V1

- **"Adicionar Tudo" (A/SELECT na V4.3):** dinheiro no offset detectado da região (US `0x1E4BB8`, confirmado no save real), e as faixas de roupas (99), comidas (99), comidas especiais (99), interiores (85), tesouros/presentes (85) e itens (99), só preenchendo bytes `0xFD` ou `0x00`, como na V2. A escrita que a V2 fazia no offset `0x1C` foi removida na revisão da V4.3 (campo não confirmado — veja "Correções da revisão da V4.3"). Na V4.4, as faixas passaram a usar as tabelas por região e as contagens de cores válidas (veja a seção V4.4).
- **Caminhos fixos da V2:** o app agora também procura `savedataArc.txt` em `3ds/tlse/`, nas pastas do Checkpoint e na raiz do SD.
- **Ícone, banner e tema da V2:** `icon.png`, `banner.png`, `top.png` e `bottom.png` (tabela acima).
- **Não foi trazido da V2:** o Makefile e o workflow da V2, porque só geram `.3dsx` e não têm build de `.cia`; a versão corrigida mantém o Makefile da V1 e o workflow limpo que gera `.cia`, `.3dsx` e `.smdh`. O workflow duplicado que estava dentro de `source/` na V1 não foi incluído.

## Compilar localmente (opcional)

Com o devkitARM instalado e a variável `DEVKITARM` apontando para ele:

```sh
make
```

A V4.4 precisa do **citro2d** e do **citro3d** instalados (pacotes `3ds-citro2d` e `3ds-citro3d` do devkitPro); o workflow do GitHub Actions já instala os dois se faltarem.

O `.cia` é gerado pelo GitHub Actions (workflow em `.github/workflows/build.yml`).
