#include <iostream>
#include <vector>
#include <string>
#include <memory>
#include <algorithm>
#include <cctype>
#include <fstream>
#include <cmath>
#include <map>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

enum class Color { WHITE, BLACK, NONE };
enum class PieceType { KING, QUEEN, ROOK, BISHOP, KNIGHT, PAWN, NONE };
enum class GameResult { ONGOING, WHITE_WINS, BLACK_WINS, DRAW_STALEMATE, DRAW_INSUFFICIENT, DRAW_REPETITION, DRAW_50MOVE };

const int BOARD_SIZE = 8;
const char COLUMNS[] = {'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h'};
const int MAX_MOVES_WITHOUT_CAPTURE = 100;

class Board;

Color getOppositeColor(Color color) {
    if (color == Color::WHITE) return Color::BLACK;
    if (color == Color::BLACK) return Color::WHITE;
    return Color::NONE;
}

bool isInBounds(int row, int col) {
    return row >= 0 && row < BOARD_SIZE && col >= 0 && col < BOARD_SIZE;
}

string positionToString(int row, int col) {
    if (!isInBounds(row, col)) return "??";
    string s;
    s += COLUMNS[col];
    s += to_string(row + 1);
    return s;
}

bool parsePosition(const string& input, int& row, int& col) {
    string trimmed = input;
    trimmed.erase(0, trimmed.find_first_not_of(" \t\n\r"));
    trimmed.erase(trimmed.find_last_not_of(" \t\n\r") + 1);

    if (trimmed.length() < 2) return false;

    char ch = (tolower(trimmed[0]));
    if (ch < 'a' || ch > 'h') return false;

    int r = 8 - (trimmed[1] - '0');
    if (r < 0 || r >= BOARD_SIZE) return false;

    int c = -1;
    for (int i = 0; i < BOARD_SIZE; i++) {
        if (COLUMNS[i] == ch) {
            c = i;
            break;
        }
    }

    if (c == -1) return false;

    row = r;
    col = c;
    return true;
}
class Piece {
protected:
    Color color;
    PieceType type;
    bool hasMoved;

public:
    Piece(Color c, PieceType t) : color(c), type(t), hasMoved(false) {}
    virtual ~Piece() = default;

    Color getColor() const { return color; }
    PieceType getType() const { return type; }
    bool getHasMoved() const { return hasMoved; }
    void setHasMoved(bool moved) { hasMoved = moved; }

    virtual bool isValidMove(const Board& board, int fromRow, int fromCol,
                             int toRow, int toCol) const = 0;
    virtual char getSymbol() const = 0;
    virtual unique_ptr<Piece> clone() const = 0;

    virtual bool canAttack(const Board& board, int fromRow, int fromCol,
                           int toRow, int toCol) const {
        return isValidMove(board, fromRow, fromCol, toRow, toCol);
    }
};

class Pawn : public Piece {
public:
    Pawn(Color c) : Piece(c, PieceType::PAWN) {}

    bool isValidMove(const Board& board, int fromRow, int fromCol,
                     int toRow, int toCol) const override;

    char getSymbol() const override {
        return (color == Color::WHITE) ? 'P' : 'p';
    }

    unique_ptr<Piece> clone() const override {
        return make_unique<Pawn>(*this);
    }
};
class Rook : public Piece {
public:
    Rook(Color c) : Piece(c, PieceType::ROOK) {}
    bool isValidMove(const Board& board, int fromRow, int fromCol,
                     int toRow, int toCol) const override;

    char getSymbol() const override {
        return (color == Color::WHITE) ? 'R' : 'r';
    }

    unique_ptr<Piece> clone() const override {
        return make_unique<Rook>(*this);
    }
};


class Knight : public Piece {
public:
    Knight(Color c) : Piece(c, PieceType::KNIGHT) {}

    bool isValidMove(const Board& board, int fromRow, int fromCol,
                     int toRow, int toCol) const override;

    char getSymbol() const override {
        return (color == Color::WHITE) ? 'N' : 'n';
    }

    unique_ptr<Piece> clone() const override {
        return make_unique<Knight>(*this);
    }
};


class Bishop : public Piece {
public:
    Bishop(Color c) : Piece(c, PieceType::BISHOP) {}

    bool isValidMove(const Board& board, int fromRow, int fromCol,
                     int toRow, int toCol) const override;

    char getSymbol() const override {
        return (color == Color::WHITE) ? 'B' : 'b';
    }

    unique_ptr<Piece> clone() const override {
        return make_unique<Bishop>(*this);
    }
};

class Queen : public Piece {
public:
    Queen(Color c) : Piece(c, PieceType::QUEEN) {}

    bool isValidMove(const Board& board, int fromRow, int fromCol,
                     int toRow, int toCol) const override;

    char getSymbol() const override {
        return (color == Color::WHITE) ? 'Q' : 'q';
    }

    unique_ptr<Piece> clone() const override {
        return make_unique<Queen>(*this);
    }
};

class King : public Piece {
public:
    King(Color c) : Piece(c, PieceType::KING) {}

    bool isValidMove(const Board& board, int fromRow, int fromCol,
                     int toRow, int toCol) const override;

    char getSymbol() const override {
        return (color == Color::WHITE) ? 'K' : 'k';
    }

    unique_ptr<Piece> clone() const override {
        return make_unique<King>(*this);
    }
};

