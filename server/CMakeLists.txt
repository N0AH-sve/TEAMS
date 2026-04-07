set(SERVER_SOURCES
        main.cpp
        ClientHandler.cpp
        CommandHandler.cpp
        PollManager.cpp
        model/DataStore.cpp
        ../common/Socket.cpp
        ArgumentParser.cpp
        Server.cpp
)

add_executable(myteams_server ${SERVER_SOURCES})
target_include_directories(myteams_server PRIVATE model)

target_link_libraries(myteams_server PRIVATE ${CMAKE_SOURCE_DIR}/libs/myteams/libmyteams.so)