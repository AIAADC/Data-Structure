#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include <time.h>

#define MAX_N 200
#define MAX_EDGES (MAX_N * (MAX_N - 1) / 2)
#define MAX_FULL_PATH (MAX_N * MAX_N + 1)
#define INF 1000000000

#define ID_NODE_COUNT 1001
#define ID_EXTRA_EDGES 1002
#define ID_MIN_WEIGHT 1003
#define ID_MAX_WEIGHT 1004
#define ID_SEED 1005
#define ID_START_NODE 1006
#define ID_END_NODE 1007
#define ID_WAYPOINTS 1008
#define ID_SHOW_WEIGHTS 1009
#define ID_GENERATE 1010
#define ID_SOLVE 1011
#define ID_RANDOM_QUERY 1012
#define ID_ANIMATE 1013
#define ID_RESULT_EDIT 1014
#define ID_LOG_LIST 1015
#define ID_STATS 1016
#define ID_CANVAS 1017

#define TIMER_ANIMATE 2001

typedef struct {
    int id;
    int x;
    int y;
} Vertex;

typedef struct {
    int u;
    int v;
    int w;
} Edge;

typedef struct {
    int vertexCount;
    int edgeCount;
    int minWeight;
    int maxWeight;
    Vertex vertices[MAX_N + 1];
    int weight[MAX_N + 1][MAX_N + 1];
    Edge edges[MAX_EDGES];
} RoadNetwork;

typedef struct {
    int distance;
    int length;
    int nodes[MAX_N + 1];
    int visitedCount;
    int relaxCount;
} Path;

typedef struct {
    int from;
    int to;
    int distance;
    int length;
    int nodes[MAX_N + 1];
} Segment;

typedef struct {
    int ready;
    int start;
    int end;
    int waypointCount;
    int waypoints[MAX_N + 1];
    int segmentCount;
    Segment segments[MAX_N + 1];
    int totalDistance;
    int fullLength;
    int fullPath[MAX_FULL_PATH];
    int visitedCount;
    int relaxCount;
} RouteResult;

static HINSTANCE g_hInst;
static HWND g_mainWnd;
static HWND g_canvasWnd;
static HWND g_resultEdit;
static HWND g_logList;
static HWND g_statsText;
static HFONT g_font;
static HFONT g_titleFont;
static RoadNetwork g_graph;
static RouteResult g_result;
static int g_animationIndex = -1;

static void InitRoadNetwork(RoadNetwork *g);
static void GenerateRoadNetwork(void);
static int Dijkstra(const RoadNetwork *g, int start, int end, Path *path, int writeLog);
static void SolveRoute(void);
static void UpdateResultPanel(void);
static void UpdateStats(void);
static void LayoutControls(HWND hwnd);
static void DrawCanvas(HWND hwnd, HDC hdc);
static void AddLog(const wchar_t *text);

static int MinInt(int a, int b) { return a < b ? a : b; }
static int MaxInt(int a, int b) { return a > b ? a : b; }
static int ClampInt(int value, int minValue, int maxValue) {
    return MaxInt(minValue, MinInt(value, maxValue));
}

static COLORREF Rgb(int r, int g, int b) {
    return RGB((BYTE)r, (BYTE)g, (BYTE)b);
}

static int RandomInt(int minValue, int maxValue) {
    return minValue + rand() % (maxValue - minValue + 1);
}

static int ReadIntFromEdit(int id, int fallback, int minValue, int maxValue) {
    wchar_t text[64];
    int value;
    HWND control = GetDlgItem(g_mainWnd, id);
    GetWindowTextW(control, text, 64);
    value = _wtoi(text);
    if (value == 0 && text[0] != L'0') {
        value = fallback;
    }
    value = ClampInt(value, minValue, maxValue);
    swprintf(text, 64, L"%d", value);
    SetWindowTextW(control, text);
    return value;
}

static void SetEditInt(int id, int value) {
    wchar_t text[64];
    swprintf(text, 64, L"%d", value);
    SetWindowTextW(GetDlgItem(g_mainWnd, id), text);
}

static HWND MakeControl(HWND parent, const wchar_t *className, const wchar_t *text,
                        DWORD style, int id) {
    HWND hwnd = CreateWindowExW(
        0, className, text, style | WS_CHILD | WS_VISIBLE,
        0, 0, 10, 10, parent, (HMENU)(INT_PTR)id, g_hInst, NULL);
    SendMessageW(hwnd, WM_SETFONT, (WPARAM)g_font, TRUE);
    return hwnd;
}

