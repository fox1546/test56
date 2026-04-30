#include "framework.h"
#include "JunqiGame.h"
#include <time.h>
#include <stdlib.h>

CJunqiGame::CJunqiGame() {
    m_gameState = STATE_NOT_STARTED;
    m_gameMode = MODE_HUMAN_VS_AI;
    m_currentTurn = SIDE_RED;
    m_bgColor = RGB(200, 200, 200);
    m_selectedPos.x = -1;
    m_selectedPos.y = -1;
    
    memset(&m_stats, 0, sizeof(m_stats));
    memset(&m_movePath, 0, sizeof(m_movePath));
    m_movePath.from.x = -1;
    m_movePath.to.x = -1;
    
    srand((unsigned int)time(NULL));
    ClearBoard();
}

CJunqiGame::~CJunqiGame() {
}

void CJunqiGame::InitGame() {
    ClearBoard();
    InitBoard();
    m_gameState = STATE_PLAYING;
    m_currentTurn = SIDE_RED;
    m_selectedPos.x = -1;
    m_selectedPos.y = -1;
    
    memset(&m_stats, 0, sizeof(m_stats));
    memset(&m_movePath, 0, sizeof(m_movePath));
    m_movePath.from.x = -1;
    m_movePath.to.x = -1;
}

void CJunqiGame::ResetGame() {
    InitGame();
}

void CJunqiGame::ClearBoard() {
    for (int row = 0; row < 12; row++) {
        for (int col = 0; col < 5; col++) {
            m_board[row][col].type = PIECE_NONE;
            m_board[row][col].side = SIDE_NONE;
            m_board[row][col].isVisible = true;
            m_board[row][col].pos.x = col;
            m_board[row][col].pos.y = row;
        }
    }
}

void CJunqiGame::InitBoard() {
    PlacePiecesForPlayer(SIDE_RED);
    PlacePiecesForPlayer(SIDE_BLUE);
}

void CJunqiGame::PlacePiecesForPlayer(PLAYER_SIDE side) {
    int startRow = (side == SIDE_RED) ? 8 : 0;
    int endRow = (side == SIDE_RED) ? 11 : 3;
    
    PIECE_TYPE pieces[] = {
        PIECE_SILING,
        PIECE_JUNZHANG,
        PIECE_SHIZHANG, PIECE_SHIZHANG,
        PIECE_LVZHANG, PIECE_LVZHANG,
        PIECE_TUANZHANG, PIECE_TUANZHANG,
        PIECE_YINGZHANG, PIECE_YINGZHANG,
        PIECE_LIANZHANG, PIECE_LIANZHANG, PIECE_LIANZHANG,
        PIECE_PAIZHANG, PIECE_PAIZHANG, PIECE_PAIZHANG,
        PIECE_GONGBING, PIECE_GONGBING, PIECE_GONGBING,
        PIECE_ZHADAN, PIECE_ZHADAN,
        PIECE_DILEI, PIECE_DILEI, PIECE_DILEI,
        PIECE_JUNQI
    };
    
    int pieceCount = sizeof(pieces) / sizeof(PIECE_TYPE);
    int placedCount = 0;
    
    for (int i = 0; i < pieceCount - 1; i++) {
        int j = rand() % (pieceCount - i);
        PIECE_TYPE temp = pieces[i];
        pieces[i] = pieces[j];
        pieces[j] = temp;
    }
    
    for (int row = startRow; row <= endRow; row++) {
        for (int col = 0; col < 5; col++) {
            if (IsCamp(POINT{col, row})) {
                continue;
            }
            
            if (pieces[placedCount] == PIECE_JUNQI) {
                if (!IsHeadquarters(POINT{col, row})) {
                    continue;
                }
            }
            
            if (pieces[placedCount] == PIECE_DILEI) {
                if (side == SIDE_RED && row < 9) continue;
                if (side == SIDE_BLUE && row > 2) continue;
            }
            
            m_board[row][col].type = pieces[placedCount];
            m_board[row][col].side = side;
            m_board[row][col].isVisible = true;
            m_board[row][col].pos.x = col;
            m_board[row][col].pos.y = row;
            placedCount++;
            
            if (placedCount >= pieceCount) break;
        }
        if (placedCount >= pieceCount) break;
    }
    
    for (int i = placedCount; i < pieceCount; i++) {
        for (int row = startRow; row <= endRow; row++) {
            for (int col = 0; col < 5; col++) {
                if (m_board[row][col].type == PIECE_NONE) {
                    if (IsCamp(POINT{col, row})) continue;
                    if (pieces[i] == PIECE_JUNQI && !IsHeadquarters(POINT{col, row})) continue;
                    if (pieces[i] == PIECE_DILEI) {
                        if (side == SIDE_RED && row < 9) continue;
                        if (side == SIDE_BLUE && row > 2) continue;
                    }
                    
                    m_board[row][col].type = pieces[i];
                    m_board[row][col].side = side;
                    m_board[row][col].isVisible = true;
                    m_board[row][col].pos.x = col;
                    m_board[row][col].pos.y = row;
                    goto next_piece;
                }
            }
        }
    next_piece:;
    }
}

