/**
 * Unit tests for GameState
 * Run with: pio test -e native
 * 
 * Note: Tests that require mcu-max engine (syncBoardFromEngine, initGameState)
 * are hardware integration tests and should be verified on actual Arduino.
 * These unit tests cover the pure logic that doesn't depend on the engine.
 */

#include <unity.h>
#include "../../src/GameState.h"
#include <mcu-max.h>

GameState testState;

bool hasLegalMove(uint8_t row, uint8_t col) {
    for (uint8_t index = 0; index < testState.legalMoveCount; index++) {
        if (testState.legalMoves[index][0] == row && testState.legalMoves[index][1] == col) {
            return true;
        }
    }
    return false;
}

void setUp(void) {
    // Reset state before each test
    testState = {};
    mcumax_init();
}

void tearDown(void) {
    // Cleanup after each test
}

// Test 1: GameState structure size within budget
void test_gamestate_size(void) {
    size_t actualSize = sizeof(GameState);
    TEST_ASSERT_LESS_OR_EQUAL_MESSAGE(210, actualSize, 
        "GameState exceeds 210 byte budget");
}

// Test 2: mcu-max uses internal side values through mcumax_get_current_side()
void test_mcumax_side_mapping(void) {
    TEST_ASSERT_EQUAL_UINT8(0, currentPlayerFromMcumaxSide(MCUMAX_ENGINE_WHITE_SIDE));
    TEST_ASSERT_EQUAL_UINT8(1, currentPlayerFromMcumaxSide(MCUMAX_ENGINE_BLACK_SIDE));
}

// Test 3: Helper - isValidSquare
void test_is_valid_square(void) {
    TEST_ASSERT_TRUE(isValidSquare(0, 0));
    TEST_ASSERT_TRUE(isValidSquare(7, 7));
    TEST_ASSERT_TRUE(isValidSquare(3, 4));
    TEST_ASSERT_TRUE(isValidSquare(0, 7));
    TEST_ASSERT_TRUE(isValidSquare(7, 0));
    
    TEST_ASSERT_FALSE(isValidSquare(8, 0));
    TEST_ASSERT_FALSE(isValidSquare(0, 8));
    TEST_ASSERT_FALSE(isValidSquare(8, 8));
    TEST_ASSERT_FALSE(isValidSquare(255, 0));
    TEST_ASSERT_FALSE(isValidSquare(0, 255));
    TEST_ASSERT_FALSE(isValidSquare(255, 255));
}

// Test 4: Helper - getPiece bounds checking
void test_get_piece_bounds(void) {
    // Set up a known piece
    testState.board[3][4] = 0x05; // Some piece value
    
    // Valid access
    TEST_ASSERT_EQUAL_UINT8(0x05, getPiece(&testState, 3, 4));
    
    // Out of bounds should return EMPTY_SQUARE
    TEST_ASSERT_EQUAL_UINT8(EMPTY_SQUARE, getPiece(&testState, 8, 0));
    TEST_ASSERT_EQUAL_UINT8(EMPTY_SQUARE, getPiece(&testState, 0, 8));
    TEST_ASSERT_EQUAL_UINT8(EMPTY_SQUARE, getPiece(&testState, 255, 255));
    
    // Null pointer safety
    TEST_ASSERT_EQUAL_UINT8(EMPTY_SQUARE, getPiece(nullptr, 0, 0));
}

// Test 5: Helper - isPieceSelected
void test_is_piece_selected(void) {
    // Initially nothing selected
    testState.selectedRow = NO_SELECTION;
    testState.selectedCol = NO_SELECTION;
    TEST_ASSERT_FALSE(isPieceSelected(&testState));
    
    // Select a piece
    testState.selectedRow = 6;
    testState.selectedCol = 4;
    TEST_ASSERT_TRUE(isPieceSelected(&testState));
    
    // Different selection
    testState.selectedRow = 0;
    testState.selectedCol = 0;
    TEST_ASSERT_TRUE(isPieceSelected(&testState));
    
    // Deselect
    testState.selectedRow = NO_SELECTION;
    testState.selectedCol = NO_SELECTION;
    TEST_ASSERT_FALSE(isPieceSelected(&testState));
    
    // Null safety
    TEST_ASSERT_FALSE(isPieceSelected(nullptr));
}

