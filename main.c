#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdlib.h>
#include <time.h>

#define BOARD_W 10
#define BOARD_H 22
#define VISIBLE_TOP 2
#define CELL 30
#define TIMER_ID 1

typedef struct { int x, y; } Block;
typedef struct { int type, rot, x, y; } Piece;

static HWND window;
static int board[BOARD_H][BOARD_W];
static Piece current, next, hold;
static int hasHold, canHold, bag[7], bagAt;
static int score, lines, level, combo;
static BOOL playing, paused, gameOver;
static DWORD lastFall;

/* S, Z, J, L, T, O, I rotations; four cells per rotation */
static const Block shapes[7][4][4] = {
    {{{1,0},{1,1},{0,1},{0,2}},{{0,1},{1,1},{1,2},{2,2}},{{1,0},{1,1},{0,1},{0,2}},{{0,1},{1,1},{1,2},{2,2}}},
    {{{0,0},{0,1},{1,1},{1,2}},{{1,1},{2,1},{0,2},{1,2}},{{0,0},{0,1},{1,1},{1,2}},{{1,1},{2,1},{0,2},{1,2}}},
    {{{0,0},{0,1},{1,1},{2,1}},{{1,0},{2,0},{1,1},{1,2}},{{0,1},{1,1},{2,1},{2,2}},{{1,0},{1,1},{0,2},{1,2}}},
    {{{2,0},{0,1},{1,1},{2,1}},{{1,0},{1,1},{1,2},{2,2}},{{0,1},{1,1},{2,1},{0,2}},{{0,0},{1,0},{1,1},{1,2}}},
    {{{1,0},{0,1},{1,1},{2,1}},{{1,0},{1,1},{2,1},{1,2}},{{0,1},{1,1},{2,1},{1,2}},{{1,0},{0,1},{1,1},{1,2}}},
    {{{1,0},{2,0},{1,1},{2,1}},{{1,0},{2,0},{1,1},{2,1}},{{1,0},{2,0},{1,1},{2,1}},{{1,0},{2,0},{1,1},{2,1}}},
    {{{0,1},{1,1},{2,1},{3,1}},{{2,0},{2,1},{2,2},{2,3}},{{0,2},{1,2},{2,2},{3,2}},{{1,0},{1,1},{1,2},{1,3}}}
};

static const COLORREF colors[8] = { RGB(0,0,0), RGB(69,231,255), RGB(255,82,103), RGB(83,130,255), RGB(255,165,65), RGB(188,104,255), RGB(255,218,79), RGB(74,222,128) };

static void refillBag(void) { int i, j, t; for(i=0;i<7;i++) bag[i]=i; for(i=6;i>0;i--){j=rand()%(i+1);t=bag[i];bag[i]=bag[j];bag[j]=t;} bagAt=0; }
static int takePiece(void) { if(bagAt==7) refillBag(); return bag[bagAt++]; }
static BOOL fits(Piece p) { int i,x,y; for(i=0;i<4;i++){ x=p.x+shapes[p.type][p.rot][i].x; y=p.y+shapes[p.type][p.rot][i].y; if(x<0||x>=BOARD_W||y>=BOARD_H||(y>=0&&board[y][x])) return FALSE;} return TRUE; }
static void spawn(void) { current.type=next.type; current.rot=0; current.x=3; current.y=0; next.type=takePiece(); if(!fits(current)){gameOver=TRUE;playing=FALSE;} }
static void resetGame(void) { ZeroMemory(board,sizeof(board)); refillBag(); next.type=takePiece(); hasHold=FALSE; canHold=TRUE; score=lines=0; level=1; combo=-1; paused=gameOver=FALSE; playing=TRUE; spawn(); lastFall=GetTickCount(); }
static void lockPiece(void) { int i,x,y,n=0,row,col; for(i=0;i<4;i++){x=current.x+shapes[current.type][current.rot][i].x;y=current.y+shapes[current.type][current.rot][i].y;if(y>=0)board[y][x]=current.type+1;} for(row=0;row<BOARD_H;row++){BOOL full=TRUE;for(col=0;col<BOARD_W;col++)if(!board[row][col])full=FALSE;if(full){for(y=row;y>0;y--)for(col=0;col<BOARD_W;col++)board[y][col]=board[y-1][col];for(col=0;col<BOARD_W;col++)board[0][col]=0;n++;}}
    if(n){static const int pts[]={0,100,300,500,800}; combo++; score+=pts[n]*level+(combo>0?50*combo*level:0);lines+=n;level=lines/10+1;}else combo=-1; canHold=TRUE; spawn(); }
