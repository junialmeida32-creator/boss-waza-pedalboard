# JP (v2.3.3)

Simulador de pedalboard modular de estúdio em **C++20 / JUCE** para **macOS (Apple Silicon `arm64`)** e **Windows (`64-bit x64`)**, com **26 pedais**, **38 presets de fábrica**, **J-IR** e **J-NAM**.

---

## ⬇️ Download (versão mais recente)

| Sistema | Baixar |
|---|---|
| **macOS** (Apple Silicon M1/M2/M3/M4) | [**Baixar .dmg**](https://github.com/junialmeida32-creator/boss-waza-pedalboard/releases/latest/download/JP-macOS-arm64.dmg) · [instalador .pkg](https://github.com/junialmeida32-creator/boss-waza-pedalboard/releases/latest/download/JP-macOS-arm64.pkg) |
| **Windows** 10/11 (64-bit) | [**Baixar .zip**](https://github.com/junialmeida32-creator/boss-waza-pedalboard/releases/latest/download/JP-Windows-x64.zip) |

Os links acima sempre apontam para a última versão publicada. O app se chamava **Boss Waza Pedalboard** até a v2.3.3; presets, ajustes e sessões salvas continuam abrindo no **JP**. Versões anteriores ficam na página de [Releases](https://github.com/junialmeida32-creator/boss-waza-pedalboard/releases).

---

## Instalação

### macOS (Apple Silicon — M1 / M2 / M3 / M4)
- **`JP-v2.3.3-macOS-arm64.dmg`** *(Recomendado)* — Imagem de disco contendo o app para arrastar para `Applications`, o instalador completo `.pkg` (App + AU + VST3) e o guia `LEIA-ME`.
- **`JP-v2.3.3-macOS-arm64.pkg`** — Instalador direto de duplo clique:
  - Standalone em `/Applications/JP.app`
  - Audio Unit (AU — Logic Pro / GarageBand) em `/Library/Audio/Plug-Ins/Components`
  - VST3 em `/Library/Audio/Plug-Ins/VST3`

> **Aviso do macOS Gatekeeper:** o app não é notarizado pela Apple. No macOS 14 ou anterior, clique com o botão direito no app/instalador e escolha **Abrir**. No macOS 15 (Sequoia) ou posterior, tente abrir uma vez, depois vá em **Ajustes do Sistema → Privacidade e Segurança** e clique em **Abrir Mesmo Assim**. Alternativa no Terminal: `xattr -cr "/Applications/JP.app"`.

### Windows (64-bit `x64` — Windows 10 / 11)
- **`JP-v2.3.3-Windows-x64.zip`** — Pacote completo com **Standalone (`.exe`)**, **VST3 (`.vst3`)**, capturas de fábrica do **J-NAM** e guia `LEIA-ME`:
  - **Standalone:** extraia o `.zip` e abra `Standalone\JP.exe` *(mantenha a pasta `Resources` ao lado do `.exe`)*.
  - **Plugin VST3 (Reaper, Ableton, Cubase, FL Studio, Studio One):** clique com o botão direito em `Instalar-VST3.bat` → **Executar como administrador** (ou copie `VST3\JP.vst3` para `C:\Program Files\Common Files\VST3\`).

> **Aviso do Windows SmartScreen:** na primeira abertura, clique em **Mais informações** → **Executar assim mesmo**.

---

## Destaques

- **26 pedais modelados**: `J-AF`, `J-TP`, `J-CP`, `J-HM`, `J-BT`, `J-BL`, `J-OD`, `J-SD`, `J-SDC`, `J-VT`, `J-CH`, `J-DM`, `J-RT`, `J-DL`, `J-RV`, `J-VL`, `J-CPB`, `J-DRB`, `J-OT`, `J-EQB`, `J-CHB`, `J-NS`, `J-EQ`, `J-AC`, `J-IR` e `J-NAM` (Neural Amp Modeler).
- **Board modular de 8 slots** + **Palco Solo** no estilo de pedais de efeito (`A | B Compare`, `Undo / Redo`, medidores `IN / OUT` em tempo real, `PRO EDIT` e afinador `J-AF` ao abrir).
- **38 presets de fábrica** (guitarra, baixo e violão) com reset completo dos 214 parâmetros, limpeza instantânea de caudas de DSP e botão **`CLEAN`** de 1 clique.
- **Verificador automático de atualizações** via GitHub Releases integrado ao aplicativo.
- **Prioridade automática de interface externa** (Yamaha / Steinberg / interfaces USB) com detecção de *hot-plug* no modo Standalone.

---

## Compilação local

### macOS
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j 4
ctest --test-dir build --output-on-failure
./scripts/package_macos.sh
```

### Windows (Visual Studio 2022 / MSVC x64)
```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```
