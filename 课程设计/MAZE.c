#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <stdbool.h>
#include <windows.h>

#define N 15
#define EMPTY 0
#define BLACK 1
#define WHITE 2
#define MAX_MOVES (N * N)

#define IN_SIZE (N * N)
#define H1 128
#define H2 64
#define OUT_SIZE (N * N)

#define MAX_SAMPLES 5000

typedef struct {
    double input[IN_SIZE];
    int action;
    double result;
} Sample;

Sample pool[MAX_SAMPLES];
int pool_cnt = 0;

typedef struct {
    double W1[IN_SIZE][H1], b1[H1];
    double W2[H1][H2], b2[H2];
    double W3_p[H2][OUT_SIZE], b3_p[OUT_SIZE];
    double W3_v[H2], b3_v;
} Network;

Network net;

int board[N][N];
int cur_player = BLACK;
int game_over = 0, winner = 0;
int difficulty = 2;
int forbidden_x = -1, forbidden_y = -1;
double last_policy[OUT_SIZE];

int recorded_moves[MAX_MOVES][3];
int rec_cnt = 0;

typedef struct Node {
    int x, y, player;
    int visits;
    double value;
    double prior;
    struct Node* parent;
    struct Node** children;
    int child_cnt;
    int untried[MAX_MOVES][2];
    int untried_cnt;
} Node;

double sigmoid(double x) { return 1.0 / (1.0 + exp(-x)); }
bool in_bounds(int x, int y) { return x >= 0 && x < N && y >= 0 && y < N; }

void init_network() {
    srand((unsigned)time(NULL));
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
            net.W3_p[i][j] = ((double)rand() / RAND_MAX - 0.5) * 0.1;
    for (int i = 0; i < OUT_SIZE; i++) net.b3_p[i] = 0.0;

    for (int i = 0; i < H2; i++)
        net.W3_v[i] = ((double)rand() / RAND_MAX - 0.5) * 0.1;
    net.b3_v = 0.0;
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

void forward_net(double input[IN_SIZE], double policy_out[OUT_SIZE], double* value_out) {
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
        double s = net.b3_p[j];
        for (int i = 0; i < H2; i++) s += h2[i] * net.W3_p[i][j];
        policy_out[j] = sigmoid(s);
    }

    double sv = net.b3_v;
    for (int i = 0; i < H2; i++) sv += h2[i] * net.W3_v[i];
    *value_out = tanh(sv);
}

void record_move(int x, int y, int p) {
    if (rec_cnt < MAX_MOVES) {
        recorded_moves[rec_cnt][0] = x;
        recorded_moves[rec_cnt][1] = y;
        recorded_moves[rec_cnt][2] = p;
        rec_cnt++;
    }
}

void collect_game_result() {
    double res = (winner == BLACK) ? 1.0 : (winner == WHITE ? -1.0 : 0.0);
    int backup[N][N];
    memcpy(backup, board, sizeof(board));
    memset(board, 0, sizeof(board));

    for (int k = 0; k < rec_cnt; k++) {
        int x = recorded_moves[k][0];
        int y = recorded_moves[k][1];
        int p = recorded_moves[k][2];

        if (pool_cnt < MAX_SAMPLES) {
            for (int i = 0; i < N; i++)
                for (int j = 0; j < N; j++)
                    pool[pool_cnt].input[i * N + j] =
                        (board[i][j] == BLACK) ? 1.0 :
                        (board[i][j] == WHITE) ? -1.0 : 0.0;
            pool[pool_cnt].action = x * N + y;
            pool[pool_cnt].result = (p == BLACK) ? res : -res;
            pool_cnt++;
        }
        board[x][y] = p;
    }

    memcpy(board, backup, sizeof(board));
    rec_cnt = 0;
}

void train_from_real_games(int epochs) {
    if (pool_cnt == 0) return;
    double lr = 0.02;

    for (int e = 0; e < epochs; e++) {
        for (int s = 0; s < pool_cnt; s++) {
            double pout[OUT_SIZE], val;
            forward_net(pool[s].input, pout, &val);

            int act = pool[s].action;
            double err_p = pout[act] - 1.0;
            for (int i = 0; i < H2; i++)
                net.W3_p[i][act] -= lr * err_p;

            double err_v = val - pool[s].result;
            for (int i = 0; i < H2; i++)
                net.W3_v[i] -= lr * err_v;
        }
    }
    save_weights("weights.bin");
}
void init_board() {
    memset(board, 0, sizeof(board));
    cur_player = BLACK;
    game_over = 0;
    winner = 0;
    forbidden_x = forbidden_y = -1;
    rec_cnt = 0;
    memset(last_policy, 0, sizeof(last_policy));
}