PIECE* CJunqiGame::GetPieceAt(int row, int col) {
    if (row < 0 || row >= 12 || col < 0 || col >= 5) {
        return nullptr;
    }
    return &m_board[row][col];
}

PIECE* CJunqiGame::GetSelectedPiece() {
    if (m_selectedPos.x < 0 || m_selectedPos.y < 0) {
        return nullptr;
    }
    return GetPieceAt(m_selectedPos.y, m_selectedPos.x);
}

POINT CJunqiGame::GetSelectedPos() {
    return m_selectedPos;
}

bool CJunqiGame::SelectPiece(int row, int col) {
    PIECE* p = GetPieceAt(row, col);
    if (!p || p->type == PIECE_NONE) {
        m_selectedPos.x = -1;
        m_selectedPos.y = -1;
        return false;
    }
    
    if (p->side != m_currentTurn) {
        return false;
    }
    
    if (p->type == PIECE_DILEI || p->type == PIECE_JUNQI) {
        return false;
    }
    
    m_selectedPos.x = col;
    m_selectedPos.y = row;
    return true;
}

MOVE_RESULT CJunqiGame::MovePiece(int toRow, int toCol) {
    if (m_selectedPos.x < 0 || m_selectedPos.y < 0) {
        return MOVE_INVALID;
    }
    
    POINT from = {m_selectedPos.x, m_selectedPos.y};
    POINT to = {toCol, toRow};
    
    if (from.x == to.x && from.y == to.y) {
        return MOVE_INVALID;
    }
    
    if (!CanMoveTo(from, to)) {
        return MOVE_INVALID;
    }
    
    PIECE* fromPiece = GetPieceAt(from.y, from.x);
    PIECE* toPiece = GetPieceAt(to.y, to.x);
    
    if (toPiece->type != PIECE_NONE) {
        if (toPiece->side == m_currentTurn) {
            return MOVE_INVALID;
        }
        
        MOVE_RESULT result = Battle(fromPiece, toPiece);
        
        if (result == MOVE_WIN) {
            m_board[to.y][to.x] = m_board[from.y][from.x];
            m_board[from.y][from.x].type = PIECE_NONE;
            m_board[from.y][from.x].side = SIDE_NONE;
            
            if (m_currentTurn == SIDE_RED) m_stats.redMoves++;
            else m_stats.blueMoves++;
            
            m_gameState = STATE_GAME_OVER;
            return MOVE_WIN;
        }
        
        if (result == MOVE_CAPTURE) {
            m_board[to.y][to.x] = m_board[from.y][from.x];
            m_board[from.y][from.x].type = PIECE_NONE;
            m_board[from.y][from.x].side = SIDE_NONE;
            
            if (m_currentTurn == SIDE_RED) {
                m_stats.redMoves++;
                m_stats.redCaptures++;
                m_stats.bluePiecesLost++;
            } else {
                m_stats.blueMoves++;
                m_stats.blueCaptures++;
                m_stats.redPiecesLost++;
            }
        } else if (result == MOVE_EXPLODE) {
            m_board[from.y][from.x].type = PIECE_NONE;
            m_board[from.y][from.x].side = SIDE_NONE;
            m_board[to.y][to.x].type = PIECE_NONE;
            m_board[to.y][to.x].side = SIDE_NONE;
            
            if (m_currentTurn == SIDE_RED) {
                m_stats.redMoves++;
                m_stats.redPiecesLost++;
                m_stats.bluePiecesLost++;
            } else {
                m_stats.blueMoves++;
                m_stats.bluePiecesLost++;
                m_stats.redPiecesLost++;
            }
        } else {
            m_board[from.y][from.x].type = PIECE_NONE;
            m_board[from.y][from.x].side = SIDE_NONE;
            
            if (m_currentTurn == SIDE_RED) {
                m_stats.redMoves++;
                m_stats.redPiecesLost++;
            } else {
                m_stats.blueMoves++;
                m_stats.bluePiecesLost++;
            }
            result = MOVE_SUCCESS;
        }
        
        m_selectedPos.x = -1;
        m_selectedPos.y = -1;
        NextTurn();
        return result;
    }
    
    m_board[to.y][to.x] = m_board[from.y][from.x];
    m_board[from.y][from.x].type = PIECE_NONE;
    m_board[from.y][from.x].side = SIDE_NONE;
    
    if (m_currentTurn == SIDE_RED) m_stats.redMoves++;
    else m_stats.blueMoves++;
    
    m_selectedPos.x = -1;
    m_selectedPos.y = -1;
    NextTurn();
    
    return MOVE_SUCCESS;
}

