# Configuração opcional por INI

[Inglês](configuration.md)

Copie o [modelo de INI](SDLXInputBridge.example.ini) para a pasta da DLL XInput e
renomeie para `SDLXInputBridge.ini`. Remova o `;` das opções que quiser ativar.
Reinicie o jogo depois de editar. A ponte funciona sem esse arquivo. Para
caminhos com caracteres fora da página de código do Windows, salve em UTF-16 LE com BOM.

## Opções gerais

| Opção | Valores e efeito |
| --- | --- |
| `RumblePercent` | De `0` a `200`, com padrão `100`. Ajusta os dois motores principais de todos os jogadores. `0` desliga a vibração. |
| `Player1RumblePercent` a `Player4RumblePercent` | Mesmos valores. Dentro da seção, substitui `RumblePercent` para aquele slot da ponte. |
| `DualSenseRumbleBoost` | `auto` mantém o padrão da DLL ou do perfil. `off` desliga o reforço. `mild` ou `strong` reforçam as vibrações fracas do DualSense. |
| `Player1LED` a `Player4LED` | `auto` usa o padrão da ponte ou do perfil, `#RRGGBB` fixa uma cor e `off` apaga o RGB. O SDL precisa expor o RGB do controle. A cor fixa tem prioridade sobre o efeito contextual do perfil. |
| `Screenshot` | `on` ou `off`. Liga ou desliga o atalho de captura da ponte. O padrão é `on`. |
| `SteamOverlay` | `on` ou `off`. Liga ou desliga o atalho Guide da ponte para a Steam. O padrão é `on`. |
| `ScreenshotDirectory` | `auto` usa Imagens → SDL XInput Bridge. Informe um caminho completo, como `D:\Capturas\Jogos`, para os arquivos gravados pela ponte. A Steam continua salvando as capturas dela na biblioteca. |

No DualSense com indicadores separados, a barra RGB fica azul em todos os slots,
e os LEDs pequenos indicam o jogador. No DualShock 4, o SDL usa azul, vermelho,
verde e rosa conforme a ordem dos jogadores. O perfil ativo pode definir uma
cor própria para cada controle.

## Remapear botões e gatilhos

Em `[buttons]`, a chave é a saída que o jogo recebe e o valor é a entrada SDL.
As saídas são `A`, `B`, `X`, `Y`, `Back`, `Start`, `LS`, `RS`, `LB`, `RB`,
`DpadUp`, `DpadDown`, `DpadLeft` e `DpadRight`. `Guide` e `Screenshot`
remapeiam os atalhos da ponte. Para `LT` e `RT`, use `lefttrigger`,
`righttrigger`, `auto` ou `off`.

Use `auto` para restaurar o padrão e `off` para desligar uma saída. Entre os
nomes de botões SDL estão `a`, `b`, `x`, `y` (baixo, direita, esquerda, cima),
`back`, `guide`, `start`, `leftstick`, `rightstick`, `leftshoulder`,
`rightshoulder`, `dpup`, `dpdown`, `dpleft`, `dpright`, `touchpad`, `misc1`
a `misc6` e `paddle1` a `paddle4`. As entradas disponíveis variam por controle.
Um valor inválido mantém a configuração anterior. Se o botão escolhido para uma
saída de gameplay não existir, a ponte usa a entrada padrão dessa saída. Em caso
de conflito, os comandos do jogo têm prioridade, seguidos de Guide e captura.

```ini
[buttons.ps5]
Back=back
Screenshot=touchpad

[buttons.045e-0b12]
Y=misc1
Screenshot=y
```

O primeiro bloco usa Share/Create como Back no DualSense. O segundo faz Share
enviar Y e coloca a captura no botão superior desse modelo de Xbox Series.
Botões extras podem acionar saídas XInput ou atalhos da ponte.

## Seções por controle e jogo

Para fixar uma cor em um jogo, defina `Player1LED=#RRGGBB` em `[general]` no INI instalado junto dele. Os perfis atendem recursos que dependem de lógica específica do jogo.

Ajuste LED e vibração por controle em `[general.ps5]` ou `[general.054c-0ce6]`.
Para remapear, use `[buttons.ps5]` ou `[buttons.054c-0ce6]`. Os números
hexadecimais são o VID e o PID que o SDL informa. As famílias incluem `ps3`,
`ps4`, `ps5`, `xbox360`, `xboxone`, `switchpro`, `joyconleft`, `joyconright`,
`joyconpair` e `gamecube`.

Para um jogo com perfil, use o ID dele, como `[persona5-royal]` ou
`[persona5-royal.buttons]`. Essas seções também aceitam sufixos de família e
modelo, como `[persona5-royal.ps5]` e `[persona5-royal.buttons.054c-0ce6]`.
A ordem é geral → família → modelo, depois a mesma ordem dentro do perfil.
A pasta de captura, os interruptores de atalhos e o reforço do DualSense valem
para o processo inteiro e são lidos nas seções geral e de jogo sem sufixo.
Consulte os [IDs e alvos dos perfis](../src/profiles/profiles.json).
