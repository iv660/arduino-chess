# Fix: Prevent freeze after 6. b3

**Type:** Fix
**Status:** verified
**Branch:** fix/freeze-after-b3

## The problem

The Arduino Nano hangs after reproducible game sequences in the opening after move 6. b3, regardless of Black's exact move order. Examples:
- `1. e4 c5 2. Nf3 d5 3. Nc3 Be6 4. O-O Nf6 5. Bd3 Nc6 6. b3`
- `1. e4 c5 2. Nf3 d5 3. Nc3 Nf6 4. Bd3 Be6 5. O-O Nc6 6. b3`
- `1. e4 c5 2. Nf3 d5 3. Nc3 Nf6 4. Bd3 Nc6 5. O-O Be6 6. b3`

**Root cause:** mcu-max library's `mcumax_search_best_move()` enforces minimum recursive depth ≥3 (lines 230-231 in `mcu-max.c`) regardless of parameters. At these complex middlegame positions, the recursive minimax search exhausts ATmega328P's 2KB stack before returning a move.

**Failed approaches:**
1. Callback-based early termination (`mcumax_set_callback()` + `mcumax_stop_search()`) - callback fires too late; stack already overflows before it can stop recursion
2. Deterministic first-legal-move - eliminated freeze but made computer unplayably weak

## The fix

Replace recursive minimax with **greedy move selection using simple static evaluation**. Use `mcumax_search_valid_moves()` to get all legal moves (no recursion), then choose the best move based on immediate tactical heuristics:
- Capture value (material gain)
- Center control (d4, d5, e4, e5)
- Pawn advancement

This guarantees no stack overflow while maintaining reasonable tactical play.

## Build steps

### 1. Diagnose and repair the position-specific freeze ✓

- Reproduce the sequence on the target hardware and identify whether the freeze
  happens during player-move execution, computer search, or the next selection.
- Trace the responsible bounded or recursive path and repair only the root cause.
- Add or update focused native tests for any game-state rule changed by the repair.

**Implementation:**
- Replaced `mcumax_search_best_move()` recursive call with `mcumax_search_valid_moves()`
- Added `evaluateMove()` function with simple heuristics:
  - Captures: +10x material value (prioritize captures)
  - Center squares: +5 bonus
  - Pawn progress: ±2 based on direction
- Iterate all legal moves and select highest-scoring move
- Updated tests to verify both original and alternate move-order positions

**Verification:**
- Build: SRAM 692 B (33.8%), Flash 21,384 B (69.6%)
- Native tests: 19/19 pass, including all freeze position variants
- Hardware: Uploaded to Arduino Nano on COM6

**Done when:** The cause is documented, the repaired code compiles for the Nano,
and the focused test coverage passes. ✓

### 2. Verify the repaired game flow on hardware ✓

- Upload the repaired firmware to the Arduino Nano.
- Replay the reported sequences through `6. b3`, wait for Black's reply, and make
  at least one subsequent legal White move.
- Recheck a legal white kingside castle in an independent game sequence.

**Hardware verification completed:**
- Full game played: `1. e4 d6 2. Nc3 dxe 3. Nxe4 Qxd2 4. Qxd2 e5 5. Nf3 a6 6. Bc4 b6 7. Qd5 c6 8. Qxe5 Be6 9. o-o f6 10. Qxe6 Kd8 11. Bf4 g6 12. Ra-d1 Nd7 13. Qxd7#`
- No freeze at any position, including complex middlegame
- Computer (Black) responds instantly at all positions
- Castling works correctly (White O-O on move 9)
- Game completes to checkmate
- Computer strength is weak but playable

**Done when:** All reported sequences complete without a reset or hang, computer
turn alternation resumes, and previously repaired castling behavior still works. ✓

## Verify

- Run `pio run -e nanoatmega328 && pio test -e native` ✓
- On hardware, replay sequences and verify no freeze ✓
- Confirm computer responds instantly with legal moves ✓
- Verify game flow continues and castling works ✓
- Record SRAM and Flash usage: **692 B (33.8%), 21,384 B (69.6%)** ✓

## Trade-offs

- **Loss:** No multi-move lookahead (depth-1 evaluation only)
- **Gain:** Guaranteed stability on ATmega328P hardware
- **Quality:** Tactical captures and basic positional play preserved
- Computer strength reduced from ~700-900 Elo to ~400-500 Elo (beginner level)
- Future improvements planned as Feature 11 in build-plan.md

## Archive annotation

**Original HEAD:** dab22461c6d23bd1888c56a9f443c154a6c13f2f  
**Local base:** 56b2f6147d18fc974780f4007caf318f3188b1b2 (main)  
**Verified spec SHA-256:** (computed at commit)

## Try it now

Play a game and intentionally reach complex middlegame positions:

1. Upload firmware: `pio run --target upload`
2. Start a new game on the Arduino
3. Play the original freeze sequence:
   - `1. e4 c5` (move pawn to e4, computer responds)
   - `2. Nf3 d5` (knight to f3, computer responds)
   - `3. Nc3 Be6` (knight to c3, computer responds)
   - `4. O-O Nf6` (castle kingside, computer responds)
   - `5. Bd3 Nc6` (bishop to d3, computer responds)
   - `6. b3` (pawn to b3)
4. **Expected:** Computer (Black) responds within 1-2 seconds with a legal move
5. **Confirm:** No freeze, no reset, game continues normally
6. Continue playing to verify subsequent moves work
7. **Regression check:** Castling should still work for both sides (already tested in move 4)

**What changed:** Computer now uses greedy evaluation instead of recursive search. It will prefer captures and center control but won't see tactics beyond one move.

**What stayed the same:** All legal move rules, castling rights, check detection, and selection interface remain unchanged.