class Board {
private:
    vector<vector<unique_ptr<Piece>>> grid;
    pair<int, int> enPassantTarget;
    Color turn;
    int halfMoveClock;


    bool whiteKingMoved;
    bool blackKingMoved;
    bool whiteRookKingsideMoved;
    bool whiteRookQueensideMoved;
    bool blackRookKingsideMoved;
    bool blackRookQueensideMoved;

public:
    Board() : enPassantTarget(-1, -1), turn(Color::WHITE), halfMoveClock(0),
              whiteKingMoved(false), blackKingMoved(false),
              whiteRookKingsideMoved(false), whiteRookQueensideMoved(false),
              blackRookKingsideMoved(false), blackRookQueensideMoved(false) {
        grid.resize(BOARD_SIZE);
        for (int i = 0; i < BOARD_SIZE; i++) {
            grid[i].resize(BOARD_SIZE);
        }
        initialize();
    }


    Board(const Board& other) : enPassantTarget(other.enPassantTarget),
                                 turn(other.turn),
                                 halfMoveClock(other.halfMoveClock),
                                 whiteKingMoved(other.whiteKingMoved),
                                 blackKingMoved(other.blackKingMoved),
                                 whiteRookKingsideMoved(other.whiteRookKingsideMoved),
                                 whiteRookQueensideMoved(other.whiteRookQueensideMoved),
                                 blackRookKingsideMoved(other.blackRookKingsideMoved),
                                 blackRookQueensideMoved(other.blackRookQueensideMoved) {
        grid.resize(BOARD_SIZE);
        for (int i = 0; i < BOARD_SIZE; i++) {
            grid[i].resize(BOARD_SIZE);
            for (int j = 0; j < BOARD_SIZE; j++) {
                if (other.grid[i][j]) {
                    grid[i][j] = other.grid[i][j]->clone();
                }
            }
        }
    }


    Board& operator=(const Board& other) {
        if (this != &other) {
            grid.resize(BOARD_SIZE);
            for (int i = 0; i < BOARD_SIZE; i++) {
                grid[i].resize(BOARD_SIZE);
                for (int j = 0; j < BOARD_SIZE; j++) {
                    grid[i][j].reset();
                    if (other.grid[i][j]) {
                        grid[i][j] = other.grid[i][j]->clone();
                    }
                }
            }
            enPassantTarget = other.enPassantTarget;
            turn = other.turn;
            halfMoveClock = other.halfMoveClock;
            whiteKingMoved = other.whiteKingMoved;
            blackKingMoved = other.blackKingMoved;
            whiteRookKingsideMoved = other.whiteRookKingsideMoved;
            whiteRookQueensideMoved = other.whiteRookQueensideMoved;
            blackRookKingsideMoved = other.blackRookKingsideMoved;
            blackRookQueensideMoved = other.blackRookQueensideMoved;
        }
        return *this;
    }

    void initialize() {
        for (int r = 0; r < BOARD_SIZE; r++) {
            for (int c = 0; c < BOARD_SIZE; c++) {
                grid[r][c].reset();
            }
        }

        for (int c = 0; c < BOARD_SIZE; c++) {
            grid[1][c] = make_unique<Pawn>(Color::BLACK);
            grid[6][c] = make_unique<Pawn>(Color::WHITE);
        }

        grid[0][0] = make_unique<Rook>(Color::BLACK);
        grid[0][1] = make_unique<Knight>(Color::BLACK);
        grid[0][2] = make_unique<Bishop>(Color::BLACK);
        grid[0][3] = make_unique<Queen>(Color::BLACK);
        grid[0][4] = make_unique<King>(Color::BLACK);
        grid[0][5] = make_unique<Bishop>(Color::BLACK);
        grid[0][6] = make_unique<Knight>(Color::BLACK);
        grid[0][7] = make_unique<Rook>(Color::BLACK);

        grid[7][0] = make_unique<Rook>(Color::WHITE);
        grid[7][1] = make_unique<Knight>(Color::WHITE);
        grid[7][2] = make_unique<Bishop>(Color::WHITE);
        grid[7][3] = make_unique<Queen>(Color::WHITE);
        grid[7][4] = make_unique<King>(Color::WHITE);
        grid[7][5] = make_unique<Bishop>(Color::WHITE);
        grid[7][6] = make_unique<Knight>(Color::WHITE);
        grid[7][7] = make_unique<Rook>(Color::WHITE);

        enPassantTarget = {-1, -1};
        turn = Color::WHITE;
        halfMoveClock = 0;
        whiteKingMoved = false;
        blackKingMoved = false;
        whiteRookKingsideMoved = false;
        whiteRookQueensideMoved = false;
        blackRookKingsideMoved = false;
        blackRookQueensideMoved = false;
    }

    Piece* getPiece(int row, int col) const {
        if (!isInBounds(row, col)) return nullptr;
        return grid[row][col].get();
    }

    void setPiece(int row, int col, unique_ptr<Piece> piece) {
        if (isInBounds(row, col)) {
            grid[row][col] = move(piece);
        }
    }


