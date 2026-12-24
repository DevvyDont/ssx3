#ifndef BX_CFMGRAPH_H
#define BX_CFMGRAPH_H

#include "bx/math3d.h"

/** The height at x of the line through a and b. */
inline float cfmGraphLine(const t2Vector& a, const t2Vector& b, float x)
{
    float y = a.y;
    x -= a.x;
    return y + (b.y - y) * x / (b.x - a.x);
}

/** A tuning curve: straight lines through four points (x rising), flat before the first and after the last. */
inline float cfmGraphEval(const t2Vector* graph, float x)
{
    if (graph[1].x < x) {
        if (graph[2].x < x) {
            if (graph[3].x < x)
                return graph[3].y;
            return cfmGraphLine(graph[2], graph[3], x);
        }
        return cfmGraphLine(graph[1], graph[2], x);
    }
    if (x < graph[0].x)
        return graph[0].y;
    return cfmGraphLine(graph[0], graph[1], x);
}

#endif /* BX_CFMGRAPH_H */
