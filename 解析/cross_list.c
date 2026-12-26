#include <stdio.h>
#include <stdlib.h>

typedef int ElemType;

typedef struct OLNode {
    int i;
    int j;
    ElemType e;
    struct OLNode *down;
    struct OLNode *right;
} OLNode, *OLink;

typedef struct {
    OLink *rhead;
    OLink *chead;
    int mu;
    int nu;
    int tu;
} CrossList;

typedef struct {
    int i;
    int j;
    ElemType e;
} Triple;

static OLink CreateNode(int i, int j, ElemType e)
{
    OLink p = (OLink)malloc(sizeof(OLNode));
    if (p == NULL) {
        fprintf(stderr, "malloc failed\n");
        exit(EXIT_FAILURE);
    }

    p->i = i;
    p->j = j;
    p->e = e;
    p->down = NULL;
    p->right = NULL;
    return p;
}

static void InitCrossList(CrossList *M, int mu, int nu)
{
    int k;

    M->mu = mu;
    M->nu = nu;
    M->tu = 0;

    M->rhead = (OLink *)malloc((mu + 1) * sizeof(OLink));
    M->chead = (OLink *)malloc((nu + 1) * sizeof(OLink));
    if (M->rhead == NULL || M->chead == NULL) {
        fprintf(stderr, "malloc failed\n");
        exit(EXIT_FAILURE);
    }

    for (k = 1; k <= mu; ++k) {
        M->rhead[k] = NULL;
    }
    for (k = 1; k <= nu; ++k) {
        M->chead[k] = NULL;
    }
}

/*
 * Insert one nonzero node into both:
 * 1. the row list ordered by column index
 * 2. the column list ordered by row index
 */
static void InsertCrossNode(CrossList *M, int i, int j, ElemType e)
{
    OLink p;
    OLink prev;
    OLink cur;

    if (i < 1 || i > M->mu || j < 1 || j > M->nu) {
        fprintf(stderr, "invalid position (%d, %d)\n", i, j);
        exit(EXIT_FAILURE);
    }

    p = CreateNode(i, j, e);

    /* Insert into row i: keep nodes ordered by column j. */
    prev = NULL;
    cur = M->rhead[i];
    while (cur != NULL && cur->j < j) {
        prev = cur;
        cur = cur->right;
    }
    p->right = cur;
    if (prev == NULL) {
        M->rhead[i] = p;
    } else {
        prev->right = p;
    }

    /* Insert into column j: keep nodes ordered by row i. */
    prev = NULL;
    cur = M->chead[j];
    while (cur != NULL && cur->i < i) {
        prev = cur;
        cur = cur->down;
    }
    p->down = cur;
    if (prev == NULL) {
        M->chead[j] = p;
    } else {
        prev->down = p;
    }

    M->tu++;
}

static void CreateCrossList(CrossList *M, int mu, int nu, const Triple data[], int tu)
{
    int k;

    InitCrossList(M, mu, nu);
    for (k = 0; k < tu; ++k) {
        InsertCrossNode(M, data[k].i, data[k].j, data[k].e);
    }
}

static void PrintByRows(const CrossList *M)
{
    int i;
    OLink p;

    printf("Row lists:\n");
    for (i = 1; i <= M->mu; ++i) {
        printf("row %d: ", i);
        p = M->rhead[i];
        if (p == NULL) {
            printf("NULL");
        }
        while (p != NULL) {
            printf("(%d,%d,%d)", p->i, p->j, p->e);
            p = p->right;
            if (p != NULL) {
                printf(" -> ");
            }
        }
        printf("\n");
    }
}

static void PrintByCols(const CrossList *M)
{
    int j;
    OLink p;

    printf("Column lists:\n");
    for (j = 1; j <= M->nu; ++j) {
        printf("col %d: ", j);
        p = M->chead[j];
        if (p == NULL) {
            printf("NULL");
        }
        while (p != NULL) {
            printf("(%d,%d,%d)", p->i, p->j, p->e);
            p = p->down;
            if (p != NULL) {
                printf(" -> ");
            }
        }
        printf("\n");
    }
}

static void PrintDenseMatrix(const CrossList *M)
{
    int i;
    int j;
    OLink p;

    printf("Dense matrix:\n");
    for (i = 1; i <= M->mu; ++i) {
        p = M->rhead[i];
        for (j = 1; j <= M->nu; ++j) {
            if (p != NULL && p->j == j) {
                printf("%4d", p->e);
                p = p->right;
            } else {
                printf("%4d", 0);
            }
        }
        printf("\n");
    }
}

static void DestroyCrossList(CrossList *M)
{
    int i;
    OLink p;
    OLink next;

    for (i = 1; i <= M->mu; ++i) {
        p = M->rhead[i];
        while (p != NULL) {
            next = p->right;
            free(p);
            p = next;
        }
    }

    free(M->rhead);
    free(M->chead);
    M->rhead = NULL;
    M->chead = NULL;
    M->mu = 0;
    M->nu = 0;
    M->tu = 0;
}

int main(void)
{
    CrossList M;
    Triple data[] = {
        {1, 1, 3},
        {2, 2, 5},
        {2, 3, 4},
        {4, 1, 8},
        {2, 1, 7}
    };
    int tu = (int)(sizeof(data) / sizeof(data[0]));

    CreateCrossList(&M, 4, 3, data, tu);

    printf("mu=%d, nu=%d, tu=%d\n\n", M.mu, M.nu, M.tu);
    PrintByRows(&M);
    printf("\n");
    PrintByCols(&M);
    printf("\n");
    PrintDenseMatrix(&M);

    DestroyCrossList(&M);
    return 0;
}
