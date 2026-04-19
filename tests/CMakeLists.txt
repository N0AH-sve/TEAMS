include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.14.0
)
FetchContent_MakeAvailable(googletest)

add_executable(myteams_tests
    test_login_logout.cpp
    test_users_user.cpp
    test_send_messages.cpp
    ${CMAKE_SOURCE_DIR}/common/Socket.cpp
    ${CMAKE_SOURCE_DIR}/server/commandHandler/CommandHandler.cpp
    ${CMAKE_SOURCE_DIR}/server/commandHandler/CommandHandler_login.cpp
    ${CMAKE_SOURCE_DIR}/server/commandHandler/CommandHandler_users.cpp
    ${CMAKE_SOURCE_DIR}/server/commandHandler/CommandHandler_messages.cpp
    ${CMAKE_SOURCE_DIR}/server/commandHandler/CommandHandler_teams.cpp
    ${CMAKE_SOURCE_DIR}/server/clientHandler/ClientHandler.cpp
    ${CMAKE_SOURCE_DIR}/server/model/DataStore.cpp
)

target_include_directories(myteams_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/server/commandHandler
    ${CMAKE_SOURCE_DIR}/server/clientHandler
    ${CMAKE_SOURCE_DIR}/server/model
    ${CMAKE_SOURCE_DIR}/common
    ${CMAKE_SOURCE_DIR}/libs/myteams
)

target_link_libraries(myteams_tests PRIVATE
    gtest
    gtest_main
    ${CMAKE_SOURCE_DIR}/libs/myteams/libmyteams.so
    uuid
)

include(GoogleTest)
gtest_discover_tests(myteams_tests)