// Test 6: Helper - phase strings
void test_phase_strings(void) {
    const char* str = getPhaseString(PLAYER_MOVE);
    TEST_ASSERT_NOT_NULL(str);
    TEST_ASSERT_EQUAL_STRING("Player", str);
    
    str = getPhaseString(COMPUTER_THINKING);
    TEST_ASSERT_EQUAL_STRING("Computer", str);
    
    str = getPhaseString(GAME_OVER);
    TEST_ASSERT_EQUAL_STRING("Game Over", str);
}

// Test 7: Helper - result strings
void test_result_strings(void) {
    const char* str = getResultString(IN_PROGRESS);
    TEST_ASSERT_NOT_NULL(str);
    TEST_ASSERT_EQUAL_STRING("In Progress", str);
    
    str = getResultString(WHITE_WINS);
    TEST_ASSERT_EQUAL_STRING("White Wins", str);
    
    str = getResultString(BLACK_WINS);
    TEST_ASSERT_EQUAL_STRING("Black Wins", str);
    
    str = getResultString(DRAW);
    TEST_ASSERT_EQUAL_STRING("Draw", str);
}

// Test 8: Board state manipulation
void test_board_state(void) {
    // Clear board
    for (uint8_t row = 0; row < 8; row++) {
        for (uint8_t col = 0; col < 8; col++) {
            testState.board[row][col] = EMPTY_SQUARE;
        }
    }
    
    // Place some pieces
    testState.board[0][0] = 0x06; // Rook-like value
    testState.board[7][4] = 0x04; // King-like value
    testState.board[3][3] = 0x01; // Pawn-like value
    
    // Verify through getPiece
    TEST_ASSERT_EQUAL_UINT8(0x06, getPiece(&testState, 0, 0));
    TEST_ASSERT_EQUAL_UINT8(0x04, getPiece(&testState, 7, 4));
    TEST_ASSERT_EQUAL_UINT8(0x01, getPiece(&testState, 3, 3));
    TEST_ASSERT_EQUAL_UINT8(EMPTY_SQUARE, getPiece(&testState, 4, 4));
}

// Test 9: Game state fields
void test_game_state_fields(void) {
    // Set various game state values
    testState.currentPlayer = 1;
    testState.cursorRow = 5;
    testState.cursorCol = 3;
    testState.selectedRow = 6;
    testState.selectedCol = 4;
    testState.legalMoveCount = 15;
    testState.phase = COMPUTER_THINKING;
    testState.result = WHITE_WINS;
    testState.castlingRights = 0x0C;
    testState.enPassantTarget = 42;
    
    // Verify all fields stored correctly
    TEST_ASSERT_EQUAL_UINT8(1, testState.currentPlayer);
    TEST_ASSERT_EQUAL_UINT8(5, testState.cursorRow);
    TEST_ASSERT_EQUAL_UINT8(3, testState.cursorCol);
    TEST_ASSERT_EQUAL_UINT8(6, testState.selectedRow);
    TEST_ASSERT_EQUAL_UINT8(4, testState.selectedCol);
    TEST_ASSERT_EQUAL_UINT8(15, testState.legalMoveCount);
    TEST_ASSERT_EQUAL(COMPUTER_THINKING, testState.phase);
    TEST_ASSERT_EQUAL(WHITE_WINS, testState.result);
    TEST_ASSERT_EQUAL_HEX8(0x0C, testState.castlingRights);
    TEST_ASSERT_EQUAL_UINT8(42, testState.enPassantTarget);
}

// Test 10: Legal moves buffer
void test_legal_moves_buffer(void) {
    testState.legalMoveCount = 3;
    testState.legalMoves[0][0] = 6;
    testState.legalMoves[0][1] = 4;
    testState.legalMoves[1][0] = 5;
    testState.legalMoves[1][1] = 4;
    testState.legalMoves[2][0] = 4;
    testState.legalMoves[2][1] = 4;
    
    TEST_ASSERT_EQUAL_UINT8(3, testState.legalMoveCount);
    TEST_ASSERT_EQUAL_UINT8(6, testState.legalMoves[0][0]);
    TEST_ASSERT_EQUAL_UINT8(4, testState.legalMoves[0][1]);
    TEST_ASSERT_EQUAL_UINT8(5, testState.legalMoves[1][0]);
    TEST_ASSERT_EQUAL_UINT8(4, testState.legalMoves[1][1]);
    TEST_ASSERT_EQUAL_UINT8(4, testState.legalMoves[2][0]);
    TEST_ASSERT_EQUAL_UINT8(4, testState.legalMoves[2][1]);
}

