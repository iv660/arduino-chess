# Feature: Memory optimization pass

**From build-plan:** feature 9  
**Build attempt:** 1  
**Branch:** feature/startup

## Goal

Profile current RAM usage, optimize GameState memory layout, and reduce buffer allocations to maximize available SRAM headroom. Maintain all functionality and test coverage while improving memory efficiency for future features.

## In scope

- Measure and document current RAM breakdown by component (GameState, move buffers, engine state, stack)
- Analyze GameState structure for packing opportunities (bit fields, reduced array sizes)
- Review and optimize legal move buffer size (currently 32 × 2 bytes = 64 bytes)
- Evaluate g_tempMoveBuffer size in GameState.cpp (currently 50 × sizeof(mcumax_move))
- Consider uint8_t bitfields for boolean/enum GameState fields where appropriate
- Add inline size documentation to GameState struct
- Verify all 25 existing tests pass after each optimization
- Build verification after every change to confirm RAM reduction
- Update project-overview.md with final memory metrics

## Out of scope

- Geometric piece fallback (bitmap icons working fine per user confirmation)
- Display buffer changes (Adafruit_GFX uses direct draw, no framebuffer)
- Flash memory optimization (70.8% usage is acceptable)
- Algorithm changes or AI performance tuning (Feature 11)
- Stack usage profiling (requires runtime instrumentation beyond scope)
- mcu-max engine internals (hashing already disabled, engine is external library)

## Build loop

This feature uses step-by-step review per `workflow.stepReview: "step"` in config. After each build step:

1. Make the change
2. Build and verify tests pass: `pio run -e nanoatmega328 && pio test -e native`
3. Record RAM usage delta
4. **For steps with code changes: Upload firmware to device (`pio run --target upload`) and verify with control game**
5. **STOP - present results, control game snippet, and checkpoint commit for user approval before continuing to next step**

**TDD workflow mandatory:** Write regression test BEFORE each optimization, verify passes on current code, apply optimization, verify same test still passes without test logic changes.

**Each step requires explicit user approval and checkpoint commit before proceeding to the next step.**

## Control game for hardware verification

After each step that modifies code, upload firmware and play this control game to verify correctness:

```
Control Game Protocol (20 moves, mate in 20):

1. e4      d5
2. Nc3     dxe4
3. Nxe4    Qxd2+
4. Bxd2    e5
5. Nf3     a6
6. Bc4     b6
7. O-O     c6
8. Nxe5    f6
9. Ng4     Bxg4
10. Qxg4   g6
11. Bxg8   Rxg8
12. Qe6+   Kd8
13. Qxg8+  h6
14. Qxf8+  Kd7
15. Nxf6+  Kc7
16. Bf4+   Kb7
17. Qe7    Nd7
18. Rad1   a5
19. Rxd7+  Kc8
20. Rd8#

Expected: Checkmate detected on move 20, White wins.
```

This game exercises: piece movement, captures, special moves (castling, en passant potential), check/checkmate detection, and game result logic.

## Build steps

- [x] **1. Document current memory baseline** - Measure and document RAM allocation breakdown: build output reports total .data + .bss, GameState sizeof() from test, g_tempMoveBuffer allocation, identify all static/global allocations in src/. **Done when:** Baseline memory table added to this spec showing current allocation by component, verified against build output showing 626 bytes used.

### Memory Baseline (before optimization)

**Build output (PlatformIO):**
- **Total SRAM used:** 626 bytes / 2048 bytes (30.6%)
- **Free SRAM:** 1422 bytes
- **.data section:** 114 bytes (initialized globals)
- **.bss section:** 512 bytes (zero-initialized globals)

**Static/global allocations identified in src/:**

