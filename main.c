/*
 * SNAKE INTELIGENTE - Versao com BFS v3.2
 * Windows Console com UTF-8 + Unicode + Emoji
 *
 * Compile: gcc snake_bfs.c -o snake_bfs.exe
 * Requer: Windows com terminal moderno (Windows Terminal recomendado)
 *
 * NOVIDADES v3.2:
 *  - Modo 2 Jogadores (P1: WASD  |  P2: Setas)
 *  - Escolha no menu: Solo / 2 Jogadores / Auto (BFS)
 *  - Cobras com visual distinto por jogador
 *  - Placar independente por jogador
 *  - Colisao entre cobras (matar o adversario)
 *  - Tela de vitoria ao fim da partida 2P
 *
 * NOVIDADES v3.3:
 *  - Fruta VIDA EXTRA (coracao): aparece a partir do nivel 4
 *  - Fica visivel por apenas 7 segundos, depois some
 *  - Aparece de forma aleatoria durante os niveis
 *  - Maximo de 3 vidas extras acumuladas
 *  - Ao morrer com vidas extras, o jogador renascera no centro
 *
 * MANTIDO v3.1:
 *  - Obstaculos reduzidos para 10, moveis a partir do nivel 5
 *  - Fruta ESCUDO (invulnerabilidade 5s)
 *  - Fruta RAIO (pontos dobros 10s)
 *  - BFS path/visited overlay
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <conio.h>
#include <windows.h>

/* ========================= DIMENSOES ========================= */

#define WIDTH       40
#define HEIGHT      26
#define TOP          3

#define ARENA_LEFT   1
#define ARENA_RIGHT (ARENA_LEFT + WIDTH*2 + 1)

#define PANEL_X     (ARENA_RIGHT + 3)
#define PANEL_W     24

#define CON_COLS    (PANEL_X + PANEL_W + 2)
#define CON_ROWS    35

/* ========================= JOGO ========================= */

#define FRUIT_COUNT     6
#define MAX_SNAKE     800
#define MAX_RANKING     5
#define RANKING_FILE  "ranking.txt"
#define OBSTACLE_COUNT  10

#define INITIAL_SPEED  140
#define MIN_SPEED       50
#define LEVEL_STEP      80

#define OBSTACLE_MOVE_LEVEL 5

#define SHIELD_DURATION  5
#define DOUBLE_DURATION 10

/* ========================= VIDA EXTRA ========================= */
#define BONUS_LIFE_DURATION     7       /* segundos que a fruta fica visivel */
#define BONUS_LIFE_MIN_LEVEL    4       /* nivel minimo para aparecer (apos fase 3) */
#define BONUS_LIFE_MAX          3       /* maximo de vidas extras acumuladas */
#define BONUS_LIFE_SPAWN_CHANCE 3       /* chance por tick (1 em N) de tentar spawnar */
#define BONUS_LIFE_COOLDOWN     15      /* segundos minimos entre spawns */

/* ========================= BFS ========================= */

#define BFS_MAX     (WIDTH * HEIGHT)

typedef struct { int x, y; } BfsNode;

BfsNode bfs_queue[BFS_MAX];
int     bfs_front = 0;
int     bfs_rear  = 0;

int     bfs_visited_arr[WIDTH + 1][HEIGHT + 1];
BfsNode bfs_parent[WIDTH + 1][HEIGHT + 1];

BfsNode bfs_path[BFS_MAX];
int     bfs_path_len = 0;

BfsNode bfs_visited_cells[BFS_MAX];
int     bfs_visited_count = 0;

int bfs_dx[4] = { 1, -1, 0,  0 };
int bfs_dy[4] = { 0,  0, 1, -1 };

/* ========================= UNICODE / EMOJI ========================= */

/* Cobra P1 (verde) */
#define SYM_HEAD_P1        "\xF0\x9F\x9F\xA2"
#define SYM_BODY_P1        "\xF0\x9F\x9F\xA9"
#define SYM_TAIL_P1        "\xF0\x9F\x9F\xA8"

/* Cobra P2 (azul) */
#define SYM_HEAD_P2        "\xF0\x9F\x94\xB5"
#define SYM_BODY_P2        "\xF0\x9F\x94\xB7"
#define SYM_TAIL_P2        "\xF0\x9F\x94\xB6"

/* Cobra AUTO */
#define SYM_HEAD_AUTO      "\xF0\x9F\xA4\x96"
#define SYM_BODY_FAST      "\xF0\x9F\x94\xB5"

/* Frutas */
#define SYM_APPLE       "\xF0\x9F\x8D\x8E"
#define SYM_GRAPE       "\xF0\x9F\x8D\x87"
#define SYM_CHERRY      "\xF0\x9F\x8D\x92"
#define SYM_STAR        "\xE2\xAD\x90"
#define SYM_GEM         "\xF0\x9F\x92\x8E"
#define SYM_SHIELD      "\xF0\x9F\x9B\xA1"
#define SYM_LIGHTNING   "\xE2\x9A\xA1"
#define SYM_HEART       "\xE2\x9D\xA4"    /* Vida extra */

/* HUD */
#define SYM_PAUSE       "\xE2\x8F\xB8"
#define SYM_SKULL       "\xF0\x9F\x92\x80"
#define SYM_TROPHY      "\xF0\x9F\x8F\x86"
#define SYM_SPEED_SLOW  "\xF0\x9F\x90\xA2"
#define SYM_SPEED_MED   "\xF0\x9F\x9A\xB6"
#define SYM_SPEED_FAST  "\xF0\x9F\x9A\x80"
#define SYM_SPEED_INS   "\xE2\x9A\xA1"
#define SYM_CROWN       "\xF0\x9F\x91\x91"
#define SYM_CTRL        "\xF0\x9F\x8E\xAE"
#define SYM_FIRE        "\xF0\x9F\x94\xA5"
#define SYM_ROBOT       "\xF0\x9F\xA4\x96"
#define SYM_BRAIN       "\xF0\x9F\xA7\xA0"
#define SYM_PATH        "\xC2\xB7"
#define SYM_OBSTACLE    "\xE2\x96\xA0"
#define SYM_SWORD       "\xE2\x9A\x94"
#define SYM_P1          "\xF0\x9F\x9F\xA2"
#define SYM_P2          "\xF0\x9F\x94\xB5"

/* Bordas */
#define BOX_TL   "\xE2\x94\x8C"
#define BOX_TR   "\xE2\x94\x90"
#define BOX_BL   "\xE2\x94\x94"
#define BOX_BR   "\xE2\x94\x98"
#define BOX_H    "\xE2\x94\x80"
#define BOX_V    "\xE2\x94\x82"
#define BOX_TLH  "\xE2\x95\x94"
#define BOX_TRH  "\xE2\x95\x97"
#define BOX_BLH  "\xE2\x95\x9A"
#define BOX_BRH  "\xE2\x95\x9D"
#define BOX_DH   "\xE2\x95\x90"
#define BOX_DV   "\xE2\x95\x91"
#define BOX_LM   "\xE2\x95\xA0"
#define BOX_RM   "\xE2\x95\xA3"
#define BLOCK    "\xE2\x96\x93"
#define DOT_BG   "\xC2\xB7"
#define BAR_FULL  "\xE2\x96\x88"
#define BAR_HALF  "\xE2\x96\x91"

/* ========================= CORES ========================= */
#define C_RESET      7
#define C_PANEL      11
#define C_PANEL_HDR  14
#define C_PANEL_VAL  15
#define C_SCORE      14
#define C_LEVEL      10
#define C_TIME       13
#define C_SPEED      12
#define C_PAUSED     12
#define C_BG         8
#define C_TITLE      14
#define C_NORMAL     7
#define C_FLASH      15
#define C_GAMEOVER   12
#define C_BEST       10
#define C_COMBO      12
#define C_BAR_FILL   10
#define C_BAR_EMPTY  8
#define C_BORDER_L1  11
#define C_BORDER_L2  10
#define C_BORDER_L3  14
#define C_BORDER_L4  12
#define C_BORDER_L5  13
#define C_BFS_PATH   9
#define C_BFS_VISIT  2
#define C_OBSTACLE   4
#define C_MODE_MAN   10
#define C_MODE_AUTO  9
#define C_BFS_INFO   3
#define C_SHIELD     9
#define C_DOUBLE     14
#define C_P1         10
#define C_P2         9
#define C_P1_DARK    2
#define C_P2_DARK    1
#define C_WINNER     14
#define C_DRAW       13
#define C_LIFE       12   /* cor da fruta vida extra (vermelho brilhante) */

/* ========================= TIPOS ========================= */

typedef struct { int x, y; } Segment;

typedef struct {
    int   x, y, value;
    const char *symbol;
    int   color, rarity;
    int   is_powerup;
} Fruit;

typedef struct {
    char name[32];
    int  score;
} RankEntry;

typedef enum {
    STATE_MENU = 0,
    STATE_PLAYING,
    STATE_RANKING,
    STATE_GAMEOVER,
    STATE_EXIT
} GameState;

typedef enum {
    DIR_UP = 0, DIR_RIGHT, DIR_DOWN, DIR_LEFT
} Direction;

typedef struct {
    int x, y;
    int dx, dy;
    int move_timer;
    int move_interval;
} Obstacle;

typedef enum {
    MODE_SOLO = 0,
    MODE_AUTO = 1,
    MODE_2P   = 2
} GameMode;

/* Estrutura de jogador */
typedef struct {
    Segment   body[MAX_SNAKE];
    int       len;
    Direction dir;
    Direction nextDir;
    int       score;
    int       alive;
    int       shieldActive;
    time_t    shieldEnd;
    int       doubleActive;
    time_t    doubleEnd;
    const char *symHead;
    const char *symBody;
    const char *symTail;
    int       label;        /* 1 ou 2 */
} Player;

/* ========================= GLOBAIS ========================= */

HANDLE hConsole;

Player    p1, p2;
GameMode  gameMode = MODE_SOLO;

Fruit     fruits[FRUIT_COUNT];
RankEntry ranking[MAX_RANKING];

Obstacle  obstacles[OBSTACLE_COUNT];
int       obstacleCount = 0;

int level         = 1;
int speedMs       = INITIAL_SPEED;
int paused        = 0;
int gameOver      = 0;
int fruitsEaten   = 0;
int comboCount    = 0;

int menuIndex      = 0;
int gameOverIndex  = 0;

static int menuNeedsRedraw     = 1;
static int menuLastIndex       = -1;
static int gameoverNeedsRedraw = 1;
static int gameoverLastIndex   = -1;
static int rankingNeedsRedraw  = 1;

time_t startTime;
time_t pauseStart;
int    pausedSeconds = 0;

static int lastElapsed  = -1;
static int lastLevel    = -1;
static int lastScore    = -1;
static int lastCombo    = -1;
static int lastShield   = -1;
static int lastDouble   = -1;
static int lastLives    = -1;

int showBfsPath  = 1;
int showBfsVisit = 0;

/* ========================= VIDA EXTRA - GLOBAIS ========================= */
int    extraLives       = 0;          /* vidas extras acumuladas (max 3) */
int    bonusFruitActive = 0;          /* 1 se a fruta de vida esta visivel */
int    bonusFruitX      = 0;
int    bonusFruitY      = 0;
time_t bonusFruitSpawnTime = 0;       /* quando a fruta foi spawnada */
time_t bonusFruitLastSpawn = 0;       /* timestamp do ultimo spawn (para cooldown) */
int    bonusTickCounter = 0;          /* contador de ticks para randomizar spawn */

