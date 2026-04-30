#include "framework.h"
#include "mfc_demo.h"
#include "JunqiGame.h"

#define MAX_LOADSTRING 100
#define CELL_SIZE 50
#define BOARD_OFFSET_X 100
#define BOARD_OFFSET_Y 50
#define ANIMATION_TIMER 1001
#define AI_MOVE_TIMER 1002

HINSTANCE hInst;
WCHAR szTitle[MAX_LOADSTRING];
WCHAR szWindowClass[MAX_LOADSTRING];

CJunqiGame g_game;
HBITMAP g_hBackBuffer = NULL;
HDC g_hBackBufferDC = NULL;
int g_backBufferWidth = 0;
int g_backBufferHeight = 0;

int g_selectedColorId = IDC_COLOR_GRAY;
int g_selectedModeId = IDC_MODE_AI;

static const wchar_t* g_strTurnRed = L"\x5F53\x524D\x56DE\x5408\x3A\x20\x7EA2\x65B9";
static const wchar_t* g_strTurnBlue = L"\x5F53\x524D\x56DE\x5408\x3A\x20\x84DD\x65B9";
static const wchar_t* g_strFontName = L"\x5FAE\x8F6F\x96C5\x9ED1";
static const wchar_t* g_strStart = L"\x8BF7\x70B9\x51FB\x22\x6E38\x620F\x2D\x3E\x5F00\x59CB\x22\x5F00\x59CB\x6E38\x620F";
static const wchar_t* g_strGameOver = L"\x6E38\x620F\x7ED3\x675F\xFF01\x0A\x0A";
static const wchar_t* g_strWinner = L"\x83B7\x80DC\x65B9\x3A\x20\x25\x73\x0A\x0A";
static const wchar_t* g_strStats = L"\x2D\x2D\x2D\x2D\x2D\x2D\x2D\x20\x7EDF\x8BA1\x4FE1\x606F\x20\x2D\x2D\x2D\x2D\x2D\x2D\x2D\x0A";
static const wchar_t* g_strRed = L"\x7EA2\x65B9\x3A\x0A";
static const wchar_t* g_strBlue = L"\x84DD\x65B9\x3A\x0A";
static const wchar_t* g_strMoves = L"\x20\x20\x79FB\x52A8\x6B21\x6570\x3A\x20\x25\x64\x0A";
static const wchar_t* g_strCaptures = L"\x20\x20\x5403\x5B50\x6570\x91CF\x3A\x20\x25\x64\x0A";
static const wchar_t* g_strLost = L"\x20\x20\x635F\x5931\x68CB\x5B50\x3A\x20\x25\x64\x0A\x0A";
static const wchar_t* g_strGameOverTitle = L"\x6E38\x620F\x7ED3\x675F";

static const wchar_t* g_pieceNamesMain[] = {
    L"",
    L"\x53F8",
    L"\x519B",
    L"\x5E08",
    L"\x65C5",
    L"\x56E2",
    L"\x8425",
    L"\x8FDE",
    L"\x6392",
    L"\x5DE5",
    L"\x70B8",
    L"\x96F7",
    L"\x65D7"
};

ATOM                MyRegisterClass(HINSTANCE hInstance);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    About(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    SettingsDlgProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    RulesDlgProc(HWND, UINT, WPARAM, LPARAM);

void CreateBackBuffer(HWND hWnd);
void DestroyBackBuffer();
void DrawBoard(HDC hdc, HWND hWnd);
void DrawPiece(HDC hdc, PIECE* piece, int x, int y, bool selected);
void DrawRailway(HDC hdc);
void DrawMoveAnimation(HDC hdc);
void ShowGameOver(HWND hWnd, PLAYER_SIDE winner);
POINT ScreenToBoard(int x, int y);

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPWSTR    lpCmdLine,
                     _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_MFCDEMO, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    if (!InitInstance (hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_MFCDEMO));

    MSG msg;

    while (GetMessage(&msg, nullptr, 0, 0))
    {
        if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    DestroyBackBuffer();
    return (int) msg.wParam;
}

ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style          = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc    = WndProc;
    wcex.cbClsExtra     = 0;
    wcex.cbWndExtra     = 0;
    wcex.hInstance      = hInstance;
    wcex.hIcon          = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_MFCDEMO));
    wcex.hCursor        = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground  = (HBRUSH)(COLOR_WINDOW+1);
    wcex.lpszMenuName   = MAKEINTRESOURCEW(IDC_MFCDEMO);
    wcex.lpszClassName  = szWindowClass;
    wcex.hIconSm        = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassExW(&wcex);
}

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
   hInst = hInstance;

   HWND hWnd = CreateWindowW(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
      CW_USEDEFAULT, 0, 700, 800, nullptr, nullptr, hInstance, nullptr);

   if (!hWnd)
   {
      return FALSE;
   }

   ShowWindow(hWnd, nCmdShow);
   UpdateWindow(hWnd);

   return TRUE;
}

