# Ben 10: Omniverse (Native PC Port — Xbox 360 Static Recompilation)

[![Build Status](https://github.com/Data-Storage-Cloud-Dev/Ben-10-Omniverse-NATIVE-PC-PORT/actions/workflows/build.yml/badge.svg)](https://github.com/Data-Storage-Cloud-Dev/Ben-10-Omniverse-NATIVE-PC-PORT/actions/workflows/build.yml)
[![Latest Release](https://img.shields.io/github/v/release/Data-Storage-Cloud-Dev/Ben-10-Omniverse-NATIVE-PC-PORT?include_prereleases&label=Download%20Release&color=22c55e)](https://github.com/Data-Storage-Cloud-Dev/Ben-10-Omniverse-NATIVE-PC-PORT/releases)
![Platform](https://img.shields.io/badge/Platform-Windows%20x64-0078D6?logo=windows&logoColor=white)
![Graphics](https://img.shields.io/badge/Graphics-Direct3D%2012%20%7C%20Vulkan-10b981)
![SDK](https://img.shields.io/badge/Powered%20by-ReXGlue%20SDK%200.16.1-16a34a)

Port nativo para **Windows (x64)** do jogo de Xbox 360 **Ben 10: Omniverse** (Title ID `44500802`), criado por meio de **recompilação estática PowerPC → C++23** utilizando o **[ReXGlue SDK](https://github.com/rexglue/rexglue-sdk)**.

> **English summary:** Native Windows x64 static recompilation (*Ben 10 Omniverse PC Port / Xbox 360 Static Recompilation*) powered by ReXGlue. Includes a native Direct3D 11 launcher (`OmniverseLauncher.exe`), automatic dedicated GPU prioritization, internal 3D resolution scaling up to 4K, customizable keyboard/mouse & gamepad controls (`gamecontrollerdb.txt` bundled), non-destructive VFS mod loader, real-time performance overlay (`F10`), save backup, intro logo skip, and structured crash diagnostics. **No copyrighted game files are included.**

---

## Principais Funcionalidades

- **Execução Nativa x64 (Sem Emulação JIT):** Código PowerPC recompilado estaticamente para C++23 nativo rodando em **Direct3D 12** (padrão no Windows) ou **Vulkan**.
- **Launcher Gráfico Nativo (`OmniverseLauncher.exe`):** Interface leve em C++23 + Win32 + Direct3D 11 + Dear ImGui (tema escuro Omniverse, sem dependência de .NET), com detecção automática de `default.xex` e monitoramento de crashes.
- **GPU Dedicada Automática:** Exports NVIDIA Optimus / AMD PowerXpress + enumeração DXGI ordenada pela maior VRAM dedicada + seletor manual de GPU no Launcher para notebooks híbridos.
- **Presets Rápidos e Escalonamento até 4K:** **Original (720p)**, **Recomendado (1080p + 2x)** e **Ultra (4K + 3x)**, modo Janela / Sem Bordas / Tela Cheia Exclusiva, VSync e opção para destravar FPS.
- **Pular Intros (`skip_intro`):** Pula de forma não-destrutiva apenas os vídeos de logos iniciais (`Movies/CNi_logo.wmv`, `D3P_logo.wmv`, `dolby_logo.wmv`, `MBG_logo.wmv`, `NBG_logo.wmv`, `ve_logo.wmv`), preservando todas as cutscenes em `Cinematics/`.
- **Overlay de Métricas em Tempo Real (`F10`):** Exibe **FPS**, **Frametime (ms)**, **GPU em uso** e **Uso de RAM** no canto superior esquerdo ou direito.
- **Sistema de Mods Não-Destrutivo (`mods/`):** Carrega sobreposições VFS em ordem de prioridade antes de `./extracted/`, com suporte a `mod.json`, reordenação visual e gerador de template no Launcher.
- **Controles Configuráveis + `gamecontrollerdb.txt`:** Controles Xbox/PlayStation/USB via SDL3 + XInput com base `SDL_GameControllerDB` incluída na Release, além de remapeamento interativo completo de Teclado & Mouse.
- **Backup de Saves em 1 Clique:** Compacta `saves/` em `saves_backup/save_YYYYMMDD_HHMMSS.zip`.
- **Logs Rotativos e Diagnóstico de Crash:** Grava `./logs/latest.log` mantendo histórico dos últimos 5 arquivos `log_YYYYMMDD_HHMMSS.log`, cabeçalho completo de hardware e tradução de endereços PowerPC (`sub_XXXXXXXX`).

---

## Guia Rápido de Instalação

> **Importante:** Este repositório **não contém** arquivos do jogo original. Você deve extrair os arquivos da sua própria cópia legal (ISO de Xbox 360) de *Ben 10: Omniverse*.

1. **Baixe a Release mais recente** na aba **[Releases](https://github.com/Data-Storage-Cloud-Dev/Ben-10-Omniverse-NATIVE-PC-PORT/releases)** (`omniverse_recomp-win-amd64-release.zip`) e extraia em uma pasta de sua preferência.
2. **Extraia sua cópia legal da ISO do Xbox 360** (ex.: `rexglue vfs dump <sua_iso.iso> extracted` ou `extract-xiso`) e coloque o conteúdo em `extracted/`:
   ```text
   omniverse_recomp-win-amd64-release/
   ├── OmniverseLauncher.exe
   ├── omniverse_recomp.exe
   ├── config.json
   ├── gamecontrollerdb.txt
   ├── extracted/
   │   ├── default.xex       <-- obrigatório
   │   ├── Cinematics/
   │   ├── Configurations/
   │   ├── Maps/
   │   ├── Movies/
   │   ├── Sounds/
   │   └── ...
   ├── mods/
   ├── saves/
   └── logs/
   ```
3. **Execute `OmniverseLauncher.exe`:**
   - Confirme o selo verde **`[OK] default.xex encontrado`**.
   - Selecione seu preset gráfico, ajuste controles ou mods se desejar e clique em **JOGAR**.

---

## Atalhos Durante o Jogo

| Tecla | Função |
|---|---|
| `F10` | Alternar Overlay de Métricas (FPS, Frametime, GPU, RAM) |
| `F3` | Overlay de Debug do ReXGlue |
| `F4` | Overlay de Configurações em Tempo Real |
| `F7` | Overlay de Conquistas (Achievements) |
| `` ` `` (Backtick) | Console de Logs / Comandos |

---

## Sistema de Mods (`mods/`)

1. Abra a aba **Mods** no `OmniverseLauncher.exe` e clique em **Criar Template de Mod**.
2. Espelhe dentro de `./mods/<seu_mod>/` o caminho relativo dos arquivos de `extracted/` (ex.: `Configurations/...`, `Maps/...`, `Sounds/...`).
3. Edite o `mod.json` opcional (`name`, `author`, `version`, `description`) e ajuste a prioridade na aba **Mods**. Os arquivos originais em `extracted/` nunca são alterados.

---

## Créditos

- **[ReXGlue SDK](https://github.com/rexglue/rexglue-sdk)** — Toolkit e runtime de recompilação estática PowerPC/Xenos.
- **[Project Xenia](https://github.com/xenia-project/xenia)** — Fundação da emulação de kernel, XAM, GPU Xenos e áudio XMA do Xbox 360.
- **[XenonRecomp](https://github.com/hedge-dev/XenonRecomp)** — Pioneirismo na arquitetura moderna de recompilação estática de Xbox 360.
- **[Dear ImGui](https://github.com/ocornut/imgui)** e **[SDL_GameControllerDB](https://github.com/mdqinc/SDL_GameControllerDB)** — Interface do Launcher/Overlay e base comunitária de controles.

---

## Aviso Legal (Disclaimer)

Projeto independente, sem fins lucrativos, desenvolvido exclusivamente para fins **educacionais, de pesquisa técnica e preservação de software**.

- **Nenhum arquivo protegido por direitos autorais** (ISOs, `default.xex`, texturas, modelos, áudio, vídeos ou scripts) da **Cartoon Network**, **Warner Bros. Discovery**, **D3Publisher**, **Monkey Bar Games**, **Vicious Cycle** ou **Microsoft / Xbox** está incluído neste repositório ou em suas Releases.
- O usuário deve fornecer os arquivos extraídos de sua própria cópia legal original do jogo.
- Todas as marcas registradas pertencem aos seus respectivos proprietários. Este projeto não promove pirataria.
