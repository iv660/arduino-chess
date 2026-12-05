/**
 * Arduino Chess - XC Slim Pad
 * Main program entry point
 */

#include <Arduino.h>
#include "GameState.h"
#include "Display.h"
#include "Input.h"

// Global game state
GameState gameState;

/**
 * Execute one bounded computer move.
 * Called when it's the computer's turn (assumes computer is black for Feature 7).
 */
void executeComputerTurn(GameState* state) {
  if (!state) return;

  state->phase = COMPUTER_THINKING;
  drawThinkingIndicator();

  if (!executeComputerMove(state)) {
    state->phase = GAME_OVER;
    return;
  }

  state->phase = PLAYER_MOVE;
}


void setup() {
  // Initialize serial for debugging
  Serial.begin(115200);
  while (!Serial && millis() < 2000) {
    ; // Wait for serial port
  }

  Serial.println(F("\n=== Arduino Chess - Starting ==="));
  
  // Initialize display
  initDisplay();
  
  // Initialize input hardware
  initInput();
  
  // Show startup screen
  drawStartupScreen();
  Serial.println(F("Startup screen displayed"));
  Serial.println(F("Waiting for Start button..."));
  
  // Wait for Start button press
  while (!isStartButtonNewlyPressed()) {
    delay(10);  // Small delay to reduce CPU usage
  }
  
  Serial.println(F("Start button pressed!"));
  
  // Initialize game state
  initGameState(&gameState);
  
  Serial.println(F("GameState initialized"));
  Serial.print(F("Memory: "));
  Serial.print(sizeof(GameState));
  Serial.println(F(" bytes"));
  
  // Draw board and turn indicator
  drawBoard(&gameState);
  Serial.println(F("Board drawn"));
  
  drawTurnIndicator(&gameState);
  Serial.println(F("Turn indicator shown"));
  
  // If player is black (computer is white), computer moves first
  if (gameState.playerColor == 1) {
    Serial.println(F("Player is black - computer moves first"));
    executeComputerTurn(&gameState);
    drawBoard(&gameState);
    drawTurnIndicator(&gameState);
  }
  
  Serial.println(F("\nDisplay ready"));
}

void loop() {
  // Store previous cursor position
  uint8_t oldRow = gameState.cursorRow;
  uint8_t oldCol = gameState.cursorCol;
  
  // Update cursor based on joystick input
  updateCursor(&gameState);
  
  // Handle button press for piece selection and move execution
  if (isButtonNewlyPressed()) {
    if (isPieceSelected(&gameState)) {
      // Piece is already selected
      if (gameState.cursorRow == gameState.selectedRow && 
          gameState.cursorCol == gameState.selectedCol) {
        // Cancel selection - button pressed on same square
        clearSelection(&gameState);
        // Redraw board to clear selection highlights
        drawBoard(&gameState);
        drawTurnIndicator(&gameState);
      } else {
        // Execute move to cursor position
        uint8_t fromRow = gameState.selectedRow;
        uint8_t fromCol = gameState.selectedCol;
        uint8_t toRow = gameState.cursorRow;
        uint8_t toCol = gameState.cursorCol;
        
        if (executeMove(&gameState, fromRow, fromCol, toRow, toCol)) {
          // Move successful - redraw entire board and update turn indicator
          drawBoard(&gameState);
          drawTurnIndicator(&gameState);

          // Check if it's the computer's turn (computer plays opposite color)
          if (gameState.currentPlayer != gameState.playerColor) {
            executeComputerTurn(&gameState);
            // Redraw board and turn indicator after computer move
            drawBoard(&gameState);
            drawTurnIndicator(&gameState);
          }
        }
      }
    } else {
      // No piece selected - try to select piece at cursor
      selectPieceAt(&gameState, gameState.cursorRow, gameState.cursorCol);
      if (isPieceSelected(&gameState)) {
        // Piece selected successfully - move cursor to first legal move
        if (gameState.legalMoveCount > 0) {
          gameState.cursorRow = gameState.legalMoves[0][0];
          gameState.cursorCol = gameState.legalMoves[0][1];
        }
        // Redraw board to show selection highlights
        drawBoard(&gameState);
      }
    }
  }
  
  // Optimized cursor redraw: only update old and new squares to avoid flicker
  if (gameState.cursorRow != oldRow || gameState.cursorCol != oldCol) {
    // Redraw old square without cursor
    drawSquare(&gameState, oldRow, oldCol, false);
    // Draw new square with cursor
    drawSquare(&gameState, gameState.cursorRow, gameState.cursorCol, true);
  }
}
