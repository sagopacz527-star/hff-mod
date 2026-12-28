cmake_minimum_required(VERSION 3.18)
project(hffmod C CXX ASM)
set(CMAKE_CXX_STANDARD 17)
include(FetchContent)
FetchContent_Declare(dobby
  GIT_REPOSITORY https://github.com/jmpews/Dobby
  GIT_TAG 5dfc8546954ce3b3198132ab13fddb89ee92cdd7)
FetchContent_MakeAvailable(dobby)

add_library(modloader SHARED src/loader.cpp)
target_include_directories(modloader PRIVATE ${dobby_SOURCE_DIR}/include)
target_link_libraries(modloader dobby_static log dl)

add_library(mod0 SHARED src/mod_gravity.cpp)
target_link_libraries(mod0 log)
