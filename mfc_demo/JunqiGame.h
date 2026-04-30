#pragma once

#include "framework.h"

enum PIECE_TYPE {
    PIECE_NONE = 0,
    PIECE_SILING = 1,
    PIECE_JUNZHANG = 2,
    PIECE_SHIZHANG = 3,
    PIECE_LVZHANG = 4,
    PIECE_TUANZHANG = 5,
    PIECE_YINGZHANG = 6,
    PIECE_LIANZHANG = 7,
    PIECE_PAIZHANG = 8,
    PIECE_GONGBING = 9,
    PIECE_ZHADAN = 10,
    PIECE_DILEI = 11,
    PIECE_JUNQI = 12
};

enum PLAYER_SIDE {
    SIDE_RED = 1,
    SIDE_BLUE = 2,
    SIDE_NONE = 0
};

enum GAME_MODE {
    MODE_HUMAN_VS_HUMAN = 0,
    MODE_HUMAN_VS_AI = 1
};

enum GAME_STATE {
    STATE_NOT_STARTED = 0,
    STATE_PLAYING = 1,
    STATE_GAME_OVER = 2
};

enum MOVE_RESULT {
    MOVE_INVALID = 0,
    MOVE_SUCCESS = 1,
    MOVE_CAPTURE = 2,
    MOVE_EXPLODE = 3,
    MOVE_WIN = 4
};

struct PIECE {
    PIECE_TYPE type;
    PLAYER_SIDE side;
    bool isVisible;
    POINT pos;
};

struct MOVE_PATH {
    POINT from;
    POINT to;
    int step;
    int totalSteps;
    bool isAnimating;
    UINT_PTR timerId;
};

struct GAME_STATS {
    int redPiecesLost;
    int bluePiecesLost;
    int redMoves;
    int blueMoves;
    int redCaptures;
    int blueCaptures;
};

class CJunqiGame {
public:
    CJunqiGame();
    ~CJunqiGame();

    void InitGame();
    void ResetGame();
    
    PIECE* GetPieceAt(int row, int col);
    PIECE* GetSelectedPiece();
    POINT GetSelectedPos();
    
    bool SelectPiece(int row, int col);
    MOVE_RESULT MovePiece(int toRow, int toCol);
    
    bool IsValidMove(POINT from, POINT to);
    bool CanMoveTo(POINT from, POINT to);
    bool IsOnRailway(POINT pos);
    bool IsCamp(POINT pos);
    bool IsHeadquarters(POINT pos);
    
    MOVE_RESULT Battle(PIECE* attacker, PIECE* defender);
    
    PLAYER_SIDE GetCurrentTurn();
    void NextTurn();
    
    GAME_STATE GetGameState();
    void SetGameState(GAME_STATE state);
    
    GAME_MODE GetGameMode();
    void SetGameMode(GAME_MODE mode);
    
    COLORREF GetBgColor();
    void SetBgColor(COLORREF color);
    
    bool CheckGameOver(PLAYER_SIDE& winner);
    void GetStats(GAME_STATS& stats);
    
    void StartMoveAnimation(POINT from, POINT to);
    void UpdateMoveAnimation();
    bool IsAnimating();
    MOVE_PATH* GetMovePath();
    
    void AIMakeMove();
    
private:
    PIECE m_board[12][5];
    POINT m_selectedPos;
    PLAYER_SIDE m_currentTurn;
    GAME_STATE m_gameState;
    GAME_MODE m_gameMode;
    COLORREF m_bgColor;
    GAME_STATS m_stats;
    MOVE_PATH m_movePath;
    
    void InitBoard();
    void ClearBoard();
    void PlacePiecesForPlayer(PLAYER_SIDE side);
    
    bool IsAdjacent(POINT from, POINT to);
    bool IsRailwayMove(POINT from, POINT to);
    bool IsStraightRailway(POINT from, POINT to);
    bool IsTurnRailway(POINT from, POINT to);
    
    bool IsPathClear(POINT from, POINT to);
    
    int GetPieceRank(PIECE_TYPE type);
    const wchar_t* GetPieceName(PIECE_TYPE type);
    
    POINT FindBestAIMove();
    int EvaluateMove(POINT from, POINT to);
};
