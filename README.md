# Ben 10: Omniverse — Native PC, Linux / Steam Deck & Android Port

[![Latest Release](https://img.shields.io/github/v/release/Data-Storage-Cloud-Dev/Ben-10-Omniverse-NATIVE-PC-PORT?label=Release&color=22c55e)](https://github.com/Data-Storage-Cloud-Dev/Ben-10-Omniverse-NATIVE-PC-PORT/releases/latest)
[![Build Status](https://img.shields.io/github/actions/workflow/status/Data-Storage-Cloud-Dev/Ben-10-Omniverse-NATIVE-PC-PORT/build.yml?branch=main&label=Multi-Platform%20Build)](https://github.com/Data-Storage-Cloud-Dev/Ben-10-Omniverse-NATIVE-PC-PORT/actions/workflows/build.yml)
[![Platforms](https://img.shields.io/badge/Platforms-Windows%20x64%20%7C%20Linux%20%2F%20Steam%20Deck%20%7C%20Android%20ARM64-0ea5e9)](#instalacao-rapida)
[![ReXGlue SDK](https://img.shields.io/badge/ReXGlue%20SDK-0.16.1-16a34a)](https://github.com/rexglue/rexglue-sdk)

Port nativo multiplataforma (**Windows x64**, **Linux x64 / Steam Deck** e **Android ARM64**) do jogo de Xbox 360 **Ben 10: Omniverse** (*Title ID `44500802`*, Monkey Bar Games), construído por meio de **recompilação estática PowerPC → C++** com o **[ReXGlue SDK 0.16.1](https://github.com/rexglue/rexglue-sdk)**.

> **Aviso Legal / Disclaimer:** Este repositório **NÃO contém** nenhuma ISO, `default.xex`, vídeos, áudio, texturas, modelos ou qualquer arquivo protegido por direitos autorais da Cartoon Network, D3Publisher, Monkey Bar Games ou Microsoft. Você **precisa fornecer os arquivos extraídos da sua própria cópia legal** do jogo de Xbox 360 na pasta `extracted/`.

---

## Orientações para como obter arquivos para jogar

- Guia de orientação para extrair e organizar os arquivos da pasta `extracted/`: [Data-Storage-Cloud-Dev/XBOX360-PORT-FILES](https://github.com/Data-Storage-Cloud-Dev/XBOX360-PORT-FILES)

## Funcionalidades (Mods) Disponíveis

- **Customizador de Cores em Tempo Real na GPU (0 MB extras em disco):** 8 presets prontos (*Original, Albedo, Ben 23, Bad Ben, Nega Ben, Ben 10.000, Eon, Dourado*), seletores RGB para **Omnitrix/HUD/Energia** e **Roupa/Aliens**, modo *Foco Neon* e **Presets Compartilháveis (`.json`)** em `mods/color_presets/`.
- **Preset Turbo 60 FPS & Controle de FPS:** seletor de limite de FPS (`Auto / 30 / 60 / 120`) + preset **Turbo 60 FPS (Vulkan + 1x + Log Normal)** otimizado para GPUs de 4 GB.
- **Modo Foto (`F9`):** grade 3×3 (`G`), ocultar painel (`H`) e captura de screenshots PNG em `saves/screenshots/` (`P` / `F12`).
- **Gerenciador de Mods Não-Destrutivo (`mods/`):** ative, desative, reordene prioridade e crie templates (`mod.json`) sem alterar `extracted/`.
- **Dev Kit Vicious Engine 2:** índice de assets `.et` / `.map` / `.rcfg`, **Descompressor/Extrator LZF 32 KB (`EntityTemplates` / `.map` / `.loc`)** integrado ao Launcher e documentação técnica completa em [docs/TECHNICAL_AUDIT.md](docs/TECHNICAL_AUDIT.md) + [tools/inspect_assets.py](tools/inspect_assets.py).
- **Qualidade de Vida & Comunidade:** Pular Logos Iniciais (`skip_intro`), Overlay de Métricas (`F10`), Discord Rich Presence, Perfis de Save (`saves_profiles/`) + Backup `.zip`, Auto-Updater, Multi-idioma (`PT-BR` / `EN` / `ES`), Launcher nativo no Linux/Steam Deck e Controles Touch + seletor SAF no Android.

---

## Principais Funcionalidades (`v0.9.0`)

### Multiplataforma & Gráficos
- **Windows x64 (Direct3D 12 & Vulkan):** executável nativo compilado com Clang/LLVM (`omniverse_recomp.exe`), GPU dedicada automática (`NvOptimusEnablement`, `AmdPowerXpressRequestHighPerformance` + seleção DXGI por maior VRAM), escalonamento interno (`1x`–`4x`) e `fast_gpu_mode`.
- **Linux x64 / Steam Deck:** pacote `.tar.gz` pronto para rodar com **Launcher gráfico nativo** (`OmniverseLauncher` em Dear ImGui + SDL2/OpenGL) e backend Vulkan.
- **Android ARM64 (Experimental):** APK com patch de compatibilidade Vulkan para GPUs móveis sem `vertexPipelineStoresAndAtomics`, **Controles Touch Virtuais na tela** (botão `[PAD]` liga/desliga) e **seletor nativo de pasta (Android SAF)** para importar `extracted/` sem cópia manual.

### Launcher Nativo (`OmniverseLauncher`)
- **Auto-Updater integrado:** verifica automaticamente novas Releases no GitHub ao iniciar.
- **Multi-idioma:** seletor instantâneo **PT-BR / EN / ES** no cabeçalho.
- **Perfis de Save (`saves_profiles/`) + Backup em 1 clique:** alterne entre múltiplos saves (com snapshot automático de segurança) ou gere backups `.zip` em `saves_backup/`.
- **Inicialização Rápida (`skip_intro`):** pula apenas os vídeos de logos iniciais (`VE_logo.wmv`, `MBG_logo.wmv`, `dolby_logo.wmv` e logos iniciais), preservando todas as cutscenes da campanha.
- **Controles Teclado/Mouse + Gamepad:** remapeamento completo + `gamecontrollerdb.txt` atualizado.
- **Diagnóstico & Logs Rotativos:** `logs/latest.log` (histórico de 5 sessões) + botão **Copiar Resumo de Diagnóstico** pronto para abrir Issues.

### Mods, Customização & Ferramentas para Criadores
- **Customizador de Cores em Tempo Real na GPU (`v0.9.0`):** hook direto em `D3DDevice_SetTextureFetchConstant` recolorindo texturas DXT1/3/5 em RAM física (0 MB extras em disco), com 8 presets prontos, seletores RGB independentes (*Omnitrix/HUD* vs *Roupa/Aliens*), *Modo Foco Neon* e **Presets Compartilháveis (`.json`)**.
- **Preset Turbo 60 FPS & Limite de FPS:** seletor de FPS (`Auto / 30 / 60 / 120`) + preset **Turbo 60 FPS (Vulkan + 1x + Log Normal)** otimizado para GPUs de 4 GB.
- **Dev Kit Vicious Engine 2:** índice de assets `.et` / `.map` / `.rcfg`, **Descompressor/Extrator LZF 32 KB (`EntityTemplates` / `.map` / `.loc`)** integrado ao Launcher e documentação técnica completa em [docs/TECHNICAL_AUDIT.md](docs/TECHNICAL_AUDIT.md) + [tools/inspect_assets.py](tools/inspect_assets.py).
- **Gerenciador de Mods Não-Destrutivo (`mods/`):** ative, desative, reordene prioridade e crie templates (`mod.json`) sem alterar `extracted/`.
- **Modo Foto (`F9`):** grade 3×3 (`G`), ocultar painel (`H`) e captura de screenshots PNG em `saves/screenshots/` (`P` / `F12`).
- **Overlay de Métricas (`F10`):** FPS, Frametime (ms), GPU + API ativa e uso de RAM em tempo real.
- **Discord Rich Presence:** exibe jogo e modo ativo no perfil do Discord (Windows e Linux).

---

## Instalação Rápida

### Windows x64
1. Baixe `omniverse_recomp-v0.9.0-windows-x64.zip` na aba **[Releases](https://github.com/Data-Storage-Cloud-Dev/Ben-10-Omniverse-NATIVE-PC-PORT/releases/latest)** e extraia em uma pasta.
2. Copie os arquivos extraídos da sua própria ISO de Xbox 360 para `extracted/` (deve conter `extracted/default.xex`).
3. Abra **`OmniverseLauncher.exe`**, confirme `[OK] default.xex encontrado` e clique em **JOGAR**.

### Linux x64 / Steam Deck
1. Baixe `omniverse_recomp-v0.9.0-linux-x64.tar.gz` nas **[Releases](https://github.com/Data-Storage-Cloud-Dev/Ben-10-Omniverse-NATIVE-PC-PORT/releases/latest)** e extraia.
2. Coloque os arquivos extraídos em `./extracted/` (contendo `default.xex`).
3. Execute `./OmniverseLauncher` (interface gráfica) ou `./launch.sh` (direto no jogo).

### Android ARM64 (Experimental)
1. Instale `omniverse_recomp-v0.9.0-android-arm64.apk` das **[Releases](https://github.com/Data-Storage-Cloud-Dev/Ben-10-Omniverse-NATIVE-PC-PORT/releases/latest)**.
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
