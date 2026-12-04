# Tomodachi Life - Save Editor (V4.3)

Editor de save do **Tomodachi Life** de Nintendo 3DS, por **Darkness Metal**.

Esta versão é a **V4.3 — tema de praia e interface nova**: mantém o editor de dinheiro e o "Adicionar Tudo" da V4.2, agora com as imagens `top.png` e `bottom.png` como fundo das telas, texto colorido e novos controles.

## V4.3 — fundos personalizados e nova interface

- **Tema de praia:** a `top.png` da V2 (cena de praia com os personagens) é o fundo da **tela de cima**; a `bottom.png` nova é um fundo de **praia** (céu, sol, mar, areia e palmeiras) na **tela de baixo** — **sem o círculo branco e sem nenhum texto** (o círculo com "Adicionar Tudo" era desenhado dentro da `bottom.png` da V2 e foi removido).
- **As imagens vão embutidas no app:** o build converte `gfx/sprites.t3s` (que lista `top.png` e `bottom.png`) em um atlas `.t3x` com o `tex3ds`, e o `bin2o` embute o atlas no `.3dsx`/`.cia`. **Você não precisa copiar nenhum PNG para o cartão SD.** Se o carregamento do fundo falhar por algum motivo, o app usa um fundo de cor sólida e continua funcionando.
- **Texto colorido, legível sobre as imagens:** o texto vai sobre um painel escuro semitransparente. Instruções da tela de cima em **azul**, save selecionado em **amarelo**, confirmações em **verde**, cancelamentos em **vermelho**.
- **A agora é o "Adicionar Tudo":** apertou A uma vez, pede confirmação; apertou A de novo, executa (roupas, dinheiro, interiores, chapéus e itens). Em `savedataArc.txt` usa os offsets fixos da V2, como antes. Em **outro save do Checkpoint**, o app aplica as mesmas escritas (dinheiro no máximo + faixas de roupas/comidas/interiores/tesouros/itens), sempre com **um único backup `.bak` no início da operação**, verificação depois e restauração do `.bak` em caso de falha — **mas só depois de um teste de layout**: o dinheiro no offset fixo tem que ser um valor plausível e pelo menos 5% dos bytes das faixas de itens têm que ser `0xFD`/`0x00` (dados aleatórios teriam ~0,8%). Se o teste falhar, **nada é editado** e aparece um erro em vermelho. Mesmo assim, esse teste é uma heurística: **teste primeiro num save descartável**, com backup do Checkpoint. Um save quase completo (95% dos itens já obtidos) ainda passa; um save 100% completo pode recusar — nesse caso não há nada para adicionar mesmo, e a recusa é segura.
- **SELECT continua como atalho do "Adicionar Tudo"** (mesma confirmação dupla do A), por compatibilidade com a V4.2.
- **B não faz mais backup:** o backup `.bak` é **automático** antes de qualquer edição, e o **Y** continua restaurando o backup. O B agora pergunta se você quer **sair do app**: "Aperte B de novo pra sair ou A pra continuar no Homebrew." B de novo sai; A cancela a saída.
- **START minimiza:** volta ao **menu HOME sem fechar o app** — o app fica suspenso até você fechar ele mesmo pelo menu HOME (apertando X ou tocando no botão de fechar na tela tátil). Isso usa `aptJumpToHomeMenu()` da libctru, o mesmo mecanismo do botão HOME do console. **Observação:** a minimização foi pensada para a versão `.cia` (título instalado, com ícone no menu HOME). Na versão `.3dsx`, quem ocupa o slot de aplicativo é o Homebrew Launcher, então o comportamento pode ser diferente — prefira o `.cia` para usar o minimizar.
- **Lista de saves com rolagem:** na tela de cima cabem 3 saves por vez; com mais saves, a lista rola e o save selecionado fica sempre visível. O cabeçalho mostra a posição (`Saves: 4/7`) e as setas `^`/`v` quando há saves fora da janela. Use Cima/Baixo para navegar.

## Correções da revisão da V4.3

Revisão completa do código feita em 2026-12-04; estes problemas foram encontrados e corrigidos aqui:

