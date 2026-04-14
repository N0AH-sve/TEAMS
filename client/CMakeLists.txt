set(CLIENT_SOURCES
        main.cpp
        Client.hpp
        Context.hpp
        EventHandler.hpp
        Client.cpp
        ../common/Socket.cpp
        CommandHandler.cpp
        CommandHandler.hpp
)

add_executable(myteams_cli ${CLIENT_SOURCES})

target_link_libraries(myteams_cli PRIVATE ${CMAKE_SOURCE_DIR}/libs/myteams/libmyteams.so)
