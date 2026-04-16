set(SERVER_SOURCES
        ${CMAKE_SOURCE_DIR}/common/Socket.cpp
        argumentParser/ArgumentParser.cpp
        clientHandler/ClientHandler.cpp
        commandHandler/CommandHandler.cpp
        commandHandler/CommandHandler_login.cpp
        commandHandler/CommandHandler_users.cpp
        commandHandler/CommandHandler_messages.cpp
        commandHandler/CommandHandler_teams.cpp
        main.cpp
        model/DataStore.cpp
        pollManager/PollManager.cpp
        saveManager/SaveManager.cpp
        Server.cpp
)

add_executable(myteams_server ${SERVER_SOURCES})
target_include_directories(myteams_server PRIVATE
        "${CMAKE_SOURCE_DIR}/libs/myteams"
        "${CMAKE_SOURCE_DIR}/common"
        "model"
)
target_link_libraries(myteams_server PRIVATE
        ${CMAKE_SOURCE_DIR}/libs/myteams/libmyteams.so
        uuid
)