- **Backup único (grave):** antes, no caminho de save do Checkpoint, o "Adicionar Tudo" fazia backup duas vezes — o segundo backup sobrescrevia o `.bak` original com o arquivo já editado, então um "restaurar backup" depois de uma falha devolveria o arquivo com o dinheiro já no máximo. Agora o backup é feito **uma única vez** no início da operação.
- **Escrita em `0x1C` removida:** a V2 escrevia 4 bytes (`0x7F 0x96 0x98 0x00` = 9.999.999) no offset `0x1C`, sem nenhuma fonte confirmando o que é esse campo. O `0x1C` fica dentro da faixa de itens (`0x00`–`0x2F`), onde valores acima de `0x63` fazem o jogo considerar o save corrompido, e 9.999.999 é o teto de ouro do jogo novo de Switch ("Living the Dream"), não do Tomodachi de 3DS. A escrita foi removida; o dinheiro máximo continua sendo 99.999.999 cents no offset `0x1E4BB8`.
- **Arquivos `.bak` ignorados na busca:** o app podia escolher o `savedataArc.bak` como se fosse o save (o nome casa com "savedata") e editar o backup em vez do save. Arquivos `.bak` nunca mais são escolhidos.
- **Erros de escrita verificados:** `doBackup()` e a restauração do `.bak` agora checam o retorno do `fwrite` e do `fclose` — um backup truncado (SD cheio, por exemplo) não conta como sucesso.
- **Mensagens de erro exatas:** cada falha do editor de dinheiro tem sua mensagem (sem memória, erro ao ler, erro ao escrever, arquivo travado). Quando não há nada para preencher, o app avisa "Ja estava tudo no maximo!" em vez de "OK! Tudo adicionado!".
- **Verificação do "Adicionar Tudo" em `savedataArc.txt`:** além do dinheiro no offset fixo, o app agora confere também as faixas de itens depois de escrever.
- **Pasta japonesa (JPN):** além de `00040000000EC300 Tomodachi Life`, o app agora varre também a pasta `00040000000EC300` sem sufixo.
- **Mensagens longas:** as mensagens da tela de baixo foram encurtadas/quebradas em duas linhas para não cortarem na borda de 320 px.
- **Sem saves duplicados:** a lista não mostra mais o mesmo arquivo duas vezes.
- **Build do `.cia` com cache:** o `bannertool` e o `makerom` agora ficam em cache entre execuções do workflow (a chave muda se o workflow mudar); se o cache não existir, eles são baixados/compilados como antes.

## O que o app faz

- Procura os saves do Tomodachi Life feitos pelo **Checkpoint** no cartão SD, e também os arquivos `savedataArc.txt` nos caminhos fixos da V2.
- Mostra o dinheiro atual de cada save.
- **Adicionar Tudo (tecla A, duas vezes):** em um arquivo `savedataArc.txt`, coloca no máximo roupas/conjuntos/acessórios (99), comidas (99), comidas especiais (99), interiores (85), tesouros/presentes (85) e itens (99), além do dinheiro no máximo no offset fixo da V2. Em outro save do Checkpoint, aplica as mesmas escritas com o teste de layout descrito acima.
- Cria um backup **`.bak`** do arquivo do save antes de editar.
- Permite restaurar o backup.

> **Versão corrigida (V4.2):** corrige o bug em que a mensagem dizia que o backup tinha sido restaurado quando a verificação falhava, mas ele não era restaurado de fato. Agora a restauração realmente acontece nesse caso — e se ela também falhar, a mensagem avisa honestamente. Isso vale para o editor de dinheiro e para o "Adicionar Tudo" (A/SELECT na V4.3). A busca pelo dinheiro também ficou mais segura: varredura byte a byte nos últimos 128 KB e recusa de edição quando o valor candidato aparece mais de 10 vezes (provável falso positivo).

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
| **A** (duas vezes) | **Adicionar Tudo** no save selecionado — a primeira vez pede confirmação |
| **B** (duas vezes) | Sair do app — a primeira vez pergunta; **A** cancela a saída e continua no Homebrew |
| **X** | Atualizar a lista de saves |
| **Y** | Restaurar o backup `.bak` |
| **SELECT** (duas vezes) | Atalho do **Adicionar Tudo** (mesmo que o A) |
| **START** | Minimizar para o menu HOME sem fechar o app (prefira a versão `.cia`) |

