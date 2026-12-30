# Háptica experimental para controles

[English](controller-haptics.md) · [Configuração INI](../configuracao.md)

Esta opção de código-fonte converte pedidos dos motores XInput em sinais
procedurais para os atuadores do DualSense e Edge compatíveis. Compile com
`-DXINPUT_BRIDGE_HAPTICS=ON`; o padrão é OFF. A versão 1.0.3 inclui essa opção nos dois pacotes.

No Team Sonic Racing, desde a 1.0.5, a háptica vem ligada para DualSense e Edge diretos compatíveis. Use `HapticFeedback=off` em `[team-sonic-racing]` para desligar.

Para ativar em geral, use o INI opcional:

```ini
[general]
HapticFeedback=on
HapticLowPercent=100
```

A seção do perfil de um jogo pode sobrescrever essas duas opções.
`HapticFeedback` aceita `on|off` ou `1|0`. `HapticLowPercent` vai de 0 a 120
e ajusta o componente de frequência mais baixa. `RumblePercent` escala primeiro
o pedido dos motores do jogo; zero desliga a saída daquele jogador.

A rota USB exige uma saída de quatro canais do próprio controle, identificada
pelo mesmo contêiner de dispositivo. Os dois canais do alto-falante ficam
silenciosos. A rota Bluetooth envia relatórios hápticos ao caminho HID
correspondente. Ambas exigem um dispositivo Sony direto identificado.
Adaptadores e controles virtuais precisam de validação própria.

A ponte usa rumble SDL quando a rota háptica compatível fica indisponível.
Cada slot possui seu trabalhador e a desconexão libera aquela geração.
A saída depende de foco no jogo, propriedade ativa e leitura recente.
O trabalhador Bluetooth limita as tentativas após falhas transitórias.
Os trabalhadores e hooks mantêm o módulo carregado durante o processo;
descarregamento a quente não é suportado.

Os sinais partem das forças pedidas pelo jogo. Um perfil pode acrescentar pistas
contextuais. Só as forças XInput não permitem identificar corrida, pausa,
colisão ou item. Veja os efeitos beta no
[perfil do All-Stars 2010](sonic-all-stars-racing.pt-BR.md).

USB, dongle e Bluetooth dependem das interfaces HID e de áudio disponíveis.
Reconexão, multijogador e sensação dos efeitos simultâneos continuam em validação beta.