int check_win_on_board(int b[N][N], int x, int y, int p) {
    int dir[4][2] = {{1, 0}, {0, 1}, {1, 1}, {1, -1}};
    for (int d = 0; d < 4; d++) {
        int c = 1;
        for (int s = 1; s < 5; s++) {
            int nx = x + dir[d][0] * s, ny = y + dir[d][1] * s;
            if (in_bounds(nx, ny) && b[nx][ny] == p) c++; else break;
        }
        for (int s = 1; s < 5; s++) {
            int nx = x - dir[d][0] * s, ny = y - dir[d][1] * s;
            if (in_bounds(nx, ny) && b[nx][ny] == p) c++; else break;
        }
        if (c >= 5) return 1;
    }
    return 0;
}

int check_win(int x, int y, int p) {
    return check_win_on_board(board, x, y, p);
}

bool overline(int x, int y) {
    int dir[4][2] = {{1, 0}, {0, 1}, {1, 1}, {1, -1}};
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
    int dir[4][2] = {{1, 0}, {0, 1}, {1, 1}, {1, -1}}, cnt = 0;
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
    int dir[4][2] = {{1, 0}, {0, 1}, {1, 1}, {1, -1}}, cnt = 0;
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
    return overline(x, y) || double_four(x, y) || double_three(x, y);
}

double eval_pos(int x, int y, int p) {
    int dir[4][2] = {{1, 0}, {0, 1}, {1, 1}, {1, -1}};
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

Node* select_child(Node* node) {
    double best = -1e9;
    Node* bestc = NULL;
    for (int i = 0; i < node->child_cnt; i++) {
        Node* c = node->children[i];
        double puct = c->value / (c->visits + 1e-6)
                    + 1.5 * c->prior * sqrt(node->visits + 1) / (1 + c->visits);
        if (puct > best) { best = puct; bestc = c; }
    }
    return bestc;
}

Node* mcts_search(int root_player, int sims) {
    Node* root = new_node(-1, -1, root_player, NULL);

    double pin[IN_SIZE], pout[OUT_SIZE], pval;
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++)
            pin[i * N + j] = (board[i][j] == BLACK) ? 1.0 :
                             (board[i][j] == WHITE) ? -1.0 : 0.0;
    forward_net(pin, pout, &pval);

    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++)
            if (board[i][j] == EMPTY && !is_forbidden(i, j, root_player)) {
                root->untried[root->untried_cnt][0] = i;
                root->untried[root->untried_cnt][1] = j;
                root->untried_cnt++;
            }

    for (int s = 0; s < sims; s++) {
        Node* node = root;
        int sim_player = root_player;

        while (node->child_cnt > 0 && node->untried_cnt == 0) {
            node = select_child(node);
            sim_player = (sim_player == BLACK) ? WHITE : BLACK;
        }

        if (node->untried_cnt > 0) {
            int idx = rand() % node->untried_cnt;
            int x = node->untried[idx][0], y = node->untried[idx][1];
            node->untried[idx][0] = node->untried[node->untried_cnt - 1][0];
            node->untried[idx][1] = node->untried[node->untried_cnt - 1][1];
            node->untried_cnt--;

            Node* child = new_node(x, y, sim_player, node);
            double cpin[IN_SIZE], cpout[OUT_SIZE], cpval;
            for (int ii = 0; ii < IN_SIZE; ii++)
                cpin[ii] = (board[ii / N][ii % N] == BLACK) ? 1.0 :
                           (board[ii / N][ii % N] == WHITE) ? -1.0 : 0.0;
            forward_net(cpin, cpout, &cpval);
            child->prior = cpout[x * N + y] + 1e-4;

            node->children = realloc(node->children, (node->child_cnt + 1) * sizeof(Node*));
            node->children[node->child_cnt++] = child;
            node = child;
        }

        int sim_board[N][N];
        memcpy(sim_board, board, sizeof(board));
        Node* path = node;
        while (path && path->x >= 0) {
            sim_board[path->x][path->y] = path->player;
            path = path->parent;
        }

        double val = 0.5;

        if (node->x >= 0 && check_win_on_board(sim_board, node->x, node->y, node->player)) {
            val = (node->player == root_player) ? 1.0 : 0.0;
        } else {
            double vin[IN_SIZE], vout[OUT_SIZE], nn_val;
            for (int i = 0; i < N; i++)
                for (int j = 0; j < N; j++)
                    vin[i * N + j] = (sim_board[i][j] == BLACK) ? 1.0 :
                                     (sim_board[i][j] == WHITE) ? -1.0 : 0.0;
            forward_net(vin, vout, &nn_val);
            double win_prob = (nn_val + 1.0) * 0.5;
            val = (node->player == root_player) ? win_prob : (1.0 - win_prob);

            int sp = (node->player == BLACK) ? WHITE : BLACK;
            for (int step = 0; step < 5; step++) {
                int bx = -1, by = -1; double best = -1;
                for (int i = 0; i < N; i++)
                    for (int j = 0; j < N; j++) {
                        if (sim_board[i][j] != EMPTY) continue;
                        double sc = eval_pos(i, j, sp) + (rand() % 100) * 0.01;
                        if (sc > best) { best = sc; bx = i; by = j; }
                    }
                if (bx < 0) break;
                sim_board[bx][by] = sp;
                if (check_win_on_board(sim_board, bx, by, sp)) {
                    val = (sp == root_player) ? 1.0 : 0.0;
                    break;
                }
                sp = (sp == BLACK) ? WHITE : BLACK;
            }
        }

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
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            if (board[i][j] != EMPTY) continue;
            board[i][j] = WHITE;
            if (check_win(i, j, WHITE)) {
                record_move(i, j, WHITE);
                game_over = 1;
                winner = WHITE;
                collect_game_result();
                train_from_real_games(5);
                return;
            }
            board[i][j] = EMPTY;
        }
    }

    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            if (board[i][j] != EMPTY) continue;
            if (is_forbidden(i, j, BLACK)) continue;
            board[i][j] = BLACK;
            if (check_win(i, j, BLACK)) {
                board[i][j] = EMPTY;
                board[i][j] = WHITE;
                record_move(i, j, WHITE);
                cur_player = BLACK;
                return;
            }
            board[i][j] = EMPTY;
        }
    }

    int sims = (difficulty == 1) ? 200 : (difficulty == 2 ? 800 : 2000);

    double pin[IN_SIZE], pout[OUT_SIZE], pval;
    for (int i = 0; i < IN_SIZE; i++)
        pin[i] = (board[i / N][i % N] == BLACK) ? 1.0 :
                 (board[i / N][i % N] == WHITE) ? -1.0 : 0.0;
    forward_net(pin, pout, &pval);
    memcpy(last_policy, pout, sizeof(pout));

    Node* best = mcts_search(WHITE, sims);
    int x = best->x, y = best->y;

    if (x < 0) {
        do { x = rand() % N; y = rand() % N; } while (board[x][y] != EMPTY);
    }

    board[x][y] = WHITE;
    record_move(x, y, WHITE);

    if (check_win(x, y, WHITE)) {
        game_over = 1;
        winner = WHITE;
        collect_game_result();
        train_from_real_games(5);
    } else {
        cur_player = BLACK;
    }
}