    unique_ptr<Piece> removePiece(int row, int col) {
        if (!isInBounds(row, col)) return nullptr;
        Piece* p = grid[row][col].get();
        if (p) {
            if (p->getType() == PieceType::ROOK) {
                if (row == 0 && col == 0) blackRookQueensideMoved = true;
                if (row == 0 && col == 7) blackRookKingsideMoved = true;
                if (row == 7 && col == 0) whiteRookQueensideMoved = true;
                if (row == 7 && col == 7) whiteRookKingsideMoved = true;
            }
            if (p->getType() == PieceType::KING) {
                if (p->getColor() == Color::WHITE) whiteKingMoved = true;
                else blackKingMoved = true;
            }
        }

        return move(grid[row][col]);
    }

    bool isEmpty(int row, int col) const {
        return getPiece(row, col) == nullptr;
    }

    bool isColorAt(int row, int col, Color color) const {
        Piece* p = getPiece(row, col);
        return p != nullptr && p->getColor() == color;
    }

    Color getColorAt(int row, int col) const {
        Piece* p = getPiece(row, col);
        return p ? p->getColor() : Color::NONE;
    }

    pair<int, int> getEnPassantTarget() const { return enPassantTarget; }
    void setEnPassantTarget(int row, int col) { enPassantTarget = {row, col}; }
    void clearEnPassantTarget() { enPassantTarget = {-1, -1}; }

    Color getTurn() const { return turn; }
    void setTurn(Color c) { turn = c; }
    void switchTurn() { turn = (turn == Color::WHITE) ? Color::BLACK : Color::WHITE; }

    int getHalfMoveClock() const { return halfMoveClock; }
    void setHalfMoveClock(int clock) { halfMoveClock = clock; }
    void incrementHalfMoveClock() { halfMoveClock++; }
    void resetHalfMoveClock() { halfMoveClock = 0; }

    void setWhiteKingMoved(bool moved) { whiteKingMoved = moved; }
    void setBlackKingMoved(bool moved) { blackKingMoved = moved; }
    void setWhiteRookKingsideMoved(bool moved) { whiteRookKingsideMoved = moved; }
    void setWhiteRookQueensideMoved(bool moved) { whiteRookQueensideMoved = moved; }
    void setBlackRookKingsideMoved(bool moved) { blackRookKingsideMoved = moved; }
    void setBlackRookQueensideMoved(bool moved) { blackRookQueensideMoved = moved; }

    bool getWhiteKingMoved() const { return whiteKingMoved; }
    bool getBlackKingMoved() const { return blackKingMoved; }
    bool getWhiteRookKingsideMoved() const { return whiteRookKingsideMoved; }
    bool getWhiteRookQueensideMoved() const { return whiteRookQueensideMoved; }
    bool getBlackRookKingsideMoved() const { return blackRookKingsideMoved; }
    bool getBlackRookQueensideMoved() const { return blackRookQueensideMoved; }

    pair<int, int> findKing(Color color) const {
        for (int r = 0; r < BOARD_SIZE; r++) {
            for (int c = 0; c < BOARD_SIZE; c++) {
                Piece* p = getPiece(r, c);
                if (p && p->getType() == PieceType::KING && p->getColor() == color) {
                    return {r, c};
                }
            }
        }
        return {-1, -1};
    }

    bool isUnderAttack(int row, int col, Color attackerColor) const {
        if (!isInBounds(row, col)) return false;

        for (int r = 0; r < BOARD_SIZE; r++) {
            for (int c = 0; c < BOARD_SIZE; c++) {
                Piece* p = getPiece(r, c);
                if (p && p->getColor() == attackerColor) {
                    if (p->canAttack(*this, r, c, row, col)) {
                        return true;
                    }
                }
            }
        }
        return false;
    }

    bool isSquareAttackedBy(int row, int col, Color attackerColor) const {
        return isUnderAttack(row, col, attackerColor);
    }

    bool moveLeavesKingInCheck(int fromRow, int fromCol, int toRow, int toCol) const {
        Board tempBoard = *this;

        unique_ptr<Piece> moved = tempBoard.removePiece(fromRow, fromCol);
        if (!moved) return false;

        Piece* piece = moved.get();
        if (piece && piece->getType() == PieceType::PAWN) {
            auto ep = tempBoard.getEnPassantTarget();
            if (ep.first != -1 && toRow == ep.first && toCol == ep.second) {
                int capturedRow = (piece->getColor() == Color::WHITE) ? toRow + 1 : toRow - 1;
                tempBoard.removePiece(capturedRow, toCol);
            }
        }

        tempBoard.setPiece(toRow, toCol, move(moved));
        tempBoard.clearEnPassantTarget();

        Color kingColor = getPiece(fromRow, fromCol)->getColor();
        auto kingPos = tempBoard.findKing(kingColor);
        if (kingPos.first == -1) return true;

        Color attacker = getOppositeColor(kingColor);
        return tempBoard.isUnderAttack(kingPos.first, kingPos.second, attacker);
    }

    bool hasInsufficientMaterial() const {
        vector<Piece*> whitePieces, blackPieces;
        for (int r = 0; r < BOARD_SIZE; r++) {
            for (int c = 0; c < BOARD_SIZE; c++) {
                Piece* p = getPiece(r, c);
                if (p) {
                    if (p->getColor() == Color::WHITE) whitePieces.push_back(p);
                    else blackPieces.push_back(p);
                }
            }
        }

        if (whitePieces.size() == 1 && blackPieces.size() == 1) return true;

        if (whitePieces.size() == 2 && blackPieces.size() == 1) {
            if (whitePieces[1]->getType() == PieceType::BISHOP) return true;
            if (whitePieces[1]->getType() == PieceType::KNIGHT) return true;
        }
        if (whitePieces.size() == 1 && blackPieces.size() == 2) {
            if (blackPieces[1]->getType() == PieceType::BISHOP) return true;
            if (blackPieces[1]->getType() == PieceType::KNIGHT) return true;
        }

        return false;
    }

