# A Way Out (Steam)

[Inglês](a-way-out.md) · [Lista de compatibilidade](../game-compatibility.pt-BR.md)

## Requisitos

Build Steam **13095794**, `AWayOut.exe`, Windows x64, XInput 1.3,
DLL **ordinal-only** com o perfil `a-way-out` incluído.
A integração confere a estrutura do executável antes de ativar.

## Recursos para controles

| Área | Comportamento acrescentado pelo perfil |
| --- | --- |
| Comandos em partida | Usa os símbolos de PlayStation do jogo para controles identificados pelo SDL como PlayStation. |
| Tela de controles | Seleciona o desenho de controle PlayStation e os símbolos correspondentes. |
| Menus compartilhados e confirmações | Seguem a família do primeiro slot da ponte. PlayStation como primário mantém os símbolos de PlayStation; Xbox como primário usa os de Xbox. |
| Cooperativo local | Resolve os símbolos e os desenhos dos cartões conforme o controle de cada jogador, permitindo PlayStation e Xbox juntos. |

As famílias PS3, PS4 e PS5 usam a arte de PS4 já existente no jogo.
O perfil seleciona os recursos do próprio jogo, sem exigir um pacote de texturas.

## Configuração e ordem dos jogadores

Instale a DLL correspondente conforme o [README](../README.pt-BR.md#como-começar).
Não é necessária uma opção de INI específica para esse perfil. Os menus
compartilhados seguem o primeiro slot da ponte, não o último controle usado.
Os slots acompanham a ordem de conexão e descoberta da ponte; apertar Guide
não muda essa ordem. No cooperativo, o controle atribuído a cada jogador define
os símbolos dele.

Se o SDL enxergar apenas um dispositivo Xbox virtual, o perfil pode não receber
a identidade física de PlayStation necessária para escolher esses símbolos.
A identificação e a atribuição dos slots precisam estar disponíveis pela rota
de entrada ativa.

Para compilar, use `.\Build.ps1 -Profile a-way-out`. Consulte o
[guia de compilação](../build.md), em inglês, e as [opções gerais](../configuracao.md).
