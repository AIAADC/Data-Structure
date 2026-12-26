#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define MAXSIZE 100

typedef struct {
    float coef;
    int expn;
} ElemType;

typedef struct {
    ElemType term[MAXSIZE];
    int termNum;
} Poly, *PolyPtr;

int Compare(int a, int b) {
    if (a < b) return -1;
    else if (a > b) return 1;
    else return 0;
}

Poly AddPoly(Poly pa, Poly pb) {
    Poly pc;
    pc.termNum = 0;
    int i = 0, j = 0, k = 0;
    float c;

    while (i < pa.termNum && j < pb.termNum) {
        switch (Compare(pa.term[i].expn, pb.term[j].expn)) {
            case -1:
                pc.term[k++] = pa.term[i++];
                break;
            case 1:
                pc.term[k++] = pb.term[j++];
                break;
            case 0:
                c = pa.term[i].coef + pb.term[j].coef;
                if (c != 0) {
                    pc.term[k].expn = pa.term[i].expn;
                    pc.term[k++].coef = c;
                }
                i++;
                j++;
                break;
        }
    }

    while (i < pa.termNum) {
        pc.term[k++] = pa.term[i++];
    }

    while (j < pb.termNum) {
        pc.term[k++] = pb.term[j++];
    }

    pc.termNum = k;
    return pc;
}

void PrintPoly(Poly p) {
    for (int i = 0; i < p.termNum; i++) {
        if (i > 0 && p.term[i].coef > 0)
            printf(" + ");
        printf("%.2fx^%d", p.term[i].coef, p.term[i].expn);
    }
    printf("\n");
}

int main() {
    Poly pa, pb, pc;

    pa.termNum = 3;
    pa.term[0].coef = 5; pa.term[0].expn = 4;
    pa.term[1].coef = 3; pa.term[1].expn = 2;
    pa.term[2].coef = 1; pa.term[2].expn = 0;

    pb.termNum = 3;
    pb.term[0].coef = 2; pb.term[0].expn = 3;
    pb.term[1].coef = -3; pb.term[1].expn = 2;
    pb.term[2].coef = 4; pb.term[2].expn = 1;

    printf("多项式 A: ");
    PrintPoly(pa);

    printf("多项式 B: ");
    PrintPoly(pb);

    pc = AddPoly(pa, pb);
    printf("A + B = ");
    PrintPoly(pc);

    return 0;
}