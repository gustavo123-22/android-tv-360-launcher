# TV Home 360

Launcher homebrew para Xbox 360, em **1280×720 (720p)**, redesenhado para acompanhar a referência de Android TV: busca no topo, sidebar e três faixas de conteúdo com tiles e cartões largos. Os cartões usam arte gráfica original em gradientes e títulos; a prévia é uma simulação de software, não uma captura do console.

## Baixar e testar

- `dist/TVHome360.xex` — launcher.
- `dist/default.xex` — cópia do mesmo XEX com nome alternativo.
- `dist/apps.cfg` — configuração de caminhos dos aplicativos.
- `assets/dashboard-preview.png` — prévia 1280×720 gerada a partir do renderer do projeto.

Coloque o XEX e `apps.cfg` na mesma pasta do console. Edite `apps.cfg` e informe o caminho de cada aplicativo **XEX compatível já instalado**. Exemplo:

```ini
NETFLIX=hdd:\Apps\Netflix\default.xex
YOUTUBE=usb:\Apps\YouTube\default.xex
NBC=
ZATTOO=
NBA=
MYCANAL=
```

As chaves aceitas são `NETFLIX`, `YOUTUBE`, `NBC`, `ZATTOO`, `NBA` e `MYCANAL`. Use os caminhos que existem no seu console (`hdd:`, `usb:`, `game:` ou um caminho relativo), sem aspas. Linhas vazias e comentários começando com `#` são ignorados. Se o caminho não estiver configurado ou o arquivo não existir, o launcher mostra uma mensagem em vez de tentar iniciar o item.

**Os aplicativos de streaming não vêm incluídos.** Os nomes e cores são tiles do launcher; ele não instala nem fornece clientes, contas, conteúdo ou serviços Netflix/YouTube/etc. Só é possível iniciar um XEX existente no console e compatível com o ambiente do usuário.

## Controles e retorno

- Direcional: navegar pelas faixas e tiles.
- A: iniciar o XEX configurado para um dos seis tiles de apps. Os cartões “Watch Next” e “Recommended” são ilustrativos.
- B ou Back: encerrar o launcher e voltar ao dashboard do Xbox.

Ao iniciar um app, o launcher envia os dados `TVHome360LaunchData` definidos em [`include/tvhome360_launch.h`](include/tvhome360_launch.h), incluindo o caminho deste launcher. Um aplicativo homebrew que implemente esse contrato pode ler os dados por `xsdk_launch_data()`, reconhecer a assinatura `TVH36001` e chamar `xsdk_launch(return_path, NULL, 0)` quando o usuário pedir para voltar. **O aplicativo aberto precisa implementar esse retorno**: o launcher não fica rodando em segundo plano e não pode obrigar um app de terceiros a voltar. Se o XEX não reconhecer os dados de handoff, ao sair dele o console pode retornar ao dashboard; nesse caso, abra o launcher novamente por lá.

## Build e testes

A prévia executa o desenho real de `main.c` em um harness nativo e renderiza as chamadas com a fonte bitmap do xsdk. Regere e execute os testes com:

```sh
XSDK_ROOT=/caminho/para/xsdk python3 assets/render_preview.py
```

O build para Xbox 360 usa o [xsdk](https://github.com/xenosworks/xsdk) e o toolchain `powerpc-xsdk-elf`:

```sh
XSDK_ROOT=/caminho/para/xsdk \
XSDK_TOOLCHAIN=/caminho/para/xsdk-gcc \
bash build-local.sh
```

Os testes nativos cobrem preenchimentos de larguras variadas, todos os pontos de foco, cinco frames, clipping das bordas, parsing de `apps.cfg` e os dados de retorno. A build atual gerou dois XEX estruturalmente reconhecidos como executáveis Xbox 360; isso não substitui teste no console. **A versão atual ainda não foi testada em Xbox 360 físico.** Um XEX de teste anterior do projeto desligou o console do usuário; trate esta build como experimental e não como validada quanto à estabilidade. Destina-se a console modificado que aceite homebrew (como RGH/JTAG), não a console retail bloqueado.

O modo `XSDK_DISPLAY_720P` do SDK pede 1280×720; a resolução efetiva e o comportamento de vídeo dependem da configuração do console e da saída conectada.

## Referências

- [xsdk — repositório e escopo](https://github.com/xenosworks/xsdk)
- [xsdk — Getting Started](https://github.com/xenosworks/xsdk/blob/main/docs/GETTING_STARTED.md)
- [xsdk — Guide (apresentação, caminhos e retorno entre títulos)](https://github.com/xenosworks/xsdk/blob/main/docs/GUIDE.md)

## Licença

O código deste protótipo está sob MIT (veja `LICENSE`). O SDK xsdk é um projeto separado, sujeito à própria licença e avisos de terceiros.
