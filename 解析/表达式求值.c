#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>

#define MAXSIZE 100

typedef struct {
    double data[MAXSIZE];
    int top;
} NumStack;

typedef struct {
    char data[MAXSIZE];
    int top;
} OpStack;

static void initNumStack(NumStack *s)
{
    s->top = -1;
}

static void initOpStack(OpStack *s)
{
    s->top = -1;
}

static int pushNum(NumStack *s, double x)
{
    if (s->top >= MAXSIZE - 1) {
        return 0;
    }
    s->data[++s->top] = x;
    return 1;
}

static int pushOp(OpStack *s, char op)
{
    if (s->top >= MAXSIZE - 1) {
        return 0;
    }
    s->data[++s->top] = op;
    return 1;
}

static int popNum(NumStack *s, double *x)
{
    if (s->top < 0) {
        return 0;
    }
    *x = s->data[s->top--];
    return 1;
}

static int popOp(OpStack *s, char *op)
{
    if (s->top < 0) {
        return 0;
    }
    *op = s->data[s->top--];
    return 1;
}

static char getTopOp(OpStack *s)
{
    if (s->top < 0) {
        return '\0';
    }
    return s->data[s->top];
}

static int isOperator(char c)
{
    return c == '+' || c == '-' || c == '*' || c == '/' ||
           c == '(' || c == ')' || c == '#';
}

static char precede(char stackTop, char current)
{
    switch (stackTop) {
    case '+':
    case '-':
        if (current == '*' || current == '/' || current == '(') {
            return '<';
        }
        return '>';
    case '*':
    case '/':
        if (current == '(') {
            return '<';
        }
        return '>';
    case '(':
        if (current == ')') {
            return '=';
        }
        return '<';
    case ')':
        return '>';
    case '#':
        if (current == '#') {
            return '=';
        }
        return '<';
    default:
        return '?';
    }
}

static int calculate(double a, char op, double b, double *result)
{
    switch (op) {
    case '+':
        *result = a + b;
        return 1;
    case '-':
        *result = a - b;
        return 1;
    case '*':
        *result = a * b;
        return 1;
    case '/':
        if (b == 0) {
            return 0;
        }
        *result = a / b;
        return 1;
    default:
        return 0;
    }
}

static int evaluateExpression(const char *expr, double *answer)
{
    NumStack opnd;
    OpStack optr;
    int i = 0;

    initNumStack(&opnd);
    initOpStack(&optr);
    pushOp(&optr, '#');

    while (expr[i] != '\0') {
        if (isspace((unsigned char)expr[i])) {
            ++i;
            continue;
        }

        if (isdigit((unsigned char)expr[i]) || expr[i] == '.') {
            char *end;
            double x = strtod(expr + i, &end);
            pushNum(&opnd, x);
            i = (int)(end - expr);
            continue;
        }

        if (!isOperator(expr[i])) {
            return 0;
        }

        for (;;) {
            char relation = precede(getTopOp(&optr), expr[i]);

            if (relation == '<') {
                pushOp(&optr, expr[i]);
                ++i;
                break;
            } else if (relation == '=') {
                char discarded;
                popOp(&optr, &discarded);
                ++i;
                break;
            } else if (relation == '>') {
                double a, b, result;
                char op;

                if (!popOp(&optr, &op) || !popNum(&opnd, &b) || !popNum(&opnd, &a)) {
                    return 0;
                }
                if (!calculate(a, op, b, &result)) {
                    return 0;
                }
                pushNum(&opnd, result);
            } else {
                return 0;
            }
        }
    }

    return opnd.top == 0 && optr.top == -1 && popNum(&opnd, answer);
}

int main(void)
{
    char expr[MAXSIZE];
    double answer;

    printf("Input expression ending with #, for example: 2+4-3*6#\n");
    if (!fgets(expr, sizeof(expr), stdin)) {
        return 1;
    }

    if (evaluateExpression(expr, &answer)) {
        printf("Result = %.10g\n", answer);
    } else {
        printf("Invalid expression or calculation error.\n");
    }

    return 0;
}