/* ========================= CONSOLE ========================= */

void gotoxy(int x, int y) {
    COORD c = { (SHORT)x, (SHORT)y };
    SetConsoleCursorPosition(hConsole, c);
}
void set_color(int color) { SetConsoleTextAttribute(hConsole, color); }
void hide_cursor(void) { CONSOLE_CURSOR_INFO ci={1,FALSE}; SetConsoleCursorInfo(hConsole,&ci); }
void show_cursor(void)  { CONSOLE_CURSOR_INFO ci={20,TRUE}; SetConsoleCursorInfo(hConsole,&ci); }
void clear_screen(void) { system("cls"); }

void write_at(int x, int y, int color, const char *text) {
    gotoxy(x,y); set_color(color); printf("%s",text); set_color(C_RESET); fflush(stdout);
}
void fill_spaces(int x, int y, int n) {
    gotoxy(x,y); for(int i=0;i<n;i++) putchar(' '); fflush(stdout);
}
void trim_newline(char *s) {
    size_t n=strlen(s);
    while(n>0&&(s[n-1]=='\n'||s[n-1]=='\r')) s[--n]='\0';
}

/* ========================= CAIXAS UNICODE ========================= */

void draw_box_unicode(int left, int top, int right, int bottom, int color) {
    set_color(color);
    gotoxy(left,top); printf("%s",BOX_TL);
    for(int x=left+1;x<right;x++) printf("%s",BOX_H);
    printf("%s",BOX_TR);
    for(int y=top+1;y<bottom;y++) { gotoxy(left,y); printf("%s",BOX_V); gotoxy(right,y); printf("%s",BOX_V); }
    gotoxy(left,bottom); printf("%s",BOX_BL);
    for(int x=left+1;x<right;x++) printf("%s",BOX_H);
    printf("%s",BOX_BR);
    set_color(C_RESET); fflush(stdout);
}

void draw_box_double(int left, int top, int right, int bottom, int color) {
    set_color(color);
    gotoxy(left,top); printf("%s",BOX_TLH);
    for(int x=left+1;x<right;x++) printf("%s",BOX_DH);
    printf("%s",BOX_TRH);
    for(int y=top+1;y<bottom;y++) { gotoxy(left,y); printf("%s",BOX_DV); gotoxy(right,y); printf("%s",BOX_DV); }
    gotoxy(left,bottom); printf("%s",BOX_BLH);
    for(int x=left+1;x<right;x++) printf("%s",BOX_DH);
    printf("%s",BOX_BRH);
    set_color(C_RESET); fflush(stdout);
}

void draw_separator_double(int left, int y, int right, int color) {
    set_color(color); gotoxy(left,y); printf("%s",BOX_LM);
    for(int x=left+1;x<right;x++) printf("%s",BOX_DH);
    printf("%s",BOX_RM); set_color(C_RESET); fflush(stdout);
}

void clear_inside_box(int left, int top, int right, int bottom) {
    for(int y=top+1;y<bottom;y++) { gotoxy(left+1,y); for(int x=left+1;x<right;x++) putchar(' '); }
    fflush(stdout);
}

void print_centered_range(int left, int right, int y, int color, const char *text) {
    int w=right-left-1, len=(int)strlen(text);
    int x=left+1+(w-len)/2; if(x<left+1) x=left+1;
    write_at(x,y,color,text);
}

/* ========================= COR DE BORDA ========================= */

int border_color_for_level(void) {
    switch(((level-1)%5)) {
        case 0: return C_BORDER_L1; case 1: return C_BORDER_L2;
        case 2: return C_BORDER_L3; case 3: return C_BORDER_L4;
        case 4: return C_BORDER_L5;
    }
    return C_BORDER_L1;
}

/* ========================= RANKING ========================= */

void load_ranking(int *count) {
    FILE *f=fopen(RANKING_FILE,"r"); *count=0; if(!f) return;
    while(*count<MAX_RANKING && fscanf(f,"%31[^;];%d\n",ranking[*count].name,&ranking[*count].score)==2) (*count)++;
    fclose(f);
}
void save_ranking(int count) {
    FILE *f=fopen(RANKING_FILE,"w"); if(!f) return;
    for(int i=0;i<count;i++) fprintf(f,"%s;%d\n",ranking[i].name,ranking[i].score);
    fclose(f);
}
int best_score(void) { int c=0; load_ranking(&c); return c?ranking[0].score:0; }

void insert_ranking(const char *name, int sc) {
    int count=0; load_ranking(&count);
    if(count<MAX_RANKING) { strncpy(ranking[count].name,name,31); ranking[count].name[31]='\0'; ranking[count].score=sc; count++; }
    else if(sc>ranking[count-1].score) { strncpy(ranking[count-1].name,name,31); ranking[count-1].name[31]='\0'; ranking[count-1].score=sc; }
    else return;
    for(int i=0;i<count-1;i++) for(int j=i+1;j<count;j++) if(ranking[j].score>ranking[i].score) { RankEntry t=ranking[i]; ranking[i]=ranking[j]; ranking[j]=t; }
    if(count>MAX_RANKING) count=MAX_RANKING;
    save_ranking(count);
}

/* ========================= UTIL ========================= */

static int arena_col(int lx) { return ARENA_LEFT+1+(lx-1)*2; }

int is_on_player(Player *p, int x, int y) {
    for(int i=0;i<p->len;i++) if(p->body[i].x==x && p->body[i].y==y) return 1;
    return 0;
}
int is_on_any_snake(int x, int y) {
    if(is_on_player(&p1,x,y)) return 1;
    if(gameMode==MODE_2P && p2.alive && is_on_player(&p2,x,y)) return 1;
    return 0;
}
int is_obstacle(int x, int y) {
    for(int i=0;i<obstacleCount;i++) if(obstacles[i].x==x && obstacles[i].y==y) return 1;
    return 0;
}
int fruit_at(int x, int y) {
    for(int i=0;i<FRUIT_COUNT;i++) if(fruits[i].x==x && fruits[i].y==y) return i;
    return -1;
}
int is_free_for_bfs(int x, int y) {
    if(x<1||x>WIDTH||y<=TOP||y>=HEIGHT) return 0;
    if(is_obstacle(x,y)) return 0;
    for(int i=1;i<p1.len;i++) if(p1.body[i].x==x && p1.body[i].y==y) return 0;
    if(gameMode==MODE_2P && p2.alive) for(int i=0;i<p2.len;i++) if(p2.body[i].x==x && p2.body[i].y==y) return 0;
    return 1;
}

/* ========================= POWER-UP HELPERS ========================= */

void update_powerups_player(Player *p) {
    time_t now=time(NULL);
    if(p->shieldActive && now>=p->shieldEnd) p->shieldActive=0;
    if(p->doubleActive && now>=p->doubleEnd) p->doubleActive=0;
}
int apply_multiplier(Player *p, int base) { return p->doubleActive ? base*2 : base; }

/* ========================= BFS ========================= */

void bfs_enqueue(int x, int y) { bfs_queue[bfs_rear].x=x; bfs_queue[bfs_rear].y=y; bfs_rear++; }
BfsNode bfs_dequeue(void) { return bfs_queue[bfs_front++]; }

int run_bfs(int sx, int sy, int fx, int fy) {
    bfs_front=0; bfs_rear=0; bfs_path_len=0; bfs_visited_count=0;
    memset(bfs_visited_arr,0,sizeof(bfs_visited_arr));
    bfs_enqueue(sx,sy); bfs_visited_arr[sx][sy]=1;
    bfs_visited_cells[bfs_visited_count].x=sx; bfs_visited_cells[bfs_visited_count].y=sy; bfs_visited_count++;
    while(bfs_front!=bfs_rear) {
        BfsNode cur=bfs_dequeue();
        if(cur.x==fx && cur.y==fy) {
            BfsNode temp[BFS_MAX]; int tl=0;
            BfsNode node={fx,fy};
            while(!(node.x==sx && node.y==sy)) { temp[tl++]=node; node=bfs_parent[node.x][node.y]; }
            bfs_path_len=0;
            for(int i=tl-1;i>=0;i--) bfs_path[bfs_path_len++]=temp[i];
            return 1;
        }
        for(int i=0;i<4;i++) {
            int nx=cur.x+bfs_dx[i], ny=cur.y+bfs_dy[i];
            if(nx>=1&&ny>TOP&&nx<=WIDTH&&ny<HEIGHT&&!bfs_visited_arr[nx][ny]&&is_free_for_bfs(nx,ny)) {
                bfs_enqueue(nx,ny); bfs_visited_arr[nx][ny]=1; bfs_parent[nx][ny]=cur;
                if(bfs_visited_count<BFS_MAX) { bfs_visited_cells[bfs_visited_count].x=nx; bfs_visited_cells[bfs_visited_count].y=ny; bfs_visited_count++; }
            }
        }
    }
    return 0;
}

int find_nearest_fruit_bfs(void) {
    int bl=999999, bi=-1;
    BfsNode bp[BFS_MAX]; int bpl=0;
    BfsNode bv[BFS_MAX]; int bvc=0;
    for(int i=0;i<FRUIT_COUNT;i++) {
        if(run_bfs(p1.body[0].x,p1.body[0].y,fruits[i].x,fruits[i].y)) {
            if(bfs_path_len<bl) {
                bl=bfs_path_len; bi=i; bpl=bfs_path_len;
                memcpy(bp,bfs_path,sizeof(BfsNode)*bpl);
                bvc=bfs_visited_count;
                memcpy(bv,bfs_visited_cells,sizeof(BfsNode)*bvc);
            }
        }
    }
    if(bi>=0) { bfs_path_len=bpl; memcpy(bfs_path,bp,sizeof(BfsNode)*bpl); bfs_visited_count=bvc; memcpy(bfs_visited_cells,bv,sizeof(BfsNode)*bvc); return 1; }
    bfs_path_len=0; bfs_visited_count=0; return 0;
}

int is_on_bfs_path(int x, int y) { for(int i=0;i<bfs_path_len;i++) if(bfs_path[i].x==x&&bfs_path[i].y==y) return 1; return 0; }
int is_bfs_vc(int x, int y) { for(int i=0;i<bfs_visited_count;i++) if(bfs_visited_cells[i].x==x&&bfs_visited_cells[i].y==y) return 1; return 0; }

/* ========================= BARRA DE PROGRESSO ========================= */

void draw_progress_bar(int x, int y, int bw, int value, int maxval) {
    if(maxval<=0) maxval=1;
    int f=(value*bw)/maxval; if(f>bw) f=bw;
    gotoxy(x,y); set_color(C_BAR_FILL); for(int i=0;i<f;i++) printf("%s",BAR_FULL);
    set_color(C_BAR_EMPTY); for(int i=f;i<bw;i++) printf("%s",BAR_HALF);
    set_color(C_RESET); fflush(stdout);
}

/* ========================= OBSTACULOS ========================= */

