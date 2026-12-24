cmake_minimum_required(VERSION 3.26 FATAL_ERROR)
project(pmpp_final CXX CUDA)

foreach(lang CXX CUDA)
	set(CMAKE_${lang}_STANDARD 20)
	set(CMAKE_${lang}_STANDARD_REQUIRED ON)
	set(CMAKE_${lang}_EXTENSIONS OFF)
endforeach()

if(MSVC)
	add_link_options(/NODEFAULTLIB:LIBCMT)
endif()

add_compile_options(
	$<$<COMPILE_LANGUAGE:CUDA>:--default-stream=per-thread>
	$<$<COMPILE_LANGUAGE:CUDA>:--extended-lambda>
	$<$<COMPILE_LANGUAGE:CUDA>:--expt-relaxed-constexpr>
	$<$<COMPILE_LANGUAGE:CUDA>:-Xptxas=-v>
)

add_executable(
    pmpp_final
    main.cpp
    kernel.cu
)

target_include_directories(pmpp_final PUBLIC include)

find_package(CUDAToolkit REQUIRED)
find_package(libcudacxx REQUIRED)
target_link_libraries(
	pmpp_final
	PUBLIC
	$<IF:$<STREQUAL:$<UPPER_CASE:${CMAKE_CUDA_RUNTIME_LIBRARY}>,"SHARED">,CUDA::cudart,CUDA::cudart_static>
	libcudacxx::libcudacxx
)
