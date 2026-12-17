# Little Board Games Club — Windows desktop GUI

Open `BoardGamesGui.vcxproj` in Visual Studio 2022 and build **Debug x64** or **Release x64**. The project is Unicode, Windows-subsystem, C++17, and links only the Windows GDI+ library. The console `main.cpp` is intentionally excluded. The game implementation files are compiled from the parent project directory and are not edited by this GUI.

Run the executable with the repository root as its working directory so Word Tic-Tac-Toe can find `dic.txt` (the game also checks `../dic.txt`).
Toggle dark mode with the menu button or press **D**; the setting remains active while navigating between scenes.

## Structure

- `GuiApp.h/.cpp`: Win32 window, per-monitor DPI handling, QPC-driven 60 Hz timer, GDI+ double buffering, and the `MenuScene`, `SetupScene`, `GameScene`, and `ResultOverlay` render components.
- `MenuShowcase.h` plus `MenuScene.cpp`, `GameListView.cpp`, `DemoPlayer.cpp`, `EmblemPainter.cpp`, `ParallaxBackground.cpp`, and `TitleAssembler.cpp`: the typography-led arcade menu, independent snapshot playback, game emblems, parallax, and intro/selection motion.
- `GameAdapters.h`: type-erased `IGameAdapter`, templated `EngineAdapter<T, Board>`, and game-specific move/setup/presentation behavior. Adapters keep `GameEngine<T>` ownership for real matches and expose pre-scripted demo snapshots separately; showcase demos never start or query a `GameEngine`.
- `wWinMain.cpp`: Windows GUI entry point.
- `Assets/AppIcon.ico`: multi-resolution XO logo embedded into the executable and used by the desktop shortcut. `GenerateAppIcon.ps1` regenerates it from the hand-drawn vector layout; `AppIcon.png` is a preview.

When a game finishes, `GameScene` waits for the final mark animation, draws any adapter-reported winning lines, holds briefly, then reveals a compact animated result banner above the board. Draws wobble the board before the result appears. Escape remains available throughout; other input is locked until the result buttons finish fading in.

The menu is a typography-first showcase: the left list scrolls around the selected title, while the right side loops that adapter's immutable demo snapshots and explanatory rule captions. Arrow keys and the mouse wheel change selection; hover only previews the row, while a click selects and a second click starts the setup transition. Demo boards use only adapter-provided dimensions, masks, drawing capabilities, and snapshots—no game logic is run until setup launches a match.

Add a game adapter and register it in `makeGames()`; the window, renderer, and animation loop remain unchanged. The animation helpers (`Animator`, `ParticleSystem`), `Button`, and `Renderer` are kept separate from the engine adapters.

## Assumptions and notes

- The workspace contains no `XOBoard`/`XOMinimaxPlayer` source and no `XO-Windows.cpp`. The classic Tic-Tac-Toe tile therefore uses a small GUI-local `ClassicXOBoard` plus a minimax player; the existing course classes remain untouched.
- The workspace includes Infinity and Memory, so both are exposed as extra adapter-backed menu games. Obstacles and Ultimate source files were not present and are not fabricated.
- Infinity and Memory have no game-specific smart player in this checkout; selecting Smart AI for those two uses the framework's `RandomPlayer` as a safe fallback.
- GDI+ is used directly from Windows; there are no external packages or assets.