void CreateBackBuffer(HWND hWnd)
{
    RECT rcClient;
    GetClientRect(hWnd, &rcClient);
    
    int width = rcClient.right - rcClient.left;
    int height = rcClient.bottom - rcClient.top;
    
    if (g_hBackBuffer && (width == g_backBufferWidth) && (height == g_backBufferHeight))
    {
        return;
    }
    
    DestroyBackBuffer();
    
    HDC hdc = GetDC(hWnd);
    g_hBackBufferDC = CreateCompatibleDC(hdc);
    g_hBackBuffer = CreateCompatibleBitmap(hdc, width, height);
    SelectObject(g_hBackBufferDC, g_hBackBuffer);
    g_backBufferWidth = width;
    g_backBufferHeight = height;
    
    ReleaseDC(hWnd, hdc);
}

void DestroyBackBuffer()
{
    if (g_hBackBufferDC)
    {
        DeleteDC(g_hBackBufferDC);
        g_hBackBufferDC = NULL;
    }
    if (g_hBackBuffer)
    {
        DeleteObject(g_hBackBuffer);
        g_hBackBuffer = NULL;
    }
}

void DrawBoard(HDC hdc, HWND hWnd)
{
    RECT rcClient;
    GetClientRect(hWnd, &rcClient);
    
    COLORREF bgColor = g_game.GetBgColor();
    HBRUSH hBgBrush = CreateSolidBrush(bgColor);
    FillRect(hdc, &rcClient, hBgBrush);
    DeleteObject(hBgBrush);
    
    int boardWidth = 5 * CELL_SIZE;
    int boardHeight = 12 * CELL_SIZE;
    
    HPEN hBoardPen = CreatePen(PS_SOLID, 2, RGB(0, 0, 0));
    HPEN hOldPen = (HPEN)SelectObject(hdc, hBoardPen);
    
    HBRUSH hBoardBrush = CreateSolidBrush(RGB(255, 248, 220));
    RECT boardRect = {BOARD_OFFSET_X, BOARD_OFFSET_Y, BOARD_OFFSET_X + boardWidth, BOARD_OFFSET_Y + boardHeight};
    FillRect(hdc, &boardRect, hBoardBrush);
    Rectangle(hdc, boardRect.left, boardRect.top, boardRect.right, boardRect.bottom);
    DeleteObject(hBoardBrush);
    
    DrawRailway(hdc);
    
    HPEN hGridPen = CreatePen(PS_SOLID, 1, RGB(150, 150, 150));
    SelectObject(hdc, hGridPen);
    
    for (int row = 0; row <= 12; row++)
    {
        int y = BOARD_OFFSET_Y + row * CELL_SIZE;
        MoveToEx(hdc, BOARD_OFFSET_X, y, NULL);
        LineTo(hdc, BOARD_OFFSET_X + boardWidth, y);
    }
    
    for (int col = 0; col <= 5; col++)
    {
        int x = BOARD_OFFSET_X + col * CELL_SIZE;
        MoveToEx(hdc, x, BOARD_OFFSET_Y, NULL);
        LineTo(hdc, x, BOARD_OFFSET_Y + boardHeight);
    }
    
    DeleteObject(hGridPen);
    
    HBRUSH hCampBrush = CreateSolidBrush(RGB(144, 238, 144));
    for (int row = 0; row < 12; row++)
    {
        for (int col = 0; col < 5; col++)
        {
            POINT pos = {col, row};
            if (g_game.IsCamp(pos))
            {
                int x = BOARD_OFFSET_X + col * CELL_SIZE + 2;
                int y = BOARD_OFFSET_Y + row * CELL_SIZE + 2;
                RECT campRect = {x, y, x + CELL_SIZE - 4, y + CELL_SIZE - 4};
                FillRect(hdc, &campRect, hCampBrush);
            }
        }
    }
    DeleteObject(hCampBrush);
    
    HBRUSH hHqBrush = CreateSolidBrush(RGB(255, 182, 193));
    for (int row = 0; row < 12; row++)
    {
        for (int col = 0; col < 5; col++)
        {
            POINT pos = {col, row};
            if (g_game.IsHeadquarters(pos))
            {
                int x = BOARD_OFFSET_X + col * CELL_SIZE + 2;
                int y = BOARD_OFFSET_Y + row * CELL_SIZE + 2;
                RECT hqRect = {x, y, x + CELL_SIZE - 4, y + CELL_SIZE - 4};
                FillRect(hdc, &hqRect, hHqBrush);
            }
        }
    }
    DeleteObject(hHqBrush);
    
    POINT selectedPos = g_game.GetSelectedPos();
    for (int row = 0; row < 12; row++)
    {
        for (int col = 0; col < 5; col++)
        {
            PIECE* piece = g_game.GetPieceAt(row, col);
            if (piece->type != PIECE_NONE)
            {
                int x = BOARD_OFFSET_X + col * CELL_SIZE;
                int y = BOARD_OFFSET_Y + row * CELL_SIZE;
                bool selected = (selectedPos.x == col && selectedPos.y == row);
                DrawPiece(hdc, piece, x, y, selected);
            }
        }
    }
    
    SelectObject(hdc, hOldPen);
    DeleteObject(hBoardPen);
    
    if (g_game.IsAnimating())
    {
        DrawMoveAnimation(hdc);
    }
    
    PLAYER_SIDE currentTurn = g_game.GetCurrentTurn();
    WCHAR turnText[64];
    if (currentTurn == SIDE_RED)
    {
        wcscpy_s(turnText, g_strTurnRed);
    }
    else
    {
        wcscpy_s(turnText, g_strTurnBlue);
    }
    
    SetTextColor(hdc, RGB(0, 0, 128));
    SetBkMode(hdc, TRANSPARENT);
    HFONT hFont = CreateFont(20, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, g_strFontName);
    HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);
    
    TextOut(hdc, BOARD_OFFSET_X, BOARD_OFFSET_Y + 12 * CELL_SIZE + 10, turnText, (int)wcslen(turnText));
    
    GAME_STATE state = g_game.GetGameState();
    if (state == STATE_NOT_STARTED)
    {
        SetTextColor(hdc, RGB(255, 0, 0));
        TextOut(hdc, BOARD_OFFSET_X + 100, BOARD_OFFSET_Y + 6 * CELL_SIZE, 
            g_strStart, (int)wcslen(g_strStart));
    }
    
    SelectObject(hdc, hOldFont);
    DeleteObject(hFont);
}

