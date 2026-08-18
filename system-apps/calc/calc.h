/* Aura OS — aura-calc: expression evaluator (Spotlight quick math).
 * GPL-3.0-or-later. Shunting-yard + RPN evaluation. */
#ifndef AURA_CALC_H
#define AURA_CALC_H

/* Evaluates expr; returns 0 and fills *result on success, or -1 and a
 * friendly message in err. Supports + - * / % ^ ( ), unary minus, floats. */
int calc_eval(const char *expr, double *result, char *err, int errsz);

#endif
