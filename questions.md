### 1. Where Should `update_garbage_timers` (and `matchTime`) Live?

**In `engine.cpp`.**

A great rule of thumb for separating `engine` from `main` is:
* **Engine (`engine.cpp`):** Anything that modifies `GameState` (board, piece, bag, garbage queue, `matchTime`, stats).
* **Main (`main.cpp`):** Anything that talks to Raylib (`GetFrameTime()`, keyboard inputs, `dasTimer`, `arrTimer`, `isPaused`, `colourBoard`, and drawing).

Because `update_garbage_timers` modifies `state.incGarbage` (inside `GameState`), it belongs in `engine.cpp`. All `main.cpp` has to do is get `dt` from Raylib (`float dt = std::min(GetFrameTime(), 0.05f);`) and hand it to the engine:
* Putting `float matchTime = 0.0f;` inside `GameState` and having a single `update_timers(GameState& state, float dt)` function in `engine.cpp` (which ticks both `state.matchTime` and `state.incGarbage` delay timers) is even cleaner—that way, even if you run headless bot-vs-bot matches without Raylib later, your engine still tracks time, PPS, APM, and VS on its own!
* *(Meanwhile, `dasTimer` and `arrTimer` stay in `main.cpp` because they only exist for human keyboard input.)*

---

### 2. Creating `GameState` in `main.cpp` (1 Now, 2 Later for AI)

**Yes, you've got the exact right idea.**

In `main.cpp`, you create `GameState player;` (plus a `GameState opponent;` for testing attacks—which later simply becomes `GameState bot;`), and drive everything through them:

* **Don't leave it completely empty at startup:** Add an `init_game(GameState& state)` function in `engine.cpp` that resets the board/stats, fills `state.bag`, and spawns the first piece at `(3, 18)`. Calling `init_game(player)` at startup—and again whenever you press `R` to reset—prevents bugs from an empty bag or uninitialized `currentPiece`.
* **During the loop (when `!isPaused`):**
  * Pass `dt` to `update_timers(player, dt)` (and `update_timers(bot, dt)` later).
  * Human inputs in `main.cpp` call engine functions on `player` (`try_rotate(player, ...)`, `hard_drop(player, bot)`).
  * Your AI controller will simply call the exact same engine functions on `bot` (`hard_drop(bot, player)`), and `resolve_garbage_and_attack` naturally sends garbage back and forth between the two `GameState`s!
* **Rendering:** Your draw functions in `main.cpp` just read from `player` (and later you can pass `player` with a left offset and `bot` with a right offset—each with its own `colourBoard[40][10]`—to draw both boards side by side!).