bool CJunqiGame::IsValidMove(POINT from, POINT to) {
    return CanMoveTo(from, to);
}

bool CJunqiGame::CanMoveTo(POINT from, POINT to) {
    if (from.x < 0 || from.x >= 5 || from.y < 0 || from.y >= 12) return false;
    if (to.x < 0 || to.x >= 5 || to.y < 0 || to.y >= 12) return false;
    
    PIECE* fromPiece = GetPieceAt(from.y, from.x);
    if (!fromPiece || fromPiece->type == PIECE_NONE) return false;
    
    if (fromPiece->type == PIECE_DILEI || fromPiece->type == PIECE_JUNQI) {
        return false;
    }
    
    PIECE* toPiece = GetPieceAt(to.y, to.x);
    if (toPiece && toPiece->type != PIECE_NONE && toPiece->side == fromPiece->side) {
        return false;
    }
    
    if (IsAdjacent(from, to)) {
        return true;
    }
    
    if (fromPiece->type == PIECE_GONGBING) {
        if (IsRailwayMove(from, to)) {
            return true;
        }
    } else {
        if (IsStraightRailway(from, to)) {
            return true;
        }
    }
    
    return false;
}

bool CJunqiGame::IsAdjacent(POINT from, POINT to) {
    int dx = abs(from.x - to.x);
    int dy = abs(from.y - to.y);
    
    return (dx + dy == 1);
}

bool CJunqiGame::IsOnRailway(POINT pos) {
    int row = pos.y;
    int col = pos.x;
    
    if (row == 1 || row == 5 || row == 6 || row == 10) {
        return true;
    }
    
    if (col == 0 || col == 4) {
        if (row >= 1 && row <= 10) {
            return true;
        }
    }
    
    return false;
}

bool CJunqiGame::IsRailwayMove(POINT from, POINT to) {
    if (!IsOnRailway(from) || !IsOnRailway(to)) {
        return false;
    }
    
    if (IsStraightRailway(from, to)) {
        return true;
    }
    
    if (IsTurnRailway(from, to)) {
        return true;
    }
    
    return false;
}

bool CJunqiGame::IsStraightRailway(POINT from, POINT to) {
    if (!IsOnRailway(from) || !IsOnRailway(to)) {
        return false;
    }
    
    if (from.x == to.x) {
        if (IsPathClear(from, to)) {
            return true;
        }
    }
    
    if (from.y == to.y) {
        if (from.y == 1 || from.y == 5 || from.y == 6 || from.y == 10) {
            if (IsPathClear(from, to)) {
                return true;
            }
        }
    }
    
    return false;
}

bool CJunqiGame::IsTurnRailway(POINT from, POINT to) {
    if (!IsOnRailway(from) || !IsOnRailway(to)) {
        return false;
    }
    
    int railwayRows[] = {1, 5, 6, 10};
    int railwayCols[] = {0, 4};
    
    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 2; c++) {
            POINT turnPoint = {railwayCols[c], railwayRows[r]};
            
            if ((from.x == turnPoint.x || from.y == turnPoint.y) &&
                (to.x == turnPoint.x || to.y == turnPoint.y)) {
                
                if (IsPathClear(from, turnPoint) && IsPathClear(turnPoint, to)) {
                    return true;
                }
            }
        }
    }
    
    return false;
}

bool CJunqiGame::IsPathClear(POINT from, POINT to) {
    if (from.x == to.x) {
        int minY = min(from.y, to.y);
        int maxY = max(from.y, to.y);
        for (int y = minY + 1; y < maxY; y++) {
            PIECE* p = GetPieceAt(y, from.x);
            if (p && p->type != PIECE_NONE) {
                return false;
            }
        }
        return true;
    }
    
    if (from.y == to.y) {
        int minX = min(from.x, to.x);
        int maxX = max(from.x, to.x);
        for (int x = minX + 1; x < maxX; x++) {
            PIECE* p = GetPieceAt(from.y, x);
            if (p && p->type != PIECE_NONE) {
                return false;
            }
        }
        return true;
    }
    
    return false;
}

