#include "ConicFitter.h"
#include "LinearAlgebra.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace fitting {

geom::Circle ConicFitter::fitBestCircle(const std::vector<geom::Vec2>& points) {
    geom::Circle result;
    const size_t count = points.size();
    if (count < 3) {
        return result;
    }

    geom::Vec2 centroid{0.0, 0.0};
    for (const auto& pt : points) {
        centroid = centroid + pt;
    }
    centroid = centroid * (1.0 / static_cast<double>(count));

    double Suu = 0.0, Suv = 0.0, Svv = 0.0;
    double Suuu = 0.0, Svvv = 0.0, Suvv = 0.0, Svuu = 0.0;

    for (const auto& pt : points) {
        const double u = pt.x - centroid.x;
        const double v = pt.y - centroid.y;
        const double u2 = u * u;
        const double v2 = v * v;

        Suu += u2;
        Svv += v2;
        Suv += u * v;
        Suuu += u2 * u;
        Svvv += v2 * v;
        Suvv += u * v2;
        Svuu += v * u2;
    }

    const double det = Suu * Svv - Suv * Suv;
    if (std::abs(det) < geom::kEpsilon) {
        return result;
    }

    const double rhs1 = 0.5 * (Suuu + Suvv);
    const double rhs2 = 0.5 * (Svvv + Svuu);

    double cx = centroid.x + (rhs1 * Svv - rhs2 * Suv) / det;
    double cy = centroid.y + (Suu * rhs2 - Suv * rhs1) / det;

    double radius = 0.0;
    for (const auto& pt : points) {
        radius += (pt - geom::Vec2{cx, cy}).length();
    }
    radius /= static_cast<double>(count);

    double damping = 1e-3;
    for (int iter = 0; iter < kMaxLmIterations; ++iter) {
        std::array<std::array<double, 3>, 3> JtJ{};
        std::array<double, 3> Jtr{};

        for (const auto& pt : points) {
            const double dx = pt.x - cx;
            const double dy = pt.y - cy;
            const double dist = std::max(1e-9, std::sqrt(dx * dx + dy * dy));
            const double residual = dist - radius;

            const double j0 = -dx / dist;
            const double j1 = -dy / dist;
            const double j2 = -1.0;

            JtJ[0][0] += j0 * j0; JtJ[0][1] += j0 * j1; JtJ[0][2] += j0 * j2;
            JtJ[1][0] += j1 * j0; JtJ[1][1] += j1 * j1; JtJ[1][2] += j1 * j2;
            JtJ[2][0] += j2 * j0; JtJ[2][1] += j2 * j1; JtJ[2][2] += j2 * j2;

            Jtr[0] -= j0 * residual;
            Jtr[1] -= j1 * residual;
            Jtr[2] -= j2 * residual;
        }

        for (int k = 0; k < 3; ++k) {
            JtJ[k][k] += damping;
        }

        std::array<double, 3> step{};
        if (!linalg::solve3x3(JtJ, Jtr, step)) {
            break;
        }

        cx += step[0];
        cy += step[1];
        radius = std::max(1e-4, radius + step[2]);

        const double stepNorm = std::sqrt(step[0] * step[0] + step[1] * step[1] + step[2] * step[2]);
        if (stepNorm < kLmConvergenceTol) {
            break;
        }
    }

    result.center = {cx, cy};
    result.radius = radius;
    result.isValid = true;
    return result;
}