void spawn_obstacles(void) {
    obstacleCount=0;
    int mx=WIDTH/2, my=(TOP+HEIGHT)/2;
    for(int i=0;i<OBSTACLE_COUNT&&obstacleCount<OBSTACLE_COUNT;i++) {
        int x,y,ok,att=0;
        do {
            ok=1; x=rand()%WIDTH+1; y=rand()%(HEIGHT-TOP-1)+TOP+1;
            if(abs(x-mx)<=5 && abs(y-my)<=2) { ok=0; continue; }
            if(gameMode==MODE_2P && abs(x-(mx+8))<=3 && abs(y-my)<=2) { ok=0; continue; }
            if(is_on_any_snake(x,y)) { ok=0; continue; }
            if(is_obstacle(x,y)) { ok=0; continue; }
            att++; if(att>200) break;
        } while(!ok);
        if(att<=200) {
            obstacles[obstacleCount].x=x; obstacles[obstacleCount].y=y;
            obstacles[obstacleCount].dx=(rand()%2==0)?1:-1;
            obstacles[obstacleCount].dy=(rand()%2==0)?1:-1;
            if(rand()%2==0) obstacles[obstacleCount].dy=0;
            else            obstacles[obstacleCount].dx=0;
            obstacles[obstacleCount].move_timer=0;
            obstacles[obstacleCount].move_interval=5+rand()%6;
            obstacleCount++;
        }
    }
}

void draw_obstacle(int x, int y) { gotoxy(arena_col(x),y); set_color(C_OBSTACLE); printf("%s ",SYM_OBSTACLE); set_color(C_RESET); fflush(stdout); }
void erase_obstacle(int x, int y) { gotoxy(arena_col(x),y); set_color(C_BG); if((x+y)%4==0) printf("%s ",DOT_BG); else printf("  "); set_color(C_RESET); fflush(stdout); }
void draw_all_obstacles(void) { for(int i=0;i<obstacleCount;i++) draw_obstacle(obstacles[i].x,obstacles[i].y); }

int update_obstacles(void) {
    if(level<OBSTACLE_MOVE_LEVEL) return 0;
    int sf=level-OBSTACLE_MOVE_LEVEL;
    for(int i=0;i<obstacleCount;i++) {
        obstacles[i].move_timer++;
        int interval=obstacles[i].move_interval-sf; if(interval<2) interval=2;
        if(obstacles[i].move_timer<interval) continue;
        obstacles[i].move_timer=0;
        int ox=obstacles[i].x, oy=obstacles[i].y, ndx=obstacles[i].dx, ndy=obstacles[i].dy;
        int nx=ox+ndx, ny=oy+ndy;
        if(nx<1||nx>WIDTH) { ndx=-ndx; nx=ox+ndx; }
        if(ny<=TOP||ny>=HEIGHT) { ndy=-ndy; ny=oy+ndy; }
        int blocked=0;
        for(int j=0;j<obstacleCount;j++) if(j!=i&&obstacles[j].x==nx&&obstacles[j].y==ny) { blocked=1; break; }
        if(blocked) { ndx=-ndx; ndy=-ndy; nx=ox+ndx; ny=oy+ndy; if(nx<1||nx>WIDTH) nx=ox; if(ny<=TOP||ny>=HEIGHT) ny=oy; }
        if(fruit_at(nx,ny)>=0) { nx=ox; ny=oy; }
        /* Nao sobrepor fruta de vida extra */
        if(bonusFruitActive && nx==bonusFruitX && ny==bonusFruitY) { nx=ox; ny=oy; }
        obstacles[i].dx=ndx; obstacles[i].dy=ndy;
        if(nx==ox&&ny==oy) continue;
        erase_obstacle(ox,oy);
        if(showBfsVisit&&is_bfs_vc(ox,oy)&&!is_on_any_snake(ox,oy)&&fruit_at(ox,oy)<0) { gotoxy(arena_col(ox),oy); set_color(C_BFS_VISIT); printf(". "); set_color(C_RESET); }
        else if(showBfsPath&&is_on_bfs_path(ox,oy)&&!is_on_any_snake(ox,oy)&&fruit_at(ox,oy)<0) { gotoxy(arena_col(ox),oy); set_color(C_BFS_PATH); printf("%s ",SYM_PATH); set_color(C_RESET); }
        obstacles[i].x=nx; obstacles[i].y=ny;
        /* Colisao com cabeca P1 */
        if(p1.alive&&nx==p1.body[0].x&&ny==p1.body[0].y&&!p1.shieldActive) return 1;
        /* Colisao com cabeca P2 */
        if(gameMode==MODE_2P&&p2.alive&&nx==p2.body[0].x&&ny==p2.body[0].y&&!p2.shieldActive) p2.alive=0;
        /* Colisao com corpo */
        int hb=0;
        for(int s=1;s<p1.len&&!hb;s++) if(obstacles[i].x==p1.body[s].x&&obstacles[i].y==p1.body[s].y) hb=1;
        if(gameMode==MODE_2P) for(int s=1;s<p2.len&&!hb;s++) if(obstacles[i].x==p2.body[s].x&&obstacles[i].y==p2.body[s].y) hb=1;
        if(hb) { obstacles[i].x=ox; obstacles[i].y=oy; obstacles[i].dx=-ndx; obstacles[i].dy=-ndy; draw_obstacle(ox,oy); continue; }
        draw_obstacle(nx,ny);
    }
    return 0;
}

/* ========================= ARENA ========================= */

void draw_board_border(void) {
    int bc=border_color_for_level(); set_color(bc);
    gotoxy(ARENA_LEFT,TOP); printf("%s",BOX_TL); for(int x=0;x<WIDTH*2;x++) printf("%s",BOX_H); printf("%s",BOX_TR);
    for(int y=TOP+1;y<HEIGHT;y++) { gotoxy(ARENA_LEFT,y); printf("%s",BLOCK); gotoxy(ARENA_RIGHT,y); printf("%s",BLOCK); }
    gotoxy(ARENA_LEFT,HEIGHT); printf("%s",BOX_BL); for(int x=0;x<WIDTH*2;x++) printf("%s",BOX_H); printf("%s",BOX_BR);
    set_color(C_RESET); fflush(stdout);
}

void draw_board_background(void) {
    for(int y=TOP+1;y<HEIGHT;y++) {
        gotoxy(ARENA_LEFT+1,y); set_color(C_BG);
        for(int x=0;x<WIDTH;x++) { if((x+y)%4==0) printf("%s ",DOT_BG); else printf("  "); }
    }
    set_color(C_RESET); fflush(stdout);
}

/* ========================= BFS OVERLAY ========================= */

void draw_bfs_visited_overlay(void) {
    if(!showBfsVisit) return;
    for(int i=0;i<bfs_visited_count;i++) {
        int x=bfs_visited_cells[i].x, y=bfs_visited_cells[i].y;
        if(is_on_any_snake(x,y)||fruit_at(x,y)>=0||is_obstacle(x,y)||is_on_bfs_path(x,y)) continue;
        if(bonusFruitActive&&x==bonusFruitX&&y==bonusFruitY) continue;
        gotoxy(arena_col(x),y); set_color(C_BFS_VISIT); printf(". "); set_color(C_RESET);
    }
    fflush(stdout);
}

void draw_bfs_path_overlay(void) {
    if(!showBfsPath) return;
    for(int i=0;i<bfs_path_len;i++) {
        int x=bfs_path[i].x, y=bfs_path[i].y;
        if(is_on_any_snake(x,y)||fruit_at(x,y)>=0||is_obstacle(x,y)) continue;
        if(bonusFruitActive&&x==bonusFruitX&&y==bonusFruitY) continue;
        gotoxy(arena_col(x),y); set_color(C_BFS_PATH); printf("%s ",SYM_PATH); set_color(C_RESET);
    }
    fflush(stdout);
}

void clear_bfs_overlay(void) {
    for(int i=0;i<bfs_visited_count;i++) {
        int x=bfs_visited_cells[i].x, y=bfs_visited_cells[i].y;
        if(is_on_any_snake(x,y)||fruit_at(x,y)>=0||is_obstacle(x,y)) continue;
        if(bonusFruitActive&&x==bonusFruitX&&y==bonusFruitY) continue;
        gotoxy(arena_col(x),y); set_color(C_BG);
        if((x+y)%4==0) printf("%s ",DOT_BG); else printf("  ");
    }
    set_color(C_RESET); fflush(stdout);
}

/* ========================= VIDA EXTRA - FUNCOES ========================= */

void draw_bonus_fruit(void) {
    if(!bonusFruitActive) return;
    gotoxy(arena_col(bonusFruitX), bonusFruitY);
    set_color(C_LIFE);
    printf("%s", SYM_HEART);
    set_color(C_RESET);
    fflush(stdout);
}

void erase_bonus_fruit(void) {
    gotoxy(arena_col(bonusFruitX), bonusFruitY);
    set_color(C_BG);
    if((bonusFruitX + bonusFruitY) % 4 == 0) printf("%s ", DOT_BG);
    else printf("  ");
    set_color(C_RESET);
    fflush(stdout);
}

void try_spawn_bonus_fruit(void) {
    /* Condicoes: nivel >= 4, nao ativa, abaixo do maximo de vidas, cooldown OK */
    if(bonusFruitActive) return;
    if(level < BONUS_LIFE_MIN_LEVEL) return;
    if(extraLives >= BONUS_LIFE_MAX) return;
    time_t now = time(NULL);
    if(now - bonusFruitLastSpawn < BONUS_LIFE_COOLDOWN) return;

    /* Chance aleatoria por tick */
    bonusTickCounter++;
    if(bonusTickCounter < BONUS_LIFE_SPAWN_CHANCE) return;
    bonusTickCounter = 0;
    if(rand() % 100 >= 15) return; /* 15% de chance quando o cooldown ja passou */

    /* Encontra posicao livre */
    int x, y, ok, att = 0;
    do {
        ok = 1;
        x = rand() % WIDTH + 1;
        y = rand() % (HEIGHT - TOP - 1) + TOP + 1;
        if(is_on_any_snake(x, y)) { ok = 0; continue; }
        if(is_obstacle(x, y))     { ok = 0; continue; }
        if(fruit_at(x, y) >= 0)   { ok = 0; continue; }
        att++;
        if(att > 200) break;
    } while(!ok);

    if(att > 200) return; /* nao encontrou posicao */

    bonusFruitX = x;
    bonusFruitY = y;
    bonusFruitSpawnTime = now;
    bonusFruitLastSpawn = now;
    bonusFruitActive = 1;

    /* Animacao de aparecimento */
    for(int f = 0; f < 3; f++) {
        gotoxy(arena_col(x), y);
        set_color(C_FLASH);
        printf("* ");
        fflush(stdout);
        Sleep(50);
        gotoxy(arena_col(x), y);
        set_color(C_BG);
        if((x+y)%4==0) printf("%s ", DOT_BG); else printf("  ");
        fflush(stdout);
        Sleep(40);
    }
    draw_bonus_fruit();
    lastLives = -1; /* forca atualizar HUD */
}

/*
 * Verifica se a fruta de vida expirou ou foi coletada.
 * Retorna 1 se o jogador coletou, 0 caso contrario.
 */
