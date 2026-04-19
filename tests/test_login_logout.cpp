/*
** EPITECH PROJECT, 2026
** MyTeams
** File description:
** Google Tests for CMD_LOGIN / CMD_LOGOUT (issue #12)
*/

#include <gtest/gtest.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <unistd.h>

#include <cstring>
#include <vector>

#include "CommandHandler.hpp"
#include "ClientHandler.hpp"
#include "DataStore.hpp"
#include "Protocol.hpp"
#include "Constants.hpp"

// Test fixture

class LoginLogoutTest : public ::testing::Test {
  protected:
    void SetUp() override {
        int fds[2];
        ASSERT_EQ(socketpair(AF_UNIX, SOCK_STREAM, 0, fds), 0);

        // Socket takes ownership of fds[0]; keep fd number as _serverFd
        Socket serverSocket(fds[0]);
        _serverFd = serverSocket.fd();
        _clientFd = fds[1];

        _clientHandler = std::make_unique<ClientHandler>(_store);
        _cmdHandler = std::make_unique<CommandHandler>(_store, *_clientHandler);
        _clientHandler->onConnect(std::move(serverSocket));
    }

    void TearDown() override {
        _cmdHandler.reset();
        _clientHandler.reset();  // closes _serverFd via Socket destructor
        if (_clientFd >= 0) {
            close(_clientFd);
            _clientFd = -1;
        }
    }

    // Build a request header
    static mtp_header_t makeHeader(CommandCode cmd, uint32_t payloadLen = 0) {
        mtp_header_t hdr{};
        hdr.signature = MTP_SIGNATURE;
        hdr.packet_type = static_cast<uint8_t>(PacketType::PACKET_REQUEST);
        hdr.command_code = static_cast<uint16_t>(cmd);
        hdr.status_code = 0;
        hdr.payload_length = payloadLen;
        return hdr;
    }

    static req_login_t makeLoginPayload(const char* name) {
        req_login_t payload{};
        std::strncpy(payload.user_name, name, MAX_NAME_LENGTH - 1);
        payload.user_name[MAX_NAME_LENGTH - 1] = '\0';
        return payload;
    }

    // Flush outgoing buffer, then read one response header from the client side.
    // If drainPayloadLen > 0, drain that many payload bytes as well.
    mtp_header_t readResponse(std::size_t drainPayloadLen = 0) {
        _clientHandler->onWritable(_serverFd);

        mtp_header_t resp{};
        const ssize_t n = read(_clientFd, &resp, sizeof(resp));
        EXPECT_EQ(n, static_cast<ssize_t>(sizeof(resp)));
        resp = networkToHostHeader(resp);

        if (drainPayloadLen > 0) {
            std::vector<uint8_t> buf(drainPayloadLen);
            read(_clientFd, buf.data(), drainPayloadLen);
        }
        return resp;
    }

    // Perform a full login and drain the response
    void doLogin(const char* name) {
        auto hdr = makeHeader(CommandCode::CMD_LOGIN, sizeof(req_login_t));
        auto payload = makeLoginPayload(name);
        _cmdHandler->handle(_serverFd, hdr,
                            reinterpret_cast<const uint8_t*>(&payload));
        readResponse(sizeof(resp_login_t));
    }

    // Perform a full logout and drain the response
    void doLogout() {
        auto hdr = makeHeader(CommandCode::CMD_LOGOUT);
        _cmdHandler->handle(_serverFd, hdr, nullptr);
        readResponse(0);
    }

    int _serverFd = -1;
    int _clientFd = -1;
    DataStore _store;
    std::unique_ptr<ClientHandler> _clientHandler;
    std::unique_ptr<CommandHandler> _cmdHandler;
};

// Two-client fixture for broadcast tests

class TwoClientLoginTest : public ::testing::Test {
  protected:
    void SetUp() override {
        int fds1[2];
        int fds2[2];
        ASSERT_EQ(socketpair(AF_UNIX, SOCK_STREAM, 0, fds1), 0);
        ASSERT_EQ(socketpair(AF_UNIX, SOCK_STREAM, 0, fds2), 0);

        Socket s1(fds1[0]);
        Socket s2(fds2[0]);
        _serverFd1 = s1.fd();
        _serverFd2 = s2.fd();
        _clientFd1 = fds1[1];
        _clientFd2 = fds2[1];

        _clientHandler = std::make_unique<ClientHandler>(_store);
        _cmdHandler = std::make_unique<CommandHandler>(_store, *_clientHandler);
        _clientHandler->onConnect(std::move(s1));
        _clientHandler->onConnect(std::move(s2));
    }

