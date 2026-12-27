# Contribuindo com Ben 10: Omniverse Native PC Port

Obrigado pelo interesse em contribuir!

## Regras Essenciais

1. **Nunca envie arquivos protegidos por direitos autorais:** Jamais inclua `.iso`, `.xex`, `.wmv`, `.cin`, texturas, áudios ou assets extraídos do jogo em commits, PRs ou Issues.
2. **Hooks específicos do jogo:** Adicione `REX_HOOK`, `REX_DETOUR` ou `REX_EXPORT` em `omniverse_recomp/src/omniverse_recomp_hooks.cpp`, mantendo compatibilidade com o build do GitHub Actions (`windows-latest` + LLVM 22.1.8 + ReXGlue SDK 0.16.1).

## Como Reportar Bugs

1. Abra o `OmniverseLauncher.exe` e vá até a aba **Diagnóstico & Logs**.
2. Caso necessário, ative o **Nível de Log** `Verbose` e reproduza o problema.
3. Clique em **Copiar Resumo de Diagnóstico** e cole o relatório completo na Issue, informando fase, alienígena/personagem e passos para reproduzir.