Depois de editar, volte ao **Checkpoint** e restaure o save editado para o jogo.

## Aviso de risco — leia antes de editar

- **O código não recalcula o checksum do save.** Se o jogo recusar o save editado, aperte **Y** no app para restaurar o `.bak`, ou restaure o backup que você fez no Checkpoint. O aviso também aparece na tela do app.
- A detecção do dinheiro pela busca (usada quando o arquivo não é `savedataArc.txt`) é uma busca por valor no arquivo do save, não uma leitura do formato oficial do save. Por isso o app recusa editar quando o valor candidato aparece muitas vezes, mas ainda é possível que ele não ache o dinheiro em algum save, ou ache o valor errado.
- O "Adicionar Tudo" (A/SELECT) usa **offsets fixos da V2**, válidos para `savedataArc.txt` segundo a pesquisa citada no código da V2 (GBAtemp/Brion). Em `savedataArc.txt` ele executa direto, como na V4.2. Em outro save do Checkpoint, antes de escrever ele verifica se o arquivo "parece" um `savedataArc` (dinheiro plausível no offset fixo + faixas de itens com muitos bytes `0xFD`/`0x00`) e só edita se o teste passar — mesmo assim, os offsets e as faixas **não foram testados aqui num save real nem num 3DS** — teste primeiro com um save que você possa perder, e só depois use no seu save principal.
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
| `top.png` | V2 (`top.png`) | 400x240 | Imagem da tela de cima do 3DS, com o título e os personagens — **fundo da tela de cima na V4.3** |
| `bottom.png` | **Nova na V4.3** (praia, gerada aqui) | 320x240 | Fundo de praia da tela de baixo, **sem o círculo e sem texto** — substitui a `bottom.png` da V2, que tinha o círculo branco com "Adicionar Tudo" |

O ícone e o banner gerados anteriormente neste trabalho foram **descartados** e substituídos pelos da V2.

A interface do app usa a paleta Tomodachi Life (azul-céu, rosa, amarelo-sol, verde-folha e branco). **Na V4.3, `top.png` e `bottom.png` deixaram de ser só tema e passaram a ser o fundo das telas** (veja a seção "V4.3 — fundos personalizados e nova interface"): elas são embutidas no app pelo `tex3ds`/`bin2o` e o texto é desenhado por cima com citro2d, sobre um painel escuro semitransparente. Nada precisa ser copiado para o cartão SD.

## O que foi mesclado da V2 para a V1

- **"Adicionar Tudo" (A/SELECT na V4.3):** dinheiro no offset fixo `0x1E4BB8`, e as faixas de roupas (99), comidas (99), comidas especiais (99), interiores (85), tesouros/presentes (85) e itens (99), só preenchendo bytes `0xFD` ou `0x00`, como na V2. A escrita que a V2 fazia no offset `0x1C` foi removida na revisão da V4.3 (campo não confirmado — veja "Correções da revisão da V4.3").
- **Caminhos fixos da V2:** o app agora também procura `savedataArc.txt` em `3ds/tlse/`, nas pastas do Checkpoint e na raiz do SD.
- **Ícone, banner e tema da V2:** `icon.png`, `banner.png`, `top.png` e `bottom.png` (tabela acima).
- **Não foi trazido da V2:** o Makefile e o workflow da V2, porque só geram `.3dsx` e não têm build de `.cia`; a versão corrigida mantém o Makefile da V1 e o workflow limpo que gera `.cia`, `.3dsx` e `.smdh`. O workflow duplicado que estava dentro de `source/` na V1 não foi incluído.

## Compilar localmente (opcional)

Com o devkitARM instalado e a variável `DEVKITARM` apontando para ele:

```sh
make
```

A V4.3 precisa do **citro2d** e do **citro3d** instalados (pacotes `3ds-citro2d` e `3ds-citro3d` do devkitPro); o workflow do GitHub Actions já instala os dois se faltarem.

O `.cia` é gerado pelo GitHub Actions (workflow em `.github/workflows/build.yml`).
