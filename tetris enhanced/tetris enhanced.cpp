// tetris enhanced.cpp : This file contains the 'main' function. Program execution begins and ends there.
//


#include <SFML/Graphics.hpp>
#include <iostream>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <SFML/Audio.hpp>

using namespace sf;

const int COLS = 10;
const int ROWS = 20;
const int BLOCK_SIZE = 30;
const int SIDEBAR_WIDTH = 150;


int board[ROWS][COLS] = { 0 };

// Lookup table of SFML colors corresponding to grid values 0 through 7
const Color PIECE_COLORS[8] = {
    Color(25, 25, 30),    // Index 0: Dark gray background color for empty grid cells
    Color::Cyan,          // Index 1: Cyan color for the I-piece
    Color::Blue,          // Index 2: Blue color for the J-piece
    Color(255, 165, 0),   // Index 3: Custom RGB Orange color for the L-piece
    Color::Yellow,        // Index 4: Yellow color for the O-piece(square)
    Color::Green,         // Index 5: Green color for the S-piece
    Color::Magenta,       // Index 6: Magenta/Purple color for the T-piece
    Color::Red            // Index 7: Red color for the Z-piece
};

// 3D array defining the initial local (x, y) coordinates of the 4 blocks for each of the 7 shapes
const int SHAPES[7][4][2] = {
    {{0,1}, {1,1}, {2,1}, {3,1}}, // Shape 0: I-piece (4 blocks in a horizontal line)
    {{0,0}, {0,1}, {1,1}, {2,1}}, // Shape 1: J-piece (corner on top-left)
    {{2,0}, {0,1}, {1,1}, {2,1}}, // Shape 2: L-piece (corner on top-right)
    {{1,0}, {2,0}, {1,1}, {2,1}}, // Shape 3: O-piece (2x2 square)
    {{1,0}, {2,0}, {0,1}, {1,1}}, // Shape 4: S-piece (stepped right)
    {{1,0}, {0,1}, {1,1}, {2,1}}, // Shape 5: T-piece (T-shape pointing up)
    {{0,0}, {1,0}, {1,1}, {2,1}}  // Shape 6: Z-piece (stepped left)
};

// Structure grouping all data needed for a single active or queued tetromino
struct Piece {
    int type;       // Stores which shape this piece is (0 to 6)
    int x, y;       // Stores the piece's top-left anchor position on the 10x20 board grid
    int blocks[4][2]; // Stores the current local (x, y) offsets of its 4 individual blocks
};

// Function that checks whether a piece's current position and rotation are legal
bool isValidPosition(const Piece& p) {
    // Loop through all 4 blocks that make up the piece
    for (int i = 0; i < 4; i++) {
        // Calculate the block's actual column on the main board
        int bx = p.x + p.blocks[i][0];
        // Calculate the block's actual row on the main board
        int by = p.y + p.blocks[i][1];

        // Return false if the block goes past the left wall, right wall, or floor
        if (bx < 0 || bx >= COLS || by >= ROWS) {
            return false;
        }
        // If the block is inside the visible board vertically, check if that grid cell is already occupied
        if (by >= 0 && board[by][bx] != 0) {
            return false;
        }
    }
    return true;
}

