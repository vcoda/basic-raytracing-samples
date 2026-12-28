#ifndef normal_jacobian_h
#define normal_jacobian_h

mat3 diagonal(vec3 d)
{
    return mat3(
        d.x, 0, 0,
        0, d.y, 0,
        0, 0, d.z);
}

// Object-space Jacobians: dN = J * dP, N is a unit outward normal.
// For a normalized vector field N = q / length(q):
// J = (I - N*N^T) * dq/dP / length(q).
mat3 normalProjection(vec3 n)
{
    return mat3(1) - outerProduct(n, n);
}

// J = dN/dP = 0
mat3 boxNormalJacobian()
{
    return mat3(0);
}

// Derivative of a radial unit vector in the XZ plane.
// t is the unit azimuthal tangent; rho is the distance to the Y axis.
mat3 radialNormalJacobian(vec3 p)
{
    float rho = length(p.xz);
    vec3 t = vec3(-p.z, 0, p.x) / rho;
    return outerProduct(t, t) / rho;
}

// On a straight cone side N = a*e_r + b*e_y, a and b are constant.
// Only the azimuthal direction contributes to its normal derivative.
mat3 cappedConeNormalJacobian(vec3 p, vec3 n)
{
    float a2 = dot(n.xz, n.xz);
    bool cap = a2 < 1e-6;
    if (cap)
        return mat3(0);
    return sqrt(a2) * radialNormalJacobian(p);
}

mat3 cappedCylinderNormalJacobian(vec3 p, vec3 n)
{
    bool cap = dot(n.xz, n.xz) < 1e-6;
    if (cap)
        return mat3(0);
    return radialNormalJacobian(p);
}

mat3 sphereNormalJacobian(vec3, vec3);

mat3 capsuleNormalJacobian(vec3 p, vec3 n, float hh)
{
    if (p.y < -hh)
        return sphereNormalJacobian(p + vec3(0, hh, 0), n);
    if (p.y > hh)
        return sphereNormalJacobian(p - vec3(0, hh, 0), n);
    return radialNormalJacobian(p);
}

// A rounded box is the offset surface of [-core, core]^3.
// q = p - clamp(p, -core, core); each active axis contributes to dq/dP.
// This covers faces, cylindrical edges and spherical corners.
mat3 roundedBoxNormalJacobian(vec3 p, vec3 n, float core)
{
    vec3 q = p - clamp(p, -core, core);
    bvec3 outside = greaterThan(abs(p), vec3(core));
    vec3 mask = mix(vec3(0), vec3(1), outside);
    return normalProjection(n) * diagonal(mask) / length(q);
}

// Two spheres and the common tangent cone between them.
// The join circles have N.y = (ra - rb) / (pb.y - pa.y).
mat3 roundedConeNormalJacobian(vec3 p, vec3 n,
    vec3 pa, vec3 pb, float ra, float rb)
{
    float s = (ra - rb) / (pb.y - pa.y);
    if (p.y < pa.y + ra * s)
        return sphereNormalJacobian(p - pa, n);
    if (p.y > pb.y + rb * s)
        return sphereNormalJacobian(p - pb, n);
    return length(n.xz) * radialNormalJacobian(p);
}

mat3 sphereNormalJacobian(vec3 p, vec3 n)
{
    return normalProjection(n) / length(p);
}

// F = x^4 + y^4 + z^4 - 1. The factor 4 in grad(F) cancels.
mat3 sphere4NormalJacobian(vec3 p, vec3 n)
{
    vec3 p2 = p * p;
    return normalProjection(n) * diagonal(3 * p2) / length(p2 * p);
}

// Y-axis torus: q = p - R*e, where e is the radial unit vector.
mat3 torusNormalJacobian(vec3 p, vec3 n, float R)
{
    float rho = length(p.xz);
    vec3 e = vec3(p.x, 0, p.z) / rho;
    vec3 q = p - R * e;
    mat3 dq = mat3(1) - R * radialNormalJacobian(p);
    return normalProjection(n) * dq / length(q);
}

// Jworld = (J - N * (N^T * J)) / |n|
mat3 localToWorldNormalJacobian(mat3 objectJ, vec3 N, vec3 n)
{
    mat3 J = mat3(gl_WorldToObject3x4EXT) * objectJ * mat3(gl_WorldToObjectEXT);
    mat3 worldJ = (J - outerProduct(N, N * J)) / length(n);
    return worldJ;
}

#endif // normal_jacobian_h