int update_bonus_fruit(void) {
    if(!bonusFruitActive) return 0;

    time_t now = time(NULL);

    /* Expirou por tempo? */
    if(now - bonusFruitSpawnTime >= BONUS_LIFE_DURATION) {
        /* Animacao de desaparecimento */
        for(int f = 0; f < 2; f++) {
            gotoxy(arena_col(bonusFruitX), bonusFruitY);
            set_color(C_LIFE);
            printf("~ ");
            fflush(stdout);
            Sleep(80);
            erase_bonus_fruit();
            Sleep(60);
        }
        bonusFruitActive = 0;
        lastLives = -1;
        return 0;
    }

    /* P1 coletou? */
    if(p1.alive && p1.body[0].x == bonusFruitX && p1.body[0].y == bonusFruitY) {
        erase_bonus_fruit();
        bonusFruitActive = 0;
        if(extraLives < BONUS_LIFE_MAX) {
            extraLives++;
            lastLives = -1;
            /* Flash na borda */
            for(int f = 0; f < 3; f++) {
                draw_box_unicode(ARENA_LEFT,TOP,ARENA_RIGHT,HEIGHT,C_LIFE);
                Sleep(30);
                draw_board_border();
                Sleep(30);
            }
        }
        return 1;
    }

    /* P2 coletou? (modo 2P nao usa vidas extras compartilhadas, apenas P1 ganha) */
    if(gameMode == MODE_2P && p2.alive &&
       p2.body[0].x == bonusFruitX && p2.body[0].y == bonusFruitY) {
        erase_bonus_fruit();
        bonusFruitActive = 0;
        lastLives = -1;
        return 0; /* P2 nao usa o sistema de vida extra */
    }

    return 0;
}

/*
 * Usa uma vida extra para ressuscitar P1 no centro.
 * Retorna 1 se conseguiu usar, 0 se nao havia vidas.
 */
int use_extra_life(Player *p) {
    if(extraLives <= 0) return 0;
    extraLives--;
    lastLives = -1;

    /* Apaga o corpo antigo da tela antes de ressuscitar */
    for(int i = 0; i < p->len; i++) {
        int bx = p->body[i].x, by = p->body[i].y;
        /* Nao apaga celulas que tenham fruta ou obstaculo */
        if(fruit_at(bx, by) < 0 && !is_obstacle(bx, by) &&
           !(bonusFruitActive && bx == bonusFruitX && by == bonusFruitY))
            erase_cell(bx, by);
    }

    /* Ressuscita no centro da arena */
    int mx = WIDTH / 2, my = (TOP + HEIGHT) / 2;
    p->len = 3;
    p->dir = DIR_RIGHT;
    p->nextDir = DIR_RIGHT;
    p->alive = 1;
    for(int i = 0; i < p->len; i++) { p->body[i].x = mx - i; p->body[i].y = my; }

    /* Escudo temporario de 3s apos ressuscitar */
    p->shieldActive = 1;
    p->shieldEnd = time(NULL) + 3;
    lastShield = -1;

    /* Animacao de ressurreicao */
    int cx = ARENA_LEFT + WIDTH, cy = (TOP + HEIGHT) / 2;
    char msg[48]; snprintf(msg, sizeof(msg), " %s VIDA EXTRA! %s ", SYM_HEART, SYM_HEART);
    for(int f = 0; f < 4; f++) {
        draw_box_unicode(ARENA_LEFT, TOP, ARENA_RIGHT, HEIGHT, C_LIFE);
        if(f % 2 == 0) write_at(cx - (int)strlen(msg)/2, cy, C_LIFE, msg);
        else fill_spaces(cx - (int)strlen(msg)/2, cy, (int)strlen(msg));
        Sleep(150);
    }
    draw_board_border();
    redraw_player(p);

    return 1;
}

/* ========================= HUD LATERAL ========================= */

/* Forward declarations */
void redraw_player(Player *p);

void draw_side_panel_frame(void) {
    int L=PANEL_X, R=PANEL_X+PANEL_W;
    draw_box_double(L,TOP,R,HEIGHT,C_PANEL);

    if(gameMode==MODE_2P) {
        char title[48]; snprintf(title,sizeof(title),"%s VS %s",SYM_P1,SYM_P2);
        print_centered_range(L,R,TOP+1,C_TITLE,title);
        draw_separator_double(L,TOP+2,R,C_PANEL);

        char h1[32]; snprintf(h1,sizeof(h1),"%s JOGADOR 1",SYM_P1);
        write_at(L+2,TOP+3,C_P1,h1);
        write_at(L+2,TOP+4,C_PANEL_HDR,"Score:");
        write_at(L+2,TOP+5,C_PANEL_HDR,"Nivel:");

        draw_separator_double(L,TOP+6,R,C_PANEL);

        char h2[32]; snprintf(h2,sizeof(h2),"%s JOGADOR 2",SYM_P2);
        write_at(L+2,TOP+7,C_P2,h2);
        write_at(L+2,TOP+8,C_PANEL_HDR,"Score:");
        write_at(L+2,TOP+9,C_PANEL_HDR,"Nivel:");

        draw_separator_double(L,TOP+10,R,C_PANEL);

        write_at(L+2,TOP+11,C_PANEL_HDR,"TEMPO");
        write_at(L+2,TOP+12,C_PANEL_HDR,"SPEED");

        draw_separator_double(L,TOP+13,R,C_PANEL);

        char pw[32]; snprintf(pw,sizeof(pw),"%s POWER-UPS",SYM_SHIELD);
        write_at(L+2,TOP+14,C_PANEL_HDR,pw);

        draw_separator_double(L,TOP+19,R,C_PANEL);

        char ct[32]; snprintf(ct,sizeof(ct),"%s CONTROLES",SYM_CTRL);
        write_at(L+2,TOP+20,C_PANEL_HDR,ct);
        write_at(L+2,TOP+21,C_P1,"P1: W A S D");
        write_at(L+2,TOP+22,C_P2,"P2: Setas");
        write_at(L+2,TOP+23,C_NORMAL,"P  Pausar");
        write_at(L+2,TOP+24,C_NORMAL,"Q  Menu");

    } else {
        char title[48]; snprintf(title,sizeof(title),"%s SNAKE BFS",SYM_BRAIN);
        print_centered_range(L,R,TOP+1,C_TITLE,title);
        draw_separator_double(L,TOP+2,R,C_PANEL);
        write_at(L+2,TOP+3, C_PANEL_HDR,"SCORE");
        write_at(L+2,TOP+5, C_PANEL_HDR,"NIVEL");
        write_at(L+2,TOP+7, C_PANEL_HDR,"SPEED");
        write_at(L+2,TOP+9, C_PANEL_HDR,"TEMPO");
        write_at(L+2,TOP+11,C_PANEL_HDR,"RECORDE");
        draw_separator_double(L,TOP+13,R,C_PANEL);
        write_at(L+2,TOP+14,C_PANEL_HDR,"MODO");
        draw_separator_double(L,TOP+16,R,C_PANEL);
        char pw[32]; snprintf(pw,sizeof(pw),"%s POWER-UPS",SYM_SHIELD);
        write_at(L+2,TOP+17,C_PANEL_HDR,pw);
        draw_separator_double(L,TOP+20,R,C_PANEL);
        char bl[32]; snprintf(bl,sizeof(bl),"%s BFS INFO",SYM_BRAIN);
        write_at(L+2,TOP+21,C_PANEL_HDR,bl);
        draw_separator_double(L,TOP+24,R,C_PANEL);
        char ct[32]; snprintf(ct,sizeof(ct),"%s CONTROLES",SYM_CTRL);
        write_at(L+2,TOP+25,C_PANEL_HDR,ct);
    }
}

const char *speed_icon(void) {
    if(speedMs>110) return SYM_SPEED_SLOW; if(speedMs>85) return SYM_SPEED_MED;
    if(speedMs>65)  return SYM_SPEED_FAST; return SYM_SPEED_INS;
}
const char *speed_label(void) {
    if(speedMs>110) return "SLOW  "; if(speedMs>85) return "NORMAL";
    if(speedMs>65)  return "FAST  "; return "INSANE";
}

