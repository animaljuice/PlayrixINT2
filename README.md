# Окружение

Dear ImGui + GLFW + OpenGL 3, C++20, CMake. Собирается на Windows, macOS и Linux, IDE может быть любой.

## 1. Подготовка окружения (один раз)

| ОС | Команда | Что ставит |
|----|---------|------------|
| Windows | `setup.bat` | через winget: VS 2022 Build Tools (C++ + Windows SDK), CMake, Ninja, Git |
| macOS | `./setup.sh` | Xcode Command Line Tools, Homebrew, cmake, ninja |
| Linux | `./setup.sh` | через apt/dnf/pacman/zypper: gcc, gdb, cmake, ninja, dev-пакеты X11/OpenGL |

Скрипты идемпотентные: что уже стоит, они пропускают. В конце выполняется первая сборка (флаг `-NoBuild` / `--no-build`, чтобы её пропустить).
Исходники GLFW 3.4 при первом configure скачиваются в `third_party/`, нужен интернет.

## 2. Сборка и запуск

```sh
./build.sh            # Windows: build.bat (сам настраивает окружение MSVC)
./build/debug/bin/match3
```

`release` собирается так: `build.sh release` / `build.bat release`.

Тесты игровой логики (после сборки): `./build/debug/bin/match3_tests`.

## 3. IDE

Проект является обычным CMake-проектом с `CMakePresets.json`, поэтому достаточно открыть папку:

- **Visual Studio 2022**: File → Open → Folder (пресеты debug/release). Альтернатива: `cmake --preset vs2022`, затем открыть `build/vs2022/match3.sln`.
- **CLion**: Open folder. Пресеты подхватятся (на Windows toolchain: Visual Studio).
- **Xcode**: `cmake --preset xcode`, затем открыть `build/xcode/match3.xcodeproj`.
- **VS Code**: расширения CMake Tools + C/C++, открыть папку.
- **Qt Creator / Rider / прочие**: открыть `CMakeLists.txt`. Для clangd есть `build/debug/compile_commands.json`.

## 4. Где писать код

- `src/game.h`, `src/game.cpp`: класс `Game` (`Init / Update(dt) / Draw / Shutdown`). Начинать отсюда.
- `src/core/`: игровая логика без ImGui (поле, правила, ход игры), отдельная библиотека `match3_core`.
- `tests/`: тесты для `src/core/`.
- Новые `.cpp`/`.h` в `src/` подхватываются автоматически при следующей сборке.
- `platform/main.cpp`: окно и цикл рендера, трогать не нужно.