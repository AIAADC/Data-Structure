#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define MAX_N 200
#define INF 1000000000

typedef struct {
    int id;
    int x;
    int y;
} Vertex;

typedef struct {
    int vertexCount;
    int edgeCount;
    int minWeight;
    int maxWeight;
    Vertex vertices[MAX_N + 1];
    int weight[MAX_N + 1][MAX_N + 1];
} RoadNetwork;

typedef struct {
    int distance;
    int length;
    int nodes[MAX_N + 1];
} Path;

static RoadNetwork graph;

static void clearInputBuffer(void);
static int readInt(const char *prompt, int minValue, int maxValue);
static void initRoadNetwork(RoadNetwork *g);
static int randomInt(int minValue, int maxValue);
static int hasEdge(const RoadNetwork *g, int u, int v);
static void addEdge(RoadNetwork *g, int u, int v, int w);
static int coordinateWeight(const RoadNetwork *g, int u, int v);
static void generateRoadNetwork(RoadNetwork *g);
static void printTitle(void);
static void printMenu(void);
static void printNetworkSummary(const RoadNetwork *g);
static void printAdjacencyList(const RoadNetwork *g);
static void printMatrix(const RoadNetwork *g);
static int dijkstra(const RoadNetwork *g, int start, int end, Path *path);
static void printPath(const Path *path);
static void queryShortestPath(const RoadNetwork *g);
static void queryPathWithWaypoints(const RoadNetwork *g);
static void printAlgorithmDescription(void);

int main(void) {
    int choice;

    srand((unsigned int)time(NULL));
    initRoadNetwork(&graph);

    printTitle();
    puts("提示：首次使用请先选择 1 随机生成路网。");

    while (1) {
        printMenu();
        choice = readInt("请输入菜单编号：", 0, 7);

        switch (choice) {
            case 1:
                generateRoadNetwork(&graph);
                break;
            case 2:
                printNetworkSummary(&graph);
                break;
            case 3:
                printAdjacencyList(&graph);
                break;
            case 4:
                printMatrix(&graph);
                break;
            case 5:
                queryShortestPath(&graph);
                break;
            case 6:
                queryPathWithWaypoints(&graph);
                break;
            case 7:
                printAlgorithmDescription();
                break;
            case 0:
                puts("\n感谢使用，程序结束。");
                return 0;
            default:
                puts("输入有误，请重新选择。");
                break;
        }
    }
}

static void clearInputBuffer(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
    }
}

static int readInt(const char *prompt, int minValue, int maxValue) {
    int value;
    int result;

    while (1) {
        printf("%s", prompt);
        result = scanf("%d", &value);
        if (result == 1 && value >= minValue && value <= maxValue) {
            clearInputBuffer();
            return value;
        }

        clearInputBuffer();
        printf("请输入 [%d, %d] 范围内的整数。\n", minValue, maxValue);
    }
}