void update_side_panel(void) {
    int L=PANEL_X;
    char buf[64];
    time_t now=time(NULL);
    int elapsed=(int)(time(NULL)-startTime)-pausedSeconds;
    if(paused) elapsed=(int)(pauseStart-startTime)-pausedSeconds;
    if(elapsed<0) elapsed=0;

    if(gameMode==MODE_2P) {
        snprintf(buf,sizeof(buf),"%-6d",p1.score); write_at(L+10,TOP+4,C_P1,buf);
        snprintf(buf,sizeof(buf),"%d  ",level);     write_at(L+10,TOP+5,C_LEVEL,buf);
        snprintf(buf,sizeof(buf),"%-6d",p2.score); write_at(L+10,TOP+8,C_P2,buf);
        snprintf(buf,sizeof(buf),"%d  ",level);     write_at(L+10,TOP+9,C_LEVEL,buf);
        if(elapsed!=lastElapsed) { snprintf(buf,sizeof(buf),"%02d:%02d",elapsed/60,elapsed%60); write_at(L+10,TOP+11,C_TIME,buf); lastElapsed=elapsed; }
        snprintf(buf,sizeof(buf),"%s %s",speed_icon(),speed_label()); write_at(L+2,TOP+12,C_SPEED,buf);

        /* Power-ups P1 */
        if(p1.shieldActive) { int r=(int)(p1.shieldEnd-now); if(r<0)r=0; snprintf(buf,sizeof(buf),"%s P1 ESC %ds",SYM_SHIELD,r); write_at(L+2,TOP+15,C_P1,buf); }
        else { fill_spaces(L+2,TOP+15,PANEL_W-3); }
        if(p1.doubleActive) { int r=(int)(p1.doubleEnd-now); if(r<0)r=0; snprintf(buf,sizeof(buf),"%s P1 x2  %ds",SYM_LIGHTNING,r); write_at(L+2,TOP+16,C_P1,buf); }
        else { fill_spaces(L+2,TOP+16,PANEL_W-3); }
        /* Power-ups P2 */
        if(p2.shieldActive) { int r=(int)(p2.shieldEnd-now); if(r<0)r=0; snprintf(buf,sizeof(buf),"%s P2 ESC %ds",SYM_SHIELD,r); write_at(L+2,TOP+17,C_P2,buf); }
        else { fill_spaces(L+2,TOP+17,PANEL_W-3); }
        if(p2.doubleActive) { int r=(int)(p2.doubleEnd-now); if(r<0)r=0; snprintf(buf,sizeof(buf),"%s P2 x2  %ds",SYM_LIGHTNING,r); write_at(L+2,TOP+18,C_P2,buf); }
        else { fill_spaces(L+2,TOP+18,PANEL_W-3); }

        if(paused) { snprintf(buf,sizeof(buf),"%s PAUSADO",SYM_PAUSE); write_at(L+2,TOP+25,C_PAUSED,buf); }
        else fill_spaces(L+2,TOP+25,12);
        return;
    }

    /* Solo / Auto */
    int score=p1.score;
    if(lastScore!=score) { snprintf(buf,sizeof(buf),"%06d",score); write_at(L+2,TOP+4,C_SCORE,buf); lastScore=score; }
    if(lastLevel!=level) {
        snprintf(buf,sizeof(buf),"%d  ",level); write_at(L+2,TOP+6,C_LEVEL,buf);
        int lb=(level-1)*LEVEL_STEP, ln=level*LEVEL_STEP, pr=score-lb, nd=ln-lb;
        draw_progress_bar(L+2,TOP+7,PANEL_W-3,pr,nd); lastLevel=level;
    } else {
        int lb=(level-1)*LEVEL_STEP, ln=level*LEVEL_STEP, pr=score-lb, nd=ln-lb;
        if(nd>0) draw_progress_bar(L+2,TOP+7,PANEL_W-3,pr,nd);
    }
    snprintf(buf,sizeof(buf),"%s %s",speed_icon(),speed_label()); write_at(L+2,TOP+8,C_SPEED,buf);
    if(elapsed!=lastElapsed) { snprintf(buf,sizeof(buf),"%02d:%02d",elapsed/60,elapsed%60); write_at(L+2,TOP+10,C_TIME,buf); lastElapsed=elapsed; }
    int rec=best_score();
    snprintf(buf,sizeof(buf),"%06d",rec);
    write_at(L+2,TOP+12,(score>0&&score>=rec)?C_BEST:C_PANEL_VAL,buf);
    if(score>0&&score>=rec) write_at(L+10,TOP+12,C_BEST,SYM_CROWN);
    else write_at(L+10,TOP+12,C_RESET,"  ");
    if(gameMode==MODE_AUTO) { snprintf(buf,sizeof(buf),"%s AUTOMATICO  ",SYM_ROBOT); write_at(L+2,TOP+15,C_MODE_AUTO,buf); }
    else                    { snprintf(buf,sizeof(buf),"%s MANUAL      ",SYM_CTRL);  write_at(L+2,TOP+15,C_MODE_MAN,buf); }

    int cs=p1.shieldActive;
    if(cs!=lastShield) {
        if(p1.shieldActive) { int r=(int)(p1.shieldEnd-now); if(r<0)r=0; snprintf(buf,sizeof(buf),"%s ESCUDO  %ds  ",SYM_SHIELD,r); write_at(L+2,TOP+18,C_SHIELD,buf); }
        else { fill_spaces(L+2,TOP+18,PANEL_W-3); write_at(L+2,TOP+18,C_BG,"Escudo: inativo "); }
        lastShield=cs;
    } else if(p1.shieldActive) { int r=(int)(p1.shieldEnd-now); if(r<0)r=0; snprintf(buf,sizeof(buf),"%s ESCUDO  %ds  ",SYM_SHIELD,r); write_at(L+2,TOP+18,C_SHIELD,buf); }

    int cd=p1.doubleActive;
    if(cd!=lastDouble) {
        if(p1.doubleActive) { int r=(int)(p1.doubleEnd-now); if(r<0)r=0; snprintf(buf,sizeof(buf),"%s x2 PTS  %ds  ",SYM_LIGHTNING,r); write_at(L+2,TOP+19,C_DOUBLE,buf); }
        else { fill_spaces(L+2,TOP+19,PANEL_W-3); write_at(L+2,TOP+19,C_BG,"x2 pts: inativo "); }
        lastDouble=cd;
    } else if(p1.doubleActive) { int r=(int)(p1.doubleEnd-now); if(r<0)r=0; snprintf(buf,sizeof(buf),"%s x2 PTS  %ds  ",SYM_LIGHTNING,r); write_at(L+2,TOP+19,C_DOUBLE,buf); }

    /* Vidas extras */
    if(lastLives!=extraLives) {
        char hearts[32]=""; int lv=extraLives; if(lv>BONUS_LIFE_MAX) lv=BONUS_LIFE_MAX;
        for(int i=0;i<lv;i++) strcat(hearts,SYM_HEART);
        if(lv==0) snprintf(buf,sizeof(buf),"%-20s","Vidas: -"); else snprintf(buf,sizeof(buf),"Vidas: %s",hearts);
        write_at(L+2,TOP+20,(lv>0)?C_LIFE:C_BG,buf);
        lastLives=extraLives;
    }

    snprintf(buf,sizeof(buf),"Caminho: %3d    ",bfs_path_len);  write_at(L+2,TOP+22,C_BFS_INFO,buf);
    snprintf(buf,sizeof(buf),"Visitados: %3d  ",bfs_visited_count); write_at(L+2,TOP+23,C_BFS_INFO,buf);

    if(gameMode==MODE_AUTO) write_at(L+2,TOP+26,C_NORMAL,"T  Modo Manual  ");
    else                    write_at(L+2,TOP+26,C_NORMAL,"WASD  Mover     ");
    write_at(L+2,TOP+27,C_NORMAL,"V  Caminho BFS  ");
    write_at(L+2,TOP+28,C_NORMAL,"T  Trocar Modo  ");
    write_at(L+2,TOP+29,C_NORMAL,"P  Pausar       ");

    if(lastCombo!=comboCount) {
        if(comboCount>=3) { snprintf(buf,sizeof(buf),"%s x%d COMBO!  ",SYM_FIRE,comboCount); write_at(L+2,TOP+30,C_COMBO,buf); }
        else fill_spaces(L+2,TOP+30,PANEL_W-3);
        lastCombo=comboCount;
    }
    if(paused) { snprintf(buf,sizeof(buf),"%s PAUSADO ",SYM_PAUSE); write_at(L+2,TOP+31,C_PAUSED,buf); }
    else fill_spaces(L+2,TOP+31,12);
}

/* ========================= DESENHO DE COBRA ========================= */

void draw_player_head(Player *p) {
    gotoxy(arena_col(p->body[0].x),p->body[0].y);
    if(p->shieldActive) { set_color(p->label==1?C_P1:C_P2); printf("%s",SYM_SHIELD); }
    else                { set_color(C_RESET); printf("%s",p->symHead); }
    set_color(C_RESET); fflush(stdout);
}

void draw_player_body_at(Player *p, int x, int y) {
    gotoxy(arena_col(x),y); set_color(C_RESET);
    printf("%s", (speedMs<=65 && p->label==1) ? SYM_BODY_FAST : p->symBody);
    set_color(C_RESET); fflush(stdout);
}

void draw_player_tail_at(Player *p, int x, int y) {
    gotoxy(arena_col(x),y); set_color(C_RESET); printf("%s",p->symTail); set_color(C_RESET); fflush(stdout);
}

void erase_cell(int x, int y) {
    gotoxy(arena_col(x),y); set_color(C_BG);
    if((x+y)%4==0) printf("%s ",DOT_BG); else printf("  ");
    set_color(C_RESET); fflush(stdout);
}

void redraw_player(Player *p) {
    if(!p->alive) return;
    for(int i=p->len-1;i>=0;i--) {
        if(i==0)            draw_player_head(p);
        else if(i==p->len-1) draw_player_tail_at(p,p->body[i].x,p->body[i].y);
        else                 draw_player_body_at(p,p->body[i].x,p->body[i].y);
    }
}

/* ========================= FRUTAS ========================= */

void draw_fruit(int i) {
    gotoxy(arena_col(fruits[i].x),fruits[i].y); set_color(fruits[i].color);
    printf("%s",fruits[i].symbol); set_color(C_RESET); fflush(stdout);
}

static const struct {
    int value; const char *symbol; int color; int rarity; int is_powerup;
} FRUIT_TABLE[] = {
    { 10, SYM_APPLE,    13, 0, 0 },
    { 20, SYM_GRAPE,    13, 0, 0 },
    { 30, SYM_CHERRY,   12, 0, 0 },
    { 50, SYM_STAR,     14, 1, 0 },
    { 80, SYM_GEM,      11, 2, 0 },
    {  5, SYM_SHIELD,    9, 1, 1 },
    { 15, SYM_LIGHTNING,14, 1, 2 },
};

void spawn_fruit_anim(int i) {
    int col=arena_col(fruits[i].x), y=fruits[i].y;
    for(int f=0;f<2;f++) {
        gotoxy(col,y);
        if(fruits[i].is_powerup==1) set_color(C_SHIELD);
        else if(fruits[i].is_powerup==2) set_color(C_DOUBLE);
        else set_color(C_FLASH);
        printf("* "); fflush(stdout); Sleep(40); erase_cell(fruits[i].x,y); Sleep(30);
    }
    draw_fruit(i);
}

void spawn_fruit(int i) {
    int x,y,ok;
    do {
        ok=1; x=rand()%WIDTH+1; y=rand()%(HEIGHT-TOP-1)+TOP+1;
        if(is_on_any_snake(x,y)) { ok=0; continue; }
        if(is_obstacle(x,y)) { ok=0; continue; }
        if(bonusFruitActive && x==bonusFruitX && y==bonusFruitY) { ok=0; continue; }
        for(int j=0;j<FRUIT_COUNT;j++) if(j!=i&&fruits[j].x==x&&fruits[j].y==y) { ok=0; break; }
    } while(!ok);
    int roll=rand()%100, fi;
    if(roll<7) fi=5; else if(roll<14) fi=6; else if(roll<24) fi=4; else if(roll<54) fi=3; else fi=rand()%3;
    fruits[i].x=x; fruits[i].y=y;
    fruits[i].value=FRUIT_TABLE[fi].value; fruits[i].symbol=FRUIT_TABLE[fi].symbol;
    fruits[i].color=FRUIT_TABLE[fi].color; fruits[i].rarity=FRUIT_TABLE[fi].rarity;
    fruits[i].is_powerup=FRUIT_TABLE[fi].is_powerup;
    spawn_fruit_anim(i);
}

/* ========================= EFEITOS ========================= */

void flash_eat(int rarity, int is_powerup) {
    int fc,flashes=rarity+1;
    if(is_powerup==1) fc=C_SHIELD; else if(is_powerup==2) fc=C_DOUBLE;
    else fc=(rarity==2)?11:(rarity==1?14:10);
    int bc=border_color_for_level();
    for(int f=0;f<flashes;f++) { draw_box_unicode(ARENA_LEFT,TOP,ARENA_RIGHT,HEIGHT,fc); Sleep(25); draw_box_unicode(ARENA_LEFT,TOP,ARENA_RIGHT,HEIGHT,bc); Sleep(25); }
    draw_board_border();
}

void flash_expire(int pt) {
    int fc=(pt==1)?C_SHIELD:C_DOUBLE;
    for(int f=0;f<2;f++) { draw_box_unicode(ARENA_LEFT,TOP,ARENA_RIGHT,HEIGHT,fc); Sleep(60); draw_board_border(); Sleep(40); }
}

void anim_death_player(int label) {
    int cx=ARENA_LEFT+WIDTH, cy=(TOP+HEIGHT)/2;
    char msg[48]; snprintf(msg,sizeof(msg)," %s J%d ELIMINADO %s ",SYM_SKULL,label,SYM_SKULL);
    int color=(label==1)?C_P1:C_P2;
    for(int i=0;i<4;i++) {
        draw_box_unicode(ARENA_LEFT,TOP,ARENA_RIGHT,HEIGHT,color);
        if(i%2==0) write_at(cx-(int)strlen(msg)/2,cy,color,msg);
        else fill_spaces(cx-(int)strlen(msg)/2,cy,(int)strlen(msg));
        Sleep(130);
    }
    draw_board_border();
}

void anim_death(void) {
    int cx=ARENA_LEFT+WIDTH, cy=(TOP+HEIGHT)/2;
    char msg[32]; snprintf(msg,sizeof(msg)," %s GAME OVER %s ",SYM_SKULL,SYM_SKULL);
    for(int i=0;i<4;i++) {
        draw_box_unicode(ARENA_LEFT,TOP,ARENA_RIGHT,HEIGHT,C_GAMEOVER);
        if(i%2==0) write_at(cx-(int)strlen(msg)/2,cy,C_GAMEOVER,msg);
        else fill_spaces(cx-(int)strlen(msg)/2,cy,(int)strlen(msg));
        Sleep(150);
    }
    draw_board_border();
}