    void TearDown() override {
        _cmdHandler.reset();
        _clientHandler.reset();
        if (_clientFd1 >= 0) { close(_clientFd1); _clientFd1 = -1; }
        if (_clientFd2 >= 0) { close(_clientFd2); _clientFd2 = -1; }
    }

    static mtp_header_t makeHeader(CommandCode cmd, uint32_t payloadLen = 0) {
        mtp_header_t hdr{};
        hdr.signature = MTP_SIGNATURE;
        hdr.packet_type = static_cast<uint8_t>(PacketType::PACKET_REQUEST);
        hdr.command_code = static_cast<uint16_t>(cmd);
        hdr.status_code = 0;
        hdr.payload_length = payloadLen;
        return hdr;
    }

    static req_login_t makeLoginPayload(const char* name) {
        req_login_t payload{};
        std::strncpy(payload.user_name, name, MAX_NAME_LENGTH - 1);
        payload.user_name[MAX_NAME_LENGTH - 1] = '\0';
        return payload;
    }

    mtp_header_t readResponseFrom(int serverFd, int clientFd,
                                  std::size_t drainPayloadLen = 0) {
        _clientHandler->onWritable(serverFd);

        mtp_header_t resp{};
        const ssize_t n = read(clientFd, &resp, sizeof(resp));
        EXPECT_EQ(n, static_cast<ssize_t>(sizeof(resp)));
        resp = networkToHostHeader(resp);

        if (drainPayloadLen > 0) {
            std::vector<uint8_t> buf(drainPayloadLen);
            read(clientFd, buf.data(), drainPayloadLen);
        }
        return resp;
    }

    void doLogin(int serverFd, int clientFd, const char* name) {
        auto hdr = makeHeader(CommandCode::CMD_LOGIN, sizeof(req_login_t));
        auto payload = makeLoginPayload(name);
        _cmdHandler->handle(serverFd, hdr,
                            reinterpret_cast<const uint8_t*>(&payload));
        readResponseFrom(serverFd, clientFd, sizeof(resp_login_t));
    }

    int _serverFd1 = -1, _serverFd2 = -1;
    int _clientFd1 = -1, _clientFd2 = -1;
    DataStore _store;
    std::unique_ptr<ClientHandler> _clientHandler;
    std::unique_ptr<CommandHandler> _cmdHandler;
};

// CMD_LOGIN — new user

TEST_F(LoginLogoutTest, Login_NewUser_ReturnsStatusOk) {
    auto hdr = makeHeader(CommandCode::CMD_LOGIN, sizeof(req_login_t));
    auto payload = makeLoginPayload("alice");

    _cmdHandler->handle(_serverFd, hdr,
                        reinterpret_cast<const uint8_t*>(&payload));

    const auto resp = readResponse(sizeof(resp_login_t));
    EXPECT_EQ(resp.command_code, static_cast<uint16_t>(CommandCode::CMD_LOGIN));
    EXPECT_EQ(resp.status_code, static_cast<uint16_t>(StatusCode::STATUS_OK));
}

TEST_F(LoginLogoutTest, Login_NewUser_ResponseHasPayload) {
    auto hdr = makeHeader(CommandCode::CMD_LOGIN, sizeof(req_login_t));
    auto payload = makeLoginPayload("alice");

    _cmdHandler->handle(_serverFd, hdr,
                        reinterpret_cast<const uint8_t*>(&payload));

    const auto resp = readResponse(0);
    EXPECT_EQ(resp.payload_length, sizeof(resp_login_t));

    // drain payload
    std::vector<uint8_t> buf(sizeof(resp_login_t));
    read(_clientFd, buf.data(), buf.size());
}

