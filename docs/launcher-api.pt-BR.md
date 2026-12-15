# API de controles para launchers

Esta interface opcional permite ao launcher ler os controles pela SDL XInput
Bridge. O launcher verifica o contrato da interface, sem exigir o hash de uma
compilação específica. Troque a DLL com o launcher e o jogo fechados, mantendo
a arquitetura, versão do XInput e modo de exportação adequados ao jogo.
Uma compilação sem esta interface opcional não fornece navegação no launcher.

A interface acompanha os builds x86 com XInput 1.3 que incluem a integração
dos launchers do Sonic 4, desde a release 1.0.2.

## Funções versionadas

Resolva os nomes com `GetProcAddress`, sem fallback por ordinal:

```c
DWORD WINAPI SDLXInputBridgeGetLauncherAbiVersion(void);
DWORD WINAPI SDLXInputBridgeReadController(void);
```

A consulta retorna `0x00010000`: versão principal 1 na palavra alta e secundária
0 na baixa. Ela não inicializa SDL nem acessa controles. Aceite a versão
principal 1 com qualquer secundária; versões secundárias preservam assinaturas
e relatório. Mudanças incompatíveis exigem outra versão principal. Se a
consulta existir e for incompatível, não tente o leitor legado.

O leitor retorna um inteiro sem sinal de 32 bits:

| Campo | Significado |
| --- | --- |
| Palavra alta | 0: desconectado; 1: Xbox; 2: PlayStation; 3: Nintendo; 4: conectado, família desconhecida |
| Palavra baixa | Botões XInput mantidos pressionados; o analógico esquerdo também gera direções digitais além do limiar de 18000 |

Ele escolhe o primeiro slot conectado da ponte, sem identificar o último
controle utilizado. Não fornece eixos brutos, gatilhos, identidade, horários ou
eventos de pressão. A família depende dos dados de tipo e fabricante do SDL;
dispositivos virtuais podem ocultar a identidade física. O launcher calcula
pressões e repetição, exige entrada neutra ao ativar, respeita o foco e prioriza
a preferência manual dos ícones. A leitura pode inicializar SDL, abrir
dispositivos e ajustar LEDs. Não a execute apenas para verificar compatibilidade.

## Compatibilidade legada

As compilações x86 existentes exportam o nome
`DWORD WINAPI Sonic4ReadController(void)` com o mesmo relatório V1. Essa função
e o contrato de pipe de `Sonic4PadStreamW` permanecem disponíveis.

Sem a consulta de versão, aceite o leitor histórico nomeado somente após
verificar PE32 x86 e os recursos de versão: `ProductName` igual a
`SDL XInput Bridge` e `CompanyName` igual a `MANAWALUA (MWL)`. Consulte as
traduções do recurso, sem fixar uma tabela de idioma. Desconsidere apenas o
NUL terminal. Essa identidade é uma convenção de compatibilidade, sem garantir
autenticidade nem permitir deduzir assinaturas arbitrárias.

Nos dois caminhos, a função deve pertencer a uma seção executável do próprio
módulo carregado. Rejeite encaminhamentos, funções ausentes e interfaces
incompatíveis com diagnóstico claro. Preserve teclado e preferências manuais.
As verificações de executáveis do jogo, recursos e entradas dos patches
continuam independentes e obrigatórias.

## Ciclo de vida e atualizações

Use um único worker de leitura, aproximadamente a cada 25 ms. Pare e aguarde
esse worker antes de iniciar o jogo ou destruir o estado do launcher. Mantenha
o módulo carregado até o processo terminar: não existe função de encerramento
do backend nem suporte a descarregamento durante a execução. Não encerre o
worker à força.

Os ordinais privados 1001/1002 correspondem à consulta e ao leitor versionados.
A release 1.0.2 usa 1003/1004 para os dois exports históricos do Sonic 4.
Os launchers devem resolver as quatro funções pelo nome. Builds de QA anteriores
usavam 101/102 para os auxiliares, em uma faixa usada pelo XInput do Windows.
