# Boss Waza Pedalboard (v2.3.3)

Simulador de pedalboard modular de estúdio em **C++20 / JUCE** para **macOS (Apple Silicon `arm64`)** e **Windows (`64-bit x64`)**, com **26 pedais**, **38 presets de fábrica**, **IR-200** e **NAM-1**.

---

## ⬇️ Download (versão mais recente)

| Sistema | Baixar |
|---|---|
| **macOS** (Apple Silicon M1/M2/M3/M4) | [**Baixar .dmg**](https://github.com/junialmeida32-creator/boss-waza-pedalboard/releases/latest/download/Boss-Waza-Pedalboard-macOS-arm64.dmg) · [instalador .pkg](https://github.com/junialmeida32-creator/boss-waza-pedalboard/releases/latest/download/Boss-Waza-Pedalboard-macOS-arm64.pkg) |
| **Windows** 10/11 (64-bit) | [**Baixar .zip**](https://github.com/junialmeida32-creator/boss-waza-pedalboard/releases/latest/download/Boss-Waza-Pedalboard-Windows-x64.zip) |

Os links acima sempre apontam para a última versão publicada. Versões anteriores ficam na página de [Releases](https://github.com/junialmeida32-creator/boss-waza-pedalboard/releases).

---

## Instalação

### macOS (Apple Silicon — M1 / M2 / M3 / M4)
- **`Boss-Waza-Pedalboard-v2.3.3-macOS-arm64.dmg`** *(Recomendado)* — Imagem de disco contendo o app para arrastar para `Applications`, o instalador completo `.pkg` (App + AU + VST3) e o guia `LEIA-ME`.
- **`Boss-Waza-Pedalboard-v2.3.3-macOS-arm64.pkg`** — Instalador direto de duplo clique:
  - Standalone em `/Applications/Boss Waza Pedalboard.app`
  - Audio Unit (AU — Logic Pro / GarageBand) em `/Library/Audio/Plug-Ins/Components`
  - VST3 em `/Library/Audio/Plug-Ins/VST3`

> **Aviso do macOS Gatekeeper:** o app não é notarizado pela Apple. No macOS 14 ou anterior, clique com o botão direito no app/instalador e escolha **Abrir**. No macOS 15 (Sequoia) ou posterior, tente abrir uma vez, depois vá em **Ajustes do Sistema → Privacidade e Segurança** e clique em **Abrir Mesmo Assim**. Alternativa no Terminal: `xattr -cr "/Applications/Boss Waza Pedalboard.app"`.

### Windows (64-bit `x64` — Windows 10 / 11)
- **`Boss-Waza-Pedalboard-v2.3.3-Windows-x64.zip`** — Pacote completo com **Standalone (`.exe`)**, **VST3 (`.vst3`)**, capturas de fábrica do **NAM-1** e guia `LEIA-ME`:
  - **Standalone:** extraia o `.zip` e abra `Standalone\Boss Waza Pedalboard.exe` *(mantenha a pasta `Resources` ao lado do `.exe`)*.
  - **Plugin VST3 (Reaper, Ableton, Cubase, FL Studio, Studio One):** clique com o botão direito em `Instalar-VST3.bat` → **Executar como administrador** (ou copie `VST3\Boss Waza Pedalboard.vst3` para `C:\Program Files\Common Files\VST3\`).

> **Aviso do Windows SmartScreen:** na primeira abertura, clique em **Mais informações** → **Executar assim mesmo**.

---

## Destaques

- **26 pedais modelados**: `TU-3W`, `XS-1`, `CP-1X`, `MO-2`, `BP-1W`, `BD-2w`, `OD-1`, `SD-1`, `SD-1W`, `PX-1`, `CE-2w`, `DC-2W`, `RT-2`, `DM-2w`, `RV-6`, `AC-2`, `BC-1X`, `BB-1X`, `OC-2`, `GEB-7`, `CEB-3`, `NS-1X`, `GE-7`, `IR-2`, `IR-200` e `NAM-1` (Neural Amp Modeler).
- **Board modular de 8 slots** + **Palco Solo** estilo BOSS Effects Pedals (`A | B Compare`, `Undo / Redo`, medidores `IN / OUT` em tempo real, `PRO EDIT` e afinador `TU-3W` ao abrir).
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
