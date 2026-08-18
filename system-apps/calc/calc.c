/* Aura OS — aura-calc: expression evaluator. GPL-3.0-or-later. */
#include "calc.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    double v;
    char op;
    int is_op;
} Tok;

static int tokens(const char *s, Tok **out, char *err, int errsz)
{
    Tok *t = NULL;
    int n = 0, cap = 0;
    int expect_num = 1;

#define PUSH_NUM(val) do { \
    if (n == cap) { cap = cap ? cap * 2 : 16; \
        t = realloc(t, (size_t)cap * sizeof(Tok)); if (!t) return -1; } \
    t[n].is_op = 0; t[n].v = (val); n++; } while (0)
#define PUSH_OP(c) do { \
    if (n == cap) { cap = cap ? cap * 2 : 16; \
        t = realloc(t, (size_t)cap * sizeof(Tok)); if (!t) return -1; } \
    t[n].is_op = 1; t[n].op = (c); n++; } while (0)

    while (*s) {
        if (isspace((unsigned char)*s)) {
            s++;
            continue;
        }
        if (isdigit((unsigned char)*s) || *s == '.') {
            char *end;
            double v = strtod(s, &end);
            if (end == s) {
                snprintf(err, errsz, "expected a number near '%c'", *s);
                free(t);
                return -1;
            }
            PUSH_NUM(v);
            s = end;
            expect_num = 0;
            continue;
        }
        switch (*s) {
        case '+':
        case '-':
            if (expect_num && *s == '-') {
                /* unary minus: applied directly to the next operand */
                PUSH_OP('u');
            } else {
                PUSH_OP(*s);
                expect_num = 1;
            }
            break;
        case '*':
        case '/':
        case '%':
        case '^':
            PUSH_OP(*s);
            expect_num = 1;
            break;
        case '(':
            PUSH_OP('(');
            expect_num = 1;
            break;
        case ')':
            PUSH_OP(')');
            expect_num = 0;
            break;
        default:
            snprintf(err, errsz, "unsupported character '%c'", *s);
            free(t);
            return -1;
        }
        s++;
    }
#undef PUSH_NUM
#undef PUSH_OP
    *out = t;
    return n;
}

static int prec(char op)
{
    switch (op) {
    case 'u': return 5;
    case '^': return 4;
    case '*':
    case '/':
    case '%': return 3;
    case '+':
    case '-': return 2;
    default: return 0;
    }
}

int calc_eval(const char *expr, double *result, char *err, int errsz)
{
    Tok *tok = NULL;
    int n = tokens(expr, &tok, err, errsz);
    double *out = NULL, *ops = NULL;
    int on = 0, opn = 0;
    int i;

    if (n < 0)
        return -1;

    out = malloc((size_t)n * sizeof(double));
    ops = malloc((size_t)n * sizeof(double));
    if (!out || !ops) {
        free(tok);
        free(out);
        free(ops);
        snprintf(err, errsz, "out of memory");
        return -1;
    }

    for (i = 0; i < n; i++) {
        if (!tok[i].is_op) {
            out[on++] = tok[i].v;
            continue;
        }
        char op = tok[i].op;
        if (op == '(') {
            ops[opn++] = '(';
            continue;
        }
        if (op == ')') {
            while (opn > 0 && ops[opn - 1] != '(') {
                char o = (char)ops[--opn];
                if (o == 'u') {
                    if (on < 1) {
                        snprintf(err, errsz, "invalid expression");
                        goto fail;
                    }
                    out[on - 1] = -out[on - 1];
                } else {
                    double b, a;
                    if (on < 2) {
                        snprintf(err, errsz, "invalid expression");
                        goto fail;
                    }
                    b = out[--on];
                    a = out[--on];
                    if (o == '/' && b == 0.0) {
                        snprintf(err, errsz, "division by zero");
                        goto fail;
                    }
                    if (o == '%' && b == 0.0) {
                        snprintf(err, errsz, "modulo by zero");
                        goto fail;
                    }
                    out[on++] = o == '+' ? a + b : o == '-' ? a - b :
                                o == '*' ? a * b : o == '/' ? a / b :
                                o == '%' ? fmod(a, b) : pow(a, b);
                }
            }
            if (opn == 0) {
                snprintf(err, errsz, "mismatched parentheses");
                goto fail;
            }
            opn--;
            continue;
        }
        while (opn > 0 && ops[opn - 1] != '(' &&
               prec((char)ops[opn - 1]) >= prec(op)) {
            char o = (char)ops[--opn];
            if (o == 'u') {
                if (on < 1) {
                    snprintf(err, errsz, "invalid expression");
                    goto fail;
                }
                out[on - 1] = -out[on - 1];
            } else {
                double b, a;
                if (on < 2) {
                    snprintf(err, errsz, "invalid expression");
                    goto fail;
                }
                b = out[--on];
                a = out[--on];
                if ((o == '/' || o == '%') && b == 0.0) {
                    snprintf(err, errsz, "division by zero");
                    goto fail;
                }
                out[on++] = o == '+' ? a + b : o == '-' ? a - b :
                            o == '*' ? a * b : o == '/' ? a / b :
                            o == '%' ? fmod(a, b) : pow(a, b);
            }
        }
        ops[opn++] = op;
    }
    while (opn > 0) {
        char o = (char)ops[--opn];
        if (o == '(') {
            snprintf(err, errsz, "mismatched parentheses");
            goto fail;
        }
        if (o == 'u') {
            if (on < 1) {
                snprintf(err, errsz, "invalid expression");
                goto fail;
            }
            out[on - 1] = -out[on - 1];
        } else {
            double b, a;
            if (on < 2) {
                snprintf(err, errsz, "invalid expression");
                goto fail;
            }
            b = out[--on];
            a = out[--on];
            if ((o == '/' || o == '%') && b == 0.0) {
                snprintf(err, errsz, "division by zero");
                goto fail;
            }
            out[on++] = o == '+' ? a + b : o == '-' ? a - b :
                        o == '*' ? a * b : o == '/' ? a / b :
                        o == '%' ? fmod(a, b) : pow(a, b);
        }
    }
    if (on != 1) {
        snprintf(err, errsz, "invalid expression");
        goto fail;
    }
    *result = out[0];
    free(tok);
    free(out);
    free(ops);
    return 0;
fail:
    free(tok);
    free(out);
    free(ops);
    return -1;
}
