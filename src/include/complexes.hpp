#pragma once
// =============================================================================
//  Implicit complexes used for testing.  DO NOT MODIFY THIS FILE.
// =============================================================================

#include <cmath>

#include "mesh.hpp"

namespace complexes {
    // -------------------------------------------------------------------------
    // Two sheets (paper, Figure 2)
    // -------------------------------------------------------------------------
    struct Sheets {
        static constexpr const char* name = "sheets";
        static constexpr Vec3 center      = {0.0, 0.0, 0.0};
        static constexpr double size      = 2.0;
        static constexpr double threshold = 0.01; // distance threshold, do not change

        HD static VertexData eval(const Vec3& p) {
            const double x = p[0], y = p[1], z = p[2];
            VertexData d;
            // blue
            d.val[0]  = z;
            d.grad[0] = {0.0, 0.0, 1.0};
            // yellow
            d.val[1]  = 0.1 * (x * x + y * y * y - 0.005) - z;
            d.grad[1] = {0.2 * x, 0.3 * y * y, -1.0};
            return d;
        }
    };

    // -------------------------------------------------------------------------
    // Sphere and cube
    // -------------------------------------------------------------------------
    struct SphereCube {
        static constexpr const char* name = "spherecube";
        static constexpr Vec3 center      = {0.0, 0.0, 0.0};
        static constexpr double size      = 2.0;
        static constexpr double threshold = 0.01; // distance threshold, do not change

        HD static VertexData eval(const Vec3& p) {
            constexpr double R = 0.6;
            constexpr double H = 0.45;
            const double x = p[0], y = p[1], z = p[2];
            VertexData d;

            // sphere
            const double r = sqrt(x * x + y * y + z * z);
            d.val[0]       = R - r;
            if (r > 0.0) {
                d.grad[0] = {-x / r, -y / r, -z / r};
            } else {
                d.grad[0] = {0.0, 0.0, 0.0};
            }

            const double ax = fabs(x), ay = fabs(y), az = fabs(z);
            d.grad[1] = {0.0, 0.0, 0.0};
            if (ax >= ay && ax >= az) {
                d.val[1]     = H - ax;
                d.grad[1][0] = x >= 0.0 ? -1.0 : 1.0;
            } else if (ay >= az) {
                d.val[1]     = H - ay;
                d.grad[1][1] = y >= 0.0 ? -1.0 : 1.0;
            } else {
                d.val[1]     = H - az;
                d.grad[1][2] = z >= 0.0 ? -1.0 : 1.0;
            }
            return d;
        }
    };
} // namespace complexes
