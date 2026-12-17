# TV Home 360

Um protótipo de launcher em tela cheia para Xbox 360, com visual inspirado na referência de Android TV enviada. A interface foi feita para **1280×720 (720p)** e navega por apps e cartões com o controle.

> **Não é o sistema operacional Android TV nem reproduz streaming.** Netflix, YouTube, NBC, Zattoo, NBA e myCANAL aparecem como tiles demonstrativos. O botão A apenas seleciona o item; não inicia esses serviços.

## Arquivos para teste

- `dist/TVHome360.xex` — título homebrew experimental para Xbox 360.
- `dist/default.xex` — cópia idêntica com nome convencional para dashboards.
- `assets/dashboard-preview.png` — simulação em PC das chamadas de desenho do código e da fonte bitmap do xsdk.

A versão anterior foi executada em um Xbox 360 e apresentou os cartões como faixas estreitas. A causa foi corrigida: um terminador NUL permanecia em um buffer compartilhado e truncava os preenchimentos seguintes. Também foram reposicionados e dimensionados os cartões para manter quatro itens completos com margem lateral.

A correção passou por teste nativo de regressão em cinco frames, incluindo preenchimentos consecutivos de larguras diferentes, todas as posições de foco e limites do texto; o XEX foi reconstruído. **Esta versão corrigida ainda não foi testada em um Xbox 360 físico.** Um build de teste anterior desligou o console; considere este homebrew experimental, não validado para estabilidade. Foi feito para console modificado que aceite homebrew (RGH/JTAG), não para console retail bloqueado.

## Controles

- Direcional: mover o foco entre apps e cartões.
- A: selecionar e atualizar a mensagem de demonstração.
- B ou Back: encerrar o título e voltar ao dashboard.

## Prévia e teste local

A prévia é gerada a partir das chamadas de desenho do próprio `main.c` exercitadas pelo teste nativo `tests/host_render.c`, usando a fonte bitmap `text_font.h` do xsdk. Ela permite verificar o layout e a regressão do buffer, mas não reproduz a GPU nem a saída de vídeo física do Xbox 360.

Com Python, Pillow, um compilador C (`cc`) e o xsdk instalado:

```sh
XSDK_ROOT=~/xsdk python3 assets/render_preview.py
```

## Recompilar

O projeto usa o [xsdk](https://github.com/xenosworks/xsdk), um SDK aberto para títulos XEX do Xbox 360. Consulte o [guia de instalação](https://github.com/xenosworks/xsdk/blob/main/docs/GETTING_STARTED.md) para os pré-requisitos Linux e a construção do toolchain `powerpc-xsdk-elf`.

Depois de instalar o SDK em `~/xsdk`, o GCC em `~/xsdk-gcc` e construir o SDK (`make -j$(nproc)` dentro de `~/xsdk`):

```sh
bash build-local.sh
```

Ou indique caminhos customizados:

```sh
XSDK_ROOT=/caminho/para/xsdk \
XSDK_TOOLCHAIN=/caminho/para/xsdk-gcc \
bash build-local.sh
```

Os resultados são copiados para `dist/TVHome360.xex` e `dist/default.xex`. O código usa o renderer de texto e o modo de apresentação 720p do xsdk, sem dependência de shaders próprios do projeto. O SDK documenta `XSDK_DISPLAY_720P` como 1280×720, com letterbox quando a saída é 4:3; a resolução efetiva depende do modo de vídeo do console.

## Referências

- [xsdk — repositório e escopo](https://github.com/xenosworks/xsdk)
- [xsdk — Getting Started](https://github.com/xenosworks/xsdk/blob/main/docs/GETTING_STARTED.md)
- [xsdk — Guide (vídeo, apresentação e controle)](https://github.com/xenosworks/xsdk/blob/main/docs/GUIDE.md)

## Licença

O código deste protótipo está sob MIT (veja `LICENSE`). O SDK xsdk é um projeto separado com sua própria licença e avisos de terceiros.
