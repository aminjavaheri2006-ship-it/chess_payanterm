# Chess Game - Advanced Programming Project
# بازی شطرنج - پروژه برنامه‌سازی پیشرفته

---

## 📖 English Version

### Project Overview
This is a complete chess game implemented in C++ running in a console environment. The project implements all standard chess rules, save/load functionality, and automatic detection of game-ending conditions including checkmate, stalemate, and various draw conditions.

### Complete Features List

#### Chess Rules Implementation
- All Standard Pieces: King, Queen, Rook, Bishop, Knight, Pawn with their exact movement rules
- Special Moves: 
  - Castling (both kingside and queenside)
  - En passant capture
  - Pawn promotion (Queen, Rook, Bishop, or Knight)
- Move Validation: 
  - Piece-specific movement patterns
  - Path obstruction checking
  - King safety verification (cannot move into check)
  - Turn-based play enforcement

#### Game State Management
- Turn tracking between White and Black
- Check detection with visual notification
- Checkmate and stalemate detection
- Draw conditions:
  - Threefold repetition
  - 50-move rule
  - Insufficient material

#### Save & Load System
- Save complete game state to chess_save.txt
- Load previously saved games
- Restores all game information:
  - Piece positions and types
  - Turn information
  - En passant targets
  - Castling rights
  - Half-move clock

#### User Interface
- Visual board display with algebraic coordinates
- Algebraic notation for moves (e.g., d2 d4)
- Move history tracking
- Error messages for invalid moves
- Color-coded turn indication

### How to Build

#### Prerequisites
- C++17 compiler or higher
- Windows (with UTF-8 console support) or Unix-like system

#### Compilation Commands
`bash
# Windows (MSVC)
cl /EHsc /std:c++17 main.cpp

# Linux/Mac (GCC)
g++ -std=c++17 -o shatranj_payment main.cpp