bool player_move(int x, int y) {
    if (!in_bounds(x, y) || board[x][y] != EMPTY) return false;
    if (is_forbidden(x, y, BLACK)) return false;

    board[x][y] = BLACK;
    record_move(x, y, BLACK);

    if (check_win(x, y, BLACK)) {
        game_over = 1;
        winner = BLACK;
        collect_game_result();
        train_from_real_games(5);
        return true;
    }
    cur_player = WHITE;
    return true;
}
void run_gui() {
    int cell = 40, margin = 40;
    int W = (N - 1) * cell + margin * 2;
    int H = W + 80;

    WNDCLASSA wc = {0};
    wc.lpfnWndProc = DefWindowProcA;
    wc.hInstance = GetModuleHandle(NULL);
    wc.lpszClassName = "GomokuWnd";
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA("GomokuWnd", "Gomoku AI",
        WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT, W + 16, H + 39,
        NULL, NULL, wc.hInstance, NULL);

    HDC hdc = GetDC(hwnd);

    while (1) {
        MSG msg;
        while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) goto end;
            if (msg.message == WM_LBUTTONDOWN) {
                int mx = LOWORD(msg.lParam);
                int my = HIWORD(msg.lParam);

                if (my > W + 5 && my < W + 40) {
                    if (mx >= margin && mx < margin + 90) difficulty = 1;
                    else if (mx >= margin + 100 && mx < margin + 190) difficulty = 2;
                    else if (mx >= margin + 200 && mx < margin + 290) difficulty = 3;
                    continue;
                }

                if (!game_over && cur_player == BLACK) {
                    int bx = (mx - margin + cell / 2) / cell;
                    int by = (my - margin + cell / 2) / cell;
                    if (in_bounds(bx, by) && board[bx][by] == EMPTY) {
                        if (is_forbidden(bx, by, BLACK)) {
                            forbidden_x = bx; forbidden_y = by;
                        } else {
                            forbidden_x = forbidden_y = -1;
                            player_move(bx, by);
                        }
                    }
                }
            }
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }

        if (!game_over && cur_player == WHITE) ai_move();

        HBRUSH bg = CreateSolidBrush(RGB(220, 190, 140));
        RECT rc = {0, 0, W, H};
        FillRect(hdc, &rc, bg);
        DeleteObject(bg);

        for (int i = 0; i < N; i++)
            for (int j = 0; j < N; j++) {
                if (board[i][j] != EMPTY) continue;
                double p = last_policy[i * N + j];
                int alpha = (int)(p * 180);
                if (alpha > 8) {
                    HBRUSH hb = CreateSolidBrush(RGB(255, 100 - alpha / 3, 0));
                    RECT rr = {
                        margin + i * cell - cell / 2 + 4,
                        margin + j * cell - cell / 2 + 4,
                        margin + i * cell + cell / 2 - 4,
                        margin + j * cell + cell / 2 - 4
                    };
                    FillRect(hdc, &rr, hb);
                    DeleteObject(hb);
                }
            }

        HPEN pen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
        SelectObject(hdc, pen);
        for (int i = 0; i < N; i++) {
            MoveToEx(hdc, margin, margin + i * cell, NULL);
            LineTo(hdc, margin + (N - 1) * cell, margin + i * cell);
            MoveToEx(hdc, margin + i * cell, margin, NULL);
            LineTo(hdc, margin + i * cell, margin + (N - 1) * cell);
        }
        DeleteObject(pen);

        for (int i = 0; i < N; i++)
            for (int j = 0; j < N; j++) {
                if (board[i][j] == EMPTY) continue;
                int cx = margin + i * cell, cy = margin + j * cell;
                HBRUSH brush = CreateSolidBrush(board[i][j] == BLACK ? RGB(0, 0, 0) : RGB(255, 255, 255));
                HPEN bpen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
                SelectObject(hdc, brush);
                SelectObject(hdc, bpen);
                Ellipse(hdc, cx - cell / 2 + 3, cy - cell / 2 + 3,
                             cx + cell / 2 - 3, cy + cell / 2 - 3);
                DeleteObject(brush);
                DeleteObject(bpen);
            }

        if (forbidden_x >= 0) {
            int cx = margin + forbidden_x * cell;
            int cy = margin + forbidden_y * cell;
            HPEN red = CreatePen(PS_SOLID, 3, RGB(255, 0, 0));
            SelectObject(hdc, red);
            MoveToEx(hdc, cx - 12, cy - 12, NULL); LineTo(hdc, cx + 12, cy + 12);
            MoveToEx(hdc, cx + 12, cy - 12, NULL); LineTo(hdc, cx - 12, cy + 12);
            DeleteObject(red);
        }

        const char* diff_text[3] = {"Easy", "Mid", "Hard"};
        for (int d = 0; d < 3; d++) {
            int bx = margin + d * 100;
            int by = W + 5;
            RECT br = {bx, by, bx + 90, by + 30};
            HBRUSH bbrush = CreateSolidBrush(difficulty == d + 1 ? RGB(100, 200, 100) : RGB(200, 200, 200));
            FillRect(hdc, &br, bbrush);
            DeleteObject(bbrush);

            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(0, 0, 0));
            TextOutA(hdc, bx + 22, by + 6, diff_text[d], (int)strlen(diff_text[d]));
        }

        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(0, 0, 0));
        char info[256];
        if (game_over) {
            sprintf(info, "Game Over! Winner: %s | Samples: %d | R=Restart",
                    winner == BLACK ? "Black" : (winner == WHITE ? "White" : "Draw"), pool_cnt);
        } else {
            sprintf(info, "Turn: %s | Samples: %d",
                    cur_player == BLACK ? "Black" : "White", pool_cnt);
        }
        if (forbidden_x >= 0) strcat(info, " | Forbidden!");
        TextOutA(hdc, margin, W + 45, info, (int)strlen(info));

        if (GetAsyncKeyState('R') & 0x8000) { init_board(); Sleep(200); }
        if (GetAsyncKeyState('1') & 0x8000) { difficulty = 1; Sleep(200); }
        if (GetAsyncKeyState('2') & 0x8000) { difficulty = 2; Sleep(200); }
        if (GetAsyncKeyState('3') & 0x8000) { difficulty = 3; Sleep(200); }

        Sleep(20);
    }
end:
    ReleaseDC(hwnd, hdc);
    DestroyWindow(hwnd);
}

int main() {
    init_network();
    init_board();

    if (!load_weights("weights.bin")) {
        printf("No weights.bin, starting from scratch.\n");
    } else {
        printf("Loaded weights.bin\n");
    }

    run_gui();
    return 0;
}