TEST_F(LoginLogoutTest, Login_NewUser_PayloadContainsCorrectName) {
    auto hdr = makeHeader(CommandCode::CMD_LOGIN, sizeof(req_login_t));
    auto payload = makeLoginPayload("alice");

    _cmdHandler->handle(_serverFd, hdr,
                        reinterpret_cast<const uint8_t*>(&payload));

    readResponse(0);  // drain header only

    resp_login_t respPayload{};
    read(_clientFd, &respPayload, sizeof(respPayload));
    EXPECT_STREQ(respPayload.user_name, "alice");
}

TEST_F(LoginLogoutTest, Login_NewUser_PayloadContainsNonEmptyUuid) {
    auto hdr = makeHeader(CommandCode::CMD_LOGIN, sizeof(req_login_t));
    auto payload = makeLoginPayload("alice");

    _cmdHandler->handle(_serverFd, hdr,
                        reinterpret_cast<const uint8_t*>(&payload));

    readResponse(0);  // drain header only

    resp_login_t respPayload{};
    read(_clientFd, &respPayload, sizeof(respPayload));
    EXPECT_GT(std::strlen(respPayload.user_uuid), 0u);
}

TEST_F(LoginLogoutTest, Login_NewUser_CreatesUserInStore) {
    doLogin("alice");

    ASSERT_EQ(_store.getUsers().size(), 1u);
    const auto& user = _store.getUsers().begin()->second;
    EXPECT_EQ(user.name, "alice");
    EXPECT_FALSE(user.uuid.empty());
}

TEST_F(LoginLogoutTest, Login_NewUser_MarksUserConnected) {
    doLogin("alice");

    const auto userOpt = _store.findUserByName("alice");
    ASSERT_TRUE(userOpt.has_value());
    EXPECT_TRUE(userOpt->get().is_connected);
}

// CMD_LOGIN — existing user (reconnect)

TEST_F(LoginLogoutTest, Login_ExistingUser_DoesNotDuplicateInStore) {
    doLogin("alice");
    doLogout();
    doLogin("alice");

    EXPECT_EQ(_store.getUsers().size(), 1u);
}

TEST_F(LoginLogoutTest, Login_ExistingUser_ReturnsStatusOk) {
    doLogin("alice");
    doLogout();

    auto hdr = makeHeader(CommandCode::CMD_LOGIN, sizeof(req_login_t));
    auto payload = makeLoginPayload("alice");
    _cmdHandler->handle(_serverFd, hdr,
                        reinterpret_cast<const uint8_t*>(&payload));

    const auto resp = readResponse(sizeof(resp_login_t));
    EXPECT_EQ(resp.status_code, static_cast<uint16_t>(StatusCode::STATUS_OK));
}

TEST_F(LoginLogoutTest, Login_ExistingUser_ReconnectMarksUserConnected) {
    doLogin("alice");
    doLogout();
    doLogin("alice");

    const auto userOpt = _store.findUserByName("alice");
    ASSERT_TRUE(userOpt.has_value());
    EXPECT_TRUE(userOpt->get().is_connected);
}

TEST_F(LoginLogoutTest, Login_ExistingUser_PreservesUuid) {
    doLogin("alice");
    const std::string uuidBefore = _store.findUserByName("alice")->get().uuid;
    doLogout();
    doLogin("alice");
    const std::string uuidAfter = _store.findUserByName("alice")->get().uuid;

    EXPECT_EQ(uuidBefore, uuidAfter);
}

// CMD_LOGIN — guard: already logged in on the same connection

TEST_F(LoginLogoutTest, Login_AlreadyLoggedIn_ReturnsAlreadyLogged) {
    doLogin("alice");

    auto hdr = makeHeader(CommandCode::CMD_LOGIN, sizeof(req_login_t));
    auto payload = makeLoginPayload("alice");
    _cmdHandler->handle(_serverFd, hdr,
                        reinterpret_cast<const uint8_t*>(&payload));

    const auto resp = readResponse(0);
    EXPECT_EQ(resp.status_code,
              static_cast<uint16_t>(StatusCode::STATUS_ERROR_ALREADY_LOGGED));
}