void DrawRailway(HDC hdc)
{
    HPEN hRailPen = CreatePen(PS_SOLID, 3, RGB(139, 69, 19));
    HPEN hOldPen = (HPEN)SelectObject(hdc, hRailPen);
    
    int rows[] = {1, 5, 6, 10};
    for (int i = 0; i < 4; i++)
    {
        int y = BOARD_OFFSET_Y + rows[i] * CELL_SIZE + CELL_SIZE / 2;
        MoveToEx(hdc, BOARD_OFFSET_X, y, NULL);
        LineTo(hdc, BOARD_OFFSET_X + 5 * CELL_SIZE, y);
    }
    
    int cols[] = {0, 4};
    for (int i = 0; i < 2; i++)
    {
        int x = BOARD_OFFSET_X + cols[i] * CELL_SIZE + CELL_SIZE / 2;
        MoveToEx(hdc, x, BOARD_OFFSET_Y + 1 * CELL_SIZE + CELL_SIZE / 2, NULL);
        LineTo(hdc, x, BOARD_OFFSET_Y + 10 * CELL_SIZE + CELL_SIZE / 2);
    }
    
    SelectObject(hdc, hOldPen);
    DeleteObject(hRailPen);
}

void DrawPiece(HDC hdc, PIECE* piece, int x, int y, bool selected)
{
    int pieceWidth = CELL_SIZE - 8;
    int pieceHeight = CELL_SIZE - 8;
    int pieceX = x + 4;
    int pieceY = y + 4;
    
    COLORREF pieceColor;
    COLORREF textColor;
    if (piece->side == SIDE_RED)
    {
        pieceColor = RGB(255, 100, 100);
        textColor = RGB(139, 0, 0);
    }
    else
    {
        pieceColor = RGB(100, 100, 255);
        textColor = RGB(0, 0, 139);
    }
    
    HBRUSH hPieceBrush = CreateSolidBrush(pieceColor);
    HPEN hBorderPen;
    
    if (selected)
    {
        hBorderPen = CreatePen(PS_SOLID, 3, RGB(255, 255, 0));
    }
    else
    {
        hBorderPen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
    }
    
    HPEN hOldPen = (HPEN)SelectObject(hdc, hBorderPen);
    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, hPieceBrush);
    
    Ellipse(hdc, pieceX, pieceY, pieceX + pieceWidth, pieceY + pieceHeight);
    
    SelectObject(hdc, hOldBrush);
    SelectObject(hdc, hOldPen);
    DeleteObject(hPieceBrush);
    DeleteObject(hBorderPen);
    
    const wchar_t* name = L"";
    if (piece->type >= 0 && piece->type <= 12)
    {
        name = g_pieceNamesMain[piece->type];
    }
    
    SetTextColor(hdc, textColor);
    SetBkMode(hdc, TRANSPARENT);
    
    HFONT hFont = CreateFont(18, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, g_strFontName);
    HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);
    
    SIZE textSize;
    GetTextExtentPoint32(hdc, name, (int)wcslen(name), &textSize);
    
    int textX = pieceX + (pieceWidth - textSize.cx) / 2;
    int textY = pieceY + (pieceHeight - textSize.cy) / 2;
    
    TextOut(hdc, textX, textY, name, (int)wcslen(name));
    
    SelectObject(hdc, hOldFont);
    DeleteObject(hFont);
}