geom::Ellipse ConicFitter::fitBestEllipse(const std::vector<geom::Vec2>& points) {
    geom::Ellipse result;
    const size_t count = points.size();
    if (count < 5) {
        return result;
    }

    geom::Vec2 mean{0.0, 0.0};
    for (const auto& pt : points) {
        mean = mean + pt;
    }
    mean = mean * (1.0 / static_cast<double>(count));

    double maxRadius = 0.0;
    for (const auto& pt : points) {
        maxRadius = std::max(maxRadius, (pt - mean).length());
    }
    if (maxRadius < 1e-9) {
        return result;
    }

    double S1[3][3]{};
    double S2[3][3]{};
    double S3[3][3]{};

    for (const auto& pt : points) {
        const double x = (pt.x - mean.x) / maxRadius;
        const double y = (pt.y - mean.y) / maxRadius;
        const double quadTerms[3] = {x * x, x * y, y * y};
        const double linTerms[3] = {x, y, 1.0};

        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                S1[r][c] += quadTerms[r] * quadTerms[c];
                S2[r][c] += quadTerms[r] * linTerms[c];
                S3[r][c] += linTerms[r] * linTerms[c];
            }
        }
    }

    std::array<std::array<double, 3>, 3> S3Mat{};
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            S3Mat[r][c] = S3[r][c];
        }
    }

    double T[3][3]{};
    for (int col = 0; col < 3; ++col) {
        const std::array<double, 3> rhs = {-S2[col][0], -S2[col][1], -S2[col][2]};
        std::array<double, 3> sol{};
        if (!linalg::solve3x3(S3Mat, rhs, sol)) {
            return result;
        }
        for (int row = 0; row < 3; ++row) {
            T[row][col] = sol[row];
        }
    }

    double Q[3][3]{};
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            double accum = 0.0;
            for (int k = 0; k < 3; ++k) {
                accum += S2[r][k] * T[k][c];
            }
            Q[r][c] = S1[r][c] + accum;
        }
    }

    double M[3][3]{};
    for (int c = 0; c < 3; ++c) {
        M[0][c] = 0.5 * Q[2][c];
        M[1][c] = -Q[1][c];
        M[2][c] = 0.5 * Q[0][c];
    }

    const double trace = M[0][0] + M[1][1] + M[2][2];
    const double minor01 = M[0][0] * M[1][1] - M[0][1] * M[1][0];
    const double minor02 = M[0][0] * M[2][2] - M[0][2] * M[2][0];
    const double minor12 = M[1][1] * M[2][2] - M[1][2] * M[2][1];

    const double c2 = -trace;
    const double c1 = minor01 + minor02 + minor12;
    const double c0 = -(M[0][0] * minor12
                        - M[0][1] * (M[1][0] * M[2][2] - M[1][2] * M[2][0])
                        + M[0][2] * (M[1][0] * M[2][1] - M[1][1] * M[2][0]));

    const double p = c1 - (c2 * c2) / 3.0;
    const double q = (2.0 * c2 * c2 * c2 - 9.0 * c2 * c1 + 27.0 * c0) / 27.0;
    const double discriminant = 0.25 * q * q + (p * p * p) / 27.0;

    double eigenvalues[3]{};
    int rootCount = 0;
    if (discriminant <= 0.0) {
        const double r = std::sqrt(std::max(0.0, -(p * p * p) / 27.0));
        const double ratio = std::max(-1.0, std::min(1.0, -0.5 * q / std::max(1e-15, r)));
        const double phi = std::acos(ratio);
        const double mag = 2.0 * std::cbrt(r);
        for (int k = 0; k < 3; ++k) {
            eigenvalues[rootCount++] = mag * std::cos((phi + 2.0 * geom::kPi * k) / 3.0) - c2 / 3.0;
        }
    } else {
        const double s1 = std::cbrt(-0.5 * q + std::sqrt(discriminant));
        const double s2 = std::cbrt(-0.5 * q - std::sqrt(discriminant));
        eigenvalues[rootCount++] = s1 + s2 - c2 / 3.0;
    }

    double a1[3]{};
    bool foundEllipse = false;
    for (int k = 0; k < rootCount; ++k) {
        const double lambda = eigenvalues[k];
        const double row0[3] = {M[0][0] - lambda, M[0][1], M[0][2]};
        const double row1[3] = {M[1][0], M[1][1] - lambda, M[1][2]};
        const double row2[3] = {M[2][0], M[2][1], M[2][2] - lambda};

        double vec[3] = {
            row0[1] * row1[2] - row0[2] * row1[1],
            row0[2] * row1[0] - row0[0] * row1[2],
            row0[0] * row1[1] - row0[1] * row1[0]
        };

        if (vec[0] * vec[0] + vec[1] * vec[1] + vec[2] * vec[2] < 1e-16) {
            vec[0] = row0[1] * row2[2] - row0[2] * row2[1];
            vec[1] = row0[2] * row2[0] - row0[0] * row2[2];
            vec[2] = row0[0] * row2[1] - row0[1] * row2[0];
        }

        const double ellipseCondition = 4.0 * vec[0] * vec[2] - vec[1] * vec[1];
        if (ellipseCondition > 1e-12) {
            const double invScale = 1.0 / std::sqrt(ellipseCondition);
            a1[0] = vec[0] * invScale;
            a1[1] = vec[1] * invScale;
            a1[2] = vec[2] * invScale;
            foundEllipse = true;
            break;
        }
    }

    if (!foundEllipse) {
        return result;
    }

    double a2[3]{};
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            a2[r] += T[r][c] * a1[c];
        }
    }

    const double A = a1[0], B = a1[1], C = a1[2];
    const double D = a2[0], E = a2[1], F = a2[2];
    const double denom = B * B - 4.0 * A * C;
    if (denom >= -1e-12) {
        return result;
    }

    const double cxNorm = (2.0 * C * D - B * E) / denom;
    const double cyNorm = (2.0 * A * E - B * D) / denom;
    const double theta = 0.5 * std::atan2(B, A - C);

    const double numerator = 2.0 * (A * E * E + C * D * D - B * D * E + denom * F);
    const double rootTerm = std::sqrt((A - C) * (A - C) + B * B);
    const double semiMajorSq = numerator / (denom * (rootTerm - (A + C)));
    const double semiMinorSq = numerator / (denom * (-rootTerm - (A + C)));

    if (semiMajorSq <= 0.0 || semiMinorSq <= 0.0) {
        return result;
    }

    result.center = {mean.x + cxNorm * maxRadius, mean.y + cyNorm * maxRadius};
    result.semiMajor = std::sqrt(semiMajorSq) * maxRadius;
    result.semiMinor = std::sqrt(semiMinorSq) * maxRadius;
    result.angleRad = theta;
    result.isValid = true;
    return result;
}

} // namespace fitting