    string getBoardState() const {
        string state;
        for (int r = 0; r < BOARD_SIZE; r++) {
            for (int c = 0; c < BOARD_SIZE; c++) {
                Piece* p = getPiece(r, c);
                if (p) {
                    state += p->getSymbol();
                } else {
                    state += '.';
                }
            }
        }
        state += (turn == Color::WHITE) ? 'W' : 'B';
        state += to_string(enPassantTarget.first) + to_string(enPassantTarget.second);
        state += whiteKingMoved ? '0' : '1';
        state += blackKingMoved ? '0' : '1';
        state += whiteRookKingsideMoved ? '0' : '1';
        state += whiteRookQueensideMoved ? '0' : '1';
        state += blackRookKingsideMoved ? '0' : '1';
        state += blackRookQueensideMoved ? '0' : '1';
        return state;
    }
};


bool Pawn::isValidMove(const Board& board, int fromRow, int fromCol,
                       int toRow, int toCol) const {
    if (!isInBounds(fromRow, fromCol) || !isInBounds(toRow, toCol)) return false;
    if (fromRow == toRow && fromCol == toCol) return false;

    int dir = (color == Color::WHITE) ? -1 : 1;
    int startRow = (color == Color::WHITE) ? 6 : 1;

    if (toCol == fromCol && toRow == fromRow + dir) {
        return board.isEmpty(toRow, toCol);
    }

    if (toCol == fromCol && toRow == fromRow + 2 * dir && fromRow == startRow) {
        return board.isEmpty(fromRow + dir, fromCol) && board.isEmpty(toRow, toCol);
    }

    if (toRow == fromRow + dir && (toCol == fromCol - 1 || toCol == fromCol + 1)) {
        if (!board.isEmpty(toRow, toCol) && board.getColorAt(toRow, toCol) != color) {
                return true;
        }
        auto ep = board.getEnPassantTarget();
        if (ep.first == toRow && ep.second == toCol) {
            int capturedRow = (color == Color::WHITE) ? toRow + 1 : toRow - 1;
            Piece* captured = board.getPiece(capturedRow, toCol);
            if (captured && captured->getType() == PieceType::PAWN &&
                captured->getColor() != color) {
                return true;
            }
        }
    }

    return false;
}

bool Rook::isValidMove(const Board& board, int fromRow, int fromCol,
                       int toRow, int toCol) const {
    if (!isInBounds(fromRow, fromCol) || !isInBounds(toRow, toCol)) return false;
    if (fromRow == toRow && fromCol == toCol) return false;

    if (fromRow != toRow && fromCol != toCol) return false;

    int rowStep = (toRow > fromRow) ? 1 : (toRow < fromRow) ? -1 : 0;
    int colStep = (toCol > fromCol) ? 1 : (toCol < fromCol) ? -1 : 0;

    int r = fromRow + rowStep;
    int c = fromCol + colStep;
    while (r != toRow || c != toCol) {
        if (!board.isEmpty(r, c)) return false;
        r += rowStep;
        c += colStep;
    }

    if (board.isEmpty(toRow, toCol) || board.getColorAt(toRow, toCol) != color) {
        return true;
    }
    return false;
}

bool Knight::isValidMove(const Board& board, int fromRow, int fromCol,
                         int toRow, int toCol) const {
    if (!isInBounds(fromRow, fromCol) || !isInBounds(toRow, toCol)) return false;
    if (fromRow == toRow && fromCol == toCol) return false;

    int dr = abs(toRow - fromRow);
    int dc = abs(toCol - fromCol);

    if (!((dr == 2 && dc == 1) || (dr == 1 && dc == 2))) return false;

    if (board.isEmpty(toRow, toCol) || board.getColorAt(toRow, toCol) != color) {
        return true;
    }
    return false;
}

bool Bishop::isValidMove(const Board& board, int fromRow, int fromCol,
                         int toRow, int toCol) const {
    if (!isInBounds(fromRow, fromCol) || !isInBounds(toRow, toCol)) return false;
    if (fromRow == toRow && fromCol == toCol) return false;

    if (abs(toRow - fromRow) != abs(toCol - fromCol)) return false;

    int rowStep = (toRow > fromRow) ? 1 : -1;
    int colStep = (toCol > fromCol) ? 1 : -1;

    int r = fromRow + rowStep;
    int c = fromCol + colStep;
    while (r != toRow && c != toCol) {
        if (!board.isEmpty(r, c)) return false;
        r += rowStep;
        c += colStep;
    }

    if (board.isEmpty(toRow, toCol) || board.getColorAt(toRow, toCol) != color) {
        return true;
    }
    return false;
}

