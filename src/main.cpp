//=============================================================================
// Adaptive tetrahedral grid refinement on the GPU - framework
//
// Flow:
//   1. make_grid -> copy mesh to GPU -> proxy kernel marks the tets to refine
//      (timed over NUM_RUNS runs) -> copy flags back -> write *.bin
//      The output file holds one byte per tet: 1 = refine, 0 = keep.
//   2. Refinement: repeat { split marked tets -> mark again } up to MAX_ROUNDS times,
//      then write the refined mesh as raw binary.
//
// You implement (search for "TODO(student)"):
//   1. main.cpp  : copy_to_device - copy the mesh to the device
//   2. kernel.cu : proxy kernel - decide which tets to refine
//   3. kernel.cu : split_marked - split the marked tets on the GPU
//
// Do not modify: include/complexes.hpp, include/mesh.hpp, and the timing and
// printing in run().
//=============================================================================

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "complexes.hpp"
#include "helpers.hpp"
#include "mesh.hpp"

// Defaults
constexpr int DEFAULT_N  = 64;
constexpr int NUM_RUNS   = 10;
constexpr int MAX_ROUNDS = 2; // refinement rounds (mark + split)

// Regular grid
// f(p) gives the VertexData (function values and gradients) at point p.
template <typename F>
TetMesh make_grid(int n, F f, Vec3 center, double size) {
    TetMesh m;
    auto id = [n](int i, int j, int k) { return (i * (n + 1) + j) * (n + 1) + k; };

    const std::size_t nv = std::size_t(n + 1) * (n + 1) * (n + 1);
    const std::size_t nt = std::size_t(6) * n * n * n;
    m.vertices.reserve(nv);
    m.vdata.reserve(nv);
    m.tets.reserve(nt);

    for (int i = 0; i <= n; ++i) {
        for (int j = 0; j <= n; ++j) {
            for (int k = 0; k <= n; ++k) {
                Vec3 p = {center[0] - size / 2 + size * i / n, center[1] - size / 2 + size * j / n,
                    center[2] - size / 2 + size * k / n};
                m.vertices.push_back(p);
                m.vdata.push_back(f(p));
            }
        }
    }

    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            for (int k = 0; k < n; ++k) {
                int v0 = id(i, j, k), v1 = id(i + 1, j, k);
                int v2 = id(i + 1, j + 1, k), v3 = id(i, j + 1, k);
                int v4 = id(i, j, k + 1), v5 = id(i + 1, j, k + 1);
                int v6 = id(i + 1, j + 1, k + 1), v7 = id(i, j + 1, k + 1);
                // 6 tets sharing the diagonal v0-v6
                m.tets.push_back({v0, v1, v2, v6});
                m.tets.push_back({v0, v2, v3, v6});
                m.tets.push_back({v0, v3, v7, v6});
                m.tets.push_back({v0, v7, v4, v6});
                m.tets.push_back({v0, v4, v5, v6});
                m.tets.push_back({v0, v5, v1, v6});
            }
        }
    }
    m.refine.assign(m.tets.size(), 0);
    return m;
}

// TODO(student): copy m.vertices, m.vdata and m.tets into the device arrays
void copy_to_device(const TetMesh& m, Vec3* d_vertices, VertexData* d_vdata, Vec4* d_tets) {
    (void) m;
    (void) d_vertices;
    (void) d_vdata;
    (void) d_tets;
}

// Copy the mesh to the GPU, run the proxy once, copy the flags back
template <typename Complex>
std::size_t mark(TetMesh& m) {
    const std::size_t nv = m.vertices.size(), nt = m.tets.size();
    auto d_vertices = pmpp::make_cuda_array<Vec3>(nv);
    auto d_vdata    = pmpp::make_cuda_array<VertexData>(nv);
    auto d_tets     = pmpp::make_cuda_array<Vec4>(nt);
    auto d_refine   = pmpp::make_cuda_array<std::uint8_t>(nt);
    copy_to_device(m, d_vertices.get(), d_vdata.get(), d_tets.get());
    mark_tets(d_vertices.get(), d_tets.get(), d_vdata.get(), d_refine.get(), unsigned(nt), Complex::threshold);
    m.refine.resize(nt);
    cudaMemcpy(m.refine.data(), d_refine.get(), nt * sizeof(std::uint8_t), cudaMemcpyDeviceToHost);
    return std::count(m.refine.begin(), m.refine.end(), std::uint8_t(1));
}

