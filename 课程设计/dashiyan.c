#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <stdbool.h>
#include <window.h>
#include <windows.h>
#define N 15
#define EMPTY 0
#define BLACK 1
#define WHITE 2
#define MAX_MOVES (N*N)
#define IN_SIZE (N*N)
#define H1 128
#define H2 64
#define OUT_SIZE (N*N)
typedef struct {
    double W1[IN_SIZE][H1];
    double b1[H1];
    double W2[H1][H2];
    double b2[H2];
    double W3[H2][OUT_SIZE];
    double b3[OUT_SIZE];
} Network;

Network net;
int board[N][N];
int move_list[MAX_MOVES][2];
int move_cnt = 0;
int cur_player = BLACK;
int game_over = 0, winner = 0;
int difficulty = 2;

typedef struct Node {
    int x, y;
    int player;
    int visits;
    double value;
    double prior;
    struct Node* parent;
    struct Node** children;
    int child_cnt;
    int untried[MAX_MOVES][2];
    int untried_cnt;
} Node;

double sigmoid(double x) {
    return 1.0 / (1.0 + exp(-x));
}

void init_network() {
    srand(42);
    for (int i = 0; i < IN_SIZE; i++)
        for (int j = 0; j < H1; j++)
            net.W1[i][j] = ((double)rand() / RAND_MAX - 0.5) * 0.1;
    for (int i = 0; i < H1; i++) net.b1[i] = 0.0;
    for (int i = 0; i < H1; i++)
        for (int j = 0; j < H2; j++)
            net.W2[i][j] = ((double)rand() / RAND_MAX - 0.5) * 0.1;
    for (int i = 0; i < H2; i++) net.b2[i] = 0.0;
    for (int i = 0; i < H2; i++)
        for (int j = 0; j < OUT_SIZE; j++)
            net.W3[i][j] = ((double)rand() / RAND_MAX - 0.5) * 0.1;
    for (int i = 0; i < OUT_SIZE; i++) net.b3[i] = 0.0;
}

void save_weights(const char* fn) {
    FILE* f = fopen(fn, "wb");
    if (!f) return;
    fwrite(&net, sizeof(Network), 1, f);
    fclose(f);
}

bool load_weights(const char* fn) {
    FILE* f = fopen(fn, "rb");
    if (!f) return false;
    fread(&net, sizeof(Network), 1, f);
    fclose(f);
    return true;
}
void forward_net(double input[IN_SIZE], double out[OUT_SIZE]) {
    double h1[H1], h2[H2];

    for (int j = 0; j < H1; j++) {
        double s = net.b1[j];
        for (int i = 0; i < IN_SIZE; i++) s += input[i] * net.W1[i][j];
        h1[j] = sigmoid(s);
    }

    for (int j = 0; j < H2; j++) {
        double s = net.b2[j];
        for (int i = 0; i < H1; i++) s += h1[i] * net.W2[i][j];
        h2[j] = sigmoid(s);
    }

    for (int j = 0; j < OUT_SIZE; j++) {
        double s = net.b3[j];
        for (int i = 0; i < H2; i++) s += h2[i] * net.W3[i][j];
        out[j] = sigmoid(s);
    }
}

void train_network_simple(int epochs) {
    printf("[NN] Training %d epochs...\n", epochs);
    double lr = 0.01;

    for (int e = 0; e < epochs; e++) {
        double input[IN_SIZE];
        for (int i = 0; i < IN_SIZE; i++)
            input[i] = (board[i / N][i % N] == BLACK) ? 1.0 :
                       (board[i / N][i % N] == WHITE) ? -1.0 : 0.0;

        double out[OUT_SIZE];
        forward_net(input, out);

        for (int j = 0; j < OUT_SIZE; j++) {
            double target = ((rand() % 2) ? 1.0 : 0.0);
            double err = out[j] - target;
            for (int i = 0; i < H2; i++)
                net.W3[i][j] -= lr * err * sigmoid(out[j]);
        }

        if (e % 10 == 0) printf("  epoch %d done\n", e);
    }

    save_weights("weights.bin");
    printf("[NN] Saved weights.bin\n");
}
bool in_bounds(int x, int y) {
    return x >= 0 && x < N && y >= 0 && y < N;
}
void init_board() {
    memset(board, 0, sizeof(board));
    move_cnt = 0;
    cur_player = BLACK;
    game_over = 0;
    winner = 0;
}
int check_win(int x, int y, int p) {
    int dir[4][2] = {{1,0}, {0,1}, {1,1}, {1,-1}};

    for (int d = 0; d < 4; d++) {
        int c = 1;
        for (int s = 1; s < 5; s++) {
            int nx = x + dir[d][0] * s, ny = y + dir[d][1] * s;
            if (in_bounds(nx, ny) && board[nx][ny] == p) c++; else break;
        }
        for (int s = 1; s < 5; s++) {
            int nx = x - dir[d][0] * s, ny = y - dir[d][1] * s;
            if (in_bounds(nx, ny) && board[nx][ny] == p) c++; else break;
        }
        if (c >= 5) return 1;
    }
    return 0;
}

