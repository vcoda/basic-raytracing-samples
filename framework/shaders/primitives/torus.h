// Based on implementation of stable torus intersection by Henrik Dick.
// https://www.shadertoy.com/view/3XdyRj

#include "../constants.h"
#define TORUS_CULL

// Solve the monic cubic z^3 + a1*z^2 + a2*z + a3 = 0.
// Return the largest real root (or the only real root).
float solveCubic(float a1, float a2, float a3)
{
    // Substitute z = v - an to obtain v^3 - 3*Q*v + 2*RR = 0:
    // an = a1/3
    // Q  = an^2 - a2/3
    // RR = an*(an^2 - a2/2) + a3/2
    float an = a1 * (1/3.);
    float an2 = an * an;
    float Q = fma(-1/3., a2, an2);
    float RR = fma(an, fma(-.5, a2, an2), .5 * a3);
    // d is the negative of the usual Cardano discriminant.
    float Q3 = Q * Q * Q;
    float d = fma(-RR, RR, Q3);
    if (d >= 0)
    {
        // Three real roots, counting multiplicities.
        // Substitute v = 2*sqrt(Q)*cos(theta), so that
        // cos(3*theta) = -RR/sqrt(Q^3).
        // Since theta is in [0, pi/3], this directly yields the largest
        // root without evaluating the other two cosines.
        // The triple-root case Q = RR = 0 is not handled separately.
        float theta = acos(-RR * inversesqrt(Q3)) * (1/3.);
        return fma(2 * sqrt(Q), cos(theta), -an);
    }
    // One real root: Cardano's formula.
    // Compute the larger-magnitude cube-root term to avoid subtracting
    // nearly equal numbers. The other term follows from their product Q.
    // v = -sign(RR)*(sQ + Q/sQ),
    // sQ = (sqrt(-d) + abs(RR))^(1/3).
    float S = sqrt(-d) + abs(RR);
    float sQ = pow(S, 1/3.);
    return fma(sQ + Q / sQ, sign(-RR), -an);
}

// Solve (t - p)^2 = h, where h is the reduced discriminant.
// Try the smaller root first; if it precedes tmin, try the larger one.
// Use tmax as the no-hit sentinel, so two results can be combined with min().
// The upper bound is checked once by the caller.
float nearestQuadraticRoot(float p, float h, float tmin, float tmax)
{
    if (h >= 0)
    {
        h = sqrt(h);
        float t = p - h;
        if (t < tmin)
            t = p + h;
        if (t >= tmin)
            return t;
    }
    return tmax;
}

