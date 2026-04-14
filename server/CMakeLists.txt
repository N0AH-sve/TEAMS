set(SERVER_SOURCES
        ../common/Socket.cpp
        argumentParser/ArgumentParser.cpp
        clientHandler/ClientHandler.cpp
        commandHandler/CommandHandler.cpp
        main.cpp
        model/DataStore.cpp
        pollManager/PollManager.cpp
        saveManager/SaveManager.cpp
        Server.cpp
)

add_executable(myteams_server ${SERVER_SOURCES})
target_include_directories(myteams_server PRIVATE model)

target_link_libraries(myteams_server PRIVATE
        ${CMAKE_SOURCE_DIR}/libs/myteams/libmyteams.so
        uuid
)