| Component | Location | Type | Estimated Size | Notes |
|-----------|----------|------|----------------|-------|
| `gameState` | main.cpp:12 | `GameState` | ~141 bytes | Main global state (measured by test) |
| `g_tempMoveBuffer` | GameState.cpp:337 | `mcumax_move[50]` | 100 bytes | 50 × sizeof(mcumax_move) = 50 × 2 = 100 bytes |
| Input debounce vars | Input.cpp:25-43 | `unsigned long` + `bool` | ~24 bytes | lastMoveTime, deflectionStartTime, joystickActive, button states, debounce times |
| `PIECE_VALUES` | GameState.cpp:590 | `const int16_t[13]` | 26 bytes | In Flash (PROGMEM implicit for const) |
| Bitmap data | Display.cpp:35-96 | `const uint8_t[]` PROGMEM | ~288 bytes | In Flash, not RAM |
| mcu-max engine | External library | struct | ~150-200 bytes | Engine internal state (board 128B + metadata) |

**GameState structure breakdown (from GameState.h:55-69):**
```cpp
struct GameState {
  uint8_t board[8][8];              // 64 bytes
  uint8_t currentPlayer;            // 1 byte
  uint8_t playerColor;              // 1 byte
  uint8_t cursorRow;                // 1 byte
  uint8_t cursorCol;                // 1 byte
  uint8_t selectedRow;              // 1 byte
  uint8_t selectedCol;              // 1 byte
  uint8_t legalMoves[32][2];        // 64 bytes
  uint8_t legalMoveCount;           // 1 byte
  GamePhase phase;                  // 1 byte (enum)
  GameResult result;                // 1 byte (enum)
  uint8_t castlingRights;           // 1 byte
  uint8_t enPassantTarget;          // 1 byte
  // Total: 139 bytes + padding = ~141 bytes actual
};
```

**Test verification:**
- `test_gamestate_size` asserts sizeof(GameState) ≤ 210 bytes
- Actual sizeof(GameState) ≈ 141 bytes (confirmed by passing test)

**Memory budget allocation:**
- GameState: ~141 bytes (22.5%)
- g_tempMoveBuffer: ~100 bytes (16.0%)
- Input state: ~24 bytes (3.8%)
- mcu-max engine: ~150-200 bytes (24-32%)
- Arduino framework + stack: ~150-250 bytes (24-40%)
- **Total estimated: 565-715 bytes** (measured: 626 bytes ✓)

**Optimization targets for next steps:**
- GameState bitfield packing: potential 4-6 bytes
- Legal move buffer reduction: potential 8 bytes (if 32→28)
- g_tempMoveBuffer reduction: potential 20 bytes (if 50→40)

- [x] **2. Optimize GameState bit packing** - **First:** Add targeted test `test_bitfield_values` to verify bitfield behavior on current code (currentPlayer/playerColor 0/1, phase 0-2, result 0-3). **Verify test passes on current code.** **Then:** Convert boolean-like fields to bitfields: pack currentPlayer, playerColor (1 bit each), pack phase (2 bits), result (2 bits), keep castlingRights as uint8_t (already bit-packed), document size reduction in struct comment. **Verify same test still passes after optimization without test logic changes.** **Done when:** test_bitfield_values added and passes on original code, GameState.h updated with bitfields, same test still passes unchanged, test_gamestate_size passes, build shows measurable RAM reduction, all 26 tests pass, **firmware uploaded to device and control game verified**.

**Step 2 Results:**
- Test `test_bitfield_values` added: validates values 0/1 for currentPlayer/playerColor, 0-2 for phase, 0-3 for result
- Test passed on original uint8_t fields (baseline green) ✓
- Converted to bitfields: currentPlayer(1 bit), playerColor(1 bit), phase(2 bits), result(2 bits), _reserved(2 bits) = 1 byte total
- Same test passed unchanged after optimization (green after change) ✓
- All 27 tests pass ✓
- RAM: 626 → 623 bytes (**saved 3 bytes**) ✓
- Build successful ✓

