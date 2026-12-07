cmake_minimum_required(VERSION 3.14)

project(emioTests LANGUAGES CXX)

include(${CMAKE_SOURCE_DIR}/cmake/project-is-top-level.cmake)
include(${CMAKE_SOURCE_DIR}/cmake/folders.cmake)

if (PROJECT_IS_TOP_LEVEL)
    find_package(emio REQUIRED)
    enable_testing()
endif ()

add_executable(emio_compile compile.cpp)

target_link_libraries(emio_compile
        emio::emio
)

target_compile_features(emio_compile PRIVATE cxx_std_20)

add_executable(emio_compile_freestanding compile.cpp)

target_link_libraries(emio_compile_freestanding
        emio::emio
)

target_compile_features(emio_compile_freestanding PRIVATE cxx_std_20)
target_compile_options(emio_compile_freestanding PRIVATE -ffreestanding)

# Consumer-style build of the double formatter. -O2 is required: GCC reports
# -Wmaybe-uninitialized only after inlining, which does not happen at -O0.
if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    add_executable(emio_compile_maybe_uninitialized maybe_uninitialized.cpp)

    target_link_libraries(emio_compile_maybe_uninitialized
            emio::emio
    )

    target_compile_features(emio_compile_maybe_uninitialized PRIVATE cxx_std_20)
    target_compile_options(emio_compile_maybe_uninitialized PRIVATE
            -O2
            -Wall
            -Wextra
            -Wpedantic
            -Wnon-virtual-dtor
            -Wnull-dereference
            -Wdouble-promotion
            -Wold-style-cast
            -Wshadow
            -Werror
            $<$<CXX_COMPILER_ID:GNU>:-Wmaybe-uninitialized>
    )
endif ()

add_folders(CompileTest)