// Function to rotate a piece 90 degrees clockwise
void rotatePiece(Piece& p) {
    // Exit immediately if the piece is an O-piece (type 3), since squares don't rotate
    if (p.type == 3) return;

    // Make a temporary copy of the piece so we can test the rotation before applying it
    Piece rotated = p;
    // Define the local pivot point (1, 1) around which the blocks will rotate
    int px = 1, py = 1;
    // Loop through all 4 blocks in the piece
    for (int i = 0; i < 4; i++) {
        // Find the block's X distance relative to the pivot
        int relX = p.blocks[i][0] - px;
        // Find the block's Y distance relative to the pivot
        int relY = p.blocks[i][1] - py;
        // Apply 90-degree clockwise rotation formula for new local X: pivotX - relY
        rotated.blocks[i][0] = px - relY;
        // Apply 90-degree clockwise rotation formula for new local Y: pivotY + relX
        rotated.blocks[i][1] = py + relX;
    }

    // If the rotated piece fits without colliding, overwrite the original piece
    if (isValidPosition(rotated)) {
        p = rotated;
    }
    else {
        // Otherwise, try a 1-cell "wall kick" to the right
        rotated.x += 1;
        // If shifting right makes it fit, apply the rotation and exit
        if (isValidPosition(rotated)) { p = rotated; return; }
        // If shifting right failed, shift 2 cells left (1 cell left of original position)
        rotated.x -= 2;
        // If shifting left makes it fit, apply the rotation and exit
        if (isValidPosition(rotated)) { p = rotated; return; }
    }
}

// Function to permanently write a landed piece's blocks into the board array
void lockPiece(const Piece& p) {
    // Loop through each of the 4 blocks in the piece
    for (int i = 0; i < 4; i++) {
        // Calculate the block's final column on the board
        int bx = p.x + p.blocks[i][0];
        // Calculate the block's final row on the board
        int by = p.y + p.blocks[i][1];
        // Ensure the block is within array bounds before writing to memory
        if (by >= 0 && by < ROWS && bx >= 0 && bx < COLS) {
            // Store (type + 1) so it maps to indices 1-7 in PIECE_COLORS (0 is reserved for empty)
            board[by][bx] = p.type + 1;
        }
    }
}

// Function to detect completed horizontal rows, erase them, and shift upper rows down
int clearLines() {
    // Keep track of how many rows are cleared during this check
    int linesCleared = 0;
    // Scan the board from the bottom row (ROWS - 1) up to the top row (0)
    for (int r = ROWS - 1; r >= 0; r--) {
        // Assume the current row is full until an empty cell is found
        bool full = true;
        // Check every column in row 'r'
        for (int c = 0; c < COLS; c++) {
            // If any cell equals 0, the row is incomplete
            if (board[r][c] == 0) {
                full = false;
                break; // Stop checking the rest of this row
            }
        }

        // If every cell in row 'r' was filled
        if (full) {
            // Increment the cleared line counter
            linesCleared++;
            // Loop upwards from the cleared row to row 1
            for (int rowAbove = r; rowAbove > 0; rowAbove--) {
                // Copy every cell from the row directly above into the current row
                for (int c = 0; c < COLS; c++) {
                    board[rowAbove][c] = board[rowAbove - 1][c];
                }
            }
            // Clear out the very top row (row 0) since everything shifted down
            for (int c = 0; c < COLS; c++) {
                board[0][c] = 0;
            }
            // Increment 'r' so the loop re-checks this same row index (which now holds the shifted row)
            r++;
        }
    }

    return linesCleared;
}

// Function to create and return a brand-new random tetromino at the top of the board
Piece spawnPiece() {
    // Declare a new Piece struct
    Piece p;
    // Pick a random shape index between 0 and 6
    p.type = rand() % 7;
    // Set horizontal spawn position near the middle of the 10-column board
    p.x = 3;
    // Set vertical spawn position at the very top row
    p.y = 0;
    // Copy the default block coordinates from the SHAPES lookup table into this piece
    for (int i = 0; i < 4; i++) {
        p.blocks[i][0] = SHAPES[p.type][i][0];
        p.blocks[i][1] = SHAPES[p.type][i][1];
    }
    return p;
}

