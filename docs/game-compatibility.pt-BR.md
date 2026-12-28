# Compatibilidade por jogo

[Inglês](game-compatibility.md)

Use **standard por padrão**. Escolha **ordinal-only** nos casos indicados na
tabela, junto da versão do XInput e da arquitetura do executável.
A standard atende chamadas por nome e por ordinal. Veja a
[referência técnica](compatibility.md#standard-and-ordinal-only-exports), em inglês.

Jogos não listados podem funcionar com a ponte base sem perfil, mas precisam
ser testados pelo próprio usuário. Um perfil acrescenta recursos de controle
específicos; não é obrigatório para a entrada e a vibração básicas. Integrações
beta podem ter cobertura limitada de eventos ou builds.

As observações mostram os recursos específicos acrescentados a cada jogo.
Atalhos compartilhados, vibração comum e cores fixas ficam no
[guia do INI](configuracao.md). Integrações mais detalhadas têm uma página própria.

| Jogo | XInput | Arquitetura | Exportação | Perfil | Observações |
| --- | --- | --- | --- | --- | --- |
| A Way Out (Steam) | 1.3 | x64 | ordinal-only | Sim | Ícones e desenhos de PlayStation, inclusive no cooperativo local com controles diferentes. [Recursos e configuração](profiles/a-way-out.pt-BR.md). |
| Disney/Pixar Toy Story 3 Complete Edition | 1.4 | x64 | standard | Não | |
| Middle-earth: Shadow of Mordor | 9.1.0 | x64 | standard | Não | |
| Onimusha: Warlords (Steam) | 9.1.0 | x64 | standard | Beta | O RGB do jogador 1 acompanha a saúde na build 17777991; requer RGB disponível no SDL. |
| Persona 5 Royal (Steam) | 1.4 | x64 | standard | Beta | Auto Find pela família do controle e RGB dinâmico em batalha e exploração. [Recursos e configuração](profiles/persona-5-royal.pt-BR.md). |
| Resident Evil 0 (Steam) | 1.3 | x86 | standard | Sim | O RGB do jogador 1 acompanha a saúde e o envenenamento do personagem ativo na build 17178773. Requer RGB disponível no SDL, incluindo conexões compatíveis de DualShock 4 e DualSense. |
| Sonic & All-Stars Racing Transformed | 1.3 | x86 | ordinal-only | Sim | Direciona controles Sony e Nintendo compatíveis para a ponte XInput. |
| Sonic & SEGA All-Stars Racing (2010) | 1.3 | x86 | standard | Beta optativa | A release tem suporte base e RGB. O código-fonte inclui háptica e gatilhos contextuais beta. [Recursos e uso](profiles/sonic-all-stars-racing.pt-BR.md). |
| Team Sonic Racing (Steam) | 1.3 | x64 | standard | Beta (código-fonte) | Recuperação de slots SDL para entrada e vibração, com componente opcional de seleção DirectInput. [Recursos e uso](profiles/team-sonic-racing.pt-BR.md). |
| Sonic the Hedgehog 4 Episode I | 1.3 | x86 | standard | Sim | Entrada e identificação da família do controle no launcher modificado. [API do launcher](launcher-api.pt-BR.md). |
| Sonic the Hedgehog 4 Episode II | 1.3 | x86 | standard | Sim | Entrada e identificação da família do controle no launcher modificado. [API do launcher](launcher-api.pt-BR.md). |

## Disponibilidade nas releases

A release pública é a **1.0.2**. As DLLs x86 XInput 1.3 incluem os leitores
dos launchers modificados do Sonic 4. Quando um pacote de tradução ou launcher
exigir uma DLL específica, siga as instruções desse pacote.

## Compilação dos perfis

Os perfis compatíveis são incluídos conforme a arquitetura e a versão do XInput.
Para compilar, veja o [guia de compilação](build.md#profiles-by-architecture-and-xinput-version),
em inglês. O atalho do perfil seleciona o alvo correspondente; por exemplo,
`.\Build.ps1 -Profile resident-evil-0` ou `-Profile onimusha-warlords`.
No Resident Evil 0, a saúde usa verde, amarelo, laranja e vermelho; o veneno usa roxo.
