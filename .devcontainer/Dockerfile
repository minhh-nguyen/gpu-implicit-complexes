# cuda4cpu compiles CUDA sources for the CPU, to run and debug kernels without an NVIDIA GPU.
# It is built from source because its release binaries are x86-64 only.
FROM ubuntu:24.04 AS cuda4cpu
RUN apt-get update && apt-get install -y --no-install-recommends \
    g++-14 cmake ninja-build git ca-certificates python3 libnuma-dev \
    && rm -rf /var/lib/apt/lists/*
RUN git clone --depth 1 --branch v0.7.0 https://github.com/javier-cabezas/cuda4cpu /src \
    && cmake -S /src -B /build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=g++-14 \
        -DCUDA4CPU_BUILD_TESTS=OFF -DCUDA4CPU_BUILD_BENCHMARKS=OFF \
    && cmake --build /build \
    && cmake --install /build --prefix /opt/cuda4cpu

FROM nvidia/cuda:13.5.1-base-ubuntu24.04

RUN apt-get update && apt-get install -y --no-install-recommends \
    cuda-nvcc-13-5 cuda-cudart-dev-13-5 \
    g++ g++-x86-64-linux-gnu cmake ninja-build git openssh-client ca-certificates clangd-19 \
    g++-14 python3 libnuma1 gdb \
    && ln -sf /usr/bin/clangd-19 /usr/local/bin/clangd \
    && rm -rf /var/lib/apt/lists/*

COPY --from=cuda4cpu /opt/cuda4cpu /opt/cuda4cpu

# cuda4cpu goes last so that nvcc still means NVIDIA's compiler.
ENV PATH=/usr/local/cuda/bin:$PATH:/opt/cuda4cpu/bin

WORKDIR /pmpp_final_project
