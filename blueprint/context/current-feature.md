# Feature: Game flow and lifecycle

## Goal

Complete the chess game by implementing random color assignment at power-on, accurate checkmate/stalemate/draw detection, game-over display, and Start button handling for new games.

## In scope

1. **Random color assignment at startup** - Use floating analog pin read for random seed, assign player as white or black at power-on
2. **Board orientation** - Flip board rendering based on player color (white plays from bottom, black from top)
3. **Game-over detection** - Detect checkmate, stalemate, and insufficient material draws after each move
4. **Result classification** - Distinguish checkmate (player in check with no moves) from stalemate (not in check, no moves) and draws
5. **Game-over display** - Show "White wins", "Black wins", or "Draw" message on screen when game ends
6. **Start button integration** - Add Start button (D4) handling to begin new game when in GAME_OVER phase
7. **New game flow** - Reset game state, reassign random colors, redraw board on Start press
8. **Phase enforcement** - Prevent move input during GAME_OVER phase until Start is pressed

## Out of scope

- Threefold repetition detection (memory/complexity constraint)
- Fifty-move rule (no move counter tracked)
- Draw by agreement or resignation
- Pause button functionality (reserved for Feature 10+ or future work)
- Game history or move logging
- Computer difficulty selection UI (stays at Medium/900 Elo)
- Save/load game state across power cycles

## Build loop

Each step includes implementation, focused unit tests for logic, build verification, and manual hardware testing for display/input behavior.

**Implementation checklist:**
- [x] 1. Add Start button pin definition, input handling, and startup screen
- [ ] 2. Implement random color assignment at startup
- [ ] 3. Add board orientation flip based on player color
- [ ] 4. Implement checkmate and stalemate detection
- [ ] 5. Add game-over result display
- [ ] 6. Integrate Start button for new game
- [ ] 7. Update executeComputerMove() to set game result
- [ ] 8. Build, verify, and hardware test full game lifecycle

### 1. Add Start button pin definition, input handling, and startup screen

**Changes:**
- Add `START_BTN_PIN` constant (D4) to Input.cpp
- Add `initInput()` setup for Start button with INPUT_PULLUP
- Create `isStartButtonNewlyPressed()` debounced function following joystick button pattern
- Export function in Input.h
- Add `drawStartupScreen()` to Display.cpp and Display.h
  - Clear screen
  - Draw "Chess" text centered and large
  - Draw "Press Start" text below, smaller size
  - Provide visual cue to user at power-on
- Call `drawStartupScreen()` from main.cpp setup() before waiting for Start button
- Add startup wait loop in setup(): wait for Start button press before initializing game

**Tests:**
- No new native tests (hardware-dependent button behavior)
- Manual hardware test: Power on, verify startup screen shows, press Start, verify game begins

**Done when:**
- Start button reading compiles
- Button press detection follows same debounce pattern as joystick button
- initInput() configures pin correctly
- Startup screen displays "Chess" and "Press Start" clearly
- Game initialization delayed until Start button pressed

---

### 2. Implement random color assignment at startup

**Changes:**
- Add `assignRandomPlayerColor(GameState*)` to GameState.cpp
- Read floating analog pin A2 (unused) for `randomSeed()`
- Call `random(0, 2)` to choose player color (0=white, 1=black)
- Set `state->playerColor` field (add uint8_t to GameState struct)
- If player is black, call mcumax_play_move() with a null move to let computer go first
- Call assignRandomPlayerColor() from initGameState() and resetGameState()

**Tests:**
- `test_random_color_assignment()` - verify playerColor is 0 or 1 after init
- `test_reset_reassigns_color()` - verify resetGameState() gives new random color

**Done when:**
- Tests pass on native target
- Build succeeds for nanoatmega328
- playerColor field present in GameState
- Random seed uses analog noise

---

### 3. Add board orientation flip based on player color

**Changes:**
- Update `drawBoard()` and `drawSquare()` in Display.cpp to check `state->playerColor`
- If playerColor==1 (black), flip row/col mapping: `displayRow = 7 - row`, `displayCol = 7 - col`
- Adjust cursor rendering and piece drawing to use flipped coordinates
- Keep internal game logic coordinates unchanged (always white at bottom internally)

**Tests:**
- No new native tests (display rendering logic)
- Manual hardware test: Power cycle multiple times, verify board orientation matches assigned color

**Done when:**
- Board renders with white pieces at bottom for white player, black pieces at bottom for black player
- Cursor navigation feels natural from player perspective
- Piece placement correct after orientation flip

---

### 4. Implement checkmate and stalemate detection

