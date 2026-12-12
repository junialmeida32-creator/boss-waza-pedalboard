# Boss Waza Pedalboard (v2.3.2)

Simulador de pedalboard modular de estúdio em **C++ / JUCE** para **macOS (Apple Silicon / arm64)** nos formatos **Standalone App**, **Audio Unit (AU)** e **VST3**.

## Download & Instalação (macOS)

Baixe o instalador pronto na aba **[Releases](../../releases/latest)**:

- **`Boss-Waza-Pedalboard-v2.3.2-macOS-arm64.dmg`** — Imagem de disco com o app para arrastar para `Applications` + instalador completo `.pkg` (App + AU + VST3) + guia `LEIA-ME`.
- **`Boss-Waza-Pedalboard-v2.3.2-macOS-arm64.pkg`** — Instalador direto de duplo clique (instala Standalone em `/Applications`, AU em `/Library/Audio/Plug-Ins/Components` e VST3 em `/Library/Audio/Plug-Ins/VST3`).

> **Nota sobre macOS Gatekeeper:** por ser um build comunitário sem notarização Apple Developer, na primeira abertura clique com o botão direito no app/instalador e escolha **Abrir** (ou execute `xattr -cr "/Applications/Boss Waza Pedalboard.app"` no Terminal).

## Destaques

- **26 pedais modelados**: `TU-3W`, `XS-1`, `CP-1X`, `MO-2`, `BP-1W`, `BD-2w`, `OD-1`, `SD-1`, `SD-1W`, `PX-1`, `CE-2w`, `DC-2W`, `RT-2`, `DM-2w`, `RV-6`, `AC-2`, `BC-1X`, `BB-1X`, `OC-2`, `GEB-7`, `CEB-3`, `NS-1X`, `GE-7`, `IR-2`, `IR-200` e `NAM-1` (Neural Amp Modeler).
- **Board modular de 8 slots** + **Palco Solo** com barra superior integrada (`A | B Compare`, `Undo / Redo`, medidores `IN / OUT` em tempo real e `PRO EDIT`).
- **38 presets de fábrica** cobrindo guitarra, baixo e violão, com amplificadores/IRs (`IR-2`, `IR-200` e `NAM-1`) posicionados no final da cadeia.
- **Prioridade automática de interface externa** (Yamaha / Steinberg / interfaces USB) com detecção de *hot-plug* no modo Standalone.

## Compilação local

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j 4
ctest --test-dir build --output-on-failure
./scripts/package_macos.sh
```
