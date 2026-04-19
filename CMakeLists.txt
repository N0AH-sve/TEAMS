cmake_minimum_required(VERSION 3.28)
project(MyTeams CXX)

set(CMAKE_CXX_STANDARD 20)
add_compile_options(-Wall -Wextra -Wshadow)

set(LIB_DIR "${CMAKE_SOURCE_DIR}/libs/myteams")
add_library(myteams_lib SHARED IMPORTED)
set_target_properties(myteams_lib PROPERTIES
        IMPORTED_LOCATION "${LIB_DIR}/libmyteams.so"
        INTERFACE_INCLUDE_DIRECTORIES "${LIB_DIR}"
)
link_directories("${CMAKE_SOURCE_DIR}/libs/myteams")


include_directories(common)

set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,-rpath,'$ORIGIN/libs/myteams'")

option(BUILD_TESTING "Build test targets" OFF)

add_subdirectory(server)
add_subdirectory(client)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
