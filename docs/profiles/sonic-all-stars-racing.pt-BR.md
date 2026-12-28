# Sonic & SEGA All-Stars Racing — feedback contextual

[English](sonic-all-stars-racing.md) · [Compatibilidade](../game-compatibility.pt-BR.md)

## Estado e compilação

Integração beta de código-fonte para o executável Windows x86 XInput 1.3
`Sonic & SEGA All-Stars Racing.exe` compatível. O perfil confere layout,
assinaturas de código e a identidade da imagem Metal Hangar R7 reconhecida
antes de instalar observadores de eventos. Outros builds conservam o suporte base.

`XINPUT_BRIDGE_ALLSTARS2010=ON` compila a beta e inclui os componentes
compartilhados de háptica e gatilhos. Exige perfis compatíveis e MinHook 1.3.4.
O padrão é OFF. A release pública 1.0.2 contém entrada, vibração e cores por jogador.

```powershell
cmake -S . -B build/allstars -G "Visual Studio 17 2022" -A Win32 -DXINPUT_BRIDGE_PROFILE=allstars2010 -DXINPUT_BRIDGE_ALLSTARS2010=ON
cmake --build build/allstars --config Release --target xinput1_3
```

Escolha o modo de exportação exigido pelo pacote. O jogo base usa standard;
pacotes que exigem ordinal-only conservam essa escolha de ABI.

## Ativação pelo INI

```ini
[allstars2010]
HapticPilot=on
HapticEvents=on
HapticLowPercent=100
TurboTriggerKick=off
TriggerFeedback=off
```

As opções de ativação começam desligadas. Com `HapticEvents=off`,
`HapticPilot` converte pedidos normais de vibração pelo transporte háptico.
Os eventos acrescentam pistas procedurais para situações reconhecidas:

| Evento | Retorno no controle |
| --- | --- |
| Narração e Press Start | Pista breve no jogador um. |
| Navegação e seleção individual | Toque curto no slot identificado. |
| Coleta aceita de item | Impacto leve quando o destinatário local é identificado. |
| Derrapagem local | Textura discreta contínua durante a derrapagem reconhecida. |
| Turbo | Impacto curto com pulso opcional nos gatilhos adaptativos. |

Destinatários ambíguos não recebem um efeito presumido. Seleção P2–P4, sensação
da caixa, atribuição de jogador e cobertura da derrapagem seguem em validação.
As pistas usam identificadores nativos e sinais procedurais.

## Opções de gatilhos

`TurboTriggerKick=on` habilita um pulso limitado a aproximadamente 60 ms nos
turbos reconhecidos. O efeito contínuo exige `TriggerFeedback=on`.
`TriggerEffect=pulse|resistance|ramp` escolhe esse efeito.
`LeftTriggerPercent` e `RightTriggerPercent` vão de 0 a 25; zero silencia
aquele lado. Os percentuais ajustam o sinal.
`TriggerPowerReduction` fica limitado a 0–7 no modo ramp.

O efeito contínuo começa na contagem e na corrida reconhecidas.
Estado desconhecido, pausa, perda de foco e leitura vencida liberam os efeitos.
O temporizador independente repete liberações enquanto o processo permanece vivo.
Um encerramento abrupto não garante a confirmação final do hardware.

O [transporte háptico compartilhado](controller-haptics.pt-BR.md) atende
DualSense e Edge diretos. Esta beta aplica os efeitos contextuais de gatilho
adaptativo nesses dois modelos. Outros controles mantêm a vibração disponível
pelo SDL. Comandos e vibração continuam por slot. Recuperação Bluetooth real e multijogador
com modelos diferentes permanecem beta.
