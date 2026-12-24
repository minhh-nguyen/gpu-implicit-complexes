FROM nvidia/cuda:13.5.1-base-ubuntu24.04

RUN apt-get update && apt-get install -y --no-install-recommends \
    cuda-nvcc-13-5 cuda-cudart-dev-13-5 \
    g++ g++-x86-64-linux-gnu cmake ninja-build git openssh-client ca-certificates clangd-19 \
    && ln -sf /usr/bin/clangd-19 /usr/local/bin/clangd \
    && rm -rf /var/lib/apt/lists/*

ENV PATH=/usr/local/cuda/bin:$PATH

WORKDIR /pmpp_final_project
