set(CLIENT_SOURCES
        src/main.cpp
)

add_executable(myteams_cli ${CLIENT_SOURCES})

target_link_libraries(myteams_cli PRIVATE ${CMAKE_SOURCE_DIR}/libs/myteams/libmyteams_cli.a)