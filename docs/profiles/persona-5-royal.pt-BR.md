# Persona 5 Royal (Steam)

[Inglês](persona-5-royal.md) · [Lista de compatibilidade](../game-compatibility.pt-BR.md)

## Requisitos e estado

**Perfil beta** para a build Steam **15515071**, `P5R.exe`, Windows x64,
XInput 1.4. Use **standard** com o perfil `persona5-royal` incluído.
As integrações dependentes do executável conferem a estrutura compatível antes
de ativar. Outras builds e sequências de eventos precisam de validação própria.

## Ícones do controle

Selecione **Auto Find** na opção de exibição dos botões do jogo. O perfil usa a
família identificada pela ponte para selecionar os ícones já existentes no
jogo, inclusive na lista de comandos de Gamepad e nos menus.

| Família do controle no SDL | Ícones no jogo |
| --- | --- |
| PS3 ou PS4 | DualShock 4 |
| PS5, incluindo DualSense Edge identificado | DualSense |
| Switch Pro ou Joy-Con | Nintendo Switch |
| Xbox 360, Xbox One ou Xbox Series X\|S | Xbox |

A identificação depende da rota de entrada ativa. O Steam Input pode apresentar
um controle virtual e seu layout precisa continuar configurado corretamente.
O perfil não acrescenta entradas ausentes no controle nem garante identificar
a família física quando essa informação não está disponível.

## RGB dinâmico

Os efeitos abaixo estão implementados no perfil beta para o **jogador 1** e
exigem controle de RGB disponível no SDL, incluindo conexões compatíveis de
DualShock 4 e DualSense. A cobertura dos eventos continua beta: implementar um
efeito não significa validar todos os encontros ou conexões de controle.

### Batalha

| Evento | Efeito na iluminação |
| --- | --- |
| Turno de comando de um personagem | Pulsação lenta na cor do personagem atual. |
| Intervalo entre comandos identificados | Volta ao vermelho base quando nenhum efeito prioritário está ativo. |
| Baton Pass | Transição entre as cores dos personagens de origem e destino. |
| Eventos Showtime compatíveis | Alterna brevemente as cores dos dois participantes. |
| Hold Up | Branco suave enquanto aguarda uma escolha. |
| Impacto do All-Out Attack | Sinal branco no impacto observado. |
| Vitória | Sinal dourado. |
| Apoio da Futaba | Sinal verde. |
| Acerto em fraqueza | Sinal na cor do elemento para os acertos reconhecidos. |
| Início de batalha | Vermelho-alaranjado na emboscada do grupo; âmbar quando o grupo é surpreendido. |

| Personagem | Cor do turno |
| --- | --- |
| Joker | Vermelho |
| Ryuji | Amarelo |
| Morgana | Azul |
| Ann | Rosa |
| Yusuke | Ciano |
| Makoto | Branco |
| Haru | Roxo |
| Akechi | Cinza |
| Violet | Azul-violeta |

### Exploração

| Situação | Efeito na iluminação |
| --- | --- |
| Áreas do cotidiano | Cores por estação: rosa na primavera, amarelo no verão, laranja no outono e azul no inverno. |
| Segurança do palácio abaixo de 40% | Amarelo. |
| Segurança do palácio de 40% a 69% | Laranja. |
| Segurança do palácio a partir de 70% | Piscadas alternadas em vermelho e azul. |
| Mementos | Roxo como base. |
| Ceifador detectado por perto no Mementos | Pulsação em vermelho-escuro. |
| Sala de Veludo | Azul, mudando para vermelho enquanto o alarme de fusão está ativo. |
| Notificação de alarme de fusão detectada fora da Sala de Veludo | Sinal laranja breve; pulsação roxa no Mementos enquanto a notificação é detectada. |

Efeitos temporários têm prioridade sobre as cores de turno ou exploração.
Quando não consegue identificar um estado compatível, o leitor usa o vermelho
base em vez de presumir um evento do jogo.

## Vibração e configuração

O perfil oferece ajuste de intensidade dos dois motores para o DualSense
primário, incluindo informações de identidade Steam compatíveis. As opções
gerais da build e do INI podem substituir esse ajuste. Trata-se de vibração
convencional; o perfil não implementa efeitos de gatilhos adaptativos.

Mantenha `Player1LED=auto` para permitir o RGB dinâmico. Uma cor fixa ou `off`
no INI tem prioridade sobre o perfil. Veja o [guia do INI](../configuracao.md)
para configurações por modelo e seções `[persona5-royal]`.

Para compilar, use `.\Build.ps1 -Architecture x64 -Profile persona5-royal`.
O perfil público de controles é separado de qualquer pacote de tradução ou
build conjunta privada. Veja a [política de escopo](../architecture.md), em inglês.
