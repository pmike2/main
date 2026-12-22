cmake_minimum_required(VERSION 3.13)

project(test_graph)

if (CMAKE_HOST_SYSTEM_VERSION VERSION_LESS 19)
	message("Mojave")
	set(CMAKE_CXX_COMPILER "/opt/local/bin/g++-mp-12")
	include_directories(/usr/local/include/freetype2)
else()
	message("Sonoma")
	list(APPEND CMAKE_PREFIX_PATH "/Volumes/Data/usr_local/lib/cmake/SDL2")
	include_directories(/Volumes/Data/usr_local/include)
	include_directories(/Volumes/Data/usr_local/include/freetype2)
	include_directories(/Volumes/Data/usr_local/include/nlohmann)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS  "${CMAKE_CXX_FLAGS} -Wno-deprecated-declarations")

set(ROOT_DIR "${CMAKE_SOURCE_DIR}/../..")

list(APPEND CMAKE_MODULE_PATH "${ROOT_DIR}/cmake_files")

find_package(GDAL REQUIRED)

include_directories(/usr/local/include)
include_directories("${ROOT_DIR}/libs")
include_directories(${GDAL_INCLUDE_DIRS})

add_library(lib_graph STATIC "${ROOT_DIR}/libs/pathfind/graph.cpp" "${ROOT_DIR}/libs/pathfind/graph.h")
add_library(lib_utile STATIC "${ROOT_DIR}/libs/utility/utile.cpp" "${ROOT_DIR}/libs/utility/utile.h")
add_library(lib_glm STATIC "${ROOT_DIR}/libs/utility/glm.cpp" "${ROOT_DIR}/libs/utility/glm.h")
add_library(lib_rand STATIC "${ROOT_DIR}/libs/utility/rand.cpp" "${ROOT_DIR}/libs/utility/rand.h")
add_library(lib_geom_2d STATIC "${ROOT_DIR}/libs/geometry/geom_2d.cpp" "${ROOT_DIR}/libs/geometry/geom_2d.h")
add_library(lib_polygon_2d STATIC "${ROOT_DIR}/libs/geometry/polygon_2d.cpp" "${ROOT_DIR}/libs/geometry/polygon_2d.h")
add_library(lib_bbox_2d STATIC "${ROOT_DIR}/libs/geometry/bbox_2d.cpp" "${ROOT_DIR}/libs/geometry/bbox_2d.h")
add_library(lib_triangulation STATIC "${ROOT_DIR}/libs/geometry/triangulation.cpp" "${ROOT_DIR}/libs/geometry/triangulation.h")

add_executable(main ./srcs/main.cpp)

target_link_libraries(main PUBLIC ${GDAL_LIBRARIES} lib_graph lib_utile lib_geom_2d lib_polygon_2d lib_bbox_2d lib_triangulation lib_glm lib_rand)
