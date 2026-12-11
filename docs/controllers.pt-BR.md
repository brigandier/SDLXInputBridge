# Compatibilidade de controles

[Inglês](controllers.md) · [README](README.pt-BR.md) · [Compatibilidade de jogos](game-compatibility.pt-BR.md)

O projeto considera todas as gerações de PlayStation, Nintendo e Xbox, além de
controles clássicos, adaptadores, relançamentos e modelos de terceiros.
Este guia cobre as famílias principais, não todos os dispositivos compatíveis.
A ponte inclui o SDL **3.4.16** e mapeamentos comunitários, mas não instala drivers.

## Reconhecimento e adequação ao jogo

O Windows precisa conseguir acessar o controle e o SDL precisa reconhecê-lo pela
interface de gamepad. Reconhecer um controle não significa que ele tenha todos
os comandos necessários para determinado jogo. Veja a
[identificação de gamepads no SDL](https://wiki.libsdl.org/SDL3/SDL_IsGamepad)
e o [suporte a mapeamentos](https://wiki.libsdl.org/SDL3/SDL_AddGamepadMapping).

Descreva o controle pelas entradas disponíveis, não pela idade do console:

| Layout | Exemplos | O que conferir no jogo |
| --- | --- | --- |
| Digital | Controle original de PlayStation, NES, SNES, Mega Drive/Genesis | Se direcional e botões disponíveis cobrem os comandos. |
| Um analógico | Controle original de Nintendo 64 | Se o jogo também exige outro analógico para câmera ou botões adicionais. |
| Dois analógicos | Modelos DualShock de PlayStation, Xbox, GameCube, Switch Pro | Se os botões e as entradas de gatilho exigidos também estão disponíveis. |
| Especializado | Controles de movimento, volantes, controles arcade | Se o SDL expõe entradas adequadas ao esquema de comandos do jogo. |

Por exemplo, um controle digital pode servir bem em um jogo de plataforma 2D,
mas faltar movimento e câmera em um jogo projetado para dois analógicos.
O controle original do PlayStation e o DualShock do mesmo console, portanto,
entram em categorias diferentes.

As categorias são orientações, não listas de modelos permitidos pelos perfis.
A entrada base continua disponível para gamepads SDL compatíveis. Os perfis
adaptam ícones, rotas de entrada ou feedback; RGB e vibração dependem das
capacidades expostas pelo controle. O remapeamento usa as
[opções disponíveis no INI](configuracao.md), sem converter automaticamente
qualquer layout ou sensor de movimento em dois analógicos.

## Drivers e conexões no Windows

Todo dispositivo precisa de um driver funcional no Windows. **Sem driver extra**
significa que o driver normal do Windows atende àquela rota; não significa que
a ponte o substitui. Adaptadores USB HID frequentemente usam o driver incluído
no Windows. Os requisitos dependem do dispositivo, adaptador, modo e conexão.

| Família de controle | Conexão ou dependência |
| --- | --- |
| PlayStation original / PS2 | Precisa de adaptador compatível para USB. Um adaptador HID padrão pode dispensar driver extra; outros exigem o driver compatível do próprio adaptador. O SDL precisa de um mapeamento utilizável. |
| Sixaxis / DualShock 3 do PS3 | Precisa de driver e configuração SDL compatíveis no Windows. O SDL cita o DsHidMini como alternativa e implementa uma rota separada e opcional para `sixaxis.sys` da Sony. Instalar o driver sozinho não seleciona essa rota no SDL. |
| DualShock 4 do PS4 | Usa a rota HID USB ou Bluetooth compatível do SDL, com os drivers USB/Bluetooth do Windows funcionando. Um aplicativo separado para emular Xbox não é obrigatório por princípio. |
| DualSense / Edge do PS5 | Usa a rota HID USB ou Bluetooth compatível do SDL. RGB, vibração e entradas extras disponíveis dependem da conexão, do firmware e da rota de entrada. |
| NES / SNES e outros controles digitais originais | Precisa de adaptador adequado para USB. Driver e mapeamento dependem do adaptador; relançamentos USB são outros dispositivos e podem já expor HID padrão ou XInput. |
| Controle original de Nintendo 64 | Precisa de adaptador N64 para USB. Adaptadores HID padrão podem funcionar sem driver extra; outros exigem configuração própria. Um analógico não oferece os comandos de dois analógicos. |
| Controle original de GameCube | Precisa de adaptador GameCube compatível. O modo PC/HID genérico e o modo de adaptador de console podem usar rotas diferentes; confira o adaptador e a rota SDL, sem presumir que todos funcionam nesta build. |
| Wii Remote / Wii U Pro Controller | Depende de Bluetooth compatível e da rota SDL específica do modelo. O GamePad com tela do Wii U é outro dispositivo e não está coberto por esta entrada. |
| Switch Pro / Joy-Con | Usa a rota USB/Bluetooth correspondente e compatível do SDL. As entradas variam por modelo e conforme os Joy-Con estejam separados ou pareados. |
| Controles de Switch 2 | A rota direta não está disponível na build padrão atual: o SDL 3.4.16 exige libusb para USB e não oferece Bluetooth nesse driver. Instalar um driver sozinho não acrescenta o backend ausente na build. |
| Controles do Xbox original | Precisa de conexão/adaptador adequado ao PC e driver Windows compatível. Confira o mapeamento SDL dessa combinação; o conector original sozinho não estabelece compatibilidade com PC. |
| Xbox 360 | O controle com fio ou o receptor sem fio correspondente precisa estar reconhecido pelo Windows. O receptor faz parte da conexão necessária nos modelos sem fio. |
| Xbox One / Series / Elite | Usa a rota de controle compatível do Windows, normalmente XInput. A entrada base não exige um remapeador separado por princípio. Share e alavancas traseiras independentes dependem de uma rota que exponha essas entradas. |

Esta é uma orientação de conexão, não uma matriz de testes físicos ou garantia
para todos os clones, adaptadores e firmwares. A build padrão da ponte mantém
[libusb desativado](../CMakeLists.txt).

## Fabricantes terceiros e variantes licenciadas

Considere modelos de **8BitDo, HORI, PowerA, Razer** e outros fabricantes pelo
protocolo e modo de Windows que realmente apresentam. A
[lista de dispositivos do SDL](https://github.com/libsdl-org/SDL/blob/release-3.4.16/src/joystick/controller_list.h)
contém muitos desses modelos; ela complementa os mapeamentos de gamepad.

Um modelo que apresenta uma interface XInput funcional no Windows normalmente
usa a rota Xbox, sem driver da ponte ou remapeador específico da marca.
Um dispositivo com vários modos pode se identificar como Switch, DirectInput
ou outro gamepad HID em outro modo. A licença e a aparência não determinam
esse protocolo sozinhas.

Como exemplo concreto, o SDL identifica o **8BitDo Ultimate Wired Controller
for Xbox** (`2dc8:2002`) na família Xbox One. A
[página do fabricante](https://www.8bitdo.com/ultimate-wired-controller-for-xbox/)
informa USB com fio e Windows 10 ou superior. Isso não estabelece os mesmos
requisitos para todos os produtos 8BitDo. Software do fabricante para perfis
personalizados ou firmware é separado da operação básica por XInput; botões
traseiros independentes e outros extras continuam dependendo do que chega ao SDL.

## Fontes SDL e limites de recursos

- [Backend de PS3 e notas sobre drivers](https://github.com/libsdl-org/SDL/blob/release-3.4.16/src/joystick/hidapi/SDL_hidapi_ps3.c) e [rota opcional do driver Sony](https://wiki.libsdl.org/SDL3/SDL_HINT_JOYSTICK_HIDAPI_PS3_SIXAXIS_DRIVER).
- [Backend de PS4](https://github.com/libsdl-org/SDL/blob/release-3.4.16/src/joystick/hidapi/SDL_hidapi_ps4.c) e [backend de PS5/Edge](https://github.com/libsdl-org/SDL/blob/release-3.4.16/src/joystick/hidapi/SDL_hidapi_ps5.c).
- [Backend XInput do Windows](https://github.com/libsdl-org/SDL/blob/release-3.4.16/src/joystick/windows/SDL_xinputjoystick.c) e [backend de Switch 2](https://github.com/libsdl-org/SDL/blob/release-3.4.16/src/joystick/hidapi/SDL_hidapi_switch2.c).

Reconhecimento, vibração convencional, RGB, indicadores de jogador e botões
extras são capacidades separadas. A ponte oferece atualmente vibração
convencional de dois motores, não efeitos de gatilhos adaptativos ou motores
dos gatilhos. Recursos anunciados pelo fabricante não se tornam automaticamente
recursos da ponte. Veja a [referência técnica](compatibility.md), em inglês, e os
[recursos por jogo](game-compatibility.pt-BR.md).