TEST_F(LoginLogoutTest, Login_AlreadyLoggedIn_NoPayloadOnError) {
    doLogin("alice");

    auto hdr = makeHeader(CommandCode::CMD_LOGIN, sizeof(req_login_t));
    auto payload = makeLoginPayload("alice");
    _cmdHandler->handle(_serverFd, hdr,
                        reinterpret_cast<const uint8_t*>(&payload));

    const auto resp = readResponse(0);
    EXPECT_EQ(resp.payload_length, 0u);
}

TEST_F(LoginLogoutTest, Login_AlreadyLoggedIn_UserCountUnchanged) {
    doLogin("alice");
    const std::size_t countBefore = _store.getUsers().size();

    auto hdr = makeHeader(CommandCode::CMD_LOGIN, sizeof(req_login_t));
    auto payload = makeLoginPayload("alice");
    _cmdHandler->handle(_serverFd, hdr,
                        reinterpret_cast<const uint8_t*>(&payload));
    readResponse(0);

    EXPECT_EQ(_store.getUsers().size(), countBefore);
}

// CMD_LOGOUT

TEST_F(LoginLogoutTest, Logout_WhenLoggedIn_ReturnsStatusOk) {
    doLogin("alice");

    auto hdr = makeHeader(CommandCode::CMD_LOGOUT);
    _cmdHandler->handle(_serverFd, hdr, nullptr);

    const auto resp = readResponse(0);
    EXPECT_EQ(resp.command_code,
              static_cast<uint16_t>(CommandCode::CMD_LOGOUT));
    EXPECT_EQ(resp.status_code, static_cast<uint16_t>(StatusCode::STATUS_OK));
}

TEST_F(LoginLogoutTest, Logout_WhenLoggedIn_NoPayload) {
    doLogin("alice");

    auto hdr = makeHeader(CommandCode::CMD_LOGOUT);
    _cmdHandler->handle(_serverFd, hdr, nullptr);

    const auto resp = readResponse(0);
    EXPECT_EQ(resp.payload_length, 0u);
}

TEST_F(LoginLogoutTest, Logout_WhenLoggedIn_MarksUserDisconnected) {
    doLogin("alice");
    doLogout();

    const auto userOpt = _store.findUserByName("alice");
    ASSERT_TRUE(userOpt.has_value());
    EXPECT_FALSE(userOpt->get().is_connected);
}

TEST_F(LoginLogoutTest, Logout_WhenLoggedIn_UserStillExistsInStore) {
    doLogin("alice");
    doLogout();

    EXPECT_EQ(_store.getUsers().size(), 1u);
    EXPECT_TRUE(_store.findUserByName("alice").has_value());
}

// CMD_LOGOUT — guard: not logged in (security: subject says non-logged users
//             cannot perform actions)

TEST_F(LoginLogoutTest, Logout_WhenNotLoggedIn_ReturnsNotLoggedIn) {
    auto hdr = makeHeader(CommandCode::CMD_LOGOUT);
    _cmdHandler->handle(_serverFd, hdr, nullptr);

    const auto resp = readResponse(0);
    EXPECT_EQ(resp.status_code,
              static_cast<uint16_t>(StatusCode::STATUS_ERROR_NOT_LOGGED_IN));
}

TEST_F(LoginLogoutTest, Logout_WhenNotLoggedIn_CommandCodePreserved) {
    auto hdr = makeHeader(CommandCode::CMD_LOGOUT);
    _cmdHandler->handle(_serverFd, hdr, nullptr);

    const auto resp = readResponse(0);
    EXPECT_EQ(resp.command_code,
              static_cast<uint16_t>(CommandCode::CMD_LOGOUT));
}

// onDisconnect — same logout path, no response (socket closed unexpectedly)

TEST_F(LoginLogoutTest, Disconnect_WhenNotLoggedIn_DoesNotCrash) {
    EXPECT_NO_THROW(_cmdHandler->onDisconnect(_serverFd));
}

TEST_F(LoginLogoutTest, Disconnect_WhenLoggedIn_MarksUserDisconnected) {
    doLogin("alice");
    _cmdHandler->onDisconnect(_serverFd);

    const auto userOpt = _store.findUserByName("alice");
    ASSERT_TRUE(userOpt.has_value());
    EXPECT_FALSE(userOpt->get().is_connected);
}