bool CJunqiGame::IsCamp(POINT pos) {
    int row = pos.y;
    int col = pos.x;
    
    if (row == 2 || row == 4 || row == 7 || row == 9) {
        if (col == 1 || col == 3) {
            return true;
        }
    }
    if (row == 3 || row == 8) {
        if (col == 2) {
            return true;
        }
    }
    
    return false;
}

bool CJunqiGame::IsHeadquarters(POINT pos) {
    int row = pos.y;
    int col = pos.x;
    
    if ((row == 0 || row == 11) && (col == 1 || col == 3)) {
        return true;
    }
    
    return false;
}

MOVE_RESULT CJunqiGame::Battle(PIECE* attacker, PIECE* defender) {
    if (defender->type == PIECE_JUNQI) {
        return MOVE_WIN;
    }
    
    if (attacker->type == PIECE_ZHADAN || defender->type == PIECE_ZHADAN) {
        return MOVE_EXPLODE;
    }
    
    if (defender->type == PIECE_DILEI) {
        if (attacker->type == PIECE_GONGBING) {
            return MOVE_CAPTURE;
        } else {
            return MOVE_EXPLODE;
        }
    }
    
    int attackerRank = GetPieceRank(attacker->type);
    int defenderRank = GetPieceRank(defender->type);
    
    if (attackerRank > defenderRank) {
        return MOVE_CAPTURE;
    } else if (attackerRank == defenderRank) {
        return MOVE_EXPLODE;
    } else {
        return MOVE_INVALID;
    }
}

int CJunqiGame::GetPieceRank(PIECE_TYPE type) {
    switch (type) {
        case PIECE_SILING: return 13;
        case PIECE_JUNZHANG: return 12;
        case PIECE_SHIZHANG: return 11;
        case PIECE_LVZHANG: return 10;
        case PIECE_TUANZHANG: return 9;
        case PIECE_YINGZHANG: return 8;
        case PIECE_LIANZHANG: return 7;
        case PIECE_PAIZHANG: return 6;
        case PIECE_GONGBING: return 5;
        case PIECE_ZHADAN: return 14;
        case PIECE_DILEI: return 15;
        case PIECE_JUNQI: return 0;
        default: return 0;
    }
}

const wchar_t* CJunqiGame::GetPieceName(PIECE_TYPE type) {
    switch (type) {
        case PIECE_SILING: return L"司";
        case PIECE_JUNZHANG: return L"军";
        case PIECE_SHIZHANG: return L"师";
        case PIECE_LVZHANG: return L"旅";
        case PIECE_TUANZHANG: return L"团";
        case PIECE_YINGZHANG: return L"营";
        case PIECE_LIANZHANG: return L"连";
        case PIECE_PAIZHANG: return L"排";
        case PIECE_GONGBING: return L"工";
        case PIECE_ZHADAN: return L"炸";
        case PIECE_DILEI: return L"雷";
        case PIECE_JUNQI: return L"旗";
        default: return L"";
    }
}

PLAYER_SIDE CJunqiGame::GetCurrentTurn() {
    return m_currentTurn;
}

void CJunqiGame::NextTurn() {
    if (m_currentTurn == SIDE_RED) {
        m_currentTurn = SIDE_BLUE;
    } else {
        m_currentTurn = SIDE_RED;
    }
}

GAME_STATE CJunqiGame::GetGameState() {
    return m_gameState;
}

void CJunqiGame::SetGameState(GAME_STATE state) {
    m_gameState = state;
}

GAME_MODE CJunqiGame::GetGameMode() {
    return m_gameMode;
}

void CJunqiGame::SetGameMode(GAME_MODE mode) {
    m_gameMode = mode;
}

COLORREF CJunqiGame::GetBgColor() {
    return m_bgColor;
}

void CJunqiGame::SetBgColor(COLORREF color) {
    m_bgColor = color;
}

