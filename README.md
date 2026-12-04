# Tomodachi Life - Save Editor (V4.2 corrigida)

Editor de save do **Tomodachi Life** de Nintendo 3DS, por **Darkness Metal**.

Esta versão é a **V1 (V4) corrigida, mesclada com a V2**: mantém o editor de dinheiro da V1, com as correções, e traz o **"Adicionar Tudo"**, o ícone, o banner e o tema da V2.

## O que o app faz

- Procura os saves do Tomodachi Life feitos pelo **Checkpoint** no cartão SD, e também os arquivos `savedataArc.txt` nos caminhos fixos da V2.
- Mostra o dinheiro atual de cada save.
- Coloca o dinheiro no máximo: **99.999.999 cents** (tecla **A**).
- **Adicionar Tudo (tecla SELECT, novidade da V2):** em um arquivo `savedataArc.txt`, coloca no máximo roupas/conjuntos/acessórios (99), comidas (99), comidas especiais (99), interiores (85), tesouros/presentes (85) e itens (99), além do dinheiro no máximo no offset fixo da V2.
- Cria um backup **`.bak`** do arquivo do save antes de editar.
- Permite restaurar o backup.

> **Versão corrigida (V4.2):** corrige o bug em que a mensagem dizia que o backup tinha sido restaurado quando a verificação falhava, mas ele não era restaurado de fato. Agora a restauração realmente acontece nesse caso — e se ela também falhar, a mensagem avisa honestamente. Isso vale para o editor de dinheiro (A) e para o "Adicionar Tudo" (SELECT). A busca pelo dinheiro também ficou mais segura: varredura byte a byte nos últimos 128 KB e recusa de edição quando o valor candidato aparece mais de 10 vezes (provável falso positivo).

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
| **A** (duas vezes) | Editar o dinheiro para o máximo — a primeira vez pede confirmação |
| **B** | Criar backup `.bak` do save selecionado |
| **X** | Atualizar a lista de saves |
| **Y** | Restaurar o backup `.bak` |
| **SELECT** (duas vezes) | **Adicionar Tudo** — só funciona em `savedataArc.txt`; a primeira vez pede confirmação |
| **START** | Sair |

Depois de editar, volte ao **Checkpoint** e restaure o save editado para o jogo.

## Aviso de risco — leia antes de editar

- **O código não recalcula o checksum do save.** Se o jogo recusar o save editado, aperte **Y** no app para restaurar o `.bak`, ou restaure o backup que você fez no Checkpoint. O aviso também aparece na tela do app.
- A detecção do dinheiro (tecla A) é uma busca por valor no arquivo do save, não uma leitura do formato oficial do save. Por isso o app recusa editar quando o valor candidato aparece muitas vezes, mas ainda é possível que ele não ache o dinheiro em algum save, ou ache o valor errado.
- O "Adicionar Tudo" (SELECT) usa **offsets fixos da V2**, válidos para `savedataArc.txt` segundo a pesquisa citada no código da V2 (GBAtemp/Brion). Ele só executa em arquivos com `savedataArc` no nome, justamente para não aplicar esses offsets em outro arquivo. Mesmo assim, os offsets e as faixas **não foram testados aqui num save real nem num 3DS** — teste primeiro com um save que você possa perder, e só depois use no seu save principal.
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
| `top.png` | V2 (`top.png`) | 400x240 | Imagem da tela de cima do 3DS, com o título e os personagens |
| `bottom.png` | V2 (`bottom.png`) | 320x240 | Imagem da tela de baixo, com o botão "Adicionar Tudo" |

O ícone e o banner gerados anteriormente neste trabalho foram **descartados** e substituídos pelos da V2.

A interface do app usa a paleta Tomodachi Life (azul-céu, rosa, amarelo-sol, verde-folha e branco). As imagens `top.png` e `bottom.png` vão no pacote como tema da V2, mas o código atual ainda usa interface de texto — o código da V2 também não carregava essas imagens na tela. Carregar as imagens como fundo das telas exigiria uma biblioteca de imagens no 3DS e teste no console: **pendente**.

## O que foi mesclado da V2 para a V1

- **"Adicionar Tudo" (SELECT):** dinheiro no offset fixo `0x1E4BB8`, valor em `0x1C`, e as faixas de roupas (99), comidas (99), comidas especiais (99), interiores (85), tesouros/presentes (85) e itens (99), só preenchendo bytes `0xFD` ou `0x00`, como na V2.
- **Caminhos fixos da V2:** o app agora também procura `savedataArc.txt` em `3ds/tlse/`, nas pastas do Checkpoint e na raiz do SD.
- **Ícone, banner e tema da V2:** `icon.png`, `banner.png`, `top.png` e `bottom.png` (tabela acima).
- **Não foi trazido da V2:** o Makefile e o workflow da V2, porque só geram `.3dsx` e não têm build de `.cia`; a versão corrigida mantém o Makefile da V1 e o workflow limpo que gera `.cia`, `.3dsx` e `.smdh`. O workflow duplicado que estava dentro de `source/` na V1 não foi incluído.

## Compilar localmente (opcional)

Com o devkitARM instalado e a variável `DEVKITARM` apontando para ele:

```sh
make
```

O `.cia` é gerado pelo GitHub Actions (workflow em `.github/workflows/build.yml`).
