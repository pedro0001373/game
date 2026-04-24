# Samurai Siege C++ Edition

Porta nativa do jogo para C++ puro em Windows, sem dependencias externas de engine.

O projeto agora esta 100% nativo em C++.
A antiga camada em HTML/JavaScript foi removida do workspace.

## Estrutura

- `src/GameTypes.h`: tipos base, enums, structs e utilitarios.
- `src/GameApp.h`: interface principal do aplicativo.
- `src/GameData.cpp`: herois, inimigos e estagios.
- `src/GameAppCore.cpp`: janela Win32, loop principal, input e estado macro.
- `src/GameAppGameplay.cpp`: combate, IA, progressao e spawns.
- `src/GameAppRender.cpp`: renderizacao, HUD, menu e telas finais.
- `src/main.cpp`: ponto de entrada `WinMain`.

## O que foi melhorado

- Combate com `stamina`, ataque leve, ataque pesado, dash e parry.
- IA com arqueiros, brutamontes, inimigos rapidos e boss com fases.
- Progressao com `level up` e tres cartas aleatorias por nivel.
- Pickups de vida, stamina e ember para score/xp extra.
- Input mais robusto com foco de janela, clique no menu e clique nas cartas de upgrade.
- Render com sprites em pixel art desenhados no proprio codigo.
- Salva o melhor score em `samurai_siege_save.txt`.
- Estrutura de estados mais limpa para evitar bugs de transicao entre menu, jogo, level up e fim de partida.

## Controles

- `WASD` ou setas: mover
- `Space`: ataque leve
- `E`: ataque pesado
- `Q`: habilidade da classe
- `Shift`: dash
- `F`: parry
- `1`, `2`, `3`: escolher heroi no menu ou upgrade no level up
- `Enter`: iniciar partida ou voltar ao menu

## Build

Na pratica, o script `build_msvc.bat` agora faz autodeteccao:

1. Tenta `cl` se voce estiver em um `Developer Command Prompt for VS`.
2. Se nao encontrar `cl`, tenta `g++` no `PATH`.
3. Se o `PATH` ainda nao estiver atualizado, usa direto a instalacao do WinLibs feita pelo `winget`.

Rode:

```bat
cd cpp_native
build_msvc.bat
```

## Toolchain baixada nesta maquina

Foi instalada a toolchain `WinLibs POSIX UCRT` via:

```bat
winget install --id BrechtSanders.WinLibs.POSIX.UCRT --accept-package-agreements --accept-source-agreements
```

Com isso, o projeto ja foi compilado e o executavel foi validado em smoke test.

O build com `g++` agora usa link estatico para reduzir dependencia de DLLs externas ao abrir o executavel final.