static void drop(BOOL hard) { Piece p=current; int distance=0; while(fits((Piece){p.type,p.rot,p.x,p.y+1})){p.y++;distance++;} if(hard){current=p;score+=distance*2;lockPiece();}else{p=current;p.y++;if(fits(p)){current=p;score++;}else lockPiece();} }
static void movePiece(int dx) { Piece p=current;p.x+=dx;if(fits(p))current=p; }
static void rotatePiece(int dir) { Piece p=current; static const int kicks[][2]={{0,0},{-1,0},{1,0},{-2,0},{2,0},{0,-1}};int i;p.rot=(p.rot+dir+4)%4;for(i=0;i<6;i++){Piece q=p;q.x+=kicks[i][0];q.y+=kicks[i][1];if(fits(q)){current=q;return;}} }
static void holdPiece(void) { int t;if(!canHold)return;canHold=FALSE;if(!hasHold){hold.type=current.type;hasHold=TRUE;spawn();}else{t=hold.type;hold.type=current.type;current.type=t;current.rot=0;current.x=3;current.y=0;if(!fits(current)){gameOver=TRUE;playing=FALSE;}} }

static void rect(HDC h,int l,int t,int r,int b,COLORREF c){HBRUSH br=CreateSolidBrush(c);RECT q={l,t,r,b};FillRect(h,&q,br);DeleteObject(br);}
static void text(HDC h,int x,int y,int size,COLORREF c,const char *s){HFONT f=CreateFontA(-size,0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,"Segoe UI");SelectObject(h,f);SetBkMode(h,TRANSPARENT);SetTextColor(h,c);TextOutA(h,x,y,s,lstrlenA(s));DeleteObject(f);}
static void block(HDC h,int x,int y,int v,BOOL ghost){COLORREF c=colors[v];if(ghost){c=RGB((GetRValue(c)+17)/2,(GetGValue(c)+20)/2,(GetBValue(c)+27)/2);}rect(h,x+2,y+2,x+CELL-2,y+CELL-2,c);rect(h,x+5,y+5,x+CELL-5,y+8,RGB(255,255,255));}
static void mini(HDC h,int type,int sx,int sy){int i;for(i=0;i<4;i++)block(h,sx+shapes[type][0][i].x*16,sy+shapes[type][0][i].y*16,type+1,FALSE);}
static void control(HDC h,int y,const char *key,const char *label){rect(h,55,y,105,y+31,RGB(43,52,82));text(h,66,y+6,13,RGB(244,247,255),key);text(h,119,y+7,14,RGB(169,181,213),label);}
static void draw(HDC h, int width, int height){int ox=300,oy=70,row,col,i;char s[32];HBRUSH bg=CreateSolidBrush(RGB(13,16,30));RECT all={0,0,width,height};FillRect(h,&all,bg);DeleteObject(bg);
    text(h,52,50,38,RGB(244,247,255),"TETRIS");text(h,54,94,14,RGB(115,130,166),"CLASSIC MODE");
    text(h,55,162,15,RGB(130,145,182),"CONTROLS");rect(h,52,190,258,510,RGB(20,25,45));
    control(h,207,"LEFT","Move left");control(h,244,"RIGHT","Move right");control(h,281,"UP","Rotate clockwise");control(h,318,"Z","Rotate counter-clockwise");control(h,355,"DOWN","Soft drop");control(h,392,"SPACE","Hard drop");control(h,429,"C","Hold piece");control(h,466,"P","Pause / Resume");
    rect(h,ox-6,oy-6,ox+BOARD_W*CELL+6,oy+(BOARD_H-VISIBLE_TOP)*CELL+6,RGB(44,53,83));rect(h,ox,oy,ox+BOARD_W*CELL,oy+(BOARD_H-VISIBLE_TOP)*CELL,RGB(20,25,45));
    for(row=VISIBLE_TOP;row<BOARD_H;row++)for(col=0;col<BOARD_W;col++){int x=ox+col*CELL,y=oy+(row-VISIBLE_TOP)*CELL;rect(h,x+1,y+1,x+CELL-1,y+CELL-1,RGB(28,34,57));if(board[row][col])block(h,x,y,board[row][col],FALSE);}
    if(playing){Piece g=current;while(fits((Piece){g.type,g.rot,g.x,g.y+1}))g.y++;for(i=0;i<4;i++){int x=ox+(g.x+shapes[g.type][g.rot][i].x)*CELL,y=oy+(g.y+shapes[g.type][g.rot][i].y-VISIBLE_TOP)*CELL;if(g.y+shapes[g.type][g.rot][i].y>=VISIBLE_TOP)block(h,x,y,g.type+1,TRUE);}for(i=0;i<4;i++){int x=ox+(current.x+shapes[current.type][current.rot][i].x)*CELL,y=oy+(current.y+shapes[current.type][current.rot][i].y-VISIBLE_TOP)*CELL;if(current.y+shapes[current.type][current.rot][i].y>=VISIBLE_TOP)block(h,x,y,current.type+1,FALSE);}}
    text(h,660,75,15,RGB(130,145,182),"NEXT");rect(h,655,103,790,190,RGB(25,31,52));mini(h,next.type,685,125);
    text(h,660,218,15,RGB(130,145,182),"HOLD");rect(h,655,246,790,333,RGB(25,31,52));if(hasHold)mini(h,hold.type,685,268);
    text(h,660,374,15,RGB(130,145,182),"SCORE");wsprintfA(s,"%06d",score);text(h,660,397,28,RGB(244,247,255),s);text(h,660,449,15,RGB(130,145,182),"LEVEL");wsprintfA(s,"%d",level);text(h,660,471,28,RGB(244,247,255),s);text(h,660,523,15,RGB(130,145,182),"LINES");wsprintfA(s,"%d",lines);text(h,660,545,28,RGB(244,247,255),s);
    text(h,55,535,14,RGB(115,130,166),"R  Restart game");text(h,55,595,14,RGB(130,145,182),"GAME FEATURES");text(h,55,620,13,RGB(90,105,143),"7-bag randomizer");text(h,55,642,13,RGB(90,105,143),"Ghost piece + combos");
    if(paused||gameOver){rect(h,ox+20,oy+250,ox+280,oy+390,RGB(17,22,40));text(h,ox+72,oy+280,30,RGB(244,247,255),gameOver?"GAME OVER":"PAUSED");text(h,ox+78,oy+327,14,RGB(151,166,204),gameOver?"Press R to play again":"Press P to resume");}
}
static LRESULT CALLBACK proc(HWND w,UINT m,WPARAM key,LPARAM lp){switch(m){case WM_CREATE:SetTimer(w,TIMER_ID,16,NULL);return 0;case WM_ERASEBKGND:return 1;case WM_TIMER:if(playing&&!paused&&!gameOver){DWORD now=GetTickCount();DWORD interval=(DWORD)(800-(level-1)*55);if(interval<90)interval=90;if(now-lastFall>=interval){Piece p=current;p.y++;if(fits(p))current=p;else lockPiece();lastFall=now;}InvalidateRect(w,NULL,FALSE);}return 0;case WM_KEYDOWN:if(key=='R'){resetGame();}else if(key=='P'&&playing)paused=!paused;else if(playing&&!paused){if(key==VK_LEFT)movePiece(-1);else if(key==VK_RIGHT)movePiece(1);else if(key==VK_UP||key=='X')rotatePiece(1);else if(key=='Z')rotatePiece(-1);else if(key==VK_DOWN)drop(FALSE);else if(key==VK_SPACE)drop(TRUE);else if(key=='C')holdPiece();}InvalidateRect(w,NULL,FALSE);return 0;case WM_PAINT:{PAINTSTRUCT ps;RECT area;HDC h=BeginPaint(w,&ps),mem=CreateCompatibleDC(h);HBITMAP bmp;GetClientRect(w,&area);bmp=CreateCompatibleBitmap(h,area.right,area.bottom);SelectObject(mem,bmp);draw(mem,area.right,area.bottom);BitBlt(h,0,0,area.right,area.bottom,mem,0,0,SRCCOPY);DeleteObject(bmp);DeleteDC(mem);EndPaint(w,&ps);return 0;}case WM_DESTROY:PostQuitMessage(0);return 0;}return DefWindowProc(w,m,key,lp);}
int WINAPI WinMain(HINSTANCE h,HINSTANCE p,LPSTR cmd,int show){(void)p;(void)cmd;WNDCLASSA wc={0};wc.lpfnWndProc=proc;wc.hInstance=h;wc.hCursor=LoadCursor(NULL,IDC_ARROW);wc.lpszClassName="TetrisC";wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);RegisterClassA(&wc);window=CreateWindowExA(0,"TetrisC","Tetris - C Edition",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,160,50,870,760,NULL,NULL,h,NULL);srand((unsigned)time(NULL));resetGame();ShowWindow(window,show);MSG msg;while(GetMessage(&msg,NULL,0,0)){TranslateMessage(&msg);DispatchMessage(&msg);}return 0;}
