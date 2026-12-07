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

# Some libstdc++ 16 versions are broken in freestanding mode with C++26. 
# See https://gcc.gnu.org/bugzilla/show_bug.cgi?id=125450
include(CheckCXXSourceCompiles)
set(CMAKE_REQUIRED_FLAGS -ffreestanding)
check_cxx_source_compiles("#include <optional>\nint main() { return 0; }" EMIO_FREESTANDING_OPTIONAL_WORKS)
unset(CMAKE_REQUIRED_FLAGS)
if (NOT EMIO_FREESTANDING_OPTIONAL_WORKS)
    set_target_properties(emio_compile_freestanding PROPERTIES CXX_STANDARD 23)
endif ()

add_folders(CompileTest)