bool overline(int x, int y) {
    int dir[4][2] = {{1,0}, {0,1}, {1,1}, {1,-1}};
    for (int d = 0; d < 4; d++) {
        int c = 1;
        for (int s = 1; s < 6; s++) {
            int nx = x + dir[d][0] * s, ny = y + dir[d][1] * s;
            if (in_bounds(nx, ny) && board[nx][ny] == BLACK) c++; else break;
        }
        for (int s = 1; s < 6; s++) {
            int nx = x - dir[d][0] * s, ny = y - dir[d][1] * s;
            if (in_bounds(nx, ny) && board[nx][ny] == BLACK) c++; else break;
        }
        if (c >= 6) return true;
    }
    return false;
}

bool double_four(int x, int y) {
    int dir[4][2] = {{1,0}, {0,1}, {1,1}, {1,-1}}, cnt = 0;
    for (int d = 0; d < 4; d++) {
        int c = 1, open = 0;
        for (int s = 1; s < 5; s++) {
            int nx = x + dir[d][0] * s, ny = y + dir[d][1] * s;
            if (in_bounds(nx, ny) && board[nx][ny] == BLACK) c++;
            else if (in_bounds(nx, ny) && board[nx][ny] == EMPTY) { open++; break; }
            else break;
        }
        for (int s = 1; s < 5; s++) {
            int nx = x - dir[d][0] * s, ny = y - dir[d][1] * s;
            if (in_bounds(nx, ny) && board[nx][ny] == BLACK) c++;
            else if (in_bounds(nx, ny) && board[nx][ny] == EMPTY) { open++; break; }
            else break;
        }
        if (c == 4 && open >= 1) cnt++;
    }
    return cnt >= 2;
}

bool double_three(int x, int y) {
    int dir[4][2] = {{1,0}, {0,1}, {1,1}, {1,-1}}, cnt = 0;
    for (int d = 0; d < 4; d++) {
        int c = 1, open = 0;
        for (int s = 1; s < 4; s++) {
            int nx = x + dir[d][0] * s, ny = y + dir[d][1] * s;
            if (in_bounds(nx, ny) && board[nx][ny] == BLACK) c++;
            else if (in_bounds(nx, ny) && board[nx][ny] == EMPTY) { open++; break; }
            else break;
        }
        for (int s = 1; s < 4; s++) {
            int nx = x - dir[d][0] * s, ny = y - dir[d][1] * s;
            if (in_bounds(nx, ny) && board[nx][ny] == BLACK) c++;
            else if (in_bounds(nx, ny) && board[nx][ny] == EMPTY) { open++; break; }
            else break;
        }
        if (c == 3 && open >= 2) cnt++;
    }
    return cnt >= 2;
}

bool is_forbidden(int x, int y, int p) {
    if (p != BLACK) return false;
    if (overline(x, y)) return true;
    if (double_four(x, y)) return true;
    if (double_three(x, y)) return true;
    return false;
}
double eval_pos(int x, int y, int p) {
    int dir[4][2] = {{1,0}, {0,1}, {1,1}, {1,-1}};
    double sc = 0;

    for (int d = 0; d < 4; d++) {
        int c = 1, open = 0;
        for (int s = 1; s < 5; s++) {
            int nx = x + dir[d][0] * s, ny = y + dir[d][1] * s;
            if (in_bounds(nx, ny) && board[nx][ny] == p) c++;
            else if (in_bounds(nx, ny) && board[nx][ny] == EMPTY) { open++; break; }
            else break;
        }
        for (int s = 1; s < 5; s++) {
            int nx = x - dir[d][0] * s, ny = y - dir[d][1] * s;
            if (in_bounds(nx, ny) && board[nx][ny] == p) c++;
            else if (in_bounds(nx, ny) && board[nx][ny] == EMPTY) { open++; break; }
            else break;
        }

        if (c >= 5) sc += 1e7;
        else if (c == 4) sc += (open == 2 ? 1e5 : 1e4);
        else if (c == 3) sc += (open == 2 ? 5e3 : 5e2);
        else if (c == 2) sc += (open == 2 ? 2e2 : 5e1);
        else if (c == 1) sc += (open == 2 ? 1e1 : 0);
    }
    return sc;
}

Node* new_node(int x, int y, int p, Node* parent) {
    Node* n = (Node*)calloc(1, sizeof(Node));
    n->x = x;
    n->y = y;
    n->player = p;
    n->parent = parent;
    return n;
}