void DrawMoveAnimation(HDC hdc)
{
    MOVE_PATH* path = g_game.GetMovePath();
    if (!path->isAnimating) return;
    
    double progress = (double)path->step / path->totalSteps;
    
    int fromX = BOARD_OFFSET_X + path->from.x * CELL_SIZE + CELL_SIZE / 2;
    int fromY = BOARD_OFFSET_Y + path->from.y * CELL_SIZE + CELL_SIZE / 2;
    int toX = BOARD_OFFSET_X + path->to.x * CELL_SIZE + CELL_SIZE / 2;
    int toY = BOARD_OFFSET_Y + path->to.y * CELL_SIZE + CELL_SIZE / 2;
    
    int currentX = (int)(fromX + (toX - fromX) * progress);
    int currentY = (int)(fromY + (toY - fromY) * progress);
    
    HPEN hTrackPen = CreatePen(PS_DASH, 2, RGB(255, 165, 0));
    HPEN hOldPen = (HPEN)SelectObject(hdc, hTrackPen);
    
    MoveToEx(hdc, fromX, fromY, NULL);
    LineTo(hdc, currentX, currentY);
    
    SelectObject(hdc, hOldPen);
    DeleteObject(hTrackPen);
    
    HBRUSH hDotBrush = CreateSolidBrush(RGB(255, 69, 0));
    HPEN hDotPen = CreatePen(PS_SOLID, 1, RGB(255, 69, 0));
    
    SelectObject(hdc, hDotBrush);
    SelectObject(hdc, hDotPen);
    
    Ellipse(hdc, currentX - 6, currentY - 6, currentX + 6, currentY + 6);
    
    DeleteObject(hDotBrush);
    DeleteObject(hDotPen);
}

POINT ScreenToBoard(int x, int y)
{
    POINT result = {-1, -1};
    
    int col = (x - BOARD_OFFSET_X) / CELL_SIZE;
    int row = (y - BOARD_OFFSET_Y) / CELL_SIZE;
    
    if (col >= 0 && col < 5 && row >= 0 && row < 12)
    {
        result.x = col;
        result.y = row;
    }
    
    return result;
}