static void initRoadNetwork(RoadNetwork *g) {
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

static int randomInt(int minValue, int maxValue) {
    return minValue + rand() % (maxValue - minValue + 1);
}

static int hasEdge(const RoadNetwork *g, int u, int v) {
    return g->weight[u][v] != INF && u != v;
}

static void addEdge(RoadNetwork *g, int u, int v, int w) {
    if (u == v || hasEdge(g, u, v)) {
        return;
    }

    g->weight[u][v] = w;
    g->weight[v][u] = w;
    g->edgeCount++;
}

static int coordinateWeight(const RoadNetwork *g, int u, int v) {
    int dx = g->vertices[u].x - g->vertices[v].x;
    int dy = g->vertices[u].y - g->vertices[v].y;
    int approximate = abs(dx) + abs(dy);
    int noise = randomInt(1, 15);
    int value = approximate / 3 + noise;

    if (value < g->minWeight) {
        value = g->minWeight;
    }
    if (value > g->maxWeight) {
        value = g->maxWeight;
    }
    return value;
}

static void generateRoadNetwork(RoadNetwork *g) {
    int n;
    int extraEdges;
    int maxEdges;
    int targetEdges;
    int i;
    int u;
    int v;
    int w;
    int attempts;

    initRoadNetwork(g);

    puts("\n================= 随机生成路网 =================");
    n = readInt("请输入节点数量 n（不少于 50，最多 200）：", 50, MAX_N);
    g->minWeight = readInt("请输入最小边权（建议 1）：", 1, 10000);
    g->maxWeight = readInt("请输入最大边权（必须不小于最小边权）：", g->minWeight, 10000);

    maxEdges = n * (n - 1) / 2;
    printf("可添加额外连边范围：0 到 %d。\n", maxEdges - (n - 1));
    extraEdges = readInt("请输入额外随机连边数（建议为节点数的 1~3 倍）：", 0, maxEdges - (n - 1));

    g->vertexCount = n;
    for (i = 1; i <= n; i++) {
        g->vertices[i].id = i;
        g->vertices[i].x = randomInt(0, 99);
        g->vertices[i].y = randomInt(0, 99);
    }

    /* 先生成一棵随机生成树，保证任意两个节点之间一定可达。 */
    for (i = 2; i <= n; i++) {
        u = i;
        v = randomInt(1, i - 1);
        w = coordinateWeight(g, u, v);
        addEdge(g, u, v, w);
    }

    targetEdges = n - 1 + extraEdges;
    attempts = 0;
    while (g->edgeCount < targetEdges && attempts < maxEdges * 20) {
        u = randomInt(1, n);
        v = randomInt(1, n);
        if (u != v && !hasEdge(g, u, v)) {
            w = coordinateWeight(g, u, v);
            addEdge(g, u, v, w);
        }
        attempts++;
    }

    printf("\n生成成功：%d 个节点，%d 条无向连边，边权范围 [%d, %d]。\n",
           g->vertexCount, g->edgeCount, g->minWeight, g->maxWeight);
    puts("路网已保证连通，可以直接进行最短路径查询。");
}

static void printTitle(void) {
    puts("============================================================");
    puts("                 题目 2：随机路网最短路径系统");
    puts("        数据结构课程设计 / C 语言 / Dijkstra 算法实现");
    puts("============================================================");
}

static void printMenu(void) {
    puts("\n------------------------- 功能菜单 -------------------------");
    puts("1. 随机生成不少于 50 个节点的路网");
    puts("2. 查看路网概况（节点坐标、节点数、边数、边权范围）");
    puts("3. 查看所有连边及权值（邻接表形式）");
    puts("4. 查看邻接矩阵");
    puts("5. 计算两点之间的最短路径");
    puts("6. 设置 1 个或多个有序途径点并计算最短路径");
    puts("7. 查看算法说明");
    puts("0. 退出程序");
    puts("------------------------------------------------------------");
}

static void printNetworkSummary(const RoadNetwork *g) {
    int i;

    if (g->vertexCount == 0) {
        puts("\n尚未生成路网，请先选择 1。");
        return;
    }

    puts("\n================= 路网概况 =================");
    printf("节点数量：%d\n", g->vertexCount);
    printf("连边数量：%d（无向边）\n", g->edgeCount);
    printf("边权范围：[%d, %d]\n", g->minWeight, g->maxWeight);
    puts("\n节点坐标（用于模拟城市路口位置）：");
    puts("+------+----------+----------+");
    puts("| 节点 |    x     |    y     |");
    puts("+------+----------+----------+");
    for (i = 1; i <= g->vertexCount; i++) {
        printf("| %4d | %8d | %8d |\n", i, g->vertices[i].x, g->vertices[i].y);
    }
    puts("+------+----------+----------+");
}

static void printAdjacencyList(const RoadNetwork *g) {
    int i;
    int j;

    if (g->vertexCount == 0) {
        puts("\n尚未生成路网，请先选择 1。");
        return;
    }

    puts("\n================= 邻接表：连边及权值 =================");
    for (i = 1; i <= g->vertexCount; i++) {
        printf("V%-3d -> ", i);
        for (j = 1; j <= g->vertexCount; j++) {
            if (hasEdge(g, i, j)) {
                printf("V%d(%d)  ", j, g->weight[i][j]);
            }
        }
        putchar('\n');
    }
}

static void printMatrix(const RoadNetwork *g) {
    int i;
    int j;

    if (g->vertexCount == 0) {
        puts("\n尚未生成路网，请先选择 1。");
        return;
    }

    puts("\n================= 邻接矩阵 =================");
    puts("说明：0 表示自己到自己，∞ 表示两个节点之间没有直接道路。");
    printf("%6s", "");
    for (i = 1; i <= g->vertexCount; i++) {
        printf("%6d", i);
    }
    putchar('\n');

    for (i = 1; i <= g->vertexCount; i++) {
        printf("%6d", i);
        for (j = 1; j <= g->vertexCount; j++) {
            if (g->weight[i][j] == INF) {
                printf("%6s", "∞");
            } else {
                printf("%6d", g->weight[i][j]);
            }
        }
        putchar('\n');
    }
}

static int dijkstra(const RoadNetwork *g, int start, int end, Path *path) {
    int dist[MAX_N + 1];
    int prev[MAX_N + 1];
    int visited[MAX_N + 1];
    int stack[MAX_N + 1];
    int i;
    int j;
    int u;
    int top;
    int minDist;

    for (i = 1; i <= g->vertexCount; i++) {
        dist[i] = INF;
        prev[i] = -1;
        visited[i] = 0;
    }
    dist[start] = 0;

    for (i = 1; i <= g->vertexCount; i++) {
        u = -1;
        minDist = INF;
        for (j = 1; j <= g->vertexCount; j++) {
            if (!visited[j] && dist[j] < minDist) {
                minDist = dist[j];
                u = j;
            }
        }

        if (u == -1) {
            break;
        }
        if (u == end) {
            break;
        }

        visited[u] = 1;
        for (j = 1; j <= g->vertexCount; j++) {
            if (!visited[j] && g->weight[u][j] != INF &&
                dist[u] + g->weight[u][j] < dist[j]) {
                dist[j] = dist[u] + g->weight[u][j];
                prev[j] = u;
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
    while (u != -1) {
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

static void printPath(const Path *path) {
    int i;

    if (path->length == 0 || path->distance == INF) {
        puts("两点之间不存在可达路径。");
        return;
    }

    printf("最短距离：%d\n", path->distance);
    printf("路径节点：");
    for (i = 0; i < path->length; i++) {
        printf("V%d", path->nodes[i]);
        if (i != path->length - 1) {
            printf(" -> ");
        }
    }
    putchar('\n');
}

static void queryShortestPath(const RoadNetwork *g) {
    int start;
    int end;
    Path path;

    if (g->vertexCount == 0) {
        puts("\n尚未生成路网，请先选择 1。");
        return;
    }

    puts("\n================= 两点最短路径 =================");
    start = readInt("请输入起点编号：", 1, g->vertexCount);
    end = readInt("请输入终点编号：", 1, g->vertexCount);

    if (start == end) {
        puts("起点和终点相同，最短距离为 0。");
        printf("路径节点：V%d\n", start);
        return;
    }

    if (dijkstra(g, start, end, &path)) {
        printPath(&path);
    } else {
        puts("两点之间不存在可达路径。");
    }
}

static void queryPathWithWaypoints(const RoadNetwork *g) {
    int start;
    int end;
    int waypointCount;
    int waypoints[MAX_N + 1];
    int sequence[MAX_N + 2];
    int fullPath[MAX_N * MAX_N + 1];
    int fullLength = 0;
    int totalDistance = 0;
    int i;
    int j;
    Path segment;

    if (g->vertexCount == 0) {
        puts("\n尚未生成路网，请先选择 1。");
        return;
    }

    puts("\n================= 有序途径点最短路径 =================");
    puts("说明：如果输入途径点 8、20、5，则程序会按 起点 -> 8 -> 20 -> 5 -> 终点 的顺序计算。");

    start = readInt("请输入起点编号：", 1, g->vertexCount);
    end = readInt("请输入终点编号：", 1, g->vertexCount);
    waypointCount = readInt("请输入途径点个数（1 个或多个）：", 1, g->vertexCount);

    for (i = 0; i < waypointCount; i++) {
        char prompt[80];
        sprintf(prompt, "请输入第 %d 个途径点编号：", i + 1);
        waypoints[i] = readInt(prompt, 1, g->vertexCount);
    }

    sequence[0] = start;
    for (i = 0; i < waypointCount; i++) {
        sequence[i + 1] = waypoints[i];
    }
    sequence[waypointCount + 1] = end;

    puts("\n分段计算结果：");
    for (i = 0; i < waypointCount + 1; i++) {
        if (sequence[i] == sequence[i + 1]) {
            printf("第 %d 段：V%d -> V%d，距离 0（同一节点）\n",
                   i + 1, sequence[i], sequence[i + 1]);
            if (fullLength == 0) {
                fullPath[fullLength++] = sequence[i];
            }
            continue;
        }

        if (!dijkstra(g, sequence[i], sequence[i + 1], &segment)) {
            printf("第 %d 段：V%d -> V%d 不可达，无法得到完整路线。\n",
                   i + 1, sequence[i], sequence[i + 1]);
            return;
        }

        printf("第 %d 段：V%d -> V%d，距离 %d，路径：",
               i + 1, sequence[i], sequence[i + 1], segment.distance);
        for (j = 0; j < segment.length; j++) {
            printf("V%d", segment.nodes[j]);
            if (j != segment.length - 1) {
                printf(" -> ");
            }
        }
        putchar('\n');

        totalDistance += segment.distance;
        for (j = 0; j < segment.length; j++) {
            if (fullLength > 0 && fullPath[fullLength - 1] == segment.nodes[j]) {
                continue;
            }
            fullPath[fullLength++] = segment.nodes[j];
        }
    }

    puts("\n完整有序途径最短路线：");
    printf("总距离：%d\n", totalDistance);
    printf("完整路径：");
    for (i = 0; i < fullLength; i++) {
        printf("V%d", fullPath[i]);
        if (i != fullLength - 1) {
            printf(" -> ");
        }
    }
    putchar('\n');
}

static void printAlgorithmDescription(void) {
    puts("\n================= 算法说明 =================");
    puts("1. 路网建模");
    puts("   将城市路口抽象为图的节点，将道路抽象为无向带权边。");
    puts("   本程序使用邻接矩阵 weight[i][j] 保存边权，INF 表示两点之间无直接道路。");
    puts("");
    puts("2. 随机生成策略");
    puts("   先用随机生成树连接所有节点，保证路网整体连通；");
    puts("   再继续加入若干条随机边，使路网更接近真实道路网络。");
    puts("");
    puts("3. 两点最短路径");
    puts("   使用 Dijkstra 算法，从起点开始不断选择当前距离最小的未访问节点，");
    puts("   并用它更新相邻节点的最短距离，最终通过 prev 数组还原完整路径。");
    puts("");
    puts("4. 有序途径点路径");
    puts("   若给定 起点 S、途径点 P1、P2、...、Pk、终点 T，");
    puts("   则依次计算 S->P1、P1->P2、...、Pk->T 的最短路径，");
    puts("   最后将各段路径拼接，并累加距离。");
    puts("");
    puts("5. 时间复杂度");
    puts("   邻接矩阵版 Dijkstra 的时间复杂度为 O(n^2)。");
    puts("   如果有 k 个途径点，需要执行 k+1 次 Dijkstra，总复杂度为 O((k+1)n^2)。");
}