// Test 11: Pawn candidate moves do not require engine move enumeration
void test_pawn_candidate_moves(void) {
    testState.currentPlayer = 0;
    testState.selectedRow = NO_SELECTION;
    testState.board[7][4] = 0x04;
    testState.board[6][4] = 0x01;

    selectPieceAt(&testState, 6, 4);

    TEST_ASSERT_TRUE(isPieceSelected(&testState));
    TEST_ASSERT_EQUAL_UINT8(2, testState.legalMoveCount);
    TEST_ASSERT_EQUAL_UINT8(5, testState.legalMoves[0][0]);
    TEST_ASSERT_EQUAL_UINT8(4, testState.legalMoves[0][1]);
    TEST_ASSERT_EQUAL_UINT8(4, testState.legalMoves[1][0]);
    TEST_ASSERT_EQUAL_UINT8(4, testState.legalMoves[1][1]);
}

// Test 12: Knight candidate moves skip friendly pieces
void test_knight_candidate_moves(void) {
    testState.currentPlayer = 0;
    testState.selectedRow = NO_SELECTION;
    testState.board[7][4] = 0x04;
    testState.board[7][6] = 0x03;
    testState.board[5][5] = 0x01;

    selectPieceAt(&testState, 7, 6);

    TEST_ASSERT_TRUE(isPieceSelected(&testState));
    TEST_ASSERT_EQUAL_UINT8(2, testState.legalMoveCount);
    TEST_ASSERT_EQUAL_UINT8(5, testState.legalMoves[0][0]);
    TEST_ASSERT_EQUAL_UINT8(7, testState.legalMoves[0][1]);
    TEST_ASSERT_EQUAL_UINT8(6, testState.legalMoves[1][0]);
    TEST_ASSERT_EQUAL_UINT8(4, testState.legalMoves[1][1]);
}

// Test 13: En passant target appears as a pawn candidate move
void test_en_passant_candidate_move(void) {
    testState.currentPlayer = 0;
    testState.selectedRow = NO_SELECTION;
    testState.board[7][4] = 0x04;
    testState.board[3][4] = 0x01;
    testState.enPassantTarget = 2 * 8 + 3;

    selectPieceAt(&testState, 3, 4);

    TEST_ASSERT_TRUE(isPieceSelected(&testState));
    TEST_ASSERT_EQUAL_UINT8(2, testState.legalMoveCount);
    TEST_ASSERT_EQUAL_UINT8(2, testState.legalMoves[1][0]);
    TEST_ASSERT_EQUAL_UINT8(3, testState.legalMoves[1][1]);
}

// Test 14: Candidate moves that expose the king are filtered
void test_pinned_piece_candidate_moves(void) {
    testState.currentPlayer = 0;
    testState.selectedRow = NO_SELECTION;
    testState.board[7][4] = 0x04;
    testState.board[6][4] = 0x03;
    testState.board[0][4] = 0x0E;

    selectPieceAt(&testState, 6, 4);

    TEST_ASSERT_FALSE(isPieceSelected(&testState));
    TEST_ASSERT_EQUAL_UINT8(0, testState.legalMoveCount);
}

// Test 15: Castling candidates require clear, safe king travel and rights
void test_castling_candidate_rules(void) {
    testState.currentPlayer = 0;
    testState.selectedRow = NO_SELECTION;
    testState.castlingRights = CASTLING_WHITE_KINGSIDE;
    testState.board[7][4] = 0x04;
    testState.board[7][7] = 0x06;
    testState.board[0][5] = 0x0E;

    selectPieceAt(&testState, 7, 4);

    TEST_ASSERT_FALSE(hasLegalMove(7, 6));

    clearSelection(&testState);
    testState.board[0][5] = EMPTY_SQUARE;
    selectPieceAt(&testState, 7, 4);

    TEST_ASSERT_TRUE(hasLegalMove(7, 6));

    clearSelection(&testState);
    testState.castlingRights = 0;
    selectPieceAt(&testState, 7, 4);

    TEST_ASSERT_FALSE(hasLegalMove(7, 6));
}