bool Queen::isValidMove(const Board& board, int fromRow, int fromCol,
                        int toRow, int toCol) const {
    if (!isInBounds(fromRow, fromCol) || !isInBounds(toRow, toCol)) return false;
    if (fromRow == toRow && fromCol == toCol) return false;

    bool isRookMove = (fromRow == toRow || fromCol == toCol);
    bool isBishopMove = (abs(toRow - fromRow) == abs(toCol - fromCol));

    if (!isRookMove && !isBishopMove) return false;

    int rowStep = (toRow > fromRow) ? 1 : (toRow < fromRow) ? -1 : 0;
    int colStep = (toCol > fromCol) ? 1 : (toCol < fromCol) ? -1 : 0;

    int r = fromRow + rowStep;
    int c = fromCol + colStep;
    while (r != toRow || c != toCol) {
        if (!board.isEmpty(r, c)) return false;
        r += rowStep;
        c += colStep;
    }

    if (board.isEmpty(toRow, toCol) || board.getColorAt(toRow, toCol) != color) {
        return true;
    }
    return false;
}

bool King::isValidMove(const Board& board, int fromRow, int fromCol,
                       int toRow, int toCol) const {
    if (!isInBounds(fromRow, fromCol) || !isInBounds(toRow, toCol)) return false;
    if (fromRow == toRow && fromCol == toCol) return false;

    int dr = abs(toRow - fromRow);
    int dc = abs(toCol - fromCol);

    if (dr <= 1 && dc <= 1) {
        if (board.isEmpty(toRow, toCol) || board.getColorAt(toRow, toCol) != color) {
            return true;
        }
    }

    if (dr == 0 && dc == 2 && !hasMoved) {
        Color opponent = getOppositeColor(color);
        auto kingPos = board.findKing(color);

        if (kingPos.first == -1) return false;


        if (toCol == fromCol + 2) {
            Piece* rook = board.getPiece(fromRow, fromCol + 3);
            if (rook && rook->getType() == PieceType::ROOK && !rook->getHasMoved()) {
                if (board.isEmpty(fromRow, fromCol + 1) && board.isEmpty(fromRow, fromCol + 2)) {
                    if (!board.isSquareAttackedBy(fromRow, fromCol, opponent) &&
                        !board.isSquareAttackedBy(fromRow, fromCol + 1, opponent) &&
                        !board.isSquareAttackedBy(fromRow, fromCol + 2, opponent)) {
                        return true;
                    }
                }
            }
        }

        else if (toCol == fromCol - 2) {
            Piece* rook = board.getPiece(fromRow, fromCol - 4);
            if (rook && rook->getType() == PieceType::ROOK && !rook->getHasMoved()) {
                if (board.isEmpty(fromRow, fromCol - 1) && board.isEmpty(fromRow, fromCol - 2) &&
                    board.isEmpty(fromRow, fromCol - 3)) {
                    if (!board.isSquareAttackedBy(fromRow, fromCol, opponent) &&
                        !board.isSquareAttackedBy(fromRow, fromCol - 1, opponent) &&
                        !board.isSquareAttackedBy(fromRow, fromCol - 2, opponent)) {
                        return true;
                    }
                }
            }
        }
    }

    return false;
}

class Display {
public:
    void showBoard(const Board& board) {
        cout << "\n  ";
        for (int c = 0; c < BOARD_SIZE; c++) {
            cout << "  " << COLUMNS[c] << " ";
        }
        cout << endl;

        cout << "  +";
        for (int c = 0; c < BOARD_SIZE; c++) {
            cout << "---+";
        }
        cout << endl;

        for (int r = 0 ; r < BOARD_SIZE ; r++) {
            cout << (BOARD_SIZE - r) << " | ";
            for (int c = 0; c < BOARD_SIZE; c++) {
                Piece* p = board.getPiece(r, c);
                char symbol = p ? p->getSymbol() : ' ';
                cout << symbol << " | ";
            }
            cout << (BOARD_SIZE - r) << endl;

            cout << "  +";
            for (int c = 0; c < BOARD_SIZE; c++) {
                cout << "---+";
            }
            cout << endl;
        }

        cout << "  ";
        for (int c = 0; c < BOARD_SIZE; c++) {
            cout << "  " << COLUMNS[c] << " ";
        }
        cout << endl;
    }

    void showMessage(const string& msg) {
        cout << "\n[INFO] " << msg << endl;
    }

    void showError(const string& msg) {
        cout << "\n[ERROR] " << msg << endl;
    }

    void showTurn(Color color) {
        string colorName = (color == Color::WHITE) ? "WHITE" : "BLACK";
        cout << "\n" << colorName << "'s turn" << endl;
    }

    void showMove(const string& from, const string& to) {
        cout << "\nMove: " << from << " -> " << to << endl;
    }

    void showCheck(bool inCheck) {
        if (inCheck) {
            cout << "\n*** CHECK! *" << endl;
        }
    }

    void showGameResult(GameResult result, Color winner = Color::NONE) {
        cout << "\n========================================" << endl;
        switch (result) {
            case GameResult::WHITE_WINS:
                cout << "* CHECKMATE! WHITE WINS! *" << endl;
                break;
            case GameResult::BLACK_WINS:
                cout << "* CHECKMATE! BLACK WINS! ***" << endl;
                break;
            case GameResult::DRAW_STALEMATE:
                cout << "*** STALEMATE! DRAW! *" << endl;
                break;
            case GameResult::DRAW_INSUFFICIENT:
                cout << "* INSUFFICIENT MATERIAL! DRAW! *" << endl;
                break;
            case GameResult::DRAW_REPETITION:
                cout << "* THREEFOLD REPETITION! DRAW! *" << endl;
                break;
            case GameResult::DRAW_50MOVE:
                cout << "* 50-MOVE RULE! DRAW! *" << endl;
                break;
            default:
                cout << "* GAME OVER ***" << endl;
        }
        cout << "========================================" << endl;
    }