bool CJunqiGame::CheckGameOver(PLAYER_SIDE& winner) {
    bool redHasMovable = false;
    bool blueHasMovable = false;
    bool redHasFlag = false;
    bool blueHasFlag = false;
    
    for (int row = 0; row < 12; row++) {
        for (int col = 0; col < 5; col++) {
            PIECE* p = GetPieceAt(row, col);
            if (p->type == PIECE_NONE) continue;
            
            if (p->side == SIDE_RED) {
                if (p->type == PIECE_JUNQI) redHasFlag = true;
                if (p->type != PIECE_DILEI && p->type != PIECE_JUNQI) {
                    redHasMovable = true;
                }
            } else if (p->side == SIDE_BLUE) {
                if (p->type == PIECE_JUNQI) blueHasFlag = true;
                if (p->type != PIECE_DILEI && p->type != PIECE_JUNQI) {
                    blueHasMovable = true;
                }
            }
        }
    }
    
    if (!redHasFlag || !redHasMovable) {
        winner = SIDE_BLUE;
        m_gameState = STATE_GAME_OVER;
        return true;
    }
    
    if (!blueHasFlag || !blueHasMovable) {
        winner = SIDE_RED;
        m_gameState = STATE_GAME_OVER;
        return true;
    }
    
    return false;
}

void CJunqiGame::GetStats(GAME_STATS& stats) {
    stats = m_stats;
}

void CJunqiGame::StartMoveAnimation(POINT from, POINT to) {
    m_movePath.from = from;
    m_movePath.to = to;
    m_movePath.step = 0;
    m_movePath.totalSteps = 10;
    m_movePath.isAnimating = true;
}

void CJunqiGame::UpdateMoveAnimation() {
    if (m_movePath.isAnimating) {
        m_movePath.step++;
        if (m_movePath.step >= m_movePath.totalSteps) {
            m_movePath.isAnimating = false;
        }
    }
}

bool CJunqiGame::IsAnimating() {
    return m_movePath.isAnimating;
}

MOVE_PATH* CJunqiGame::GetMovePath() {
    return &m_movePath;
}

void CJunqiGame::AIMakeMove() {
    POINT bestMoveFrom = {-1, -1};
    POINT bestMoveTo = {-1, -1};
    int bestScore = -10000;
    
    for (int row = 0; row < 12; row++) {
        for (int col = 0; col < 5; col++) {
            PIECE* p = GetPieceAt(row, col);
            if (p->type == PIECE_NONE || p->side != SIDE_BLUE) continue;
            if (p->type == PIECE_DILEI || p->type == PIECE_JUNQI) continue;
            
            POINT from = {col, row};
            
            for (int toRow = 0; toRow < 12; toRow++) {
                for (int toCol = 0; toCol < 5; toCol++) {
                    POINT to = {toCol, toRow};
                    if (from.x == to.x && from.y == to.y) continue;
                    
                    if (!CanMoveTo(from, to)) continue;
                    
                    int score = EvaluateMove(from, to);
                    if (score > bestScore) {
                        bestScore = score;
                        bestMoveFrom = from;
                        bestMoveTo = to;
                    }
                }
            }
        }
    }
    
    if (bestMoveFrom.x >= 0 && bestMoveFrom.y >= 0) {
        m_selectedPos = bestMoveFrom;
        MovePiece(bestMoveTo.y, bestMoveTo.x);
    }
}

int CJunqiGame::EvaluateMove(POINT from, POINT to) {
    int score = 0;
    
    PIECE* fromPiece = GetPieceAt(from.y, from.x);
    PIECE* toPiece = GetPieceAt(to.y, to.x);
    
    if (toPiece->type != PIECE_NONE) {
        if (toPiece->type == PIECE_JUNQI) {
            return 10000;
        }
        
        MOVE_RESULT result = Battle(fromPiece, toPiece);
        if (result == MOVE_CAPTURE) {
            score += GetPieceRank(toPiece->type) * 100;
        } else if (result == MOVE_EXPLODE) {
            if (toPiece->type == PIECE_ZHADAN) {
                score += 50;
            } else if (toPiece->type == PIECE_DILEI) {
                score -= 50;
            } else {
                score -= GetPieceRank(fromPiece->type) * 50;
            }
        } else {
            return -10000;
        }
    }
    
    if (IsCamp(to)) {
        score += 200;
    }
    
    int distanceToEnemy = 0;
    if (fromPiece->side == SIDE_BLUE) {
        distanceToEnemy = 11 - to.y;
    } else {
        distanceToEnemy = to.y;
    }
    score += (12 - distanceToEnemy) * 5;
    
    if (fromPiece->type == PIECE_GONGBING) {
        for (int r = 0; r < 12; r++) {
            for (int c = 0; c < 5; c++) {
                PIECE* p = GetPieceAt(r, c);
                if (p->type == PIECE_DILEI && p->side != fromPiece->side) {
                    int dist = abs(to.y - r) + abs(to.x - c);
                    score += (20 - dist) * 10;
                }
            }
        }
    }
    
    return score + (rand() % 20 - 10);
}
