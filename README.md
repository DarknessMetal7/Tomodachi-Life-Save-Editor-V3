# Tomodachi Life - Save Editor (V4.3)

Editor de save do **Tomodachi Life** de Nintendo 3DS, por **Darkness Metal**.

Esta versão é a **V4.3 — tema de praia e interface nova**: mantém o editor de dinheiro e o "Adicionar Tudo" da V4.2, agora com as imagens `top.png` e `bottom.png` como fundo das telas, texto colorido e novos controles.

## V4.3 — fundos personalizados e nova interface

- **Tema de praia:** a `top.png` da V2 (cena de praia com os personagens) é o fundo da **tela de cima**; a `bottom.png` nova é um fundo de **praia** (céu, sol, mar, areia e palmeiras) na **tela de baixo** — **sem o círculo branco e sem nenhum texto** (o círculo com "Adicionar Tudo" era desenhado dentro da `bottom.png` da V2 e foi removido).
- **As imagens vão embutidas no app:** o build converte `gfx/sprites.t3s` (que lista `top.png` e `bottom.png`) em um atlas `.t3x` com o `tex3ds`, e o `bin2o` embute o atlas no `.3dsx`/`.cia`. **Você não precisa copiar nenhum PNG para o cartão SD.** Se o carregamento do fundo falhar por algum motivo, o app usa um fundo de cor sólida e continua funcionando.
- **Texto colorido, legível sobre as imagens:** o texto vai sobre um painel escuro semitransparente. Instruções da tela de cima em **azul**, save selecionado em **amarelo**, confirmações em **verde**, cancelamentos em **vermelho**.
- **A agora é o "Adicionar Tudo":** apertou A uma vez, pede confirmação; apertou A de novo, executa (roupas, dinheiro, interiores, chapéus e itens). Em `savedataArc.txt` usa os offsets fixos da V2, como antes. Em **outro save do Checkpoint**, o app aplica as mesmas escritas (dinheiro no máximo + faixas de roupas/comidas/interiores/tesouros/itens), sempre com backup `.bak` antes, verificação depois e restauração do `.bak` em caso de falha — **mas só depois de um teste de layout**: o dinheiro no offset fixo tem que ser um valor plausível e as faixas de itens têm que ser, em boa parte, bytes `0xFD`/`0x00`. Se o teste falhar, **nada é editado** e aparece um erro em vermelho. Mesmo assim, esse teste é uma heurística: **teste primeiro num save descartável**, com backup do Checkpoint.
- **SELECT continua como atalho do "Adicionar Tudo"** (mesma confirmação dupla do A), por compatibilidade com a V4.2.
- **B não faz mais backup:** o backup `.bak` é **automático** antes de qualquer edição, e o **Y** continua restaurando o backup. O B agora pergunta se você quer **sair do app**: "Aperte B de novo pra sair ou A pra continuar no Homebrew." B de novo sai; A cancela a saída.
- **START minimiza:** volta ao **menu HOME sem fechar o app** — o app fica suspenso até você fechar ele mesmo pelo menu HOME (apertando X ou tocando no botão de fechar na tela tátil). Isso usa `aptJumpToHomeMenu()` da libctru, o mesmo mecanismo do botão HOME do console. **Observação:** a minimização foi pensada para a versão `.cia` (título instalado, com ícone no menu HOME). Na versão `.3dsx`, quem ocupa o slot de aplicativo é o Homebrew Launcher, então o comportamento pode ser diferente — prefira o `.cia` para usar o minimizar.
- Com 4 saves ou mais na lista, a última linha da lista pode passar da borda inferior da tela de cima (o texto é cortado, o conteúdo continua o mesmo).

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

- **"Adicionar Tudo" (A/SELECT na V4.3):** dinheiro no offset fixo `0x1E4BB8`, valor em `0x1C`, e as faixas de roupas (99), comidas (99), comidas especiais (99), interiores (85), tesouros/presentes (85) e itens (99), só preenchendo bytes `0xFD` ou `0x00`, como na V2.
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
