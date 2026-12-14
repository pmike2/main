cmake_minimum_required(VERSION 3.13)

project(tpf_hpa)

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
	link_directories(/Volumes/Data/usr_local/lib)
endif()

# glm a besoin d'un c++ >= 14
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS  "${CMAKE_CXX_FLAGS} -Wno-deprecated-declarations")

set(ROOT_DIR "${CMAKE_SOURCE_DIR}/../..")

list(APPEND CMAKE_MODULE_PATH "${ROOT_DIR}/cmake_files")

find_package(SDL2 REQUIRED)
find_package(SDL2_image REQUIRED)
find_package(OpenGL REQUIRED)
find_package(Freetype REQUIRED)

include_directories(/usr/local/include)
include_directories("${ROOT_DIR}/libs")
include_directories(${SDL2_INCLUDE_DIRS} ${SDL2IMAGE_INCLUDE_DIRS})

add_library(lib_repere STATIC "${ROOT_DIR}/libs/view/repere.cpp" "${ROOT_DIR}/libs/view/repere.h")
add_library(lib_view_system STATIC "${ROOT_DIR}/libs/view/view_system.cpp" "${ROOT_DIR}/libs/view/view_system.h")

add_library(lib_gl_utils STATIC "${ROOT_DIR}/libs/opengl/gl_utils.cpp" "${ROOT_DIR}/libs/opengl/gl_utils.h")
add_library(lib_gl_ihm STATIC "${ROOT_DIR}/libs/opengl/gl_ihm.cpp" "${ROOT_DIR}/libs/opengl/gl_ihm.h")
add_library(lib_gl_draw STATIC "${ROOT_DIR}/libs/opengl/gl_draw.cpp" "${ROOT_DIR}/libs/opengl/gl_draw.h")

add_library(lib_input_state STATIC "${ROOT_DIR}/libs/utility/input_state.cpp" "${ROOT_DIR}/libs/utility/input_state.h")
add_library(lib_font STATIC "${ROOT_DIR}/libs/utility/font.cpp" "${ROOT_DIR}/libs/utility/font.h")
add_library(lib_rand STATIC "${ROOT_DIR}/libs/utility/rand.cpp" "${ROOT_DIR}/libs/utility/rand.h")
add_library(lib_glm STATIC "${ROOT_DIR}/libs/utility/glm.cpp" "${ROOT_DIR}/libs/utility/glm.h")
add_library(lib_string STATIC "${ROOT_DIR}/libs/utility/string.cpp" "${ROOT_DIR}/libs/utility/string.h")
add_library(lib_fps_count STATIC "${ROOT_DIR}/libs/utility/fps_count.cpp" "${ROOT_DIR}/libs/utility/fps_count.h")

add_library(lib_bbox_2d STATIC "${ROOT_DIR}/libs/geometry/bbox_2d.cpp" "${ROOT_DIR}/libs/geometry/bbox_2d.h")
add_library(lib_geom_2d STATIC "${ROOT_DIR}/libs/geometry/geom_2d.cpp" "${ROOT_DIR}/libs/geometry/geom_2d.h")
add_library(lib_polygon_2d STATIC "${ROOT_DIR}/libs/geometry/polygon_2d.cpp" "${ROOT_DIR}/libs/geometry/polygon_2d.h")
add_library(lib_bbox_3d STATIC "${ROOT_DIR}/libs/geometry/bbox_3d.cpp" "${ROOT_DIR}/libs/geometry/bbox_3d.h")
add_library(lib_geom_3d STATIC "${ROOT_DIR}/libs/geometry/geom_3d.cpp" "${ROOT_DIR}/libs/geometry/geom_3d.h")
add_library(lib_triangulation STATIC "${ROOT_DIR}/libs/geometry/triangulation.cpp" "${ROOT_DIR}/libs/geometry/triangulation.h")
add_library(lib_convex_hull STATIC "${ROOT_DIR}/libs/geometry/convex_hull.cpp" "${ROOT_DIR}/libs/geometry/convex_hull.h")

add_library(lib_graph STATIC "${ROOT_DIR}/libs/pathfind/graph.cpp" "${ROOT_DIR}/libs/pathfind/graph.h")
add_library(lib_path_find STATIC "${ROOT_DIR}/libs/pathfind/path_find.cpp" "${ROOT_DIR}/libs/pathfind/path_find.h")
add_library(lib_path_find_hpa STATIC "${ROOT_DIR}/libs/pathfind/path_find_hpa.cpp" "${ROOT_DIR}/libs/pathfind/path_find_hpa.h")
add_library(lib_a_star STATIC "${ROOT_DIR}/libs/pathfind/a_star.cpp" "${ROOT_DIR}/libs/pathfind/a_star.h")

add_library(lib_path_finder_test STATIC ./srcs/path_finder_hpa_test.cpp ./srcs/path_finder_hpa_test.h)

add_executable(main ./srcs/main.cpp)

set(EXT_LIBS ${SDL2_LIBRARIES} ${SDL2_IMAGE_LIBRARIES} ${OPENGL_LIBRARIES} ${FREETYPE_LIBRARIES})
set(VIEW_LIBS lib_repere lib_view_system)
set(OPENGL_LIBS lib_gl_utils lib_gl_ihm lib_gl_draw)
set(UTILITY_LIBS lib_input_state lib_font lib_rand lib_glm lib_string lib_fps_count)
set(GEOMETRY_LIBS lib_bbox_2d lib_geom_2d lib_polygon_2d lib_bbox_3d lib_geom_3d lib_triangulation lib_convex_hull)
set(PATHFIND_LIBS lib_graph lib_path_find lib_path_find_hpa lib_a_star)
set(SPECIFIC_LIBS lib_path_finder_test)

target_link_libraries(main PUBLIC ${EXT_LIBS} ${VIEW_LIBS} ${OPENGL_LIBS} ${UTILITY_LIBS} ${GEOMETRY_LIBS} ${PATHFIND_LIBS} ${SPECIFIC_LIBS})