// Write the mesh as raw binary: 3 doubles per vertex, 4 ints (vertex indices) per tet
void write_mesh(const TetMesh& m, const std::string& vertices_file, const std::string& tets_file) {
    std::ofstream(vertices_file, std::ios::binary)
        .write(reinterpret_cast<const char*>(m.vertices.data()), m.vertices.size() * sizeof(Vec3));
    std::ofstream(tets_file, std::ios::binary)
        .write(reinterpret_cast<const char*>(m.tets.data()), m.tets.size() * sizeof(Vec4));
}

template <typename Complex>
void run(int n) {
    std::printf("complex: %s, grid n = %d, threshold = %g\n", Complex::name, n, Complex::threshold);

    cudaFree(nullptr);

    TetMesh m            = make_grid(n, Complex::eval, Complex::center, Complex::size);
    const std::size_t nv = m.vertices.size(), nt = m.tets.size();
    std::printf("mesh: %zu vertices, %zu tets\n", nv, nt);

    //---- Part 1: proxy  --------------------------------
    auto d_vertices = pmpp::make_cuda_array<Vec3>(nv);
    auto d_vdata    = pmpp::make_cuda_array<VertexData>(nv);
    auto d_tets     = pmpp::make_cuda_array<Vec4>(nt);
    auto d_refine   = pmpp::make_cuda_array<std::uint8_t>(nt);
    copy_to_device(m, d_vertices.get(), d_vdata.get(), d_tets.get());

    mark_tets(d_vertices.get(), d_tets.get(), d_vdata.get(), d_refine.get(), unsigned(nt), Complex::threshold);
    std::vector<float> times(NUM_RUNS);
    for (float& t : times) {
        t = mark_tets(d_vertices.get(), d_tets.get(), d_vdata.get(), d_refine.get(), unsigned(nt), Complex::threshold);
    }
    std::sort(times.begin(), times.end());
    double mean = 0.0;
    for (float t : times) {
        mean += t / NUM_RUNS;
    }
    const double median = times[NUM_RUNS / 2];

    // Copy flags back
    cudaMemcpy(m.refine.data(), d_refine.get(), nt * sizeof(std::uint8_t), cudaMemcpyDeviceToHost);
    const std::size_t marked = std::count(m.refine.begin(), m.refine.end(), std::uint8_t(1));

    // Write the flags: one byte per tet
    const std::string out = std::string("refine_") + Complex::name + "_" + std::to_string(n) + ".bin";
    std::ofstream(out, std::ios::binary).write(reinterpret_cast<const char*>(m.refine.data()), nt);

    std::printf("marked: %zu of %zu tets\n", marked, nt);
    std::printf("proxy kernel: median %.3f ms, mean %.3f ms over %d runs (%.1f Mtets/s)\n", median, mean, NUM_RUNS,
        nt / median / 1e3);
    std::printf("output: %s\n", out.c_str());

    //---- Part 2: refinement = split + mark, repeated -----------------
    std::size_t total_split = 0;
    for (int round = 0; round < MAX_ROUNDS && std::count(m.refine.begin(), m.refine.end(), std::uint8_t(1)) > 0;
        ++round) {
        const std::size_t split = split_marked<Complex>(m);
        if (split == 0) {
            break;
        }
        total_split += split;
        const std::size_t now_marked = mark<Complex>(m);
        std::printf("round %d: split %zu edges -> %zu vertices, %zu tets, %zu marked\n", round, split,
            m.vertices.size(), m.tets.size(), now_marked);
    }
    if (total_split > 0) {
        const std::string suffix = std::string(Complex::name) + "_" + std::to_string(n) + ".bin";
        write_mesh(m, "vertices_" + suffix, "tets_" + suffix);
        std::printf("refined mesh: vertices_%s, tets_%s\n", suffix.c_str(), suffix.c_str());
    }
}

int main(int argc, char** argv) {
    const std::string name = argc > 1 ? argv[1] : "sheets";
    const int n            = argc > 2 ? std::atoi(argv[2]) : DEFAULT_N;
    if (n <= 0) {
        std::cerr << "grid size n must be positive\n";
        return 1;
    }

    if (name == complexes::Sheets::name) {
        run<complexes::Sheets>(n);
    } else if (name == complexes::SphereCube::name) {
        run<complexes::SphereCube>(n);
    } else {
        std::cerr << "usage: " << argv[0] << " [sheets|spherecube] [n]\n";
        return 1;
    }
    return 0;
}