static void InitRoadNetwork(RoadNetwork *g) {
    int i;
    int j;
    g->vertexCount = 0;
    g->edgeCount = 0;
    g->minWeight = 1;
    g->maxWeight = 99;
    for (i = 0; i <= MAX_N; i++) {
        for (j = 0; j <= MAX_N; j++) {
            g->weight[i][j] = INF;
        }
        g->weight[i][i] = 0;
    }
}

static int HasEdge(const RoadNetwork *g, int u, int v) {
    return u != v && g->weight[u][v] != INF;
}

static void AddEdge(RoadNetwork *g, int u, int v, int w) {
    if (u == v || HasEdge(g, u, v) || g->edgeCount >= MAX_EDGES) {
        return;
    }
    g->weight[u][v] = w;
    g->weight[v][u] = w;
    g->edges[g->edgeCount].u = u;
    g->edges[g->edgeCount].v = v;
    g->edges[g->edgeCount].w = w;
    g->edgeCount++;
}

static int CoordinateWeight(const RoadNetwork *g, int u, int v) {
    int dx = g->vertices[u].x - g->vertices[v].x;
    int dy = g->vertices[u].y - g->vertices[v].y;
    int approximate = abs(dx) + abs(dy);
    int noise = RandomInt(1, 15);
    int value = approximate / 3 + noise;
    return ClampInt(value, g->minWeight, g->maxWeight);
}

static void ResetResult(void) {
    ZeroMemory(&g_result, sizeof(g_result));
    g_result.totalDistance = INF;
    g_animationIndex = -1;
}

static void GenerateRoadNetwork(void) {
    int n;
    int extraEdges;
    int maxEdges;
    int targetEdges;
    int seed;
    int i;
    int attempts;

    n = ReadIntFromEdit(ID_NODE_COUNT, 72, 50, MAX_N);
    maxEdges = n * (n - 1) / 2;
    extraEdges = ReadIntFromEdit(ID_EXTRA_EDGES, n * 2, 0, maxEdges - (n - 1));
    seed = ReadIntFromEdit(ID_SEED, (int)time(NULL), 1, 2147483647);

    srand((unsigned int)seed);
    InitRoadNetwork(&g_graph);
    ResetResult();
    SendMessageW(g_logList, LB_RESETCONTENT, 0, 0);

    g_graph.vertexCount = n;
    g_graph.minWeight = ReadIntFromEdit(ID_MIN_WEIGHT, 1, 1, 10000);
    g_graph.maxWeight = ReadIntFromEdit(ID_MAX_WEIGHT, 99, g_graph.minWeight, 10000);

    for (i = 1; i <= n; i++) {
        g_graph.vertices[i].id = i;
        g_graph.vertices[i].x = RandomInt(4, 96);
        g_graph.vertices[i].y = RandomInt(4, 96);
    }

    for (i = 2; i <= n; i++) {
        int u = i;
        int v = RandomInt(1, i - 1);
        AddEdge(&g_graph, u, v, CoordinateWeight(&g_graph, u, v));
    }

    targetEdges = n - 1 + extraEdges;
    attempts = 0;
    while (g_graph.edgeCount < targetEdges && attempts < maxEdges * 20) {
        int u = RandomInt(1, n);
        int v = RandomInt(1, n);
        if (u != v && !HasEdge(&g_graph, u, v)) {
            AddEdge(&g_graph, u, v, CoordinateWeight(&g_graph, u, v));
        }
        attempts++;
    }

    SetEditInt(ID_START_NODE, 1);
    SetEditInt(ID_END_NODE, n);
    {
        wchar_t text[80];
        swprintf(text, 80, L"%d %d", n / 3, n * 2 / 3);
        SetWindowTextW(GetDlgItem(g_mainWnd, ID_WAYPOINTS), text);
    }

    UpdateStats();
    SolveRoute();
}

static void AddLog(const wchar_t *text) {
    int index = (int)SendMessageW(g_logList, LB_ADDSTRING, 0, (LPARAM)text);
    SendMessageW(g_logList, LB_SETTOPINDEX, MaxInt(0, index - 12), 0);
}

