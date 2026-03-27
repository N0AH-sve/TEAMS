set(CLIENT_SOURCES
        src/main.cpp
)

add_executable(myteams_cli ${CLIENT_SOURCES})

target_link_libraries(myteams_server PRIVATE ${CMAKE_SOURCE_DIR}/libs/myteams/libmyteams.so)