// Intersect a ray P(t) = ro + t*rd with a torus centered at the origin.
// The symmetry axis is Y; the major circle lies in the XZ plane.
// tor.x = major radius R, tor.y = minor radius r (ring torus: R > r > 0).
// rd must be normalized; tmin and tmax must use the same parameterization.
// Return the nearest root in [tmin, tmax), with 0 <= tmin < tmax.
// t is only valid when the function returns true.
bool torusIntersection(vec3 ro, vec3 rd, float tmin, float tmax, vec2 tor,
    out float t)
{
    float x = dot(ro, ro);
    float p = dot(ro, rd);
    // The torus lies inside a sphere of radius R+r.
    // Sphere equation: t^2 + 2*p*t + x - (R+r)^2 = 0.
    // Reject if its reduced discriminant is negative, or if the origin
    // is outside the sphere and the ray points away from its center.
#ifdef TORUS_CULL
    {
        float r = tor.x + tor.y;
        float h = fma(r, r, -x);
        if (fma(p, p, h) < 0 || ((p > 0) && (h < 0)))
            return false;
    }
#endif
    // Implicit torus equation:
    // (dot(P,P) + R^2 - r^2)^2 = 4*R^2*(P.x^2 + P.z^2).
    // Substitute P = ro + t*rd, with dot(rd,rd) = 1, to find the quartic
    // directly in the form (t^2 + 2*p*t + q)^2 = 4*(a*t^2 + 2*b*t + c):
    // q = dot(ro,ro) + R^2 - r^2
    // a = R^2*(1 - rd.y^2)
    // b = R^2*(p - rd.y*ro.y)
    // c = R^2*(dot(ro,ro) - ro.y^2).
    float Ra2 = tor.x * tor.x;
    float ra2 = tor.y * tor.y;
    float q = x + Ra2 - ra2;
    float a = Ra2 * fma(-rd.y, rd.y, 1.);
    float c = Ra2 * fma(-ro.y, ro.y, x);
    // k = a*p - b = R^2*rd.y*(ro.y - p*rd.y).
    // Eliminate b algebraically instead of computing it separately.
    float k = (Ra2 * rd.y) * fma(-p, rd.y, ro.y);
    // Shift the ray parameter by u = t + p to remove the cubic term:
    // (u^2 + c2)^2 + 8*k*u - 4*c1 = 0,
    // where c1 = c + a*(a-q) + 2*p*k and c2 = q - 2*a - p^2.
    //
    // Introduce n and complete the square:
    // (u^2 + c2 + 2*n)^2
    //     = 4*(n*u^2 - 2*k*u + c1 + n*c2 + n^2).
    // Require the right-hand quadratic to be a perfect square:
    // k^2 = n*(c1 + n*c2 + n^2).
    //
    // This gives the resolvent cubic:
    // n^3 + c2*n^2 + c1*n + c0 = 0, where c0 = -k^2.
    // A suitable positive root n allows us to write the right side as
    // 4*(Q*u - C)^2, with Q = sqrt(n), C = k/Q.
    float c0 = -k * k;
    float c1 = fma(2 * p, k, fma(a, a - q, c));
    float c2 = fma(-p, p, fma(-2., a, q));
    float n, Q, C;
    // Select the general or near-zero-k solution.
    // Equivalent to abs(c0/c1) > 1e-7 for nonzero c1, without division.
    // The threshold is inherited from the original solver.
    if (-c0 > 1e-7 * abs(c1))
    {
        n = solveCubic(c2, c1, c0);
        // One Newton refinement improves the accuracy of the cubic root.
        // F(n)  = c0 + n*(c1 + n*(c2 + n))
        // F'(n) = c1 + n*(2*c2 + 3*n)
        // Reuse s = c2 + n, so 2*c2 + 3*n = 2*s + n.
        float s = c2 + n;
        n -= fma(n, fma(n, s, c1), c0) /
             fma(n, fma(2., s, n), c1);
        if (n < 0)
            return false;
        Q = sqrt(n);
        C = k / Q;
    }
    else
    {
        // Near k = 0, the small root approaches n = 0 and the general
        // formula may lose precision or make k/sqrt(n) ill-conditioned.
        // Neglect n^2 and n^3 in the resolvent:
        // c1*n + c0 ~= 0, hence n ~= k^2/c1.
        // Choose the signed Q = k/sqrt(c1) and C = sqrt(c1).
        // Q*C = k and Q^2 = n; this avoids a second division.
        // For k = 0 and c1 < 0 there are no real roots.
        // The degenerate case k = c1 = 0 may have tangent roots;
        // it is deliberately not handled by the current implementation.
        if (c1 <= 0)
            return false;
        C = sqrt(c1);
        Q = k / C;
        n = Q * Q;
    }
    // The completed square now factors into two monic quadratics:
    // (u^2 - 2*Q*u + c2 + 2*n + 2*C) *
    // (u^2 + 2*Q*u + c2 + 2*n - 2*C) = 0.
    //
    // Since Q^2 = n, their reduced discriminants simplify to
    // h0 = -c2 - n - 2*C and h1 = -c2 - n + 2*C.
    // Undo u = t + p to obtain the four possible ray parameters:
    // t =  Q - p +/- sqrt(h0)
    // t = -Q - p +/- sqrt(h1).
    // No reconstruction of the original quadratic coefficients is needed.
    float h = -c2 - n;
    C *= 2;
    float t0 = nearestQuadraticRoot(Q - p, h - C, tmin, tmax);
    float t1 = nearestQuadraticRoot(-Q - p, h + C, tmin, tmax);
    // tmax doubles as the miss sentinel and the exclusive upper bound.
    t = min(t0, t1);
    return t < tmax;
}

vec3 torusNormal(vec3 p, float majorRadius)
{
    return p - vec3(p.x, 0, p.z) * (majorRadius / length(p.xz));
}

vec2 torusTexCoord(vec3 p, float majorRadius)
{
    bool pole = dot(p.xz, p.xz) < 1e-6;
    float u = pole ? .5 : atan(p.z, p.x) * InvTwoPi + .5;
    float v = atan(p.y, length(p.xz) - majorRadius) * InvTwoPi + .5;
    return vec2(u, v);
}