static int Dijkstra(const RoadNetwork *g, int start, int end, Path *path, int writeLog) {
    int dist[MAX_N + 1];
    int prev[MAX_N + 1];
    int visited[MAX_N + 1];
    int stack[MAX_N + 1];
    int i;
    int j;
    int u;
    int top;

    for (i = 1; i <= g->vertexCount; i++) {
        dist[i] = INF;
        prev[i] = -1;
        visited[i] = 0;
    }

    path->visitedCount = 0;
    path->relaxCount = 0;
    dist[start] = 0;

    for (i = 1; i <= g->vertexCount; i++) {
        int minDist = INF;
        u = -1;
        for (j = 1; j <= g->vertexCount; j++) {
            if (!visited[j] && dist[j] < minDist) {
                minDist = dist[j];
                u = j;
            }
        }

        if (u == -1) {
            break;
        }

        visited[u] = 1;
        path->visitedCount++;
        if (writeLog && i <= 120) {
            wchar_t line[220];
            swprintf(line, 220, L"第 %d 轮：选中当前距离最小的 V%d，dist=%d。", i, u, dist[u]);
            AddLog(line);
        }

        if (u == end) {
            break;
        }

        for (j = 1; j <= g->vertexCount; j++) {
            if (!visited[j] && g->weight[u][j] != INF &&
                dist[u] + g->weight[u][j] < dist[j]) {
                int old = dist[j];
                dist[j] = dist[u] + g->weight[u][j];
                prev[j] = u;
                path->relaxCount++;
                if (writeLog && path->relaxCount <= 180) {
                    wchar_t line[260];
                    if (old == INF) {
                        swprintf(line, 260, L"  松弛 V%d -> V%d，权值 %d，dist[V%d]：∞ -> %d。",
                                 u, j, g->weight[u][j], j, dist[j]);
                    } else {
                        swprintf(line, 260, L"  松弛 V%d -> V%d，权值 %d，dist[V%d]：%d -> %d。",
                                 u, j, g->weight[u][j], j, old, dist[j]);
                    }
                    AddLog(line);
                }
            }
        }
    }

    if (dist[end] == INF) {
        path->distance = INF;
        path->length = 0;
        return 0;
    }

    top = 0;
    u = end;
    while (u != -1 && top <= MAX_N) {
        stack[top++] = u;
        u = prev[u];
    }

    path->distance = dist[end];
    path->length = 0;
    for (i = top - 1; i >= 0; i--) {
        path->nodes[path->length++] = stack[i];
    }
    return 1;
}

static int ParseWaypoints(int *waypoints) {
    wchar_t buffer[1024];
    wchar_t *context = NULL;
    wchar_t *token;
    int count = 0;
    int n = g_graph.vertexCount;

    GetWindowTextW(GetDlgItem(g_mainWnd, ID_WAYPOINTS), buffer, 1024);
    token = wcstok(buffer, L" ,，;；\t\r\n", &context);
    while (token != NULL && count < MAX_N) {
        int value = _wtoi(token);
        if (value >= 1 && value <= n) {
            waypoints[count++] = value;
        }
        token = wcstok(NULL, L" ,，;；\t\r\n", &context);
    }
    return count;
}

static void SolveRoute(void) {
    int sequence[MAX_N + 2];
    int waypointCount;
    int i;
    int j;

    if (g_graph.vertexCount == 0) {
        return;
    }

    ResetResult();
    SendMessageW(g_logList, LB_RESETCONTENT, 0, 0);

    g_result.start = ReadIntFromEdit(ID_START_NODE, 1, 1, g_graph.vertexCount);
    g_result.end = ReadIntFromEdit(ID_END_NODE, g_graph.vertexCount, 1, g_graph.vertexCount);
    waypointCount = ParseWaypoints(g_result.waypoints);
    g_result.waypointCount = waypointCount;

    sequence[0] = g_result.start;
    for (i = 0; i < waypointCount; i++) {
        sequence[i + 1] = g_result.waypoints[i];
    }
    sequence[waypointCount + 1] = g_result.end;

    g_result.ready = 1;
    g_result.totalDistance = 0;
    g_result.fullLength = 0;

    AddLog(L"开始按 起点 -> 有序途径点 -> 终点 分段执行 Dijkstra。");
    for (i = 0; i < waypointCount + 1; i++) {
        Path path;
        Segment *seg = &g_result.segments[g_result.segmentCount];
        int from = sequence[i];
        int to = sequence[i + 1];

        if (from == to) {
            path.distance = 0;
            path.length = 1;
            path.nodes[0] = from;
            path.visitedCount = 0;
            path.relaxCount = 0;
        } else if (!Dijkstra(&g_graph, from, to, &path, i == 0)) {
            g_result.totalDistance = INF;
            AddLog(L"某一段不可达，无法拼出完整路线。");
            break;
        }

        seg->from = from;
        seg->to = to;
        seg->distance = path.distance;
        seg->length = path.length;
        for (j = 0; j < path.length; j++) {
            seg->nodes[j] = path.nodes[j];
        }
        g_result.segmentCount++;
        g_result.totalDistance += path.distance;
        g_result.visitedCount += path.visitedCount;
        g_result.relaxCount += path.relaxCount;

        for (j = 0; j < path.length && g_result.fullLength < MAX_FULL_PATH; j++) {
            if (g_result.fullLength > 0 && g_result.fullPath[g_result.fullLength - 1] == path.nodes[j]) {
                continue;
            }
            g_result.fullPath[g_result.fullLength++] = path.nodes[j];
        }
    }

    UpdateResultPanel();
    InvalidateRect(g_canvasWnd, NULL, TRUE);
}