    void showPromotionOptions() {
        cout << "\nChoose promotion piece:" << endl;
        cout << "  Q - Queen" << endl;
        cout << "  R - Rook" << endl;
        cout << "  B - Bishop" << endl;
        cout << "  N - Knight" << endl;
        cout << "Enter choice: ";
    }

    void showMainMenu() {
        cout << "\n========================================" << endl;
        cout << "           CHESS GAME" << endl;
        cout << "========================================" << endl;
        cout << "  1. New Game" << endl;
        cout << "  2. Load Game" << endl;
        cout << "  3. Quit" << endl;
        cout << "========================================" << endl;
        cout << "Enter choice: ";
    }
};

class Game {
private:
    Board board;
    Display display;
    bool gameOver;
    GameResult result;
    vector<Board> boardHistory;
    vector<string> moveHistory;
    map<string, int> positionCount;

public:
    Game() : gameOver(false), result(GameResult::ONGOING) {}

    void run() {
#ifdef _WIN32
        SetConsoleOutputCP(CP_UTF8);
#endif

        while (true) {
            display.showMainMenu();
            string choice;
            getline(cin, choice);

            if (choice == "1") {
                startNewGame();
                playGame();
            } else if (choice == "2") {
                loadGame("chess_save.txt");
                playGame();
            } else if (choice == "3") {
                display.showMessage("Goodbye!");
                break;
            } else {
                display.showError("Invalid choice. Please enter 1, 2, or 3.");
            }
        }
    }

    void startNewGame() {
        board = Board();
        gameOver = false;
        result = GameResult::ONGOING;
        boardHistory.clear();
        moveHistory.clear();
        positionCount.clear();
        boardHistory.push_back(board);
        positionCount[board.getBoardState()] = 1;
    }

    void playGame() {
        display.showMessage("Welcome to Chess!");
        display.showMessage("Enter moves as: source destination (e.g., d2 d4)");
        display.showMessage("Type 'save' to save game, 'quit' to exit");

        while (!gameOver) {
            display.showBoard(board);
            display.showTurn(board.getTurn());

            Color currentColor = board.getTurn();
            auto kingPos = board.findKing(currentColor);
            bool inCheck = false;
            if (kingPos.first != -1) {
                Color attacker = getOppositeColor(currentColor);
                inCheck = board.isUnderAttack(kingPos.first, kingPos.second, attacker);
            }
            display.showCheck(inCheck);

            string input;
            cout << "\n> ";
            getline(cin, input);

            input.erase(0, input.find_first_not_of(" \t\n\r"));
            input.erase(input.find_last_not_of(" \t\n\r") + 1);

            if (input.empty()) continue;

            if (input == "quit" || input == "exit") {
                display.showMessage("Game exited.");
                break;
            }

            if (input == "save") {
                saveGame("chess_save.txt");
                continue;
            }
            if (input.length() < 4) {
                display.showError("Invalid input format. Use: source destination (e.g., d2 d4)");
                continue;
            }

            string source, dest;
            size_t spacePos = input.find(' ');
            if (spacePos == string::npos) {
                display.showError("Invalid input format. Use: source destination (e.g., d2 d4)");
                continue;
            }

            source = input.substr(0, spacePos);
            dest = input.substr(spacePos + 1);

            source.erase(0, source.find_first_not_of(" \t"));
            source.erase(source.find_last_not_of(" \t") + 1);
            dest.erase(0, dest.find_first_not_of(" \t"));
            dest.erase(dest.find_last_not_of(" \t") + 1);

            int fromRow, fromCol, toRow, toCol;
            if (!parsePosition(source, fromRow, fromCol)) {
                display.showError("Invalid source position: " + source);
                continue;
            }

            if (!parsePosition(dest, toRow, toCol)) {
                display.showError("Invalid destination position: " + dest);
                continue;
            }

            if (!makeMove(fromRow, fromCol, toRow, toCol)) {
                continue;
            }

            display.showMove(source, dest);

            Piece* piece = board.getPiece(toRow, toCol);
            if (piece && piece->getType() == PieceType::PAWN) {
                if ((piece->getColor() == Color::WHITE && toRow == 0) ||
                    (piece->getColor() == Color::BLACK && toRow == 7)) {
                    handlePromotion(toRow, toCol);
                }
            }

            checkGameStatus();


            if (!gameOver) {
                board.switchTurn();
            }

            boardHistory.push_back(board);
            moveHistory.push_back(source + " " + dest);
            positionCount[board.getBoardState()]++;
        }

        if (gameOver) {
            display.showBoard(board);
            display.showGameResult(result);
        }
    }

