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

## Recuperação do RGB após reconectar

A ponte guarda o último RGB pedido
para cada slot conectado e o reaplica periodicamente enquanto o jogo consulta
a entrada. Isso também cobre o reset da luz sem uma desconexão detectada.
A cor fixa ou `off` do INI continua tendo prioridade. A recuperação usa a cor
mais recente do perfil, sem reiniciá-lo ou voltar à sua cor inicial. Controles
sem capacidade RGB não recebem saída RGB.

A recuperação respeita o cache de cinco segundos do SDL para pedidos de cor
idênticos; por isso, pode levar alguns segundos após o dispositivo ficar pronto.
Após desconexão completa, as configurações são reaplicadas na abertura e o
estado RGB antigo não passa para um controle substituto. A atribuição dos
índices e dos indicadores de jogador mantém o comportamento existente. Isso
não adiciona recarregamento do INI durante a execução.

## Cores padrão incluídas

All-Stars Racing e All-Stars Racing Transformed usam ciano, magenta, amarelo
e verde nos slots um a quatro, em controles com RGB disponível no SDL.
Os indicadores de jogador do DualSense continuam separados da cor RGB.

Sonic 4 Episode I usa ciano no primeiro controle RGB e em todos os slots de
DualSense; os DualShock 4 adicionais mantêm suas cores normais de jogador.
O Episode II usa ciano e laranja nos slots um e dois, inclusive no Episode Metal;
os demais mantêm a iluminação normal de jogador. São cores fixas, sem
identificação do personagem. O INI pode substituí-las.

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
Botões extras podem acionar saídas XInput ou atalhos da ponte. Acrescente
`Extra` à chave de uma saída digital XInput para adicionar uma segunda entrada
e manter a principal. Por exemplo, `AExtra=paddle1` faz o botão traseiro
direito do DualSense Edge também acionar A. Use `off` ou `auto` para limpar
o mapeamento extra.

## Seções por controle e jogo

Para fixar uma cor em um jogo, defina `Player1LED=#RRGGBB` em `[general]` no INI instalado junto dele. Os perfis atendem recursos que dependem de lógica específica do jogo.

Ajuste LED e vibração por controle em `[general.ps5]` ou `[general.054c-0ce6]`.
Para remapear, use `[buttons.ps5]` ou `[buttons.054c-0ce6]`. Os números
hexadecimais são o VID e o PID que o SDL informa. As famílias incluem `ps3`,
`ps4`, `ps5`, `xbox360`, `xboxone`, `switchpro`, `joyconleft`, `joyconright`,
`joyconpair` e `gamecube`.

Controles Xbox Series X|S identificados pelo SDL como Xbox One usam a família
`xboxone`; não existe uma família de INI separada chamada `xboxseries`.
Uma rota XInput genérica do Windows pode informar outra família Xbox.
A seção específica por modelo fica disponível quando o SDL preserva o VID/PID.

O Share do Series usa o atalho de captura quando o SDL expõe o botão como
`misc1` e a Steam não está gerenciando esse atalho. O XInput sozinho não expõe
Share; a disponibilidade depende da rota no Windows e da conexão.

O DualSense Edge usa a família `ps5`; Xbox Elite e Elite Series 2 usam
`xboxone` quando identificados nessa família. O SDL 3.4.16 tem mapeamentos para
os botões traseiros e Fn do Edge e para as alavancas traseiras dos Elite.
Eles podem ser remapeados com `paddle1` a `paddle4` quando a rota ativa expõe
essas entradas separadamente. Perfis internos do controle ou uma rota XInput
genérica podem ocultá-las ou duplicar botões comuns. O remapeamento atribui
essas entradas a saídas XInput existentes ou atalhos da ponte; ele não cria
botões adicionais na API XInput.

Para um jogo com perfil, use o ID dele, como `[persona5-royal]` ou
`[persona5-royal.buttons]`. Essas seções também aceitam sufixos de família e
modelo, como `[persona5-royal.ps5]` e `[persona5-royal.buttons.054c-0ce6]`.
A ordem é geral → família → modelo, depois a mesma ordem dentro do perfil.
A pasta de captura, os interruptores de atalhos e o reforço do DualSense valem
para o processo inteiro e são lidos nas seções geral e de jogo sem sufixo.
Consulte os [IDs e alvos dos perfis](../src/profiles/profiles.json).

## Opções do Sonic 4 Episode II

Os controles um e dois usam cores RGB fixas: ciano (`#00CCEE`) e laranja
(`#FFB252`). Isso também vale para o Episode Metal. O terceiro e o quarto
mantêm as cores e os indicadores normais de jogador do respectivo controle.
O preset exige suporte RGB informado pelo SDL e não lê o estado do personagem.
As opções `Player1LED` a `Player4LED`, incluindo `off`, têm prioridade.

## Padrões do Team Sonic Racing

Controles com RGB usam azul `#369CEF`, verde `#66C440`, amarelo `#F4C430` e
vermelho `#E64545` nos slots um a quatro. Os indicadores de jogador do DualSense
continuam separados. Uma cor explícita ou `off` no INI tem prioridade.

O perfil beta usa 125% de rumble para a família PS5 quando não há percentual no
INI. Todo `RumblePercent` explícito global, por família, modelo ou jogador
prevalece, inclusive 100%. O exemplo padrão com `RumblePercent=100` global
conserva esse valor. Para selecionar 125, use um ajuste explícito mais específico.

## Saída háptica experimental

Compilações com `XINPUT_BRIDGE_HAPTICS=ON` aceitam
`HapticFeedback=on|off` (também `1|0`) e `HapticLowPercent=0..120` em
`[general]` e na seção do perfil. Os padrões são off e 100.
O perfil sobrescreve os valores gerais. Veja o
[guia de háptica](profiles/controller-haptics.pt-BR.md) e as
[opções do All-Stars 2010](profiles/sonic-all-stars-racing.pt-BR.md).

No Team Sonic Racing, desde a 1.0.5, a háptica vem ligada para DualSense e Edge diretos compatíveis. Use `HapticFeedback=off` em `[team-sonic-racing]` para desligar.