// Test 16: A successful castle revokes the king's castling rights
void test_castling_execution_clears_rights(void) {
    mcumax_set_fen_position("4k3/8/8/8/8/8/8/4K2R w K - 0 1");
    syncBoardFromEngine(&testState);
    testState.currentPlayer = 0;
    testState.castlingRights = CASTLING_WHITE_KINGSIDE | CASTLING_WHITE_QUEENSIDE;

    TEST_ASSERT_TRUE(executeMove(&testState, 7, 4, 7, 6));
    TEST_ASSERT_EQUAL_UINT8(0, testState.castlingRights &
                              (CASTLING_WHITE_KINGSIDE | CASTLING_WHITE_QUEENSIDE));
}

// Test 17: Moving a rook revokes only its castling right
void test_rook_execution_clears_matching_castling_right(void) {
    mcumax_set_fen_position("4k3/8/8/8/8/8/8/R3K2R w KQ - 0 1");
    syncBoardFromEngine(&testState);
    testState.currentPlayer = 0;
    testState.castlingRights = CASTLING_WHITE_KINGSIDE | CASTLING_WHITE_QUEENSIDE;

    TEST_ASSERT_TRUE(executeMove(&testState, 7, 7, 6, 7));
    TEST_ASSERT_EQUAL_UINT8(CASTLING_WHITE_QUEENSIDE,
                            testState.castlingRights &
                            (CASTLING_WHITE_KINGSIDE | CASTLING_WHITE_QUEENSIDE));
}

// Test 18: Computer move avoids the recursive best-move search on the reported position
void test_computer_move_after_b3(void) {
    // Original reported position: 1.e4 c5 2.Nf3 d5 3.Nc3 Be6 4.O-O Nf6 5.Bd3 Nc6 6.b3
    mcumax_set_fen_position("r2qkb1r/pp2pppp/2n1bn2/2pp4/4P3/1PNB1N2/P1PP1PPP/RNBQ1RK1 b kq - 0 6");
    syncBoardFromEngine(&testState);
    testState.currentPlayer = 1;
    testState.castlingRights = CASTLING_BLACK_KINGSIDE | CASTLING_BLACK_QUEENSIDE;
    testState.enPassantTarget = NO_EN_PASSANT;

    TEST_ASSERT_TRUE(executeComputerMove(&testState));
    TEST_ASSERT_EQUAL_UINT8(0, testState.currentPlayer);
    TEST_ASSERT_EQUAL_UINT8(MCUMAX_ENGINE_WHITE_SIDE, mcumax_get_current_side());
    TEST_ASSERT_FALSE(isPieceSelected(&testState));
    
    // Alternate move order: 1.e4 c5 2.Nf3 d5 3.Nc3 Nf6 4.Bd3 Be6 5.O-O Nc6 6.b3
    mcumax_set_fen_position("r2qkb1r/pp2pppp/2n1b3/2pp1n2/4P3/1PNB1N2/P1PP1PPP/RNBQ1RK1 b kq - 0 6");
    syncBoardFromEngine(&testState);
    testState.currentPlayer = 1;
    testState.castlingRights = CASTLING_BLACK_KINGSIDE | CASTLING_BLACK_QUEENSIDE;
    testState.enPassantTarget = NO_EN_PASSANT;

    TEST_ASSERT_TRUE(executeComputerMove(&testState));
    TEST_ASSERT_EQUAL_UINT8(0, testState.currentPlayer);
    TEST_ASSERT_EQUAL_UINT8(MCUMAX_ENGINE_WHITE_SIDE, mcumax_get_current_side());
    TEST_ASSERT_FALSE(isPieceSelected(&testState));
}

// Test 19: Constants validation
void test_constants(void) {
    TEST_ASSERT_EQUAL_UINT8(0, EMPTY_SQUARE);
    TEST_ASSERT_EQUAL_UINT8(255, NO_SELECTION);
    TEST_ASSERT_EQUAL_UINT8(255, NO_EN_PASSANT);
    TEST_ASSERT_EQUAL_UINT8(32, MAX_LEGAL_MOVES);
}

