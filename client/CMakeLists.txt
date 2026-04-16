set(CLIENT_SOURCES
        src/main.cpp
        src/Client.hpp
        src/Context.hpp
        src/EventHandler.hpp
        src/Client.cpp
        ${CMAKE_SOURCE_DIR}/common/Socket.cpp
        src/CommandParser.cpp
        src/CommandParser.hpp
        src/CommandDispatcher.hpp
        src/CommandDispatcher.cpp
        src/RunClient.hpp
        src/RunClient.cpp
        src/EventHandler.cpp

)

add_executable(myteams_cli ${CLIENT_SOURCES})

target_link_libraries(myteams_cli PRIVATE ${CMAKE_SOURCE_DIR}/libs/myteams/libmyteams.so)