void anim_level_up(void) {
    char msg[32]; int cx=ARENA_LEFT+WIDTH, cy=(TOP+HEIGHT)/2;
    snprintf(msg,sizeof(msg),"  LEVEL %d!  ",level);
    if(level==OBSTACLE_MOVE_LEVEL) {
        char warn[48]; snprintf(warn,sizeof(warn)," OBSTACULOS MOVEIS! ");
        for(int i=0;i<4;i++) { write_at(cx-(int)strlen(warn)/2,cy-1,C_GAMEOVER,warn); Sleep(100); fill_spaces(cx-(int)strlen(warn)/2,cy-1,(int)strlen(warn)); Sleep(70); }
    }
    for(int i=0;i<3;i++) { write_at(cx-(int)strlen(msg)/2,cy,C_FLASH,msg); Sleep(120); fill_spaces(cx-(int)strlen(msg)/2,cy,(int)strlen(msg)); Sleep(80); }
    for(int x=1;x<=WIDTH;x++) erase_cell(x,cy);
    for(int i=0;i<FRUIT_COUNT;i++) if(fruits[i].y==cy) draw_fruit(i);
    for(int i=0;i<obstacleCount;i++) if(obstacles[i].y==cy) draw_obstacle(obstacles[i].x,obstacles[i].y);
    if(bonusFruitActive&&bonusFruitY==cy) draw_bonus_fruit();
    redraw_player(&p1); if(gameMode==MODE_2P) redraw_player(&p2);
    draw_board_border();
}

/* ========================= OVERLAY DE PAUSA ========================= */

void draw_pause_overlay(void) {
    int arenaW=WIDTH*2, boxW=20;
    int L=ARENA_LEFT+1+(arenaW-boxW)/2, R=L+boxW, T=(TOP+HEIGHT)/2-2, B=T+4;
    draw_box_double(L,T,R,B,C_PAUSED); clear_inside_box(L,T,R,B);
    char pt[32]; snprintf(pt,sizeof(pt),"%s PAUSADO",SYM_PAUSE);
    print_centered_range(L,R,T+1,C_PAUSED,pt);
    print_centered_range(L,R,T+2,C_NORMAL,"P para retomar");
}

void clear_pause_overlay(void) {
    int arenaW=WIDTH*2, boxW=20;
    int L=ARENA_LEFT+1+(arenaW-boxW)/2, R=L+boxW, T=(TOP+HEIGHT)/2-2, B=T+4;
    for(int y=T;y<=B;y++) { gotoxy(L,y); for(int x=L;x<=R+1;x++) putchar(' '); }
    fflush(stdout); draw_board_border();
    for(int y=T;y<=B;y++) for(int lx=1;lx<=WIDTH;lx++) { int col=arena_col(lx); if(col>=L&&col<=R+1) erase_cell(lx,y); }
    draw_all_obstacles();
    for(int i=0;i<FRUIT_COUNT;i++) draw_fruit(i);
    if(bonusFruitActive) draw_bonus_fruit();
    redraw_player(&p1); if(gameMode==MODE_2P) redraw_player(&p2);
    draw_bfs_visited_overlay(); draw_bfs_path_overlay();
}

/* ========================= INIT ========================= */

void init_player(Player *p, int label, int sx, int sy, Direction d,
                 const char *sh, const char *sb, const char *st) {
    p->label=label; p->len=5; p->dir=d; p->nextDir=d; p->score=0; p->alive=1;
    p->shieldActive=0; p->shieldEnd=0; p->doubleActive=0; p->doubleEnd=0;
    p->symHead=sh; p->symBody=sb; p->symTail=st;
    int ddx=(d==DIR_RIGHT)?1:(d==DIR_LEFT)?-1:0;
    for(int i=0;i<p->len;i++) { p->body[i].x=sx-i*ddx; p->body[i].y=sy; }
}

void init_game(void) {
    level=1; speedMs=INITIAL_SPEED; paused=0; gameOver=0; pausedSeconds=0;
    lastElapsed=-1; lastLevel=-1; lastScore=-1; lastCombo=-1; lastShield=-1; lastDouble=-1; lastLives=-1;
    fruitsEaten=0; comboCount=0; bfs_path_len=0; bfs_visited_count=0;

    /* Reset vida extra */
    extraLives=0;
    bonusFruitActive=0;
    bonusFruitX=0; bonusFruitY=0;
    bonusFruitSpawnTime=0;
    bonusFruitLastSpawn=0;
    bonusTickCounter=0;

    int mx=WIDTH/2, my=(TOP+HEIGHT)/2;

    init_player(&p1, 1, mx-4, my, DIR_RIGHT, SYM_HEAD_P1, SYM_BODY_P1, SYM_TAIL_P1);

    if(gameMode==MODE_AUTO) {
        p1.symHead=SYM_HEAD_AUTO;
    }

    if(gameMode==MODE_2P) {
        init_player(&p2, 2, mx+8, my, DIR_LEFT, SYM_HEAD_P2, SYM_BODY_P2, SYM_TAIL_P2);
    }

    clear_screen();
    spawn_obstacles();
    draw_board_border();
    draw_board_background();
    draw_all_obstacles();
    draw_side_panel_frame();

    redraw_player(&p1);
    if(gameMode==MODE_2P) redraw_player(&p2);

    for(int i=0;i<FRUIT_COUNT;i++) spawn_fruit(i);

    if(gameMode!=MODE_2P) {
        find_nearest_fruit_bfs();
        draw_bfs_visited_overlay();
        draw_bfs_path_overlay();
    }

    startTime=time(NULL);
    update_side_panel();
}

/* ========================= MOVER JOGADOR ========================= */

int move_player(Player *p, int *fi_out) {
    *fi_out=-1;
    if(!p->alive) return 0;

    p->dir=p->nextDir;
    int nx=p->body[0].x, ny=p->body[0].y;
    if(p->dir==DIR_UP)    ny--;
    else if(p->dir==DIR_RIGHT) nx++;
    else if(p->dir==DIR_DOWN)  ny++;
    else if(p->dir==DIR_LEFT)  nx--;

    /* Parede */
    if(nx<1||nx>WIDTH||ny<=TOP||ny>=HEIGHT) {
        if(!p->shieldActive) return 1;
        if(nx<1) nx=1; else if(nx>WIDTH) nx=WIDTH;
        if(ny<=TOP) ny=TOP+1; else if(ny>=HEIGHT) ny=HEIGHT-1;
        if(p->dir==DIR_UP) p->nextDir=DIR_DOWN;
        else if(p->dir==DIR_DOWN) p->nextDir=DIR_UP;
        else if(p->dir==DIR_LEFT) p->nextDir=DIR_RIGHT;
        else if(p->dir==DIR_RIGHT) p->nextDir=DIR_LEFT;
        p->dir=p->nextDir;
    }

    /* Obstaculo */
    if(is_obstacle(nx,ny)) {
        if(!p->shieldActive) return 1;
        nx=p->body[0].x; ny=p->body[0].y;
    }

    /* Proprio corpo */
    {
        int fi=fruit_at(nx,ny);
        if(fi<0) {
            for(int i=0;i<p->len-1;i++) if(p->body[i].x==nx&&p->body[i].y==ny) { if(!p->shieldActive) return 1; break; }
        }
    }

    /* Corpo do adversario (modo 2P) */
    if(gameMode==MODE_2P) {
        Player *other=(p->label==1)?&p2:&p1;
        if(other->alive) {
            if(nx==other->body[0].x&&ny==other->body[0].y) { if(!p->shieldActive) return 1; }
            for(int i=1;i<other->len;i++) if(other->body[i].x==nx&&other->body[i].y==ny) { if(!p->shieldActive) return 1; break; }
        }
    }

    /* Converte cabeca atual em corpo */
    draw_player_body_at(p,p->body[0].x,p->body[0].y);

    Segment oldTail=p->body[p->len-1];
    for(int i=p->len;i>0;i--) p->body[i]=p->body[i-1];
    p->body[0].x=nx; p->body[0].y=ny;

    int fi=fruit_at(nx,ny);
    *fi_out=fi;

    if(fi>=0) {
        p->len++; if(p->len>=MAX_SNAKE) p->len=MAX_SNAKE-1;
        draw_player_tail_at(p,p->body[p->len-1].x,p->body[p->len-1].y);
        draw_player_head(p);
    } else {
        erase_cell(oldTail.x,oldTail.y);
        /* Restaura visual do adversario se necessario */
        if(gameMode==MODE_2P) {
            Player *oth=(p->label==1)?&p2:&p1;
            if(oth->alive) for(int s=0;s<oth->len;s++) {
                if(oth->body[s].x==oldTail.x&&oth->body[s].y==oldTail.y) {
                    if(s==0) draw_player_head(oth);
                    else if(s==oth->len-1) draw_player_tail_at(oth,oth->body[s].x,oth->body[s].y);
                    else draw_player_body_at(oth,oth->body[s].x,oth->body[s].y);
                    break;
                }
            }
        }
        /* Restaura fruta de vida se foi sobrescrita pela cauda */
        if(bonusFruitActive && oldTail.x==bonusFruitX && oldTail.y==bonusFruitY) {
            draw_bonus_fruit();
        }
        draw_player_tail_at(p,p->body[p->len-1].x,p->body[p->len-1].y);
        draw_player_head(p);
    }
    return 0;
}

void process_fruit(Player *p, int fi) {
    if(fi<0||!p->alive) return;
    time_t now=time(NULL);
    int rarity=fruits[fi].rarity, is_pw=fruits[fi].is_powerup;
    p->score+=apply_multiplier(p,fruits[fi].value);
    if(is_pw==1) { p->shieldActive=1; p->shieldEnd=now+SHIELD_DURATION; lastShield=-1; }
    else if(is_pw==2) { p->doubleActive=1; p->doubleEnd=now+DOUBLE_DURATION; lastDouble=-1; }
    fruitsEaten++; comboCount++;
    int combined=(p1.score+(gameMode==MODE_2P?p2.score:0));
    int newLevel=combined/LEVEL_STEP+1; if(newLevel<1) newLevel=1;
    int didLevel=(newLevel>level);
    if(didLevel) { level=newLevel; speedMs-=8; if(speedMs<MIN_SPEED) speedMs=MIN_SPEED; }
    spawn_fruit(fi);
    flash_eat(rarity,is_pw);
    if(didLevel) { anim_level_up(); draw_board_border(); }
}

/* ========================= UPDATE GAME ========================= */

