set(CLIENT_SOURCES
        src/main.cpp
        src/Client.hpp
        src/Context.hpp
        src/EventHandler.hpp
        src/Client.cpp
        src/CommandParser.cpp
        src/CommandParser.hpp
        src/CommandDispatcher.hpp
        src/CommandDispatcher.cpp
        src/RunClient.hpp
        src/RunClient.cpp
        src/EventHandler.cpp
        ${CMAKE_SOURCE_DIR}/common/Socket.cpp

)
add_executable(myteams_cli ${CLIENT_SOURCES})

target_link_libraries(myteams_cli PRIVATE myteams_lib uuid)

target_include_directories(myteams_cli PRIVATE
        "${CMAKE_SOURCE_DIR}/common"
        "${CMAKE_SOURCE_DIR}/libs/myteams"
)