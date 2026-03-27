set(SERVER_SOURCES
        src/main.cpp
)

add_executable(myteams_server ${SERVER_SOURCES})

target_link_libraries(myteams_server PRIVATE ${CMAKE_SOURCE_DIR}/libs/myteams/libmyteams_server.a)