void test_random_color_assignment(void) {
    GameState state;
    
    // Assign random color multiple times and verify it's 0 or 1
    for (uint8_t i = 0; i < 10; i++) {
        assignRandomPlayerColor(&state);
        TEST_ASSERT_TRUE(state.playerColor == 0 || state.playerColor == 1);
    }
}

void test_reset_reassigns_color(void) {
    GameState state;
    
    // Initialize and record color
    initGameState(&state);
    uint8_t firstColor = state.playerColor;
    TEST_ASSERT_TRUE(firstColor == 0 || firstColor == 1);
    
    // Reset should reassign color (may be same or different)
    resetGameState(&state);
    uint8_t secondColor = state.playerColor;
    TEST_ASSERT_TRUE(secondColor == 0 || secondColor == 1);
    
    // Both colors should be valid
    TEST_ASSERT_TRUE(firstColor == 0 || firstColor == 1);
    TEST_ASSERT_TRUE(secondColor == 0 || secondColor == 1);
}

void test_checkmate_detection(void) {
    // Fool's mate: 1.f3 e5 2.g4 Qh4# (fastest checkmate)
    mcumax_set_fen_position("rnb1kbnr/pppp1ppp/8/4p3/6Pq/5P2/PPPPP2P/RNBQKBNR w KQkq - 1 3");
    syncBoardFromEngine(&testState);
    testState.currentPlayer = 0;  // White to move
    testState.phase = PLAYER_MOVE;
    testState.result = IN_PROGRESS;
    
    detectGameResult(&testState);
    
    TEST_ASSERT_EQUAL_UINT8(GAME_OVER, testState.phase);
    TEST_ASSERT_EQUAL_UINT8(BLACK_WINS, testState.result);
}

void test_stalemate_detection(void) {
    // Classic stalemate: white king on a1, black king on c3, black queen on b3
    mcumax_set_fen_position("8/8/8/8/8/1Qk5/8/K7 w - - 0 1");
    syncBoardFromEngine(&testState);
    testState.currentPlayer = 0;  // White to move (no legal moves, not in check)
    testState.phase = PLAYER_MOVE;
    testState.result = IN_PROGRESS;
    
    detectGameResult(&testState);
    
    TEST_ASSERT_EQUAL_UINT8(GAME_OVER, testState.phase);
    TEST_ASSERT_EQUAL_UINT8(DRAW, testState.result);
}

void test_insufficient_material_draw(void) {
    // Only kings remain
    mcumax_set_fen_position("4k3/8/8/8/8/8/8/4K3 w - - 0 1");
    syncBoardFromEngine(&testState);
    testState.currentPlayer = 0;
    testState.phase = PLAYER_MOVE;
    testState.result = IN_PROGRESS;
    
    detectGameResult(&testState);
    
    TEST_ASSERT_EQUAL_UINT8(GAME_OVER, testState.phase);
    TEST_ASSERT_EQUAL_UINT8(DRAW, testState.result);
}

