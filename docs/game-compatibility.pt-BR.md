# Compatibilidade por jogo

[Inglês](game-compatibility.md)

Escolha a versão do XInput e a arquitetura do executável indicadas abaixo. As
observações descrevem os recursos dos perfis e as cores padrão. Veja o [guia de compilação](build.md)
e as [opções do INI](configuracao.md).

| Jogo | XInput | Arquitetura | Perfil | Observações |
| --- | --- | --- | --- | --- |
| A Way Out | 1.3 | x64 | Sim | Desenhos e símbolos de PlayStation. Os menus compartilhados seguem o jogador 1, e cada jogador vê os símbolos do próprio controle no cooperativo local. Requer a DLL por ordinal e a build Steam 13095794. |
| Disney/Pixar Toy Story 3 Complete Edition | 1.4 | x64 | Não | |
| Middle-earth: Shadow of Mordor | 9.1.0 | x64 | Não | |
| Onimusha: Warlords | 9.1.0 | x64 | Beta | O RGB do primeiro controle acompanha a saúde na build Steam 17777991. |
| Persona 5 Royal | 1.4 | x64 | Beta | O Auto Find seleciona ícones pela família do controle, inclusive nas configurações de Gamepad. Na build Steam 15515071, o RGB do primeiro controle reage a eventos de batalha e exploração. |
| Resident Evil 0 | 1.3 | x86 | Sim | O RGB do primeiro controle acompanha a saúde e o envenenamento do personagem ativo na build Steam 17178773, inclusive DualShock 4 e DualSense quando o SDL expõe o RGB. |
| Sonic & All-Stars Racing Transformed | 1.3 | x86 | Sim | Direciona controles Sony e Nintendo compatíveis para a ponte e usa o ciano padrão dos Sonics. Requer a DLL por ordinal. |
| Sonic & SEGA All-Stars Racing | 1.3 | x86 | Não | Ciano padrão dos Sonics. |
| Sonic the Hedgehog 4 Episode I | 1.3 | x86 | Não | Ciano padrão dos Sonics. |
| Sonic the Hedgehog 4 Episode II | 1.3 | x86 | Não | Ciano padrão dos Sonics. |

## Iluminação nos Sonics

O primeiro controle com RGB fica ciano por padrão. O DualSense usa ciano em
todos os slots e indica o jogador pelos LEDs separados. O DualShock 4 mantém
as cores padrão de jogador a partir do segundo slot. O INI pode definir outra
cor em qualquer slot cujo RGB esteja acessível pelo SDL.

## Configuração por perfil

- **A Way Out.** Use `.\Build.ps1 -Profile a-way-out`.
- **Onimusha: Warlords.** Use `.\Build.ps1 -Profile onimusha-warlords`. O LED de saúde requer um controle com RGB disponível no SDL.
- **Persona 5 Royal.** Use `.\Build.ps1 -Profile persona5-royal` e selecione Auto Find na opção de exibição dos botões do jogo.
- **Resident Evil 0.** Use `.\Build.ps1 -Profile resident-evil-0`. A barra indica a saúde em verde, amarelo, laranja e vermelho. Roxo indica envenenamento.
- **Sonic & All-Stars Racing Transformed.** Use `.\Build.ps1 -Profile transformed`.