**Changes:**
- Add `isKingInCheck(const GameState*, uint8_t playerColor)` helper to GameState.cpp
  - Find king position for given player
  - Use existing `isSquareAttacked()` function to check if king square is attacked
- Add `detectGameResult(GameState*)` to GameState.cpp
  - Called after executeMove() and executeComputerMove()
  - If `mcumax_search_valid_moves()` returns 0 for current player:
    - If king in check: set result to WHITE_WINS or BLACK_WINS (opponent wins)
    - If king not in check: set result to DRAW (stalemate)
  - Check for insufficient material (optional simple check: only kings remaining)
  - Set `state->phase = GAME_OVER` when result determined
- Call detectGameResult() from executeMove() and executeComputerMove() after move succeeds

**Tests:**
- `test_checkmate_detection()` - set up known checkmate position (e.g., back-rank mate), verify WHITE_WINS or BLACK_WINS
- `test_stalemate_detection()` - set up known stalemate position, verify DRAW result
- `test_insufficient_material()` - kings only, verify DRAW
- `test_game_continues_with_legal_moves()` - normal position, verify IN_PROGRESS

**Done when:**
- All native tests pass
- Checkmate correctly identifies winner
- Stalemate correctly identifies draw
- Game phase transitions to GAME_OVER when appropriate

---

### 5. Add game-over result display

**Changes:**
- Add `drawGameResult(const GameState*)` to Display.cpp
- Clear a centered rectangular area at screen top (above turn indicator region)
- Display result message based on state->result:
  - WHITE_WINS: "White wins!"
  - BLACK_WINS: "Black wins!"
  - DRAW: "Draw"
- Use large text or bold indicator to make result clear
- Call drawGameResult() from main.cpp when phase == GAME_OVER

**Tests:**
- No new native tests (display rendering)
- Manual hardware test: Force checkmate, verify correct win message
- Manual hardware test: Force stalemate, verify "Draw" message

**Done when:**
- Result message visible and legible on hardware
- Message does not obscure board
- Correct message shows for each result type

---

### 6. Integrate Start button for new game

**Changes:**
- Update main.cpp loop() to check `isStartButtonNewlyPressed()` when `phase == GAME_OVER`
- On Start press during GAME_OVER:
  - Call `resetGameState(&gameState)` (assigns new random color)
  - Redraw full board with `drawBoard(&gameState)`
  - Redraw turn indicator with `drawTurnIndicator(&gameState)`
  - If new game assigns player as black, call `executeComputerTurn(&gameState)` immediately
- Prevent joystick input and button moves when phase == GAME_OVER (add phase guard at top of input handling)

**Tests:**
- No new native tests (integration behavior)
- Manual hardware test: Play to checkmate, press Start, verify new game begins
- Manual hardware test: Verify color reassignment on new game
- Manual hardware test: Confirm no input response during GAME_OVER until Start pressed

**Done when:**
- Start button successfully resets game
- New random color assignment works
- Input correctly disabled during GAME_OVER
- Computer moves first if player assigned black

---

### 7. Update executeComputerMove() to set game result

**Changes:**
- In GameState.cpp `executeComputerMove()`, when `mcumax_search_best_move()` returns MCUMAX_MOVE_INVALID:
  - Call `detectGameResult(state)` instead of only setting phase = GAME_OVER
  - Remove standalone `state->phase = GAME_OVER` line (detectGameResult handles this)
- Ensure result is classified correctly (checkmate vs stalemate from computer perspective)

**Tests:**
- Extend `test_computer_move_after_b3()` to verify result is set when no moves available
- Add `test_computer_checkmated()` - force position where computer is mated, verify BLACK_WINS

**Done when:**
- executeComputerMove() correctly sets result when computer has no legal moves
- Tests confirm result classification

---

### 8. Build, verify, and hardware test full game lifecycle

**Changes:**
- Run full Verify command: `pio run -e nanoatmega328 && pio test -e native`
- Fix any compilation or test failures
- Upload to hardware and test complete game scenarios:
  - Power on, play checkmate, press Start for new game
  - Power on multiple times, verify random colors
  - Force stalemate position, verify draw detection
  - Play as white and as black, verify board orientation

**Tests:**
- All existing tests must continue passing
- All new native tests pass
- Manual hardware test protocol documented in implementation notes

**Done when:**
- Build succeeds with no warnings
- All native tests pass
- Hardware testing confirms full lifecycle works
- Game flow feels complete and polished

## Files / areas

