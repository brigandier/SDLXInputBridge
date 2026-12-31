<p align="center">
  <img src="assets/logo.png" width="200" alt="Logotipo SDL Bridge: um controle ligado a três trilhas de circuito">
</p>

# SDL XInput Bridge

**Uma DLL para Windows que liga jogos XInput à API de controles do SDL3.**

[Inglês](../README.md) · [Compatibilidade por jogo](game-compatibility.pt-BR.md) · [Compatibilidade de controles](controllers.pt-BR.md) · [Opções do INI](configuracao.md) · [Guia de compilação](build.md)

## Objetivo

O SDL XInput Bridge permite que jogos de Windows com XInput usem mais modelos
de controle reconhecidos pelo SDL3, dos clássicos aos atuais. O jogo
carrega a ponte como sua DLL XInput. O SDL3 lê o controle, e a ponte devolve
as entradas no formato que o jogo espera.

O projeto considera controles de todas as gerações de PlayStation, Nintendo
e Xbox, incluindo adaptadores compatíveis e relançamentos modernos.
O suporte depende do modelo, do adaptador, do driver no Windows, da conexão e
do mapeamento SDL; fazer parte desse escopo não garante compatibilidade.
Controles antigos podem atender jogos cujos comandos caibam nas entradas disponíveis.

```text
Jogo no Windows  →  DLL XInput  →  SDL3  →  Controle
```

A ideia é usar esses controles direto da pasta do jogo, sem exigir um
remapeador separado ou o Steam Input em jogos compatíveis. Jogos com suporte
limitado a DirectInput também podem receber um perfil quando têm uma rota
XInput utilizável. Recursos como ícones de controle e iluminação contextual
ficam nos perfis dos jogos que precisam deles.

Jogos não listados também podem funcionar com a ponte base, sem perfil. Nesses
casos, o próprio usuário precisa testar: o executável deve carregar a DLL local
e corresponder à arquitetura, à versão do XInput e às funções suportadas.
Um jogo não listado ainda não é uma entrada de compatibilidade verificada.

A ponte permanece focada no suporte a controles. Correções de áudio, vídeo e
tradução pertencem a componentes separados. As integrações existentes são
preservadas até que a separação tenha sido validada. A
[política de arquitetura e escopo](architecture.md), em inglês, define essa regra.
Pacotes de tradução podem usar uma variante específica, mantida e compilada pelo
especialista responsável, fora das releases padrão da ponte.
Uma distribuição organizada de packs por jogo fica como plano futuro.

## Recursos

- **Entrada e multiplayer local** — botões, direcional, analógicos, gatilhos, até quatro controles e reconexão.
- **Vibração e iluminação** — vibração de dois motores, reforço opcional do DualSense e RGB onde o SDL oferece controle.
- **INI opcional** — remapeie botões e gatilhos, ajuste os atalhos e personalize o comportamento por modelo de controle ou perfil de jogo.
- **Atalhos durante o jogo** — capture pela Steam ou salve um PNG local e abra ou feche a sobreposição da Steam com Guide.

Para os recursos específicos de cada jogo, use os links da
[tabela de compatibilidade](game-compatibility.pt-BR.md). Perfis mais complexos
têm páginas próprias de recursos e configuração.

[Team Sonic Racing](profiles/team-sonic-racing.pt-BR.md) usa **XInput 1.3 x64 standard**. O perfil beta filtra entradas duplicadas na própria DLL. Ao atualizar, retire da pasta do jogo apenas o antigo filtro da ponte.

## Compatibilidade de controles

Consulte o [guia de compatibilidade de controles](controllers.pt-BR.md) para as
famílias principais de consoles, drivers, adaptadores, modelos de terceiros e
layouts disponíveis. O guia separa o reconhecimento do dispositivo da adequação
ao jogo e aponta fontes SDL para os requisitos específicos.

## Como começar

1. Descubra a versão do XInput e a arquitetura do seu jogo na [lista de compatibilidade](game-compatibility.pt-BR.md) ou na [referência técnica](compatibility.md).
2. **Use `standard` por padrão.** Abra **Releases** e baixe o ZIP `standard` em **Assets**. Escolha `ordinal-only` somente quando a [lista de compatibilidade](game-compatibility.pt-BR.md) indicar. A DLL padrão já atende chamadas por nome e por ordinal.
3. Dentro do ZIP, encontre a pasta que corresponde à DLL XInput e à arquitetura do jogo. Feche o jogo e coloque essa DLL ao lado do executável que carrega o XInput. Guarde uma cópia se já houver uma DLL com o mesmo nome.
4. Abra o jogo. Para personalizar a ponte, copie o modelo de INI do pacote para a pasta da DLL com o nome `SDLXInputBridge.ini`.

Cada ZIP contém as DLLs do seu modo de exportação, o modelo de INI opcional e os
avisos de licença. O SDL3 é embutido em cada DLL. Para compilar a partir do
código-fonte, consulte o [guia de compilação](build.md).

## Código-fonte e licença

O [núcleo](../src/core) cuida do comportamento compartilhado. Os
[perfis](../src/profiles) oferecem suporte específico para cada jogo. O
[guia de contribuição](../CONTRIBUTING.md) explica como trabalhar
com fork e pull request.

[Licença MIT](../LICENSE) · [Avisos de terceiros](../THIRD_PARTY_NOTICES.md) · [Créditos](../CREDITS.md)
