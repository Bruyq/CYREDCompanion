# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project state

CYREDCompanion is a Cyberpunk RED character manager (Qt 6 Widgets, C++23, CMake). The functional spec is `SPEC.md` (French); v1 as described there is implemented. Tests use Qt Test + CTest. No linter config.

## Toolchain

The project is developed in Qt Creator with the kit **Desktop Qt 6.12.0 MinGW 64-bit**:
- Qt: `D:/Qt/6.12.0/mingw_64` (passed as `CMAKE_PREFIX_PATH`)
- Compiler / make: `D:/Qt/Tools/mingw1310_64/bin/` (`g++.exe`, `mingw32-make.exe`)
- Generator: `MinGW Makefiles`
- Qt Creator's build dir: `build/Desktop_Qt_6_12_0_MinGW_64_bit_Debug/` — don't delete or reconfigure it with different settings; it is managed by Qt Creator.

## Commands

The MinGW and Qt `bin` directories must be on `PATH` for building and running (the exe needs the Qt DLLs):

```powershell
$env:PATH = "D:\Qt\Tools\mingw1310_64\bin;D:\Qt\6.12.0\mingw_64\bin;$env:PATH"

# Build using the existing Qt Creator build directory
cmake --build "build/Desktop_Qt_6_12_0_MinGW_64_bit_Debug"

# Or configure a fresh build dir from scratch
cmake -S . -B build/cli -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug -DCMAKE_PREFIX_PATH=D:/Qt/6.12.0/mingw_64
cmake --build build/cli
ctest --test-dir build/cli --output-on-failure

# Run
& "build/Desktop_Qt_6_12_0_MinGW_64_bit_Debug/CYREDCompanion.exe"
```

If `cmake` is not on `PATH`, Qt's bundled one is typically under `D:/Qt/Tools/CMake_64/bin/`.

## Architecture notes

- `src/core/` → static lib `cyred_core`, **QtCore only, no widgets**. All game rules, value clamping and JSON (de)serialisation live here and are tested in `tests/`.
  - Catalogues (`Stat.h`, `Role.h`, `SkillCatalog.h`) are `constexpr std::array`s of `QStringView` (`u"..."`); they are the single place for labels and stable JSON keys. The UI builds stat/skill widgets from them at runtime, so adding a skill = adding one catalogue line.
  - `CyberwareCatalog.h` (`kCyberSections`: 12 sections, slot counts) follows the same pattern; `Character` keeps per-section "base piece installed" flags and implant lists, and refuses to deactivate a non-empty section.
  - Beware of Qt keyword macros in code that includes Qt headers: `slots`, `signals`, `emit` cannot be used as identifiers (e.g. a member named `slots`).
  - `WeaponCatalog.h` (`kWeapons` + range tables) follows the same pattern; weapon rules are pure functions in `WeaponAttack`. A `Character` stores only `{typeId, ammo}` per weapon, everything else is read from the catalogue.
  - `DiceRoller` takes injectable `std::function<int()>` sources (d10, and d6 for `rollD6`); `RollFormatter` is the only producer of roll result strings (exact formats in SPEC.md, checked by `tst_formatter`). Multi-line results go in `RollText::details`.
  - `CharacterRepository` writes `<uuid>.json` via `QSaveFile` under `AppDataLocation/characters/`.
- `src/ui/` → static lib `cyred_ui` (linked by the app and by widget tests): `MainFrame`, `CharacterSelectDialog`, `CharacterSheetWindow` (`.ui` for the static frame and the Compétences/Armes/Inventaire/Cybermatériel/Histoires tabs; stats, skills, the weapon table, the inventory table, the cyberware grid and the story list are built in code), `InventoryItemDialog`, `ImplantDialog` and `StoryDialog` (add pop-ups, injectable via `setItemEditor` / `setImplantEditor` / `setStoryEditor`), `EditableLabel` (label that turns into a `QLineEdit` / `QTextEdit` when clicked; the owner validates `textEdited` and calls `setText` back to refuse), `StoryWidget` (one story of the "Histoires" tab: collapse arrow, editable title, "−", editable description), `StatPairEditor` (LUCK/EMP current + initial on one line), `ArrowSpinBox` (QSpinBox subclass with ▲▼ buttons stacked vertically on the right; **every numeric field uses it, never create a bare `QSpinBox`** — in `.ui` files, promote it via `<customwidgets>`) and `WheelGuard` (wheel filter installed on every spin box / combo). `MainFrame` is the only top-level window (shown maximized by `main.cpp`): a "Fichier" menu (create / select via a modal `CharacterSelectDialog` / quit) and one closable tab per open `CharacterSheetWindow` (a `QMainWindow` embedded with `setWindowFlags(Qt::Widget)`; closing a tab calls `close()` so its `closeEvent` saves). Name prompt, picker and warnings are injectable for `tst_mainframe`.
- **New source files must be listed in `CMakeLists.txt`** (the `cyred_core` or `cyred_ui` library, or `cyred_add_test(<name>)` / `cyred_add_widget_test(<name>)` for `tests/<name>.cpp`; widget tests run with `QT_QPA_PLATFORM=offscreen`). Warnings (`-Wall -Wextra` / `/W4`) come from the `cyred_warnings` interface target; keep the build warning-free.
- Qt 6 only (≥ 6.5). New modules need a `COMPONENTS` entry in `find_package(Qt6 ...)` and `Qt6::<Module>` in `target_link_libraries`.
- `WIN32_EXECUTABLE TRUE`: the app has no console, so `qDebug()` output is only visible in Qt Creator's Application Output or a debugger.