void ShowGameOver(HWND hWnd, PLAYER_SIDE winner)
{
    GAME_STATS stats;
    g_game.GetStats(stats);
    
    WCHAR message[1024];
    const wchar_t* winnerName = (winner == SIDE_RED) ? L"\x7EA2\x65B9" : L"\x84DD\x65B9";
    
    wcscpy_s(message, g_strGameOver);
    wcscat_s(message, g_strWinner);
    wcscat_s(message, g_strStats);
    wcscat_s(message, g_strRed);
    wcscat_s(message, g_strMoves);
    wcscat_s(message, g_strCaptures);
    wcscat_s(message, g_strLost);
    wcscat_s(message, g_strBlue);
    wcscat_s(message, g_strMoves);
    wcscat_s(message, g_strCaptures);
    wcscat_s(message, g_strLost);
    
    WCHAR formattedMsg[1024];
    swprintf_s(formattedMsg, message, winnerName,
        stats.redMoves, stats.redCaptures, stats.redPiecesLost,
        stats.blueMoves, stats.blueCaptures, stats.bluePiecesLost);
    
    MessageBox(hWnd, formattedMsg, g_strGameOverTitle, MB_OK | MB_ICONINFORMATION);
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
        {
            g_game.SetBgColor(RGB(200, 200, 200));
        }
        break;
        
    case WM_COMMAND:
        {
            int wmId = LOWORD(wParam);
            switch (wmId)
            {
            case IDM_GAME_START:
                {
                    g_game.InitGame();
                    InvalidateRect(hWnd, NULL, FALSE);
                }
                break;
                
            case IDM_GAME_SETTINGS:
                {
                    DialogBox(hInst, MAKEINTRESOURCE(IDD_SETTINGS_DIALOG), hWnd, SettingsDlgProc);
                }
                break;
                
            case IDM_GAME_RULES:
                {
                    DialogBox(hInst, MAKEINTRESOURCE(IDD_RULES_DIALOG), hWnd, RulesDlgProc);
                }
                break;
                
            case IDM_ABOUT:
                DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
                break;
                
            case IDM_EXIT:
                DestroyWindow(hWnd);
                break;
                
            default:
                return DefWindowProc(hWnd, message, wParam, lParam);
            }
        }
        break;
        
    case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);
            
            CreateBackBuffer(hWnd);
            
            if (g_hBackBufferDC)
            {
                DrawBoard(g_hBackBufferDC, hWnd);
                BitBlt(hdc, 0, 0, g_backBufferWidth, g_backBufferHeight,
                    g_hBackBufferDC, 0, 0, SRCCOPY);
            }
            
            EndPaint(hWnd, &ps);
        }
        break;
        
    case WM_LBUTTONDOWN:
        {
            if (g_game.GetGameState() != STATE_PLAYING) break;
            if (g_game.IsAnimating()) break;
            
            int x = LOWORD(lParam);
            int y = HIWORD(lParam);
            POINT boardPos = ScreenToBoard(x, y);
            
            if (boardPos.x < 0 || boardPos.y < 0) break;
            
            PLAYER_SIDE currentTurn = g_game.GetCurrentTurn();
            GAME_MODE gameMode = g_game.GetGameMode();
            
            if (gameMode == MODE_HUMAN_VS_AI && currentTurn == SIDE_BLUE)
            {
                break;
            }
            
            POINT selectedPos = g_game.GetSelectedPos();
            if (selectedPos.x >= 0 && selectedPos.y >= 0)
            {
                MOVE_RESULT result = g_game.MovePiece(boardPos.y, boardPos.x);
                if (result != MOVE_INVALID)
                {
                    g_game.StartMoveAnimation(selectedPos, boardPos);
                    SetTimer(hWnd, ANIMATION_TIMER, 50, NULL);
                    
                    if (result == MOVE_WIN)
                    {
                        PLAYER_SIDE winner;
                        if (g_game.CheckGameOver(winner))
                        {
                            KillTimer(hWnd, ANIMATION_TIMER);
                            ShowGameOver(hWnd, winner);
                        }
                    }
                }
                else
                {
                    g_game.SelectPiece(boardPos.y, boardPos.x);
                }
            }
            else
            {
                g_game.SelectPiece(boardPos.y, boardPos.x);
            }
            
            InvalidateRect(hWnd, NULL, FALSE);
        }
        break;
        
    case WM_TIMER:
        {
            if (wParam == ANIMATION_TIMER)
            {
                g_game.UpdateMoveAnimation();
                InvalidateRect(hWnd, NULL, FALSE);
                
                if (!g_game.IsAnimating())
                {
                    KillTimer(hWnd, ANIMATION_TIMER);
                    
                    PLAYER_SIDE winner;
                    if (g_game.CheckGameOver(winner))
                    {
                        ShowGameOver(hWnd, winner);
                    }
                    else
                    {
                        GAME_MODE mode = g_game.GetGameMode();
                        PLAYER_SIDE turn = g_game.GetCurrentTurn();
                        
                        if (mode == MODE_HUMAN_VS_AI && turn == SIDE_BLUE)
                        {
                            SetTimer(hWnd, AI_MOVE_TIMER, 500, NULL);
                        }
                    }
                }
            }
            else if (wParam == AI_MOVE_TIMER)
            {
                KillTimer(hWnd, AI_MOVE_TIMER);
                
                if (g_game.GetGameState() == STATE_PLAYING)
                {
                    POINT oldPos = g_game.GetSelectedPos();
                    g_game.AIMakeMove();
                    POINT newPos = g_game.GetSelectedPos();
                    
                    if (oldPos.x >= 0)
                    {
                        g_game.StartMoveAnimation(oldPos, newPos);
                        SetTimer(hWnd, ANIMATION_TIMER, 50, NULL);
                    }
                    
                    InvalidateRect(hWnd, NULL, FALSE);
                }
            }
        }
        break;
        
    case WM_SIZE:
        {
            DestroyBackBuffer();
            InvalidateRect(hWnd, NULL, FALSE);
        }
        break;
        
    case WM_DESTROY:
        KillTimer(hWnd, ANIMATION_TIMER);
        KillTimer(hWnd, AI_MOVE_TIMER);
        DestroyBackBuffer();
        PostQuitMessage(0);
        break;
        
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}