static void AppendText(wchar_t *buffer, int capacity, const wchar_t *text) {
    wcsncat(buffer, text, capacity - (int)wcslen(buffer) - 1);
}

static void UpdateResultPanel(void) {
    wchar_t buffer[16000];
    wchar_t line[512];
    int i;
    int j;

    buffer[0] = L'\0';
    if (!g_result.ready) {
        SetWindowTextW(g_resultEdit, L"请先生成路网并计算路径。");
        return;
    }

    swprintf(line, 512,
             L"节点数：%d    无向边：%d    边权范围：[%d, %d]\r\n",
             g_graph.vertexCount, g_graph.edgeCount, g_graph.minWeight, g_graph.maxWeight);
    AppendText(buffer, 16000, line);
    swprintf(line, 512,
             L"起点：V%d    终点：V%d    途径点数量：%d\r\n",
             g_result.start, g_result.end, g_result.waypointCount);
    AppendText(buffer, 16000, line);

    if (g_result.totalDistance == INF) {
        AppendText(buffer, 16000, L"\r\n结果：存在不可达分段，未得到完整路径。\r\n");
        SetWindowTextW(g_resultEdit, buffer);
        return;
    }

    swprintf(line, 512,
             L"总距离：%d    分段数：%d    访问节点累计：%d    松弛次数累计：%d\r\n\r\n",
             g_result.totalDistance, g_result.segmentCount, g_result.visitedCount, g_result.relaxCount);
    AppendText(buffer, 16000, line);

    for (i = 0; i < g_result.segmentCount; i++) {
        Segment *seg = &g_result.segments[i];
        swprintf(line, 512, L"第 %d 段：V%d -> V%d，距离 %d\r\n路径：",
                 i + 1, seg->from, seg->to, seg->distance);
        AppendText(buffer, 16000, line);
        for (j = 0; j < seg->length; j++) {
            swprintf(line, 512, L"V%d%s", seg->nodes[j], j == seg->length - 1 ? L"" : L" -> ");
            AppendText(buffer, 16000, line);
        }
        AppendText(buffer, 16000, L"\r\n\r\n");
    }

    AppendText(buffer, 16000, L"完整路径：");
    for (i = 0; i < g_result.fullLength; i++) {
        swprintf(line, 512, L"V%d%s", g_result.fullPath[i], i == g_result.fullLength - 1 ? L"" : L" -> ");
        AppendText(buffer, 16000, line);
    }
    SetWindowTextW(g_resultEdit, buffer);
}

static void UpdateStats(void) {
    wchar_t text[256];
    double density = 0.0;
    if (g_graph.vertexCount > 1) {
        double maxEdges = (double)g_graph.vertexCount * (g_graph.vertexCount - 1) / 2.0;
        density = (double)g_graph.edgeCount / maxEdges * 100.0;
    }
    swprintf(text, 256, L"路网概况：%d 个节点，%d 条无向边，密度 %.1f%%，保证连通",
             g_graph.vertexCount, g_graph.edgeCount, density);
    SetWindowTextW(g_statsText, text);
}

static int IsWaypoint(int node) {
    int i;
    for (i = 0; i < g_result.waypointCount; i++) {
        if (g_result.waypoints[i] == node) {
            return 1;
        }
    }
    return 0;
}

static int PathEdgeIndex(int u, int v) {
    int i;
    if (!g_result.ready || g_result.fullLength < 2) {
        return -1;
    }
    for (i = 1; i < g_result.fullLength; i++) {
        int a = g_result.fullPath[i - 1];
        int b = g_result.fullPath[i];
        if ((a == u && b == v) || (a == v && b == u)) {
            return i - 1;
        }
    }
    return -1;
}

static void VertexPoint(HWND hwnd, int id, POINT *pt) {
    RECT rc;
    int margin;
    GetClientRect(hwnd, &rc);
    margin = MaxInt(34, MinInt(rc.right - rc.left, rc.bottom - rc.top) / 16);
    pt->x = margin + g_graph.vertices[id].x * (rc.right - rc.left - margin * 2) / 100;
    pt->y = margin + 54 + g_graph.vertices[id].y * (rc.bottom - rc.top - margin * 2 - 74) / 100;
}