    bool makeMove(int fromRow, int fromCol, int toRow, int toCol) {
        if (!isInBounds(fromRow, fromCol) || !isInBounds(toRow, toCol)) {
            display.showError("Position out of bounds.");
            return false;
        }

        Piece* piece = board.getPiece(fromRow, fromCol);
        if (!piece) {
            display.showError("No piece at source position.");
            return false;
        }

        if (piece->getColor() != board.getTurn()) {
            display.showError("It's not your turn!");
            return false;
        }

        if (!board.isEmpty(toRow, toCol) && board.getColorAt(toRow, toCol) == piece->getColor()) {
            display.showError("Destination has your own piece.");
            return false;
        }

        if (!piece->isValidMove(board, fromRow, fromCol, toRow, toCol)) {
            display.showError("Invalid move for this piece.");
            return false;
        }

        if (board.moveLeavesKingInCheck(fromRow, fromCol, toRow, toCol)) {
            display.showError("This move would leave your king in check!");
            return false;
        }

        bool isCapture = !board.isEmpty(toRow, toCol);

        bool isEnPassant = false;
        if (piece->getType() == PieceType::PAWN) {
            auto ep = board.getEnPassantTarget();
            if (ep.first != -1 && toRow == ep.first && toCol == ep.second) {
                isEnPassant = true;
                isCapture = true;
            }
        }

        bool isCastling = false;
        if (piece->getType() == PieceType::KING && abs(toCol - fromCol) == 2) {
            isCastling = true;
        }
        if (isCapture || piece->getType() == PieceType::PAWN) {
            board.resetHalfMoveClock();
        } else {
            board.incrementHalfMoveClock();
        }

        if (piece->getType() == PieceType::KING) {
            if (piece->getColor() == Color::WHITE) board.setWhiteKingMoved(true);
            else board.setBlackKingMoved(true);
        }
        if (piece->getType() == PieceType::ROOK) {
            if (fromRow == 0 && fromCol == 0) board.setBlackRookQueensideMoved(true);
            if (fromRow == 0 && fromCol == 7) board.setBlackRookKingsideMoved(true);
            if (fromRow == 7 && fromCol == 0) board.setWhiteRookQueensideMoved(true);
            if (fromRow == 7 && fromCol == 7) board.setWhiteRookKingsideMoved(true);
        }

        unique_ptr<Piece> moved = board.removePiece(fromRow, fromCol);

        if (isEnPassant) {
            int capturedRow = (piece->getColor() == Color::WHITE) ? toRow + 1 : toRow - 1;
            board.removePiece(capturedRow, toCol);
        }

        if (isCastling) {
            if (toCol == fromCol + 2) {
                unique_ptr<Piece> rook = board.removePiece(fromRow, fromCol + 3);
                if (rook) {
                    rook->setHasMoved(true);
                    if (fromRow == 0) board.setBlackRookKingsideMoved(true);
                    else if (fromRow == 7) board.setWhiteRookKingsideMoved(true);
                }
                board.setPiece(fromRow, fromCol + 1, move(rook));
            } else if (toCol == fromCol - 2) {
                unique_ptr<Piece> rook = board.removePiece(fromRow, fromCol - 4);
                if (rook) {
                    rook->setHasMoved(true);
                    if (fromRow == 0) board.setBlackRookQueensideMoved(true);
                    else if (fromRow == 7) board.setWhiteRookQueensideMoved(true);
                }
                board.setPiece(fromRow, fromCol - 1, move(rook));
            }
        }

        moved->setHasMoved(true);
        board.setPiece(toRow, toCol, move(moved));

        board.clearEnPassantTarget();
        if (piece->getType() == PieceType::PAWN && abs(toRow - fromRow) == 2) {
            int epRow = (fromRow + toRow) / 2;
            board.setEnPassantTarget(epRow, fromCol);
        }

        return true;
    }

    void handlePromotion(int row, int col) {
        if (!isInBounds(row, col)) return;

        Piece* piece = board.getPiece(row, col);
        if (!piece || piece->getType() != PieceType::PAWN) return;

        Color color = piece->getColor();

        char choice;
        while (true) {
            display.showPromotionOptions();
            string input;
            getline(cin, input);
            if (!input.empty()) {
                choice = tolower(input[0]);
                if (choice == 'q' || choice == 'r' || choice == 'b' || choice == 'n') {
                    break;
                }
            }
            display.showError("Invalid choice. Choose Q, R, B, or N.");
        }

        unique_ptr<Piece> newPiece;
        switch (choice) {
            case 'q': newPiece = make_unique<Queen>(color); break;
            case 'r': newPiece = make_unique<Rook>(color); break;
            case 'b': newPiece = make_unique<Bishop>(color); break;
            case 'n': newPiece = make_unique<Knight>(color); break;
            default: newPiece = make_unique<Queen>(color); break;
        }

        board.setPiece(row, col, move(newPiece));
        display.showMessage("Pawn promoted!");
    }

