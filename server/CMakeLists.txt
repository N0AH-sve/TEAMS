set(SERVER_SOURCES
        main.cpp
        CommandHandler.cpp
)

add_executable(myteams_server ${SERVER_SOURCES})
target_include_directories(myteams_server PRIVATE model)

target_link_libraries(myteams_server PRIVATE
        ${CMAKE_SOURCE_DIR}/libs/myteams/libmyteams.so
        uuid
)