static void FillRoundRect(HDC hdc, RECT rc, int radius, COLORREF color) {
    HBRUSH brush = CreateSolidBrush(color);
    HPEN pen = CreatePen(PS_SOLID, 1, color);
    HGDIOBJ oldBrush = SelectObject(hdc, brush);
    HGDIOBJ oldPen = SelectObject(hdc, pen);
    RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, radius, radius);
    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(brush);
    DeleteObject(pen);
}

static void DrawTextAt(HDC hdc, int x, int y, const wchar_t *text, COLORREF color) {
    SetTextColor(hdc, color);
    SetBkMode(hdc, TRANSPARENT);
    TextOutW(hdc, x, y, text, (int)wcslen(text));
}

static void DrawCanvas(HWND hwnd, HDC hdc) {
    RECT rc;
    RECT header;
    RECT badge;
    HBRUSH bgBrush;
    int i;
    int showWeights = (SendMessageW(GetDlgItem(g_mainWnd, ID_SHOW_WEIGHTS),
                                    BM_GETCHECK, 0, 0) == BST_CHECKED);

    GetClientRect(hwnd, &rc);
    bgBrush = CreateSolidBrush(Rgb(246, 248, 250));
    FillRect(hdc, &rc, bgBrush);
    DeleteObject(bgBrush);

    header = rc;
    header.bottom = 48;
    FillRoundRect(hdc, header, 0, Rgb(255, 255, 255));
    SelectObject(hdc, g_titleFont);
    DrawTextAt(hdc, 18, 12, L"随机路网可视化画布", Rgb(23, 34, 43));
    SelectObject(hdc, g_font);

    if (g_graph.vertexCount == 0) {
        DrawTextAt(hdc, 28, 88, L"点击左侧“生成路网”开始。", Rgb(101, 113, 125));
        return;
    }

    {
        wchar_t info[256];
        swprintf(info, 256, L"%d 个节点 / %d 条无向边 / 黄色为当前最短路径",
                 g_graph.vertexCount, g_graph.edgeCount);
        DrawTextAt(hdc, 250, 17, info, Rgb(101, 113, 125));
    }

    for (i = 0; i < g_graph.edgeCount; i++) {
        Edge *edge = &g_graph.edges[i];
        POINT a;
        POINT b;
        int pathIndex = PathEdgeIndex(edge->u, edge->v);
        int isPath = pathIndex >= 0;
        int animated = isPath && (g_animationIndex < 0 || pathIndex <= g_animationIndex);
        HPEN pen = CreatePen(PS_SOLID, animated ? 5 : 1,
                             animated ? Rgb(242, 184, 75) : Rgb(142, 154, 166));
        HGDIOBJ oldPen = SelectObject(hdc, pen);

        VertexPoint(hwnd, edge->u, &a);
        VertexPoint(hwnd, edge->v, &b);
        MoveToEx(hdc, a.x, a.y, NULL);
        LineTo(hdc, b.x, b.y);
        SelectObject(hdc, oldPen);
        DeleteObject(pen);

        if (showWeights && (animated || g_graph.vertexCount <= 85)) {
            wchar_t w[16];
            RECT label;
            int mx = (a.x + b.x) / 2;
            int my = (a.y + b.y) / 2;
            swprintf(w, 16, L"%d", edge->w);
            label.left = mx - 14;
            label.top = my - 9;
            label.right = mx + 14;
            label.bottom = my + 9;
            FillRoundRect(hdc, label, 7, animated ? Rgb(255, 244, 214) : Rgb(255, 255, 255));
            SetTextColor(hdc, animated ? Rgb(112, 67, 7) : Rgb(80, 96, 109));
            SetBkMode(hdc, TRANSPARENT);
            DrawTextW(hdc, w, -1, &label, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }
    }

    for (i = 1; i <= g_graph.vertexCount; i++) {
        POINT p;
        COLORREF fill = Rgb(255, 255, 255);
        COLORREF outline = Rgb(82, 98, 114);
        COLORREF textColor = Rgb(36, 49, 59);
        int radius = 6;
        int isStart = g_result.ready && i == g_result.start;
        int isEnd = g_result.ready && i == g_result.end;
        int isWay = g_result.ready && IsWaypoint(i);
        int isPathNode = 0;
        int j;
        HBRUSH brush;
        HPEN pen;
        HGDIOBJ oldBrush;
        HGDIOBJ oldPen;

        for (j = 0; j < g_result.fullLength; j++) {
            if (g_result.fullPath[j] == i) {
                isPathNode = 1;
                break;
            }
        }

        if (isPathNode) {
            fill = Rgb(255, 241, 196);
            outline = Rgb(201, 129, 22);
            radius = 7;
        }
        if (isWay) {
            fill = Rgb(79, 111, 201);
            outline = Rgb(38, 60, 134);
            textColor = Rgb(255, 255, 255);
            radius = 8;
        }
        if (isStart) {
            fill = Rgb(27, 143, 106);
            outline = Rgb(14, 93, 71);
            textColor = Rgb(255, 255, 255);
            radius = 9;
        }
        if (isEnd) {
            fill = Rgb(214, 77, 63);
            outline = Rgb(146, 49, 38);
            textColor = Rgb(255, 255, 255);
            radius = 9;
        }

        VertexPoint(hwnd, i, &p);
        brush = CreateSolidBrush(fill);
        pen = CreatePen(PS_SOLID, 2, outline);
        oldBrush = SelectObject(hdc, brush);
        oldPen = SelectObject(hdc, pen);
        Ellipse(hdc, p.x - radius, p.y - radius, p.x + radius, p.y + radius);
        SelectObject(hdc, oldBrush);
        SelectObject(hdc, oldPen);
        DeleteObject(brush);
        DeleteObject(pen);

        if (g_graph.vertexCount <= 95 || isStart || isEnd || isWay) {
            wchar_t label[12];
            RECT textRc;
            swprintf(label, 12, L"%d", i);
            textRc.left = p.x - 15;
            textRc.top = p.y - 8;
            textRc.right = p.x + 15;
            textRc.bottom = p.y + 8;
            SetTextColor(hdc, textColor);
            SetBkMode(hdc, TRANSPARENT);
            DrawTextW(hdc, label, -1, &textRc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }
    }

    badge.left = 16;
    badge.top = rc.bottom - 42;
    badge.right = rc.right - 16;
    badge.bottom = rc.bottom - 12;
    FillRoundRect(hdc, badge, 8, Rgb(255, 255, 255));
    {
        wchar_t text[512];
        if (g_result.ready && g_result.totalDistance != INF) {
            swprintf(text, 512, L"总距离 %d    分段 %d    访问节点 %d    松弛 %d",
                     g_result.totalDistance, g_result.segmentCount, g_result.visitedCount, g_result.relaxCount);
        } else {
            swprintf(text, 512, L"生成路网后可计算两点或有序途径点最短路径");
        }
        DrawTextW(hdc, text, -1, &badge, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
}

static LRESULT CALLBACK CanvasProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        DrawCanvas(hwnd, hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_LBUTTONDBLCLK:
        SendMessageW(g_mainWnd, WM_COMMAND, ID_ANIMATE, 0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static void CreateLabel(HWND parent, const wchar_t *text, int id) {
    MakeControl(parent, L"STATIC", text, SS_LEFT, id);
}

static void CreateUi(HWND hwnd) {
    g_font = CreateFontW(18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                         OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                         DEFAULT_PITCH | FF_DONTCARE, L"Microsoft YaHei UI");
    g_titleFont = CreateFontW(24, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                              OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                              DEFAULT_PITCH | FF_DONTCARE, L"Microsoft YaHei UI");

    CreateLabel(hwnd, L"节点数（≥50）", 3001);
    MakeControl(hwnd, L"EDIT", L"72", WS_BORDER | ES_NUMBER | ES_AUTOHSCROLL, ID_NODE_COUNT);
    CreateLabel(hwnd, L"额外连边", 3002);
    MakeControl(hwnd, L"EDIT", L"120", WS_BORDER | ES_NUMBER | ES_AUTOHSCROLL, ID_EXTRA_EDGES);
    CreateLabel(hwnd, L"最小边权", 3003);
    MakeControl(hwnd, L"EDIT", L"1", WS_BORDER | ES_NUMBER | ES_AUTOHSCROLL, ID_MIN_WEIGHT);
    CreateLabel(hwnd, L"最大边权", 3004);
    MakeControl(hwnd, L"EDIT", L"99", WS_BORDER | ES_NUMBER | ES_AUTOHSCROLL, ID_MAX_WEIGHT);
    CreateLabel(hwnd, L"随机种子", 3005);
    MakeControl(hwnd, L"EDIT", L"20260508", WS_BORDER | ES_NUMBER | ES_AUTOHSCROLL, ID_SEED);

    MakeControl(hwnd, L"BUTTON", L"显示边权", BS_AUTOCHECKBOX, ID_SHOW_WEIGHTS);
    SendMessageW(GetDlgItem(hwnd, ID_SHOW_WEIGHTS), BM_SETCHECK, BST_CHECKED, 0);

    MakeControl(hwnd, L"BUTTON", L"生成路网", BS_PUSHBUTTON, ID_GENERATE);
    MakeControl(hwnd, L"BUTTON", L"计算路径", BS_PUSHBUTTON, ID_SOLVE);
    MakeControl(hwnd, L"BUTTON", L"随机查询", BS_PUSHBUTTON, ID_RANDOM_QUERY);
    MakeControl(hwnd, L"BUTTON", L"演示路径", BS_PUSHBUTTON, ID_ANIMATE);

    CreateLabel(hwnd, L"起点", 3006);
    MakeControl(hwnd, L"EDIT", L"1", WS_BORDER | ES_NUMBER | ES_AUTOHSCROLL, ID_START_NODE);
    CreateLabel(hwnd, L"终点", 3007);
    MakeControl(hwnd, L"EDIT", L"50", WS_BORDER | ES_NUMBER | ES_AUTOHSCROLL, ID_END_NODE);
    CreateLabel(hwnd, L"途径点（空格/逗号分隔，按顺序）", 3008);
    MakeControl(hwnd, L"EDIT", L"24 48", WS_BORDER | ES_AUTOHSCROLL, ID_WAYPOINTS);

    g_statsText = MakeControl(hwnd, L"STATIC", L"路网概况：尚未生成", SS_LEFT, ID_STATS);

    g_resultEdit = MakeControl(hwnd, L"EDIT", L"请点击“生成路网”。",
                               WS_BORDER | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY | WS_VSCROLL,
                               ID_RESULT_EDIT);
    g_logList = MakeControl(hwnd, L"LISTBOX", L"",
                            WS_BORDER | LBS_NOINTEGRALHEIGHT | WS_VSCROLL | LBS_NOTIFY,
                            ID_LOG_LIST);

    g_canvasWnd = CreateWindowExW(0, L"RoadCanvasClass", L"", WS_CHILD | WS_VISIBLE | WS_BORDER,
                                  0, 0, 10, 10, hwnd, (HMENU)(INT_PTR)ID_CANVAS, g_hInst, NULL);
    SendMessageW(g_canvasWnd, WM_SETFONT, (WPARAM)g_font, TRUE);
}

static void MoveItem(int id, int x, int y, int w, int h) {
    MoveWindow(GetDlgItem(g_mainWnd, id), x, y, w, h, TRUE);
}

static void LayoutControls(HWND hwnd) {
    RECT rc;
    int w;
    int h;
    int left = 18;
    int panelW = 320;
    int rightW = 380;
    int gap = 14;
    int x1;
    int x2;
    int y;
    int labelH = 22;
    int editH = 30;
    int colW = 150;
    int rightX;

    GetClientRect(hwnd, &rc);
    w = rc.right - rc.left;
    h = rc.bottom - rc.top;
    rightX = w - rightW - 18;

    if (w < 980) {
        panelW = 290;
        rightW = 330;
        rightX = w - rightW - 12;
    }

    y = 22;
    x1 = left;
    x2 = left + colW + 12;
    MoveItem(3001, x1, y, colW, labelH);
    MoveItem(3002, x2, y, colW, labelH);
    y += labelH;
    MoveItem(ID_NODE_COUNT, x1, y, colW, editH);
    MoveItem(ID_EXTRA_EDGES, x2, y, colW, editH);
    y += editH + 12;

    MoveItem(3003, x1, y, colW, labelH);
    MoveItem(3004, x2, y, colW, labelH);
    y += labelH;
    MoveItem(ID_MIN_WEIGHT, x1, y, colW, editH);
    MoveItem(ID_MAX_WEIGHT, x2, y, colW, editH);
    y += editH + 12;

    MoveItem(3005, x1, y, colW, labelH);
    y += labelH;
    MoveItem(ID_SEED, x1, y, colW, editH);
    MoveItem(ID_SHOW_WEIGHTS, x2, y + 2, colW, editH);
    y += editH + 14;

    MoveItem(ID_GENERATE, x1, y, colW, 34);
    MoveItem(ID_SOLVE, x2, y, colW, 34);
    y += 42;
    MoveItem(ID_RANDOM_QUERY, x1, y, colW, 34);
    MoveItem(ID_ANIMATE, x2, y, colW, 34);
    y += 50;

    MoveItem(3006, x1, y, colW, labelH);
    MoveItem(3007, x2, y, colW, labelH);
    y += labelH;
    MoveItem(ID_START_NODE, x1, y, colW, editH);
    MoveItem(ID_END_NODE, x2, y, colW, editH);
    y += editH + 12;

    MoveItem(3008, x1, y, panelW, labelH);
    y += labelH;
    MoveItem(ID_WAYPOINTS, x1, y, panelW, editH);
    y += editH + 14;

    MoveItem(ID_STATS, x1, y, panelW, 56);

    MoveWindow(g_canvasWnd, left + panelW + gap, 18,
               MaxInt(240, rightX - (left + panelW + gap) - gap),
               MaxInt(360, h - 36), TRUE);

    MoveWindow(g_resultEdit, rightX, 18, rightW, MaxInt(240, h / 2 - 30), TRUE);
    MoveWindow(g_logList, rightX, h / 2 + 10, rightW, MaxInt(220, h / 2 - 28), TRUE);
}

static void DrawMainBackground(HWND hwnd, HDC hdc) {
    RECT rc;
    HBRUSH brush = CreateSolidBrush(Rgb(239, 244, 247));
    GetClientRect(hwnd, &rc);
    FillRect(hdc, &rc, brush);
    DeleteObject(brush);
}

static void RandomQuery(void) {
    int n;
    int start;
    int end;
    int count;
    wchar_t way[128] = L"";
    int i;

    if (g_graph.vertexCount == 0) {
        return;
    }

    n = g_graph.vertexCount;
    srand((unsigned int)time(NULL));
    start = RandomInt(1, n);
    do {
        end = RandomInt(1, n);
    } while (end == start);
    count = RandomInt(0, 3);
    for (i = 0; i < count; i++) {
        wchar_t temp[24];
        int p = RandomInt(1, n);
        if (p == start || p == end) {
            p = (p % n) + 1;
        }
        swprintf(temp, 24, i == 0 ? L"%d" : L" %d", p);
        wcscat(way, temp);
    }

    SetEditInt(ID_START_NODE, start);
    SetEditInt(ID_END_NODE, end);
    SetWindowTextW(GetDlgItem(g_mainWnd, ID_WAYPOINTS), way);
    SolveRoute();
}

static LRESULT CALLBACK MainProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE:
        g_mainWnd = hwnd;
        CreateUi(hwnd);
        InitRoadNetwork(&g_graph);
        GenerateRoadNetwork();
        return 0;

    case WM_SIZE:
        LayoutControls(hwnd);
        return 0;

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case ID_GENERATE:
            GenerateRoadNetwork();
            return 0;
        case ID_SOLVE:
            SolveRoute();
            return 0;
        case ID_RANDOM_QUERY:
            RandomQuery();
            return 0;
        case ID_SHOW_WEIGHTS:
            InvalidateRect(g_canvasWnd, NULL, TRUE);
            return 0;
        case ID_ANIMATE:
            if (g_result.ready && g_result.fullLength > 1) {
                g_animationIndex = -1;
                SetTimer(hwnd, TIMER_ANIMATE, 330, NULL);
            }
            return 0;
        }
        break;

    case WM_TIMER:
        if (wParam == TIMER_ANIMATE) {
            g_animationIndex++;
            if (g_animationIndex >= g_result.fullLength - 1) {
                KillTimer(hwnd, TIMER_ANIMATE);
                g_animationIndex = -1;
            }
            InvalidateRect(g_canvasWnd, NULL, TRUE);
            return 0;
        }
        break;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        DrawMainBackground(hwnd, hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_DESTROY:
        if (g_font) {
            DeleteObject(g_font);
        }
        if (g_titleFont) {
            DeleteObject(g_titleFont);
        }
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                    PWSTR lpCmdLine, int nCmdShow) {
    WNDCLASSW wc;
    WNDCLASSW canvasClass;
    HWND hwnd;
    MSG msg;

    (void)hPrevInstance;
    (void)lpCmdLine;

    g_hInst = hInstance;
    SetProcessDPIAware();

    ZeroMemory(&canvasClass, sizeof(canvasClass));
    canvasClass.lpfnWndProc = CanvasProc;
    canvasClass.hInstance = hInstance;
    canvasClass.lpszClassName = L"RoadCanvasClass";
    canvasClass.hCursor = LoadCursor(NULL, IDC_CROSS);
    canvasClass.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassW(&canvasClass);

    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = MainProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"RoadNetworkGuiClass";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassW(&wc);

    hwnd = CreateWindowExW(
        0,
        L"RoadNetworkGuiClass",
        L"题目2：随机路网最短路径 C语言GUI可视化",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        1320,
        820,
        NULL,
        NULL,
        hInstance,
        NULL);

    if (!hwnd) {
        return 0;
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    while (GetMessageW(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}