void net_policy_value(int player, double* value_out) {
    double input[IN_SIZE];
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++)
            input[i * N + j] = board[i][j] == BLACK ? 1.0 :
                               (board[i][j] == WHITE ? -1.0 : 0.0);
    double out[OUT_SIZE];
    forward_net(input, out);
    *value_out = (board[7][7] == player) ? 0.6 : 0.4;
}
Node* select_child(Node* node) {
    double best = -1e9;
    Node* bestc = NULL;
    for (int i = 0; i < node->child_cnt; i++) {
        Node* c = node->children[i];
        double ucb = c->value / (c->visits + 1e-6)
                   + 1.5 * sqrt(log(node->visits + 1) / (c->visits + 1e-6));
        if (ucb > best) {
            best = ucb;
            bestc = c;
        }
    }
    return bestc;
}
Node* mcts_search(int root_player, int simulations) {
    Node* root = new_node(-1, -1, root_player, NULL);
    double dummy;
    net_policy_value(root_player, &dummy);
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++)
            if (board[i][j] == EMPTY && !is_forbidden(i, j, root_player)) {
                root->untried[root->untried_cnt][0] = i;
                root->untried[root->untried_cnt][1] = j;
                root->untried_cnt++;
            }
    for (int s = 0; s < simulations; s++) {
        Node* node = root;
        int sim_player = root_player;

        while (node->child_cnt > 0 && node->untried_cnt == 0) {
            node = select_child(node);
            sim_player = (sim_player == BLACK) ? WHITE : BLACK;
        }

        if (node->untried_cnt > 0) {
            int idx = rand() % node->untried_cnt;
            int x = node->untried[idx][0];
            int y = node->untried[idx][1];
            node->untried[idx][0] = node->untried[node->untried_cnt - 1][0];
            node->untried[idx][1] = node->untried[node->untried_cnt - 1][1];
            node->untried_cnt--;

            Node* child = new_node(x, y, sim_player, node);
            node->children = realloc(node->children, (node->child_cnt + 1) * sizeof(Node*));
            node->children[node->child_cnt++] = child;
            node = child;
        }
        int sim_board[N][N];
        memcpy(sim_board, board, sizeof(board));
        int px = node->x, py = node->y;
        if (px >= 0) sim_board[px][py] = node->player;

        int sp = (node->player == BLACK) ? WHITE : BLACK;
        double val = 0.5;

        for (int step = 0; step < 20; step++) {
            int bx = -1, by = -1;
            double best = -1;

            for (int i = 0; i < N; i++)
                for (int j = 0; j < N; j++) {
                    if (sim_board[i][j] != EMPTY) continue;
                    double sc = eval_pos(i, j, sp) + (rand() % 100) * 0.01;
                    if (sc > best) {
                        best = sc;
                        bx = i;
                        by = j;
                    }
                }

            if (bx < 0) break;

            sim_board[bx][by] = sp;
            if (check_win(bx, by, sp)) {
                val = (sp == root_player) ? 1.0 : 0.0;
                goto backprop;
            }
            sp = (sp == BLACK) ? WHITE : BLACK;
        }
        val = 0.5;
backprop:
        while (node) {
            node->visits++;
            node->value += (node->player == root_player) ? val : (1.0 - val);
            node = node->parent;
        }
    }
    Node* best = root->children[0];
    for (int i = 1; i < root->child_cnt; i++)
        if (root->children[i]->visits > best->visits)
            best = root->children[i];

    return best;
}
void ai_move() {
    int sims = (difficulty == 1) ? 50 : (difficulty == 2 ? 200 : 800);

    if (load_weights("weights.bin")) printf("[NN] Loaded weights.bin\n");
    else train_network_simple(20);
    Node* best = mcts_search(WHITE, sims);
    int x = best->x, y = best->y;

    if (x < 0) {
        do {
            x = rand() % N;
            y = rand() % N;
        } while (board[x][y] != EMPTY);
    }
    board[x][y] = WHITE;
    move_list[move_cnt][0] = x;
    move_list[move_cnt][1] = y;
    move_cnt++;

    printf("AI(W) -> (%d,%d)\n", x, y);

    if (check_win(x, y, WHITE)) {
        game_over = 1;
        winner = WHITE;
        return;
    }
    cur_player = BLACK;
}
bool player_move(int x, int y) {
    if (!in_bounds(x, y) || board[x][y] != EMPTY) return false;

    if (is_forbidden(x, y, BLACK)) {
        printf("!! 禁手位置 (%d,%d)，请重下\n", x, y);
        return false;
    }
    board[x][y] = BLACK;
    move_list[move_cnt][0] = x;
    move_list[move_cnt][1] = y;
    move_cnt++;
    if (check_win(x, y, BLACK)) {
        game_over = 1;
        winner = BLACK;
        return true;
    }

    cur_player = WHITE;
    return true;
}