void update_game(void) {
    if(paused||gameOver) return;

    /* Expiracao power-ups */
    int ws1=p1.shieldActive, wd1=p1.doubleActive;
    update_powerups_player(&p1);
    if(gameMode==MODE_2P) update_powerups_player(&p2);
    if(ws1&&!p1.shieldActive) { flash_expire(1); draw_player_head(&p1); }
    if(wd1&&!p1.doubleActive) flash_expire(2);

    /* BFS overlay */
    if(gameMode!=MODE_2P) clear_bfs_overlay();

    /* Obstaculos */
    if(update_obstacles()) { gameOver=1; return; }

    /* Fruta de vida extra */
    update_bonus_fruit();
    if(gameMode!=MODE_2P) try_spawn_bonus_fruit();

    /* BFS auto */
    if(gameMode==MODE_AUTO) {
        find_nearest_fruit_bfs();
        if(bfs_path_len>0) {
            int bx=bfs_path[0].x, by=bfs_path[0].y;
            int hx=p1.body[0].x, hy=p1.body[0].y;
            int ddx=bx-hx, ddy=by-hy;
            if(ddy==-1) p1.nextDir=DIR_UP;
            else if(ddx==1) p1.nextDir=DIR_RIGHT;
            else if(ddy==1) p1.nextDir=DIR_DOWN;
            else if(ddx==-1) p1.nextDir=DIR_LEFT;
        }
    }

    /* Mover P1 */
    int fi1=-1;
    if(p1.alive) {
        int r1=move_player(&p1,&fi1);
        if(r1==1) {
            /* Tenta usar vida extra antes de morrer */
            if(gameMode!=MODE_2P && use_extra_life(&p1)) {
                /* Ressuscitou, continua jogando */
            } else {
                p1.alive=0;
                if(gameMode==MODE_2P) { anim_death_player(1); if(!p2.alive) { gameOver=1; return; } }
                else { gameOver=1; return; }
            }
        }
        if(fi1>=0) process_fruit(&p1,fi1);
    }

    /* Mover P2 */
    if(gameMode==MODE_2P && p2.alive) {
        int fi2=-1;
        int r2=move_player(&p2,&fi2);
        if(r2==1) {
            p2.alive=0;
            anim_death_player(2);
            if(!p1.alive) { gameOver=1; return; }
        }
        if(fi2>=0) process_fruit(&p2,fi2);
    }

    /* Encerra quando apenas um sobrou */
    if(gameMode==MODE_2P && (!p1.alive||!p2.alive)) { gameOver=1; return; }

    /* Overlay */
    if(gameMode!=MODE_2P) {
        find_nearest_fruit_bfs();
        draw_bfs_visited_overlay();
        draw_bfs_path_overlay();
    }

    update_side_panel();
}

/* ========================= TELAS ========================= */

static const char *TITLE_ART[6] = {
    "  _____ _   _          _  _______",
    " / ____| \\ | |   /\\   | |/ /  ___|",
    "| (___ |  \\| |  /  \\  | ' /| |__  ",
    " \\___ \\| . ` | / /\\ \\ |  < |  __| ",
    " ____) | |\\  |/ ____ \\| . \\| |___ ",
    "|_____/|_| \\_/_/    \\_\\_|\\_\\_____|",
};

static void draw_title(int cx, int ty) {
    int cols[6]={10,10,11,11,10,10};
    for(int r=0;r<6;r++) {
        int len=(int)strlen(TITLE_ART[r]); gotoxy(cx-len/2,ty+r);
        set_color(cols[r]); printf("%s",TITLE_ART[r]);
    }
    set_color(C_RESET); fflush(stdout);
}

static void screen_box(int L,int T,int R,int B,int fc,int ac) {
    int my=(T+B)/2; set_color(fc);
    gotoxy(L,T); printf("%s",BOX_TLH); for(int x=L+1;x<R;x++) printf("%s",BOX_DH); printf("%s",BOX_TRH);
    gotoxy(L,B); printf("%s",BOX_BLH); for(int x=L+1;x<R;x++) printf("%s",BOX_DH); printf("%s",BOX_BRH);
    for(int y=T+1;y<B;y++) {
        if(y==my) { set_color(ac); gotoxy(L,y); printf("%s",BOX_LM); for(int x=L+1;x<R;x++) printf("%s",BOX_DH); gotoxy(R,y); printf("%s",BOX_RM); }
        else { set_color(fc); gotoxy(L,y); printf("%s",BOX_DV); gotoxy(R,y); printf("%s",BOX_DV); }
    }
    set_color(C_RESET); fflush(stdout);
}

static void screen_sep(int L,int y,int R,int color) {
    set_color(color); gotoxy(L+1,y); printf("%s",BOX_LM);
    for(int x=L+2;x<R;x++) printf("%s",BOX_DH);
    printf("%s",BOX_RM); set_color(C_RESET); fflush(stdout);
}

static void screen_clear_box(int L,int T,int R,int B) {
    for(int y=T+1;y<B;y++) { gotoxy(L+1,y); for(int x=L+1;x<R;x++) putchar(' '); }
    fflush(stdout);
}

static void screen_center(int L,int R,int y,int color,const char *text) {
    int w=R-L-1, len=(int)strlen(text), x=L+1+(w-len)/2;
    if(x<L+1) x=L+1; gotoxy(x,y); set_color(color); printf("%s",text); set_color(C_RESET); fflush(stdout);
}

static void screen_cursor(int x,int y,int sel) {
    static DWORD last=0; static int on=1;
    DWORD now=GetTickCount(); if(now-last>450) { on=!on; last=now; }
    gotoxy(x,y);
    if(sel&&on) { set_color(14); printf(">"); } else { set_color(0); printf(" "); }
    set_color(C_RESET); fflush(stdout);
}

static void screen_dots(int L,int y,int R,int color) {
    set_color(color); gotoxy(L+2,y);
    for(int x=L+2;x<R-1;x++) printf(".");
    set_color(C_RESET); fflush(stdout);
}

/* ---------------------------------------------------------------
 * MENU PRINCIPAL
 * --------------------------------------------------------------- */

void render_menu_screen(void) {
    if(menuNeedsRedraw) {
        clear_screen();
        int L=10,R=69,T=1,B=32,cx=(L+R)/2;
        screen_box(L,T,R,B,10,14); screen_clear_box(L,T,R,B);
        draw_title(cx,T+2);
        screen_dots(L,T+9,R,2);
        screen_center(L,R,T+10,8,"B F S   E D I T I O N   v 3 . 3");
        char sub[80]; snprintf(sub,sizeof(sub),"%s Cobra Inteligente  %s  2 Jogadores  %s Vidas",SYM_BRAIN,SYM_SWORD,SYM_HEART);
        screen_center(L,R,T+11,3,sub);
        screen_sep(L,T+12,R,10);
        screen_sep(L,B-2,R,2);
        screen_center(L,R,B-1,8,"W / S   MOVER        ENTER   CONFIRMAR");
        menuNeedsRedraw=0; menuLastIndex=-1;
    }

    { int L=10,R=69,T=1,cx=(L+R)/2; (void)cx; for(int i=0;i<5;i++) screen_cursor(L+4,T+14+i*3,i==menuIndex); }

    if(menuLastIndex!=menuIndex) {
        int L=10,R=69,T=1;
        const char *labels[]={"1 JOGADOR  (Manual)","2 JOGADORES (WASD vs Setas)","AUTO  (BFS)","RANKING","SAIR"};
        int hiCol[]={10,9,3,14,12};

        for(int i=0;i<5;i++) {
            int oy=T+14+i*3;
            gotoxy(L+2,oy); for(int x=L+2;x<R-1;x++) putchar(' ');
            if(i==menuIndex) {
                char line[64]; snprintf(line,sizeof(line),"[ %s ]",labels[i]);
                gotoxy(L+3,oy); set_color(hiCol[i]); printf("<<");
                gotoxy(R-4,oy); set_color(hiCol[i]); printf(">>");
                screen_center(L,R,oy,hiCol[i],line);
            } else screen_center(L,R,oy,8,labels[i]);
        }

        { int rs=best_score(); char rec[40]; snprintf(rec,sizeof(rec),"HIGH  SCORE     %06d",rs);
          gotoxy(L+2,T+29); for(int x=L+2;x<R-1;x++) putchar(' ');
          screen_center(L,R,T+29,rs>0?14:8,rec); }

        menuLastIndex=menuIndex;
    }
}

/* ---------------------------------------------------------------
 * RANKING
 * --------------------------------------------------------------- */

void render_ranking_screen(void) {
    if(!rankingNeedsRedraw) return;
    clear_screen();
    int L=12,R=67,T=2,B=28;
    screen_box(L,T,R,B,14,11); screen_clear_box(L,T,R,B);
    screen_center(L,R,T+1,14,"H A L L   O F   F A M E");
    screen_sep(L,T+2,R,14);
    screen_center(L,R,T+3,8,"#      NOME                     SCORE");
    screen_sep(L,T+4,R,8);
    int count=0; load_ranking(&count);
    if(count==0) screen_center(L,R,T+13,8,"- - -  SEM SCORES  - - -");
    else {
        const char *pos[]={"1ST","2ND","3RD","4TH","5TH"};
        int posCol[]={14,11,13,7,7};
        for(int i=0;i<count;i++) {
            char line[64]; int y=T+6+i*3;
            if(i==0) { set_color(14); gotoxy(L+2,y-1); for(int x=L+2;x<R-1;x++) printf("%s",BOX_DH); gotoxy(L+2,y+1); for(int x=L+2;x<R-1;x++) printf("%s",BOX_DH); set_color(C_RESET); fflush(stdout); }
            snprintf(line,sizeof(line),"[%s]   %-18s   %06d",pos[i],ranking[i].name,ranking[i].score);
            screen_center(L,R,y,posCol[i],line);
        }
    }
    screen_sep(L,B-2,R,14);
    screen_center(L,R,B-1,8,"ENTER / ESC     VOLTAR AO MENU");
    rankingNeedsRedraw=0;
}

/* ---------------------------------------------------------------
 * GAME OVER / VITORIA
 * --------------------------------------------------------------- */

