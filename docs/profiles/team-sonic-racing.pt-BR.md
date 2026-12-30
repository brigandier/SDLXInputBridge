# Team Sonic Racing

[English](team-sonic-racing.md) · [Compatibilidade](../game-compatibility.pt-BR.md)

## Estado e requisitos

Integração beta para Steam AppID 785260, Windows x64, XInput 1.3 standard e
`GameApp_PcDx11_x64Final.exe`. O perfil confere o layout compatível do executável
antes de ativar a integração. Outros layouts exigem validação própria.

O perfil preserva um provedor XInput funcional. Quando o provedor informa um slot
desconectado sem entrar na ponte, recupera o slot SDL correspondente para entrada,
capacidades e vibração. A função de vibração XInput 9.1.0 resolvida separadamente
pelo jogo usa a mesma recuperação.
Quando a entrada confirma um controle SDL direto, a saída 9.1.0 mantém esse
jogador mesmo que o provedor nativo tenha outro controle no mesmo índice.
O pedido de parada segue o mesmo dono; um controle desconectado não recebe saída.

Quando há um Xbox direto e outra família de controle, a ponte usa a ordem SDL para entrada, capacidades e vibração. Dispositivos gerenciados pela Steam preservam a rota do provedor. Quando alguém se desconecta, os demais mantêm suas posições. O multijogador local com modelos diferentes continua experimental.

## Seleção de DirectInput

O componente opcional `dinput8.dll` filtra um controle do DirectInput quando a
ponte confirma um slot SDL com os mesmos identificadores de fabricante e produto.
Teclado, mouse e controles sem confirmação continuam disponíveis no DirectInput.
Cada enumeração reserva no máximo uma ocorrência por slot, até quatro slots.

Esses identificadores não distinguem individualmente dois controles idênticos.
Adaptadores ou identificadores ausentes podem deixar entrada duplicada. Use esse
componente no jogo compatível e valide combinações de controles separadamente.
A presença do módulo DirectInput carregado, sozinha, não identifica a rota do jogador.

## Compilação e uso

A versão 1.0.5 inclui a beta em XInput 1.3 x64 standard. O filtro opcional fica em
`optional/team-sonic-racing/x64/`. Para compilar, use os comandos abaixo.

```powershell
cmake -S . -B build/tsr -G "Visual Studio 17 2022" -A x64 -DXINPUT_BRIDGE_PROFILE=team-sonic-racing -DXINPUT_BRIDGE_TSR_DINPUT=ON
cmake --build build/tsr --config Release --target xinput1_3 tsr_dinput8
```

Com o jogo fechado, guarde cópias dos proxies existentes antes de colocar as DLLs
compatíveis `xinput1_3.dll` e, opcionalmente, `dinput8.dll` ao lado do executável.
Para entrada SDL direta, desative o Steam Input apenas nesse jogo. Confirme
navegação e comandos antes de avaliar a vibração.

## Vibração e configuração

O perfil compatível usa 125% de rumble como padrão para a família SDL PS5,
incluindo DualSense e Edge, e 100% para as outras famílias. Todo valor explícito
`RumblePercent` no INI tem prioridade, inclusive `[general] RumblePercent=100`.
A precedência de família, modelo e jogador segue o
[guia do INI](../configuracao.md). O percentual ajusta o sinal de rumble.

A partir da 1.0.5, a háptica experimental vem ligada neste perfil para
DualSense e Edge em conexões diretas compatíveis. Os demais usam vibração SDL.
Para voltar à vibração convencional na próxima abertura, use o INI opcional:

```ini
[team-sonic-racing]
HapticFeedback=off
```

Ao compilar, use `-DXINPUT_BRIDGE_HAPTICS=ON` para incluir o recurso. Veja os
[requisitos de conexão](controller-haptics.pt-BR.md).
