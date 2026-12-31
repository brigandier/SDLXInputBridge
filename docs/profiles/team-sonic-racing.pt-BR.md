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

## Instalação e atualização

Com o jogo fechado, copie apenas `xinput1_3/x64/xinput1_3.dll` do pacote
**standard** para a pasta de `GameApp_PcDx11_x64Final.exe`. Mantenha o INI existente.
Para usar a SDL diretamente, desative o Steam Input só para esse jogo.

Se você instalou a `dinput8.dll` opcional da ponte em uma versão anterior,
guarde-a fora da pasta do jogo. Preserve as DLLs de outros mods e os arquivos
do Windows. Se outro componente já controla o DirectInput, o filtro integrado
deixa essa rota intacta e pode haver entradas duplicadas.

## Como o filtro funciona

A partir da 1.0.6, a própria ponte filtra a lista do DirectInput. Ela reserva
até uma entrada por jogador da SDL com os mesmos identificadores de fabricante
e produto, até quatro jogadores. Teclado, mouse e controles sem correspondência
continuam disponíveis. Modelos idênticos podem compartilhar identificadores e
alguns adaptadores não os fornecem.

Os comandos de menu e a vibração em corrida foram confirmados com um DualSense
Edge na candidata de uma DLL. **O multijogador local ainda aguarda teste físico**,
inclusive a vibração independente de cada jogador.

## Compilação

```powershell
cmake -S . -B build/tsr -G "Visual Studio 17 2022" -A x64 -DXINPUT_BRIDGE_PROFILE=team-sonic-racing
cmake --build build/tsr --config Release --target xinput1_3
```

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