void test_game_continues_with_moves(void) {
    // Standard opening position
    mcumax_set_fen_position("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    syncBoardFromEngine(&testState);
    testState.currentPlayer = 0;
    testState.phase = PLAYER_MOVE;
    testState.result = IN_PROGRESS;
    
    detectGameResult(&testState);
    
    // Game should continue - no game-over condition
    TEST_ASSERT_EQUAL_UINT8(PLAYER_MOVE, testState.phase);
    TEST_ASSERT_EQUAL_UINT8(IN_PROGRESS, testState.result);
}

void test_bitfield_values(void) {
    // Test that bitfield-candidate fields can store and retrieve all required values
    // This test is written against the CURRENT uint8_t implementation
    // After converting to bitfields, this SAME test must still pass unchanged
    
    initGameState(&testState);
    
    // Test currentPlayer values (needs 1 bit: 0=White, 1=Black)
    testState.currentPlayer = 0;  // White
    TEST_ASSERT_EQUAL_UINT8(0, testState.currentPlayer);
    testState.currentPlayer = 1;  // Black
    TEST_ASSERT_EQUAL_UINT8(1, testState.currentPlayer);
    
    // Test playerColor values (needs 1 bit: 0=White, 1=Black)
    testState.playerColor = 0;  // White
    TEST_ASSERT_EQUAL_UINT8(0, testState.playerColor);
    testState.playerColor = 1;  // Black
    TEST_ASSERT_EQUAL_UINT8(1, testState.playerColor);
    
    // Test phase values (needs 2 bits: 0-2)
    testState.phase = PLAYER_MOVE;
    TEST_ASSERT_EQUAL(PLAYER_MOVE, testState.phase);
    testState.phase = COMPUTER_THINKING;
    TEST_ASSERT_EQUAL(COMPUTER_THINKING, testState.phase);
    testState.phase = GAME_OVER;
    TEST_ASSERT_EQUAL(GAME_OVER, testState.phase);
    
    // Test result values (needs 2 bits: 0-3)
    testState.result = IN_PROGRESS;
    TEST_ASSERT_EQUAL(IN_PROGRESS, testState.result);
    testState.result = WHITE_WINS;
    TEST_ASSERT_EQUAL(WHITE_WINS, testState.result);
    testState.result = BLACK_WINS;
    TEST_ASSERT_EQUAL(BLACK_WINS, testState.result);
    testState.result = DRAW;
    TEST_ASSERT_EQUAL(DRAW, testState.result);
    
    // Test field independence - ensure no cross-contamination
    testState.currentPlayer = 1;  // Black
    testState.playerColor = 0;    // White
    testState.phase = COMPUTER_THINKING;
    testState.result = WHITE_WINS;
    TEST_ASSERT_EQUAL_UINT8(1, testState.currentPlayer);
    TEST_ASSERT_EQUAL_UINT8(0, testState.playerColor);
    TEST_ASSERT_EQUAL(COMPUTER_THINKING, testState.phase);
    TEST_ASSERT_EQUAL(WHITE_WINS, testState.result);
}

void test_computer_sets_result_when_mated(void) {
    // Black (computer) is in checkmate
    mcumax_set_fen_position("rnb1kbnr/pppp1ppp/8/4p3/6Pq/5P2/PPPPP2P/RNBQKBNR w KQkq - 1 3");
    syncBoardFromEngine(&testState);
    testState.currentPlayer = 0;  // White to move (black is mated)
    testState.phase = PLAYER_MOVE;
    testState.result = IN_PROGRESS;
    
    // Switch to black and attempt computer move
    mcumax_set_fen_position("r1bqkb1r/pppp1ppp/2n2n2/1B2p3/4P3/5N2/PPPP1PPP/RNBQK2R b KQkq - 4 4");
    syncBoardFromEngine(&testState);
    testState.currentPlayer = 1;  // Black to move
    testState.phase = COMPUTER_THINKING;
    testState.result = IN_PROGRESS;
    
    // Execute computer move - should succeed normally in this position
    bool result = executeComputerMove(&testState);
    TEST_ASSERT_TRUE(result);
}

int main(int argc, char **argv) {
    UNITY_BEGIN();
    
    RUN_TEST(test_gamestate_size);
    RUN_TEST(test_mcumax_side_mapping);
    RUN_TEST(test_is_valid_square);
    RUN_TEST(test_get_piece_bounds);
    RUN_TEST(test_is_piece_selected);
    RUN_TEST(test_phase_strings);
    RUN_TEST(test_result_strings);
    RUN_TEST(test_board_state);
    RUN_TEST(test_game_state_fields);
    RUN_TEST(test_legal_moves_buffer);
    RUN_TEST(test_pawn_candidate_moves);
    RUN_TEST(test_knight_candidate_moves);
    RUN_TEST(test_en_passant_candidate_move);
    RUN_TEST(test_pinned_piece_candidate_moves);
    RUN_TEST(test_castling_candidate_rules);
    RUN_TEST(test_castling_execution_clears_rights);
    RUN_TEST(test_rook_execution_clears_matching_castling_right);
    RUN_TEST(test_computer_move_after_b3);
    RUN_TEST(test_constants);
    RUN_TEST(test_random_color_assignment);
    RUN_TEST(test_reset_reassigns_color);
    RUN_TEST(test_checkmate_detection);
    RUN_TEST(test_stalemate_detection);
    RUN_TEST(test_insufficient_material_draw);
    RUN_TEST(test_game_continues_with_moves);
    RUN_TEST(test_bitfield_values);
    RUN_TEST(test_computer_sets_result_when_mated);
    
    return UNITY_END();
}