TEST_F(LoginLogoutTest, Disconnect_WhenLoggedIn_UserStillExistsInStore) {
    doLogin("alice");
    _cmdHandler->onDisconnect(_serverFd);

    EXPECT_TRUE(_store.findUserByName("alice").has_value());
}

TEST_F(LoginLogoutTest, Disconnect_WhenLoggedIn_SendsNoResponseToClient) {
    doLogin("alice");
    // outgoing buffer is now empty (doLogin drained the response)
    _cmdHandler->onDisconnect(_serverFd);

    // Flush: nothing should be written
    _clientHandler->onWritable(_serverFd);

    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(_clientFd, &fds);
    timeval tv{0, 0};
    const int ready = select(_clientFd + 1, &fds, nullptr, nullptr, &tv);
    EXPECT_EQ(ready, 0);
}

TEST_F(LoginLogoutTest, Disconnect_AfterDisconnect_SecondCallDoesNotCrash) {
    doLogin("alice");
    _cmdHandler->onDisconnect(_serverFd);
    // Second call with the same fd should be a no-op
    EXPECT_NO_THROW(_cmdHandler->onDisconnect(_serverFd));
}

// Security (from subject): non-logged users cannot issue any command

TEST_F(LoginLogoutTest, Security_AnyCommandWithoutLogin_ReturnsNotLoggedIn) {
    // CMD_USERS is representative of "any protected command"
    auto hdr = makeHeader(CommandCode::CMD_USERS);
    _cmdHandler->handle(_serverFd, hdr, nullptr);

    const auto resp = readResponse(0);
    EXPECT_EQ(resp.status_code,
              static_cast<uint16_t>(StatusCode::STATUS_ERROR_NOT_LOGGED_IN));
}

TEST_F(LoginLogoutTest, Security_CommandWithoutLogin_ResponseHasCorrectCode) {
    auto hdr = makeHeader(CommandCode::CMD_USERS);
    _cmdHandler->handle(_serverFd, hdr, nullptr);

    const auto resp = readResponse(0);
    EXPECT_EQ(resp.command_code,
              static_cast<uint16_t>(CommandCode::CMD_USERS));
}

TEST_F(LoginLogoutTest, Security_UnknownCommandAfterLogin_ReturnsErrorUnknown) {
    doLogin("alice");

    mtp_header_t hdr{};
    hdr.signature = MTP_SIGNATURE;
    hdr.packet_type = static_cast<uint8_t>(PacketType::PACKET_REQUEST);
    hdr.command_code = 0xFFFF;
    hdr.status_code = 0;
    hdr.payload_length = 0;
    _cmdHandler->handle(_serverFd, hdr, nullptr);

    const auto resp = readResponse(0);
    EXPECT_EQ(resp.status_code,
              static_cast<uint16_t>(StatusCode::STATUS_ERROR_UNKNOWN));
}

// Broadcast: EVT_USER_LOGGED_IN sent to already-connected peers

TEST_F(TwoClientLoginTest, Broadcast_Login_OtherClientReceivesLoggedInEvent) {
    // Client 1 logs in first
    doLogin(_serverFd1, _clientFd1, "alice");

    // Client 2 logs in; client 1 should receive EVT_USER_LOGGED_IN
    auto hdr = makeHeader(CommandCode::CMD_LOGIN, sizeof(req_login_t));
    auto payload = makeLoginPayload("bob");
    _cmdHandler->handle(_serverFd2, hdr,
                        reinterpret_cast<const uint8_t*>(&payload));

    // Flush both sockets
    _clientHandler->onWritable(_serverFd1);
    _clientHandler->onWritable(_serverFd2);

    // Drain client 2's own login response
    mtp_header_t resp2{};
    read(_clientFd2, &resp2, sizeof(resp2));
    resp2 = networkToHostHeader(resp2);
    ASSERT_EQ(resp2.status_code, static_cast<uint16_t>(StatusCode::STATUS_OK));
    // Drain the resp_login_t payload
    std::vector<uint8_t> drain(resp2.payload_length);
    if (resp2.payload_length > 0)
        read(_clientFd2, drain.data(), drain.size());

    // Client 1 should now have an event packet
    mtp_header_t evt{};
    const ssize_t n = read(_clientFd1, &evt, sizeof(evt));
    ASSERT_EQ(n, static_cast<ssize_t>(sizeof(evt)));
    evt = networkToHostHeader(evt);

    EXPECT_EQ(evt.packet_type,
              static_cast<uint8_t>(PacketType::PACKET_EVENT));
    EXPECT_EQ(evt.command_code,
              static_cast<uint16_t>(CommandCode::EVT_USER_LOGGED_IN));
}