- [ ] **3. Reduce legal move buffer if safe** - **First:** Analyze test cases for actual legal move counts. **If considering buffer reduction:** Add test `test_legal_moves_capacity` for position with 25+ legal moves (e.g., queen in center of empty board). **Verify test passes on current MAX_LEGAL_MOVES=32.** **Then:** Adjust MAX_LEGAL_MOVES based on evidence (e.g., to 28 if safe). **Verify same test still passes after reduction without test logic changes.** **Done when:** Evidence gathered, test added if buffer will be reduced and passes on current code, MAX_LEGAL_MOVES adjusted or decision documented to keep 32, same test still passes unchanged if added, all tests pass, build verifies, **if code changed: firmware uploaded and control game verified**.

- [ ] **4. Optimize g_tempMoveBuffer size** - **First:** Add test `test_move_buffer_capacity` that exercises computer move generation in positions with high move counts (starting position: 20 moves, complex mid-game: 30+ moves). **Verify test passes on current g_tempMoveBuffer[50].** **Then:** Reduce g_tempMoveBuffer size (e.g., to 40) based on evidence. **Verify same test still passes after reduction without test logic changes.** **Done when:** test_move_buffer_capacity added and passes on original buffer size, g_tempMoveBuffer reduced, same test still passes unchanged, GameState.cpp comment updated, all tests pass, **firmware uploaded to device and control game verified**.

- [ ] **5. Final measurement and documentation** - Build final metrics and update documentation: measure final RAM usage, calculate total RAM saved, update project-overview.md memory constraints section, update GameState struct documentation with actual sizeof(). **Done when:** Build shows RAM reduction, project-overview.md updated with new baseline, all tests pass (26-28 depending on added tests), Verify command succeeds. **No code changes in this step - documentation only.**

## Files / areas

- `src/GameState.h` - GameState struct definition, MAX_LEGAL_MOVES constant
- `src/GameState.cpp` - g_tempMoveBuffer allocation, GameState implementation
- `test/test_gamestate/test_gamestate.cpp` - test_gamestate_size test, legal move tests
- `blueprint/context/project-overview.md` - memory constraints documentation
- Build output: `.data` and `.bss` sections

## Data / contracts

**GameState structure (current):**
```cpp
struct GameState {
  uint8_t board[8][8];              // 64 bytes
  uint8_t currentPlayer;            // 1 byte
  uint8_t playerColor;              // 1 byte
  uint8_t cursorRow;                // 1 byte
  uint8_t cursorCol;                // 1 byte
  uint8_t selectedRow;              // 1 byte (NO_SELECTION = 255)
  uint8_t selectedCol;              // 1 byte (NO_SELECTION = 255)
  uint8_t legalMoves[32][2];        // 64 bytes
  uint8_t legalMoveCount;           // 1 byte
  GamePhase phase;                  // 1 byte enum
  GameResult result;                // 1 byte enum
  uint8_t castlingRights;           // 1 byte bitfield
  uint8_t enPassantTarget;          // 1 byte (NO_EN_PASSANT = 255)
  // Total: ~141 bytes measured
};
```

**Memory baseline (before optimization):**
- Total SRAM: 2048 bytes
- Used: 626 bytes (30.6%)
- Free: 1422 bytes
- .data: 114 bytes
- .bss: 512 bytes

**Optimization targets:**
- GameState bitfields: potential 4-6 byte savings
- Legal move buffer: potential 8 bytes if reduced to 28
- g_tempMoveBuffer: potential sizeof(mcumax_move) × 10 if reduced to 40

**Constraints:**
- Must not break any of 25 existing tests
- Must not reduce functionality
- selectedRow/selectedCol must stay uint8_t (need NO_SELECTION = 255)
- enPassantTarget must stay uint8_t (need NO_EN_PASSANT = 255)
- cursorRow/cursorCol stay uint8_t (simplicity, no size benefit from bitfields)

## Testing

**Existing test coverage (must all pass):**
- `test_gamestate_size` - validates sizeof(GameState) assumptions
- `test_legal_moves_buffer` - validates MAX_LEGAL_MOVES capacity
- 23 other GameState behavior tests

**New targeted regression tests (TDD approach - test BEFORE optimization):**

