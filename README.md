# Ben 10: Omniverse — Native PC, Linux / Steam Deck & Android Port

[![Latest Release](https://img.shields.io/github/v/release/Data-Storage-Cloud-Dev/Ben-10-Omniverse-NATIVE-PC-PORT?label=Release&color=22c55e)](https://github.com/Data-Storage-Cloud-Dev/Ben-10-Omniverse-NATIVE-PC-PORT/releases/latest)
[![Build Status](https://img.shields.io/github/actions/workflow/status/Data-Storage-Cloud-Dev/Ben-10-Omniverse-NATIVE-PC-PORT/build.yml?branch=main&label=Multi-Platform%20Build)](https://github.com/Data-Storage-Cloud-Dev/Ben-10-Omniverse-NATIVE-PC-PORT/actions/workflows/build.yml)
[![Platforms](https://img.shields.io/badge/Platforms-Windows%20x64%20%7C%20Linux%20%2F%20Steam%20Deck%20%7C%20Android%20ARM64-0ea5e9)](#instalacao-rapida)
[![ReXGlue SDK](https://img.shields.io/badge/ReXGlue%20SDK-0.16.1-16a34a)](https://github.com/rexglue/rexglue-sdk)

Port nativo multiplataforma (**Windows x64**, **Linux x64 / Steam Deck** e **Android ARM64**) do jogo de Xbox 360 **Ben 10: Omniverse** (*Title ID `44500802`*, Monkey Bar Games), construído por meio de **recompilação estática PowerPC → C++** com o **[ReXGlue SDK 0.16.1](https://github.com/rexglue/rexglue-sdk)**.

> **Status da Última Build (`v1.0.5`):** Esta versão foi **compilada e validada automaticamente no GitHub Actions**, mas **ainda não foi testada manualmente em gameplay pelo mantenedor**. Caso encontre qualquer problema ao testar, use o botão **Copiar Resumo de Diagnóstico** no Launcher e abra uma Issue com o `logs/latest.log`.

> **Aviso Legal / Disclaimer:** Este repositório **NÃO contém** nenhuma ISO, `default.xex`, vídeos, áudio, texturas, modelos ou qualquer arquivo protegido por direitos autorais da Cartoon Network, D3Publisher, Monkey Bar Games ou Microsoft. Você **precisa fornecer os arquivos extraídos da sua própria cópia legal** do jogo de Xbox 360 na pasta `extracted/`.

---

## Orientações para como obter arquivos para jogar

- Guia de orientação para extrair e organizar os arquivos da pasta `extracted/`: **[Data-Storage-Cloud-Dev/XBOX360-PORT-FILES](https://github.com/Data-Storage-Cloud-Dev/XBOX360-PORT-FILES)**

---

## Funcionalidades (Mods) Disponíveis (`v1.0.5`)

- **Correções da `v1.0.5`:**
  - **Correção crítica dos modelos corrompidos (cores personalizadas):** recolorização GPU agora exige texturas `stacked == 0`, `dimension == 1`, potência de 2 (`32..1024`), usa apenas o tamanho exato não-padded do mip 0 (sem invadir *vertex buffers* vizinhos na RAM física).
  - **Swapper de `$CHAR_*` mais claro & remoção do swap Young/Teen instável:** rótulos claros (`Jogar como` / `Substituir`) com prévia, botão de limpeza para `mods/ov_skin_swap_young_teen/` e metadados `VERSIONINFO` / manifest `asInvoker` no `OmniverseLauncher.exe`.

- **Correções da `v1.0.4` (Android & Linux):**
  - **Caminho externo do Android (`XDG_DATA_HOME`):** `GetExecutableDir()` agora usa `XDG_DATA_HOME` / `XDG_CONFIG_HOME` (`/sdcard/Android/data/<package>/files`) em vez de `/proc/self/exe` (`/system/bin`), corrigindo o fechamento em ~1s no Android (`extracted/`, `saves/`, `config.json` e `logs/latest.log` agora são encontrados corretamente).
  - **Vulkan padrão no Android e Linux:** `gpu_driver` agora assume `"vulkan"` automaticamente fora do Windows (em vez de `"d3d12"`).

- **Correções da `v1.0.3`:**
  - **Recolorização GPU corrigida (PM4 Type-0 + Type-3):** o scanner do ring buffer agora captura escritas diretas PM4 Type-0 emitidas pelo `SetTexture` inlined do Omniverse (`0x4800..0x48BF`), trata texturas Xenos macro-tiled e mipmaps (`dw4`/`dw5`), corrige o offset físico `0xE0000000` (`+0x1000`) e amplia a faixa de azul/índigo do Rook.
  - **Swap seguro com correção de GUID BE64 (`0x28`):** troca Young↔Teen limitada aos 6 pares `$SKIN_*` compatíveis, novo **Swap Jogável entre `$CHAR_*`** (14 templates) e substituição do antigo mod de chefe Malware (sem `PlayerInput`, que travava o jogador) pelo **Preset Malware (Jogável - Cores)**, que também remove qualquer `mods/ov_boss_malware/` antigo.

- **Customizador de Cores em Tempo Real na GPU (0 MB extras em disco):** interceptação direta dos pacotes PM4 da GPU Xenos (`SET_CONSTANT` / `SET_CONSTANT2` + `Present`) recolorindo texturas DXT1/3/5 em RAM física, com 8 presets prontos (*Original, Albedo, Ben 23, Bad Ben, Nega Ben, Ben 10.000, Eon, Dourado*), seletores RGB para **Omnitrix/HUD/Energia**, **Roupa/Aliens** e **Armadura do Rook**, modo *Foco Neon* e **Presets Compartilháveis (`.json`)** em `mods/color_presets/`.
- **Geradores de Mods Locais Vicious Engine 2 (no Launcher, 1 clique):**
  - **Troca de Skins Young Ben ↔ Teen Ben:** jogue as fases do passado com o Ben adolescente ou do presente com o Ben criança.
  - **Arctiguana Desbloqueado (Debug/All-Maps):** libera o Arctiguana e variantes em mapas adicionais via repacker LZF local em `mods/`.
  - **Boss Swap:** troque chefes/encontros entre mapas de forma não-destrutiva.
  - **Editor de Legendas `.loc` → CSV:** exporte textos do jogo para CSV (traduções/memes) e reempacote como mod.
- **Menu Rápido In-Game (`F2`):** alterne filtros visuais, cronômetro de speedrun e pop-ups de conquistas sem sair do jogo *(100% livre de conflito com `F3`/`F4`/`F7` do ReXGlue)*.
- **Filtros Visuais em Tempo Real (`F2`):** *Original*, *Noir (Cinematográfico 2.35:1)*, *Retro Sépia (CRT)*, *Alto Contraste* e *Omnitrix Night Vision*.
- **Preset Turbo 60 FPS & Controle de FPS:** seletor de limite de FPS (`Auto / 30 / 60 / 120`) + preset **Turbo 60 FPS (Vulkan + 1x + Log Normal)** otimizado para GPUs de 4 GB.
- **Modo Foto (`F9`), Cronômetro Speedrun RTA (`F6`) & Pop-ups de Conquistas:** grade 3×3 (`G`), ocultar painel (`H`), captura de screenshots PNG em `saves/screenshots/` (`P` / `F12`) e cronômetro ao vivo.
- **Gerenciador de Mods Não-Destrutivo (`mods/`):** ative, desative, reordene prioridade e crie templates (`mod.json`) sem alterar `extracted/`.
- **Dev Kit Vicious Engine 2:** índice de assets `.et` / `.map` / `.rcfg`, catálogo de áudio/músicas, **Descompressor & Repacker LZF 32 KB (`EntityTemplates` / `.map` / `.loc`)** integrado ao Launcher e documentação técnica completa em [docs/TECHNICAL_AUDIT.md](docs/TECHNICAL_AUDIT.md) + [tools/inspect_assets.py](tools/inspect_assets.py).
- **Qualidade de Vida & Comunidade:** Pular Logos Iniciais (`skip_intro`), Overlay de Métricas (`F10`), Discord Rich Presence, Perfis de Save (`saves_profiles/`) + Backup `.zip`, Auto-Updater, Multi-idioma (`PT-BR` / `EN` / `ES`), Launcher nativo no Linux/Steam Deck e Controles Touch + seletor SAF no Android.

---

## Atalhos In-Game

| Tecla | Função |
|---|---|
| **`F2`** | Abrir / fechar o **Menu Rápido de Mods** (filtros visuais, speedrun, toasts) |
| **`F6`** | Ligar / desligar **Cronômetro Speedrun RTA** |
| **`F9`** | Ativar / sair do **Modo Foto** (`G` Grade · `H` Ocultar painel · `P`/`F12` Capturar PNG) |
| **`F10`** | Alternar **Overlay de Métricas** (FPS, Frametime, GPU e RAM) |

---

## Multiplataforma & Launcher (`OmniverseLauncher`)

- **Windows x64 (Direct3D 12 & Vulkan):** executável nativo compilado com Clang/LLVM (`omniverse_recomp.exe`), GPU dedicada automática (`NvOptimusEnablement`, `AmdPowerXpressRequestHighPerformance` + seleção DXGI por maior VRAM), escalonamento interno (`1x`–`4x`) e `fast_gpu_mode`.
- **Linux x64 / Steam Deck:** pacote `.tar.gz` com **Launcher gráfico nativo** (`OmniverseLauncher` em Dear ImGui + SDL2/OpenGL) e backend Vulkan.
- **Android ARM64 (Experimental):** APK com patch de compatibilidade Vulkan para GPUs móveis sem `vertexPipelineStoresAndAtomics`, **Controles Touch Virtuais** (`[PAD]`) e **seletor nativo de pasta (Android SAF)**.
- **Launcher completo:** Auto-Updater integrado, multi-idioma (`PT-BR` / `EN` / `ES`), Perfis de Save + Backup `.zip`, remapeamento Teclado/Mouse + `gamecontrollerdb.txt` e Diagnóstico com logs rotativos (`logs/latest.log`).

---

## Instalação Rápida

### Windows x64
1. Baixe `omniverse_recomp-v1.0.2-windows-x64.zip` na aba **[Releases](https://github.com/Data-Storage-Cloud-Dev/Ben-10-Omniverse-NATIVE-PC-PORT/releases/latest)** e extraia em uma pasta.
2. Copie os arquivos extraídos da sua própria ISO de Xbox 360 para `extracted/` (deve conter `extracted/default.xex`).
3. Abra **`OmniverseLauncher.exe`**, confirme `[OK] default.xex encontrado` e clique em **JOGAR**.

### Linux x64 / Steam Deck
1. Baixe `omniverse_recomp-v1.0.2-linux-x64.tar.gz` nas **[Releases](https://github.com/Data-Storage-Cloud-Dev/Ben-10-Omniverse-NATIVE-PC-PORT/releases/latest)** e extraia.
2. Coloque os arquivos extraídos em `./extracted/` (contendo `default.xex`).
3. Execute `./OmniverseLauncher` (interface gráfica) ou `./launch.sh` (direto no jogo).

### Android ARM64 (Experimental)
1. Instale `omniverse_recomp-v1.0.2-android-arm64.apk` das **[Releases](https://github.com/Data-Storage-Cloud-Dev/Ben-10-Omniverse-NATIVE-PC-PORT/releases/latest)**.
2. Ao abrir pela primeira vez, use o botão **Select Folder (SAF)** para importar sua pasta `extracted/` (ou copie manualmente para `/sdcard/Android/data/dev.ben10recomp.omniverse/files/extracted/`).
3. Use um controle Bluetooth/USB-C ou os controles touch virtuais (`[PAD]` no canto superior direito).

---

## Outros Ports da Coleção Ben 10 (Xbox 360 → PC / Linux / Android)

- **[Ben 10: Alien Force – Vilgax Attacks](https://github.com/Data-Storage-Cloud-Dev/Ben-10-AF-VA)**
- **[Ben 10 Ultimate Alien: Cosmic Destruction](https://github.com/Data-Storage-Cloud-Dev/Ben-10-Ultimate-Alien-Cosmic-Destruction-NATIVE-PC-PORT)**
- **[Guia de Arquivos (`XBOX360-PORT-FILES`)](https://github.com/Data-Storage-Cloud-Dev/XBOX360-PORT-FILES)**

---

## Créditos

- **[ReXGlue SDK](https://github.com/rexglue/rexglue-sdk)** — Toolkit e runtime de recompilação estática para Xbox 360.
- **[Project Xenia](https://github.com/xenia-project/xenia)** & **[XenonRecomp](https://github.com/hedge-dev/XenonRecomp)** — Pesquisa de GPU Xenos e recompilação estática.
- **[Dear ImGui](https://github.com/ocornut/imgui)** & **[SDL_GameControllerDB](https://github.com/mdqinc/SDL_GameControllerDB)** — Interface dos Launchers e mapeamento de controles.
- **Ben 10: Omniverse** é propriedade intelectual de Cartoon Network / D3Publisher / Monkey Bar Games. Projeto independente sem fins lucrativos para preservação técnica.