TEST_F(TwoClientLoginTest,
       Broadcast_Login_SenderDoesNotReceiveOwnLoggedInEvent) {
    // Client 1 logs in: no other clients yet → no broadcast to anyone
    auto hdr = makeHeader(CommandCode::CMD_LOGIN, sizeof(req_login_t));
    auto payload = makeLoginPayload("alice");
    _cmdHandler->handle(_serverFd1, hdr,
                        reinterpret_cast<const uint8_t*>(&payload));

    _clientHandler->onWritable(_serverFd1);

    // Drain only the login response (header + payload)
    mtp_header_t loginResp{};
    read(_clientFd1, &loginResp, sizeof(loginResp));
    loginResp = networkToHostHeader(loginResp);
    ASSERT_EQ(loginResp.status_code,
              static_cast<uint16_t>(StatusCode::STATUS_OK));
    if (loginResp.payload_length > 0) {
        std::vector<uint8_t> buf(loginResp.payload_length);
        read(_clientFd1, buf.data(), buf.size());
    }

    // Nothing else should arrive for client 1
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(_clientFd1, &fds);
    timeval tv{0, 0};
    EXPECT_EQ(select(_clientFd1 + 1, &fds, nullptr, nullptr, &tv), 0);
}

TEST_F(TwoClientLoginTest, Broadcast_Logout_OtherClientReceivesLoggedOutEvent) {
    doLogin(_serverFd1, _clientFd1, "alice");
    doLogin(_serverFd2, _clientFd2, "bob");

    // Alice logs out
    auto hdr = makeHeader(CommandCode::CMD_LOGOUT);
    _cmdHandler->handle(_serverFd1, hdr, nullptr);

    // Flush both
    _clientHandler->onWritable(_serverFd1);
    _clientHandler->onWritable(_serverFd2);

    // Drain alice's logout response
    mtp_header_t logoutResp{};
    read(_clientFd1, &logoutResp, sizeof(logoutResp));

    // Bob should receive EVT_USER_LOGGED_OUT
    mtp_header_t evt{};
    const ssize_t n = read(_clientFd2, &evt, sizeof(evt));
    ASSERT_EQ(n, static_cast<ssize_t>(sizeof(evt)));
    evt = networkToHostHeader(evt);

    EXPECT_EQ(evt.packet_type,
              static_cast<uint8_t>(PacketType::PACKET_EVENT));
    EXPECT_EQ(evt.command_code,
              static_cast<uint16_t>(CommandCode::EVT_USER_LOGGED_OUT));
}

TEST_F(TwoClientLoginTest,
       Broadcast_Logout_EventPayloadContainsCorrectUserInfo) {
    doLogin(_serverFd1, _clientFd1, "alice");
    doLogin(_serverFd2, _clientFd2, "bob");

    // Alice logs out
    auto hdr = makeHeader(CommandCode::CMD_LOGOUT);
    _cmdHandler->handle(_serverFd1, hdr, nullptr);

    _clientHandler->onWritable(_serverFd1);
    _clientHandler->onWritable(_serverFd2);

    // Drain alice's logout response
    mtp_header_t logoutResp{};
    read(_clientFd1, &logoutResp, sizeof(logoutResp));

    // Read event header + payload on bob's side
    mtp_header_t evtHdr{};
    read(_clientFd2, &evtHdr, sizeof(evtHdr));
    evtHdr = networkToHostHeader(evtHdr);

    ASSERT_EQ(evtHdr.payload_length, sizeof(evt_user_status_t));

    evt_user_status_t evtPayload{};
    read(_clientFd2, &evtPayload, sizeof(evtPayload));
    EXPECT_STREQ(evtPayload.user_name, "alice");
    EXPECT_GT(std::strlen(evtPayload.user_uuid), 0u);
}