void render_gameover_screen(void) {
    if(gameoverNeedsRedraw) {
        clear_screen();
        int L=10,R=69,T=2,B=28;
        screen_box(L,T,R,B,12,14); screen_clear_box(L,T,R,B);
        int elapsed=(int)(pauseStart>startTime?pauseStart-startTime:time(NULL)-startTime)-pausedSeconds;
        if(elapsed<0) elapsed=0;
        char buf[64];

        if(gameMode==MODE_2P) {
            int winner=0;
            if(!p1.alive&&p2.alive)      winner=2;
            else if(p1.alive&&!p2.alive) winner=1;
            else if(p1.score>p2.score)   winner=1;
            else if(p2.score>p1.score)   winner=2;

            if(winner==0) {
                screen_center(L,R,T+1,C_DRAW,"E M P A T E  !");
            } else {
                char wt[80];
                snprintf(wt,sizeof(wt),"%s  JOGADOR %d VENCEU  %s", winner==1?SYM_P1:SYM_P2, winner, SYM_TROPHY);
                screen_center(L,R,T+1,winner==1?C_P1:C_P2,wt);
            }
            screen_sep(L,T+2,R,12);

            char line1[64]; snprintf(line1,sizeof(line1),"%s J1  Score: %06d  %s",SYM_P1,p1.score,p1.alive?"(VIVO)":"(ELIMINADO)");
            screen_center(L,R,T+4,C_P1,line1);
            char line2[64]; snprintf(line2,sizeof(line2),"%s J2  Score: %06d  %s",SYM_P2,p2.score,p2.alive?"(VIVO)":"(ELIMINADO)");
            screen_center(L,R,T+6,C_P2,line2);
            snprintf(buf,sizeof(buf),"NIVEL     >>   %d",level);              screen_center(L,R,T+8,10,buf);
            snprintf(buf,sizeof(buf),"TEMPO     >>   %02d : %02d",elapsed/60,elapsed%60); screen_center(L,R,T+10,13,buf);
            snprintf(buf,sizeof(buf),"FRUTAS    >>   %d",fruitsEaten);        screen_center(L,R,T+12,11,buf);
        } else {
            screen_center(L,R,T+1,12,"G A M E    O V E R");
            screen_sep(L,T+2,R,12);
            snprintf(buf,sizeof(buf),"SCORE     >>   %06d",p1.score); screen_center(L,R,T+4,14,buf);
            snprintf(buf,sizeof(buf),"NIVEL     >>   %d",level);      screen_center(L,R,T+6,10,buf);
            snprintf(buf,sizeof(buf),"TEMPO     >>   %02d : %02d",elapsed/60,elapsed%60); screen_center(L,R,T+8,13,buf);
            snprintf(buf,sizeof(buf),"FRUTAS    >>   %d",fruitsEaten); screen_center(L,R,T+10,11,buf);
            snprintf(buf,sizeof(buf),"COMBO     >>   %d x",comboCount); screen_center(L,R,T+12,12,buf);
            snprintf(buf,sizeof(buf),"MODO      >>   %s",gameMode==MODE_AUTO?"BFS AUTO":"MANUAL");
            screen_center(L,R,T+14,gameMode==MODE_AUTO?9:10,buf);
            if(p1.score>0&&p1.score>=best_score()) { screen_sep(L,T+15,R,14); screen_center(L,R,T+16,14,"* *  N O V O   R E C O R D E  * *"); }
        }

        screen_sep(L,B-3,R,12);
        screen_center(L,R,B-2,8,"W / S   MOVER        ENTER   CONFIRMAR");
        gameoverNeedsRedraw=0; gameoverLastIndex=-1;
    }

    if(gameoverLastIndex!=gameOverIndex) {
        int L=10,R=69,B=28;
        const char *opts[]={"JOGAR  NOVAMENTE","VOLTAR  AO  MENU"};
        int hiCol[]={10,8};
        for(int i=0;i<2;i++) {
            int oy=B-5+i*2;
            gotoxy(L+2,oy); for(int x=L+2;x<R-1;x++) putchar(' ');
            if(i==gameOverIndex) {
                char line[40]; snprintf(line,sizeof(line),"[ %s ]",opts[i]);
                gotoxy(L+3,oy); set_color(hiCol[i]); printf("<<");
                gotoxy(R-4,oy); set_color(hiCol[i]); printf(">>");
                screen_center(L,R,oy,hiCol[i],line);
            } else screen_center(L,R,oy,8,opts[i]);
        }
        gameoverLastIndex=gameOverIndex;
    }
}

/* ========================= INPUT ========================= */

void input_menu(GameState *state) {
    if(!_kbhit()) return;
    int k=_getch();
    if(k==0||k==224) {
        k=_getch();
        if(k==72) { menuIndex--; if(menuIndex<0) menuIndex=4; }
        else if(k==80) { menuIndex++; if(menuIndex>4) menuIndex=0; }
        return;
    }
    if(k=='w'||k=='W') { menuIndex--; if(menuIndex<0) menuIndex=4; }
    else if(k=='s'||k=='S') { menuIndex++; if(menuIndex>4) menuIndex=0; }
    else if(k==13) {
        if(menuIndex==0) { gameMode=MODE_SOLO; init_game(); menuNeedsRedraw=1; *state=STATE_PLAYING; }
        else if(menuIndex==1) { gameMode=MODE_2P; init_game(); menuNeedsRedraw=1; *state=STATE_PLAYING; }
        else if(menuIndex==2) { gameMode=MODE_AUTO; init_game(); menuNeedsRedraw=1; *state=STATE_PLAYING; }
        else if(menuIndex==3) { rankingNeedsRedraw=1; *state=STATE_RANKING; }
        else *state=STATE_EXIT;
    } else if(k==27) *state=STATE_EXIT;
}

void input_ranking(GameState *state) {
    if(!_kbhit()) return;
    int k=_getch();
    if(k==13||k==27||k=='m'||k=='M') { menuNeedsRedraw=1; *state=STATE_MENU; }
}

void input_game(GameState *state) {
    if(!_kbhit()) return;
    int k=_getch();

    if(k==0||k==224) {
        k=_getch();
        if(gameMode==MODE_2P && p2.alive) {
            if(k==72&&p2.dir!=DIR_DOWN)  p2.nextDir=DIR_UP;
            else if(k==77&&p2.dir!=DIR_LEFT)  p2.nextDir=DIR_RIGHT;
            else if(k==80&&p2.dir!=DIR_UP)    p2.nextDir=DIR_DOWN;
            else if(k==75&&p2.dir!=DIR_RIGHT) p2.nextDir=DIR_LEFT;
        } else if(gameMode==MODE_SOLO && p1.alive) {
            if(k==72&&p1.dir!=DIR_DOWN)  p1.nextDir=DIR_UP;
            else if(k==77&&p1.dir!=DIR_LEFT)  p1.nextDir=DIR_RIGHT;
            else if(k==80&&p1.dir!=DIR_UP)    p1.nextDir=DIR_DOWN;
            else if(k==75&&p1.dir!=DIR_RIGHT) p1.nextDir=DIR_LEFT;
        }
        return;
    }

    if(gameMode!=MODE_AUTO && p1.alive) {
        if((k=='w'||k=='W')&&p1.dir!=DIR_DOWN)  p1.nextDir=DIR_UP;
        else if((k=='d'||k=='D')&&p1.dir!=DIR_LEFT)  p1.nextDir=DIR_RIGHT;
        else if((k=='s'||k=='S')&&p1.dir!=DIR_UP)    p1.nextDir=DIR_DOWN;
        else if((k=='a'||k=='A')&&p1.dir!=DIR_RIGHT) p1.nextDir=DIR_LEFT;
    }

    if(k=='p'||k=='P') {
        if(!paused) {
            paused=1; pauseStart=time(NULL); update_side_panel(); draw_pause_overlay();
        } else {
            paused=0;
            int pl=(int)(time(NULL)-pauseStart); pausedSeconds+=pl;
            if(p1.shieldActive) p1.shieldEnd+=pl;
            if(p1.doubleActive) p1.doubleEnd+=pl;
            if(gameMode==MODE_2P) { if(p2.shieldActive) p2.shieldEnd+=pl; if(p2.doubleActive) p2.doubleEnd+=pl; }
            /* Ajusta timer da fruta de vida extra pelo tempo pausado */
            if(bonusFruitActive) bonusFruitSpawnTime+=pl;
            clear_pause_overlay(); update_side_panel();
        }
    } else if(k=='q'||k=='Q') { menuNeedsRedraw=1; *state=STATE_MENU; }
    else if(gameMode!=MODE_2P) {
        if(k=='v'||k=='V') {
            showBfsPath=!showBfsPath;
            if(!showBfsPath) { for(int i=0;i<bfs_path_len;i++) { int px=bfs_path[i].x,py=bfs_path[i].y; if(!is_on_any_snake(px,py)&&fruit_at(px,py)<0&&!is_obstacle(px,py)) erase_cell(px,py); } }
            else draw_bfs_path_overlay();
        } else if(k=='g'||k=='G') {
            showBfsVisit=!showBfsVisit;
            if(!showBfsVisit) { clear_bfs_overlay(); draw_all_obstacles(); for(int i=0;i<FRUIT_COUNT;i++) draw_fruit(i); if(bonusFruitActive) draw_bonus_fruit(); redraw_player(&p1); if(showBfsPath) draw_bfs_path_overlay(); }
            else draw_bfs_visited_overlay();
        } else if(k=='t'||k=='T') {
            if(gameMode==MODE_SOLO) { gameMode=MODE_AUTO; p1.symHead=SYM_HEAD_AUTO; }
            else { gameMode=MODE_SOLO; p1.symHead=SYM_HEAD_P1; }
            update_side_panel();
        }
    }
}

void input_gameover(GameState *state) {
    if(!_kbhit()) return;
    int k=_getch();
    if(k==0||k==224) { k=_getch(); if(k==72) gameOverIndex=0; else if(k==80) gameOverIndex=1; return; }
    if(k=='w'||k=='W') gameOverIndex=0;
    else if(k=='s'||k=='S') gameOverIndex=1;
    else if(k==13) {
        if(gameOverIndex==0) { init_game(); gameoverNeedsRedraw=1; menuNeedsRedraw=1; *state=STATE_PLAYING; }
        else { menuNeedsRedraw=1; gameoverNeedsRedraw=1; *state=STATE_MENU; }
    }
}

/* ========================= MAIN ========================= */

int main(void) {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    hConsole=GetStdHandle(STD_OUTPUT_HANDLE);
    if(hConsole==INVALID_HANDLE_VALUE) { printf("Erro ao obter o console.\n"); return 1; }
    COORD bufSize={(SHORT)CON_COLS,(SHORT)CON_ROWS};
    SetConsoleScreenBufferSize(hConsole,bufSize);
    SMALL_RECT winRect={0,0,(SHORT)(CON_COLS-1),(SHORT)(CON_ROWS-1)};
    SetConsoleWindowInfo(hConsole,TRUE,&winRect);
    SetConsoleTitleA("SNAKE BFS - Cobra Inteligente v3.3");
    srand((unsigned int)time(NULL));
    hide_cursor();

    GameState state=STATE_MENU;

    while(state!=STATE_EXIT) {

        if(state==STATE_MENU) { render_menu_screen(); input_menu(&state); Sleep(30); }

        else if(state==STATE_RANKING) { render_ranking_screen(); input_ranking(&state); Sleep(50); }

        else if(state==STATE_PLAYING) {
            input_game(&state);
            if(state!=STATE_PLAYING) continue;

            if(!paused) {
                update_game();

                if(gameOver) {
                    if(gameMode!=MODE_2P) anim_death();

                    show_cursor();

                    if(gameMode==MODE_2P) {
                        int ws=p1.score>p2.score?p1.score:p2.score;
                        if(ws>0) {
                            char name[32];
                            gotoxy(0,HEIGHT+2); set_color(C_TITLE);
                            printf("  Vencedor - Digite seu nome: "); fflush(stdout); set_color(C_PANEL_VAL);
                            if(fgets(name,sizeof(name),stdin)!=NULL) trim_newline(name); else strcpy(name,"Jogador");
                            if(strlen(name)==0) strcpy(name,"Jogador");
                            insert_ranking(name,ws);
                        }
                    } else {
                        char name[32];
                        gotoxy(0,HEIGHT+2); set_color(C_TITLE);
                        printf("  Digite seu nome: "); fflush(stdout); set_color(C_PANEL_VAL);
                        if(fgets(name,sizeof(name),stdin)!=NULL) trim_newline(name); else strcpy(name,"Jogador");
                        if(strlen(name)==0) strcpy(name,"Jogador");
                        insert_ranking(name,p1.score);
                    }

                    hide_cursor();
                    gameOverIndex=0; gameoverNeedsRedraw=1; state=STATE_GAMEOVER;
                } else {
                    int sp=speedMs;
                    if(gameMode==MODE_AUTO&&sp>80) sp=80;
                    Sleep(sp);
                }
            } else Sleep(50);
        }

        else if(state==STATE_GAMEOVER) { render_gameover_screen(); input_gameover(&state); Sleep(50); }
    }

    show_cursor(); clear_screen(); set_color(C_RESET); return 0;
}
