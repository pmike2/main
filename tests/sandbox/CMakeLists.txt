cmake_minimum_required(VERSION 3.13)

project(sandbox)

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

include_directories(/usr/local/include)
include_directories("${ROOT_DIR}/libs")

add_library(lib_rand STATIC "${ROOT_DIR}/libs/utility/rand.cpp" "${ROOT_DIR}/libs/utility/rand.h")

add_executable(main ./srcs/main.cpp)

target_link_libraries(main PUBLIC lib_rand)
