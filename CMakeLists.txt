cmake_minimum_required(VERSION 3.0)
project(encrypt)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAEK_CXX_FLAGS ${CAMEK_CXX_FLAGS} -g)
set(EXECUTABLE_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/bin)

include_directories(${PROJECT_SOURCE_DIR}/include/encDecCode)
include_directories(${PROJECT_SOURCE_DIR}/include/shareMemory)
include_directories(${PROJECT_SOURCE_DIR}/include/net/server)

add_subdirectory(src)