**Modified:**
- `src/GameState.h` - add playerColor field, add isKingInCheck, detectGameResult declarations
- `src/GameState.cpp` - implement random color assignment, game-over detection, result classification
- `src/Display.h` - add drawGameResult declaration
- `src/Display.cpp` - implement board orientation flip, game result display
- `src/Input.h` - add isStartButtonNewlyPressed declaration
- `src/Input.cpp` - add Start button pin and debounced input
- `src/main.cpp` - integrate Start button, enforce phase guards, call game result display

**Modified tests:**
- `test/test_gamestate/test_gamestate.cpp` - add checkmate, stalemate, insufficient material, color assignment tests

## Data / contracts

**GameState structure changes:**
- Add `uint8_t playerColor;` field (0=white, 1=black)

**New functions:**
- `void assignRandomPlayerColor(GameState*)` - set random player color using analog noise seed
- `bool isKingInCheck(const GameState*, uint8_t playerColor)` - check if given player's king is under attack
- `void detectGameResult(GameState*)` - classify game-over (checkmate/stalemate/draw) and set result field
- `void drawStartupScreen()` - display "Chess" title and "Press Start" prompt at power-on
- `void drawGameResult(const GameState*)` - display game result message on screen
- `bool isStartButtonNewlyPressed()` - debounced Start button detection

**mcu-max API usage:**
- `mcumax_search_best_move()` returns MCUMAX_MOVE_INVALID (from=0x80) when no legal moves
- `mcumax_search_valid_moves()` returns 0 when no legal moves for current side
- Use these signals to detect checkmate/stalemate

## Testing

**Unit tests (native target):**
- Random color assignment (playerColor is 0 or 1)
- Checkmate detection and winner determination
- Stalemate detection and draw classification
- Insufficient material draw (kings only)
- Game continues correctly when moves available
- Computer game-over result setting

**Manual hardware tests:**
- Startup screen display at power-on
- Start button press detection from startup screen
- Random color assignment across power cycles
- Board orientation flip for black player
- Checkmate detection and win display
- Stalemate detection and draw display
- Start button new game flow
- Input disabled during GAME_OVER
- Computer move first when player is black

**Verification:**
- Run `pio run -e nanoatmega328 && pio test -e native` after each step
- Confirm SRAM usage remains under budget (target <800 bytes, max 2048 bytes)

## Notes for the AI

**Critical constraints:**
- SRAM: 2048 bytes total, currently ~692 bytes used. Adding playerColor (1 byte) is safe.
- Stack depth: Keep function call depth minimal; use existing isSquareAttacked() helper.
- Checkmate vs stalemate: Must check if king is in check to distinguish. Use isSquareAttacked() for king square.
- Random seed: Use `randomSeed(analogRead(A2))` where A2 is floating (not connected).
- Board flip: Only flip display coordinates, not internal game logic. Keep internal board with white at rows 6-7.
- Start button debounce: Follow same pattern as joystick button in Input.cpp.
- mcu-max side values: mcumax_get_current_side() returns MCUMAX_ENGINE_WHITE_SIDE (0x08) or MCUMAX_ENGINE_BLACK_SIDE (0x10).
- Phase guards: Check `phase == GAME_OVER` to block input until Start pressed.

**Testing strategy:**
- Use native tests for game logic (checkmate/stalemate detection, color assignment)
- Hardware tests for display rendering and button input
- Reuse existing test helpers (hasLegalMove, board setup patterns)
- Focus tests on edge cases: checkmate vs stalemate, insufficient material, new game flow

**mcu-max integration:**
- mcumax_search_valid_moves(buffer, 50) returns 0 when no legal moves
- mcumax_search_best_move() returns move.from == MCUMAX_SQUARE_INVALID (0x80) when no moves
- Current code in executeComputerMove() already checks for invalid move
- Need to add result classification when this happens

**Display considerations:**
- Game result message should be prominent but not cover the board
- Use existing drawTurnIndicator() region or area above it
- Keep message short: "White wins!", "Black wins!", "Draw"
- Consider using existing font or slightly larger text size

**Input flow:**
- During PLAYER_MOVE: joystick and button work normally
- During COMPUTER_THINKING: input ignored (already happens)
- During GAME_OVER: only Start button active, joystick and move buttons ignored
- After Start press: reset to PLAYER_MOVE (or COMPUTER_THINKING if computer goes first)

**Edge cases:**
- Player assigned black: Computer moves first after initialization
- Insufficient material: Both sides have only kings (simplest draw condition)
- New game after checkmate: Must clear old result and board state
- Rapid Start presses: Debouncing handles this

**Memory safety:**
- playerColor adds 1 byte to GameState
- No new large buffers needed
- Stack usage increase minimal (isKingInCheck is small helper)
- Expected total SRAM: ~693-700 bytes (well within budget)