int main() {
    // Seed the random number generator with the current system time so pieces are different every run
    srand(static_cast<unsigned>(time(0)));

    // Declare an SFML Music object (streams audio from disk rather than loading all into RAM)
    Music bgMusic;
    // Open "Music.wav" from the project directory
    if (bgMusic.openFromFile("Music.wav")) {
        // Set the music to loop automatically when it reaches the end of the track
        bgMusic.setLoop(true);
        // Set playback volume (0 to 100)
        bgMusic.setVolume(50.0f);
        // Start playing the background theme
        bgMusic.play();
    }
    else {
        // Print a warning to the console if Music.wav could not be opened
        std::cout << "Warning: Could not load Music.wav. Make sure it is in the project folder." << std::endl;
    }

    // Calculate total window width: 300px playfield + 150px sidebar = 450px
    int windowWidth = (COLS * BLOCK_SIZE) + SIDEBAR_WIDTH;
    // Calculate total window height: 20 rows * 30px = 600px
    int windowHeight = ROWS * BLOCK_SIZE;
    // Create the SFML window with the calculated dimensions and title
    RenderWindow window(VideoMode(windowWidth, windowHeight), "Tetris - Level 1");
    // Cap the frame rate at 60 frames per second to prevent excessive CPU usage
    window.setFramerateLimit(60);

    // Spawn the initial falling piece
    Piece current = spawnPiece();
    // Spawn the initial queued piece shown in the Next preview box
    Piece next = spawnPiece();

    // Track drops remaining until Block Skip can be used again (0 means ready immediately)
    int skipCooldown = 0;
    // Constant defining how many pieces must be dropped to recharge Block Skip
    const int SKIP_COOLDOWN_MAX = 3;

    // Create a clock to measure elapsed time for automatic downward gravity
    Clock fallClock;
    // Set Level 1 gravity speed: piece drops 1 row every 0.6 seconds
    float fallDelay = 0.6f;
    // Initialize the player's score to 0
    int score = 0;
    // Flag indicating whether the game has ended
    bool gameOver = false;

    // Print game title and instructions to the background console window
    std::cout << "=== TETRIS LEVEL 1 ===" << std::endl;
    std::cout << "Controls: Left/Right = Move | Up = Rotate | Down = Soft Drop | Space = Hard Drop | Shift = Block Skip" << std::endl;
    std::cout << "Block Skip: READY" << std::endl;

    // Create a reusable square shape slightly smaller than BLOCK_SIZE to leave a 2px grid gap
    RectangleShape cellShape(Vector2f(BLOCK_SIZE - 2, BLOCK_SIZE - 2));

    // Calculate width/height of the Next Piece preview box (4x4 blocks = 120x120 pixels)
    const int PREVIEW_BOX_SIZE = 4 * BLOCK_SIZE;
    // Center the preview box horizontally inside the 150px right sidebar
    const float PREVIEW_X = (COLS * BLOCK_SIZE) + (SIDEBAR_WIDTH - PREVIEW_BOX_SIZE) / 2.0f;
    // Position the preview box 30 pixels down from the top of the window
    const float PREVIEW_Y = 30.0f;

    // Create the rectangular frame for the Next Piece preview box
    RectangleShape previewFrame(Vector2f(PREVIEW_BOX_SIZE, PREVIEW_BOX_SIZE));
    // Set the screen coordinates of the preview box
    previewFrame.setPosition(PREVIEW_X, PREVIEW_Y);
    // Fill the preview box background with a dark shade
    previewFrame.setFillColor(Color(20, 20, 25));
    // Give the preview box a 2-pixel border
    previewFrame.setOutlineThickness(2.0f);
    // Set the default border color to muted gray-blue
    previewFrame.setOutlineColor(Color(70, 70, 85));

    // Create a small rectangular bar shape to represent each of the 3 Block Skip charge pips
    RectangleShape pipShape(Vector2f(32.0f, 12.0f));
    // Give each charge pip a 1.5-pixel outline
    pipShape.setOutlineThickness(1.5f);
    // Set the outline color of each pip
    pipShape.setOutlineColor(Color(80, 80, 95));

    // Main game loop: continues running as long as the SFML window stays open
    while (window.isOpen()) {
        Event event;
        // Poll all pending events from the OS queue
        while (window.pollEvent(event)) {
            // If the user clicks the window's 'X' close button, close the window
            if (event.type == Event::Closed) {
                window.close();
            }

            // Process single-press keyboard inputs only if the game is still active
            if (!gameOver && event.type == Event::KeyPressed) {
                // Create a copy of the current piece to test movement before committing
                Piece test = current;

                // Left Arrow: test moving 1 column left
                if (event.key.code == Keyboard::Left) {
                    test.x -= 1;
                    // Apply move if valid
                    if (isValidPosition(test)) current = test;
                }
                // Right Arrow: test moving 1 column right
                else if (event.key.code == Keyboard::Right) {
                    test.x += 1;
                    // Apply move if valid
                    if (isValidPosition(test)) current = test;
                }
                // Up Arrow: rotate the active piece clockwise
                else if (event.key.code == Keyboard::Up) {
                    rotatePiece(current);
                }
                // Down Arrow: soft drop 1 row down
                else if (event.key.code == Keyboard::Down) {
                    test.y += 1;
                    if (isValidPosition(test)) {
                        current = test;
                        // Reset the gravity timer so it doesn't double-drop immediately
                        fallClock.restart();
                    }
                }
                // Spacebar: hard drop straight down to the lowest valid row
                else if (event.key.code == Keyboard::Space) {
                    // Keep shifting 'test' down by 1 row until it hits a block or the floor
                    while (isValidPosition(test)) {
                        current = test;
                        test.y += 1;
                    }
                    // Reset the gravity clock so the piece locks cleanly on the next tick
                    fallClock.restart();
                }
                // Left Shift or Right Shift: trigger the Block Skip ability
                else if (event.key.code == Keyboard::LShift || event.key.code == Keyboard::RShift) {
                    // Check if the cooldown has reached 0 (ready to use)
                    if (skipCooldown == 0) {
                        // Save the type of the piece being skipped
                        int skippedType = next.type;
                        // Generate a new next piece
                        next = spawnPiece();
                        // Re-roll if the random generator picked the exact same piece type
                        while (next.type == skippedType) {
                            next = spawnPiece();
                        }
                        // Set cooldown to 3 drops required before the next skip
                        skipCooldown = SKIP_COOLDOWN_MAX;
                        // Log activation to the console
                        std::cout << "Block Skip used! Drop 3 pieces to recharge." << std::endl;
                    }
                    else {
                        // Inform the player via console how many drops remain
                        std::cout << "Block Skip on cooldown: " << skipCooldown << " drop(s) remaining." << std::endl;
                    }
                }
            }
        }

        // Check if enough time has passed for gravity to pull the piece down 1 row
        if (!gameOver && fallClock.getElapsedTime().asSeconds() >= fallDelay) {
            // Create a test copy 1 row lower
            Piece test = current;
            test.y += 1;

            // If the space below is clear, move the piece down
            if (isValidPosition(test)) {
                current = test;
            }
            else {
                // Otherwise, the piece has landed—lock it permanently onto the board
                lockPiece(current);

                // If Block Skip is currently recharging, decrement its cooldown counter by 1
                if (skipCooldown > 0) {
                    skipCooldown--;
                    // Notify the player in the console when it finishes recharging or updates
                    if (skipCooldown == 0) {
                        std::cout << "Block Skip: READY!" << std::endl;
                    }
                    else {
                        std::cout << "Block Skip recharging: " << skipCooldown << " drop(s) remaining." << std::endl;
                    }
                }

                // Check for and clear any completed horizontal lines
                int cleared = clearLines();
                // If at least 1 line was cleared, add 100 points per line and print to console
                if (cleared > 0) {
                    score += cleared * 100;
                    std::cout << "Lines cleared: " << cleared << " | Score: " << score << std::endl;
                }

                // Move the queued 'next' piece into play as the new 'current' piece
                current = next;
                // Generate a fresh piece for the 'next' preview slot
                next = spawnPiece();

                // If the newly spawned piece immediately collides with existing blocks, the board is full
                if (!isValidPosition(current)) {
                    gameOver = true;
                    std::cout << "GAME OVER! Final Score: " << score << std::endl;
                }
            }
            // Restart the gravity timer for the next fall interval
            fallClock.restart();
        }

        // Clear the previous frame with a dark background color
        window.clear(Color(15, 15, 20));

        // 1. Render the 10x20 grid and all previously locked blocks
        for (int r = 0; r < ROWS; r++) {
            for (int c = 0; c < COLS; c++) {
                // Position the cell at (column * 30 + 1px padding, row * 30 + 1px padding)
                cellShape.setPosition(c * BLOCK_SIZE + 1, r * BLOCK_SIZE + 1);
                // Set cell color based on the board value (0 = empty dark gray, 1-7 = block color)
                cellShape.setFillColor(PIECE_COLORS[board[r][c]]);
                // Draw the cell to the hidden frame buffer
                window.draw(cellShape);
            }
        }

        // 2. Render the currently falling piece on top of the grid
        if (!gameOver) {
            // Set the block color to match the active piece's type
            cellShape.setFillColor(PIECE_COLORS[current.type + 1]);
            // Loop through all 4 blocks of the falling piece
            for (int i = 0; i < 4; i++) {
                // Calculate board column
                int bx = current.x + current.blocks[i][0];
                // Calculate board row
                int by = current.y + current.blocks[i][1];
                // Only draw blocks that are at or below row 0 (visible inside the playfield)
                if (by >= 0) {
                    cellShape.setPosition(bx * BLOCK_SIZE + 1, by * BLOCK_SIZE + 1);
                    window.draw(cellShape);
                }
            }
        }

        // 3. Render the Next Piece preview box in the right sidebar
        // Change the preview box outline to bright Cyan when Block Skip is ready, or muted gray while recharging
        previewFrame.setOutlineColor(skipCooldown == 0 ? Color::Cyan : Color(70, 70, 85));
        // Draw the preview box frame
        window.draw(previewFrame);

        // Calculate horizontal centering offset: 4-wide pieces (I=0, O=3) need 0 offset; 3-wide pieces shift right by half a block
        float xOffset = (next.type == 0 || next.type == 3) ? 0.0f : (BLOCK_SIZE / 2.0f);
        // Shift down by 1 block height to center the piece vertically inside the 4-block-tall box
        float yOffset = BLOCK_SIZE;

        // Set the fill color for the queued next piece
        cellShape.setFillColor(PIECE_COLORS[next.type + 1]);
        // Draw each of the 4 blocks of the queued piece inside the preview box
        for (int i = 0; i < 4; i++) {
            float px = PREVIEW_X + xOffset + (next.blocks[i][0] * BLOCK_SIZE) + 1;
            float py = PREVIEW_Y + yOffset + (next.blocks[i][1] * BLOCK_SIZE) + 1;
            cellShape.setPosition(px, py);
            window.draw(cellShape);
        }

        // 4. Render the 3 Block Skip charge pips directly below the preview box
        // Calculate how many pips are currently charged (0, 1, 2, or 3)
        int chargedPips = SKIP_COOLDOWN_MAX - skipCooldown;
        // Loop through all 3 pip slots from left to right
        for (int i = 0; i < SKIP_COOLDOWN_MAX; i++) {
            // Space each 32px pip 44px apart horizontally, 16px below the preview box
            pipShape.setPosition(PREVIEW_X + i * 44.0f, PREVIEW_Y + PREVIEW_BOX_SIZE + 16.0f);
            // Check if this pip slot is charged
            if (i < chargedPips) {
                // Color all 3 pips bright green when ready, or amber-yellow while charging
                pipShape.setFillColor(skipCooldown == 0 ? Color(50, 220, 120) : Color(230, 180, 40));
            }
            else {
                // Fill uncharged pip slots with a dark inactive color
                pipShape.setFillColor(Color(30, 30, 38));
            }
            window.draw(pipShape);
        }

        window.display();
    }

    return 0;
}