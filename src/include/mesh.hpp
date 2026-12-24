#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#ifdef __CUDACC__
#define HD __host__ __device__
#else
#define HD
#endif

using Vec2 = std::array<double, 2>;
using Vec3 = std::array<double, 3>;
using Vec4 = std::array<int, 4>;

// Number of implicit functions in every complex
constexpr int NUM_FUNCS = 2;

// Per-vertex data: value and gradient of each implicit function
struct VertexData {
    std::array<double, NUM_FUNCS> val;
    std::array<Vec3, NUM_FUNCS> grad;
};

// Host-side mesh
struct TetMesh {
    std::vector<Vec3> vertices;
    std::vector<Vec4> tets;
    std::vector<VertexData> vdata; // one per vertex: vdata[v].val[f], vdata[v].grad[f] =
                                   // value / gradient of function f at vertex v
    std::vector<std::uint8_t> refine; // one per tet: 1 = split this tet, 0 = keep
};

// ---- GPU entry points (implemented in kernel.cu) ----------------------------

float mark_tets(const Vec3* vertices, const Vec4* tets, const VertexData* vdata, std::uint8_t* refine,
    unsigned num_tets, double threshold);

template <typename Complex>
std::size_t split_marked(TetMesh& m);