    void checkGameStatus() {
        Color currentColor = board.getTurn();
        auto kingPos = board.findKing(currentColor);

        if (kingPos.first == -1) {
            gameOver = true;
            result = (currentColor == Color::WHITE) ? GameResult::BLACK_WINS : GameResult::WHITE_WINS;
            return;
        }

        Color opponent = getOppositeColor(currentColor);
        bool inCheck = board.isUnderAttack(kingPos.first, kingPos.second, opponent);
        bool hasLegalMove = false;
        for (int r = 0; r < BOARD_SIZE && !hasLegalMove; r++) {
            for (int c = 0; c < BOARD_SIZE && !hasLegalMove; c++) {
                Piece* piece = board.getPiece(r, c);
                if (piece && piece->getColor() == currentColor) {
                    for (int tr = 0; tr < BOARD_SIZE && !hasLegalMove; tr++) {
                        for (int tc = 0; tc < BOARD_SIZE && !hasLegalMove; tc++) {
                            if (r == tr && c == tc) continue;
                            if (!piece->isValidMove(board, r, c, tr, tc)) continue;
                            if (board.moveLeavesKingInCheck(r, c, tr, tc)) continue;
                            hasLegalMove = true;
                        }
                    }
                }
            }
        }

        if (!hasLegalMove) {
            gameOver = true;
            if (inCheck) {
                result = (currentColor == Color::WHITE) ? GameResult::BLACK_WINS : GameResult::WHITE_WINS;
            } else {
                result = GameResult::DRAW_STALEMATE;
            }
            return;
        }

        if (board.hasInsufficientMaterial()) {
            gameOver = true;
            result = GameResult::DRAW_INSUFFICIENT;
            return;
        }

        if (positionCount[board.getBoardState()] >= 3) {
            gameOver = true;
            result = GameResult::DRAW_REPETITION;
            return;
        }

        if (board.getHalfMoveClock() >= MAX_MOVES_WITHOUT_CAPTURE) {
            gameOver = true;
            result = GameResult::DRAW_50MOVE;
            return;
        }
    }

    void saveGame(const string& filename) {
        ofstream file(filename);
        if (!file.is_open()) {
            display.showError("Could not save game to " + filename);
            return;
        }

        file << "turn " << (board.getTurn() == Color::WHITE ? "WHITE" : "BLACK") << endl;
        file << "halfmove " << board.getHalfMoveClock() << endl;

        auto ep = board.getEnPassantTarget();
        file << "enpassant " << ep.first << " " << ep.second << endl;

        file << "castling "
             << board.getWhiteKingMoved() << " "
             << board.getBlackKingMoved() << " "
             << board.getWhiteRookKingsideMoved() << " "
             << board.getWhiteRookQueensideMoved() << " "
             << board.getBlackRookKingsideMoved() << " "
             << board.getBlackRookQueensideMoved() << endl;

        for (int r = 0; r < BOARD_SIZE; r++) {
            for (int c = 0; c < BOARD_SIZE; c++) {
                Piece* p = board.getPiece(r, c);
                if (p) {
                    char type = p->getSymbol();
                    char color = (p->getColor() == Color::WHITE) ? 'W' : 'B';
                    file << "piece " << type << " " << color << " " << r << " " << c
                         << " " << p->getHasMoved() << endl;
                }
            }
        }

        file.close();
        display.showMessage("Game saved to " + filename);
    }

    void loadGame(const string& filename) {
        ifstream file(filename);
        if (!file.is_open()) {
            display.showError("Could not load game from " + filename);
            return;
        }

        for (int r = 0; r < BOARD_SIZE; r++) {
            for (int c = 0; c < BOARD_SIZE; c++) {
                board.removePiece(r, c);
            }
        }

        string token;
        bool validFile = true;

        try {
            while (file >> token) {
                if (token == "turn") {
                    string color;
                    file >> color;
                    if (color == "WHITE" || color == "BLACK") {
                        board.setTurn(color == "WHITE" ? Color::WHITE : Color::BLACK);
                        } else {
                        validFile = false;
                        break;
                    }
                } else if (token == "halfmove") {
                    int clock;
                    file >> clock;
                    board.setHalfMoveClock(clock);
                } else if (token == "enpassant") {
                    int row, col;
                    file >> row >> col;
                    board.setEnPassantTarget(row, col);
                } else if (token == "castling") {
                    bool wk, bk, wrk, wrq, brk, brq;
                    file >> wk >> bk >> wrk >> wrq >> brk >> brq;
                    board.setWhiteKingMoved(wk);
                    board.setBlackKingMoved(bk);
                    board.setWhiteRookKingsideMoved(wrk);
                    board.setWhiteRookQueensideMoved(wrq);
                    board.setBlackRookKingsideMoved(brk);
                    board.setBlackRookQueensideMoved(brq);
                } else if (token == "piece") {
                    char type, color;
                    int row, col;
                    bool hasMoved;
                    file >> type >> color >> row >> col >> hasMoved;

                    if (!isInBounds(row, col)) {
                        validFile = false;
                        break;
                    }

                    Color c = (color == 'W') ? Color::WHITE : Color::BLACK;
                    unique_ptr<Piece> piece;
                    char t = tolower(type);
                    if (t == 'p') piece = make_unique<Pawn>(c);
                    else if (t == 'r') piece = make_unique<Rook>(c);
                    else if (t == 'n') piece = make_unique<Knight>(c);
                    else if (t == 'b') piece = make_unique<Bishop>(c);
                    else if (t == 'q') piece = make_unique<Queen>(c);
                    else if (t == 'k') piece = make_unique<King>(c);
                    else {
                        validFile = false;
                        break;
                    }

                    if (piece) {
                        piece->setHasMoved(hasMoved);
                        board.setPiece(row, col, move(piece));
                    }
                }
            }
        } catch (...) {
            validFile = false;
        }

        file.close();

        if (!validFile) {
            display.showError("Invalid save file. Starting new game.");
            startNewGame();
            return;
        }

        gameOver = false;
        result = GameResult::ONGOING;
        boardHistory.clear();
        moveHistory.clear();
        positionCount.clear();
        boardHistory.push_back(board);
        positionCount[board.getBoardState()] = 1;

        display.showMessage("Game loaded from " + filename);
    }
};

int main() {
    Game game;
    game.run();
    return 0;
}