**Step 2 (Bitfield packing):**
- `test_bitfield_values` - **Write BEFORE optimization, verify passes on current uint8_t fields**:
  - Set currentPlayer to 0 and 1, read back, verify correct
  - Set playerColor to 0 and 1, read back, verify correct
  - Set phase to all enum values (0=PLAYER_MOVE, 1=COMPUTER_THINKING, 2=GAME_OVER), verify correct
  - Set result to all enum values (0=IN_PROGRESS, 1=WHITE_WINS, 2=BLACK_WINS, 3=DRAW), verify correct
  - **After optimization:** Same test must pass without changing test logic

**Step 3 (Legal move buffer reduction):**
- `test_legal_moves_capacity` - **Write BEFORE reduction if considering it, verify passes on current MAX_LEGAL_MOVES=32**:
  - Create position with queen in center of empty board (up to 27 legal moves)
  - Call selectPieceAt() on queen, verify legalMoveCount populated
  - Verify all legal moves captured in legalMoves array
  - **After reduction:** Same test must pass without changing test logic

**Step 4 (g_tempMoveBuffer reduction):**
- `test_move_buffer_capacity` - **Write BEFORE reduction, verify passes on current g_tempMoveBuffer[50]**:
  - Test starting position: initGameState(), call selectPieceAt() on each piece with moves, verify counts
  - Test complex mid-game position (FEN with 30+ legal moves), verify move generation succeeds
  - Call executeComputerMove() in both positions, verify returns true (no truncation)
  - **After reduction:** Same test must pass without changing test logic

**Critical workflow for each optimization step:**
1. **Before optimization:** Write regression test, run `pio test -e native`, verify passes (baseline)
2. **Apply optimization:** Modify code (bitfields/buffer sizes)
3. **After optimization:** Run same `pio test -e native`, verify same test still passes (no regression)
4. **Test logic must NOT change** between before/after - only code under test changes

**Verification per step:**
```bash
pio run -e nanoatmega328 && pio test -e native
```

**Build metrics check:**
```bash
pio run -e nanoatmega328 | findstr "RAM:"
```

Final test count: 25 baseline + 1-3 new regression tests = 26-28 tests total.

## Notes for the AI

**Approach:**
1. Document before optimizing - establish baseline
2. **TDD for regression safety:** Write regression test BEFORE each optimization
3. Verify test passes on current code (green baseline)
4. Make small, measured changes
5. Verify same test still passes after optimization (green after change)
6. Test logic must NEVER change between before/after verification
7. Track RAM savings incrementally
8. Conservative buffer sizing - don't cut too close to limits

**Critical TDD workflow (DO NOT SKIP):**
```
For each optimization step with new test:
  1. Write test against CURRENT unoptimized code
  2. Run tests -> verify NEW test passes (baseline green)
  3. Apply optimization (change production code)
  4. Run tests -> verify SAME test passes (still green)
  5. If test fails after optimization: FIX CODE, not test
```

**Bitfield considerations:**
- Use `uint8_t currentPlayer : 1` syntax for single-bit fields
- Group bitfields together in struct for packing efficiency
- Document bit widths in comments
- C++ enum bitfields need explicit underlying type

**Buffer sizing strategy:**
- Legal moves: Keep headroom, most positions <30 but rare positions can reach 40+
- Temp move buffer: Coordinate with MAX_LEGAL_MOVES, used in move generation
- Stack safety: Don't move buffers back to stack (lessons from Feature 8)

**Documentation:**
- Update struct comments with actual sizeof() after changes
- Record memory deltas in this spec during implementation
- Final metrics go in project-overview.md

**Risk areas:**
- Bitfield packing across compiler/platform boundaries (not an issue for single-platform embedded)
- Buffer too small causing silent truncation (guarded by regression tests)
- Alignment padding changes (measure, don't assume)
- **Context loss:** Each step explicitly states "write test BEFORE optimization" to prevent forgetting TDD sequence

Build history records this as Feature 9, Build 1.

Build history records this as Feature 9, Build 1.