void print_board() {
    printf("\n   ");
    for (int j = 0; j < N; j++) printf("%2d", j);
    printf("\n");

    for (int i = 0; i < N; i++) {
        printf("%2d ", i);
        for (int j = 0; j < N; j++) {
            if (board[i][j] == EMPTY) printf(" .");
            else if (board[i][j] == BLACK) printf(" X");
            else printf(" O");
        }
        printf("\n");
    }
    printf("Difficulty: %d (1/2/3切换, R重开)\n", difficulty);
}
void run_gui() {
    int cell = 40, margin = 40;
    int W = (N - 1) * cell + margin * 2;
    int H = W + 60;

    HWND hwnd = GetConsoleWindow();
    HDC hdc = GetDC(hwnd);
    while (1) {
        MSG msg;
        while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) return;
            if (msg.message == WM_LBUTTONDOWN && !game_over && cur_player == BLACK) {
                int mx = LOWORD(msg.lParam);
                int my = HIWORD(msg.lParam);
                int bx = (mx - margin + cell / 2) / cell;
                int by = (my - margin + cell / 2) / cell;
                if (in_bounds(bx, by) && board[bx][by] == EMPTY) {
                    if (player_move(bx, by)) {
                    }
                }
            }
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        if (!game_over && cur_player == WHITE) {
            ai_move();
        }
        HBRUSH bg = CreateSolidBrush(RGB(220, 190, 140));
        RECT rc = {0, 0, W, H};
        FillRect(hdc, &rc, bg);
        DeleteObject(bg);


        HPEN pen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
        SelectObject(hdc, pen);
        for (int i = 0; i < N; i++) {
            MoveToEx(hdc, margin, margin + i * cell, NULL);
            LineTo(hdc, margin + (N - 1) * cell, margin + i * cell);
            MoveToEx(hdc, margin + i * cell, margin, NULL);
            LineTo(hdc, margin + i * cell, margin + (N - 1) * cell);
        }
        DeleteObject(pen);

        for (int i = 0; i < N; i++) {
            for (int j = 0; j < N; j++) {
                if (board[i][j] == EMPTY) continue;
                int cx = margin + i * cell;
                int cy = margin + j * cell;
                HBRUSH brush = CreateSolidBrush(board[i][j] == BLACK ? RGB(0, 0, 0) : RGB(255, 255, 255));
                HPEN bpen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
                SelectObject(hdc, brush);
                SelectObject(hdc, bpen);
                Ellipse(hdc, cx - cell / 2 + 3, cy - cell / 2 + 3, cx + cell / 2 - 3, cy + cell / 2 - 3);
                DeleteObject(brush);
                DeleteObject(bpen);
            }
        }

        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(0, 0, 0));
        char info[128];
        if (game_over) {
            sprintf(info, "Game Over! Winner: %s   Press R to Restart",
                    winner == BLACK ? "Black" : (winner == WHITE ? "White" : "Draw"));
        } else {
            sprintf(info, "Turn: %s | Difficulty: %d (1/2/3) | R=Restart",
                    cur_player == BLACK ? "Black" : "White", difficulty);
        }
        TextOutA(hdc, margin, W + 15, info, (int)strlen(info));
        if (GetAsyncKeyState('R') & 0x8000) {
            init_board();
            Sleep(200);
        }
        if (GetAsyncKeyState('1') & 0x8000) { difficulty = 1; Sleep(200); }
        if (GetAsyncKeyState('2') & 0x8000) { difficulty = 2; Sleep(200); }
        if (GetAsyncKeyState('3') & 0x8000) { difficulty = 3; Sleep(200); }

        Sleep(20);
    }
}
int main() {
    init_network();
    init_board();
    char cmd[16];
    while (1) {
        print_board();

        if (game_over) {
            printf("Game Over. Winner: %s\n",
                   winner == BLACK ? "Black" : (winner == WHITE ? "White" : "Draw"));
            printf("输入 R 重开，Q 退出: ");
            scanf("%15s", cmd);
            if (cmd[0] == 'Q' || cmd[0] == 'q') break;
            if (cmd[0] == 'R' || cmd[0] == 'r') {
                init_board();
                continue;
            }
            continue;
        }
        if (cur_player == BLACK) {
            printf("黑棋(禁手规则)输入 x y (如 7 7): ");
            int x, y;
            if (scanf("%d %d", &x, &y) != 2) {
                getchar();
                continue;
            }
            if (player_move(x, y)) {
                if (game_over) continue;
                ai_move();
            }
        }
    }
    return 0;
}