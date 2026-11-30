# The prototype of SPK 0001. Built on its own, from this folder:
#   cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
#   cmake --build build
cmake_minimum_required(VERSION 3.20)
project(Spike0001 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets)

set(LIBRARY "${CMAKE_CURRENT_SOURCE_DIR}/../../library")
add_library(
	Library STATIC
	"${LIBRARY}/src/arena.c" "${LIBRARY}/src/builder.c" "${LIBRARY}/src/context.c"
	"${LIBRARY}/src/csv.c" "${LIBRARY}/src/json.c" "${LIBRARY}/src/media.c"
	"${LIBRARY}/src/queries.c" "${LIBRARY}/src/resolver.c" "${LIBRARY}/src/text.c"
	"${LIBRARY}/src/trace.c" "${LIBRARY}/src/platform_linux.c")
target_include_directories(Library PUBLIC "${LIBRARY}/include")
set_target_properties(Library PROPERTIES C_STANDARD 99 C_EXTENSIONS OFF)

add_executable(
	Spike0001
	"src/data.cpp" "src/data.hpp" "src/dot.cpp" "src/dot.hpp" "src/drawing.cpp"
	"src/drawing.hpp" "src/graph.cpp" "src/graph.hpp" "src/layered.cpp" "src/layered.hpp" "src/main.cpp" "src/ordering.cpp" "src/ordering.hpp" "src/spacing.cpp"
	"src/spacing.hpp")
target_link_libraries(Spike0001 PRIVATE Library Qt6::Widgets)
target_compile_options(Spike0001 PRIVATE -Wall -Wextra)
