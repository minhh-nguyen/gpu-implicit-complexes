#include <cstdio>
#include <utility>
#include <vector_types.h>

#include "complexes.hpp"
#include "helpers.hpp"
#include "include/complexes.hpp"
#include "include/mesh.hpp"
#include "mesh.hpp"

// ### Kernel helpers ###
#define BLOCKSIZE 256
#define INDEX(idx, num)                                            \
    unsigned int const idx = threadIdx.x + BLOCKSIZE * blockIdx.x; \
    if (idx >= num)                                                \
    return
#define GRIDBLOCK(num) auto const gb = makeGridBlock(num, BLOCKSIZE)
inline unsigned divrnd(unsigned a, unsigned b) {
    return ((a + b - 1) / b);
}
inline auto const makeGridBlock(unsigned int const num, unsigned int const blockSize) {
    dim3 const grid(divrnd(num, blockSize));
    dim3 const block(blockSize);
    return std::make_pair(grid, block);
}
#define CALL(x) x<<<gb.first, gb.second>>>
#define CUDA_CHECK(x)                                                                         \
    do {                                                                                      \
        cudaError_t err_ = (x);                                                               \
        if (err_ != cudaSuccess)                                                              \
            printf("CUDA error %s at %s:%d\n", cudaGetErrorString(err_), __FILE__, __LINE__); \
    } while (0)
// ######################

//   vertices[v] : position of vertex v
//   tets[t]     : the 4 vertex indices of tet t
//   vdata[v]    : value and gradient of every implicit function at vertex v
//   refine[t]   : output, 1 if tet t must be split, 0 otherwise
//   threshold   : distance threshold (epsilon as in the paper) = 0.01
__global__ void proxy(const Vec3* vertices, const Vec4* tets, const VertexData* vdata, std::uint8_t* refine,
    unsigned num_tets, double threshold) {
    INDEX(t, num_tets);

    // TODO(student): set refine[t] = 1 if tet t has to be refined, else 0.
    // Implement the IA criterion of the paper
    (void) vertices;
    (void) tets;
    (void) vdata;
    (void) threshold;
    refine[t] = 0;
}

float mark_tets(const Vec3* vertices, const Vec4* tets, const VertexData* vdata, std::uint8_t* refine,
    unsigned num_tets, double threshold) {
    cudaEvent_t start, stop;
    CUDA_CHECK(cudaEventCreate(&start));
    CUDA_CHECK(cudaEventCreate(&stop));

    GRIDBLOCK(num_tets);
    CUDA_CHECK(cudaEventRecord(start));
    CALL(proxy)(vertices, tets, vdata, refine, num_tets, threshold);
    CUDA_CHECK(cudaGetLastError());
    CUDA_CHECK(cudaEventRecord(stop));
    CUDA_CHECK(cudaEventSynchronize(stop));

    float ms = 0.0f;
    CUDA_CHECK(cudaEventElapsedTime(&ms, start, stop));
    CUDA_CHECK(cudaEventDestroy(start));
    CUDA_CHECK(cudaEventDestroy(stop));
    return ms;
}

// TODO(student): split every tet with m.refine[t] == 1 by longest-edge
// bisection, on the GPU.
template <typename Complex>
std::size_t split_marked(TetMesh& m) {
    (void) m;
    return 0;
}

// The framework uses these two instantiations
template std::size_t split_marked<complexes::Sheets>(TetMesh&);
template std::size_t split_marked<complexes::SphereCube>(TetMesh&);