INT_PTR CALLBACK SettingsDlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        {
            CheckRadioButton(hDlg, IDC_COLOR_RED, IDC_COLOR_WHITE, g_selectedColorId);
            CheckRadioButton(hDlg, IDC_MODE_HUMAN, IDC_MODE_AI, g_selectedModeId);
        }
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        {
            int wmId = LOWORD(wParam);
            
            if (wmId >= IDC_COLOR_RED && wmId <= IDC_COLOR_WHITE)
            {
                g_selectedColorId = wmId;
            }
            else if (wmId >= IDC_MODE_HUMAN && wmId <= IDC_MODE_AI)
            {
                g_selectedModeId = wmId;
            }
            
            if (wmId == IDOK)
            {
                COLORREF color;
                switch (g_selectedColorId)
                {
                case IDC_COLOR_RED: color = RGB(255, 200, 200); break;
                case IDC_COLOR_BLUE: color = RGB(200, 200, 255); break;
                case IDC_COLOR_GREEN: color = RGB(200, 255, 200); break;
                case IDC_COLOR_YELLOW: color = RGB(255, 255, 200); break;
                case IDC_COLOR_GRAY: color = RGB(200, 200, 200); break;
                case IDC_COLOR_WHITE: color = RGB(255, 255, 255); break;
                default: color = RGB(200, 200, 200); break;
                }
                g_game.SetBgColor(color);
                
                GAME_MODE mode = (g_selectedModeId == IDC_MODE_AI) ? MODE_HUMAN_VS_AI : MODE_HUMAN_VS_HUMAN;
                g_game.SetGameMode(mode);
                
                EndDialog(hDlg, IDOK);
                return (INT_PTR)TRUE;
            }
            else if (wmId == IDCANCEL)
            {
                EndDialog(hDlg, IDCANCEL);
                return (INT_PTR)TRUE;
            }
        }
        break;
    }
    return (INT_PTR)FALSE;
}

INT_PTR CALLBACK RulesDlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}
