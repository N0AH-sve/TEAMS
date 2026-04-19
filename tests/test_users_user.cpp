/*
** EPITECH PROJECT, 2026
** MyTeams
** File description:
** Google Tests for CMD_USERS / CMD_USER (issue #13)
*/

#include <gtest/gtest.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <unistd.h>

#include <algorithm>
#include <cstring>
#include <vector>

#include "CommandHandler.hpp"
#include "ClientHandler.hpp"
#include "DataStore.hpp"
#include "Protocol.hpp"
#include "Constants.hpp"
#include "User.hpp"

// ─── Fixture ─────────────────────────────────────────────────────────────────

class UsersCommandTest : public ::testing::Test {
  protected:
    void SetUp() override {
        int fds[2];
        ASSERT_EQ(socketpair(AF_UNIX, SOCK_STREAM, 0, fds), 0);

        Socket serverSocket(fds[0]);
        _serverFd = serverSocket.fd();
        _clientFd = fds[1];

        _clientHandler = std::make_unique<ClientHandler>(_store);
        _cmdHandler = std::make_unique<CommandHandler>(_store, *_clientHandler);
        _clientHandler->onConnect(std::move(serverSocket));
    }

    void TearDown() override {
        _cmdHandler.reset();
        _clientHandler.reset();
        if (_clientFd >= 0) {
            close(_clientFd);
            _clientFd = -1;
        }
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

    // Flush outgoing buffer then read one response header from the client side.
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

    // Perform a full login and drain the response.
    void doLogin(const char* name) {
        auto hdr = makeHeader(CommandCode::CMD_LOGIN, sizeof(req_login_t));
        auto payload = makeLoginPayload(name);
        _cmdHandler->handle(_serverFd, hdr,
                            reinterpret_cast<const uint8_t*>(&payload));
        readResponse(sizeof(resp_login_t));
    }

    // Insert a user directly into the DataStore (bypasses CMD_LOGIN).
    void addUserToStore(const std::string& uuid, const std::string& name,
                        bool connected = false) {
        User u;
        u.uuid = uuid;
        u.name = name;
        u.is_connected = connected;
        _store.addUser(u);
    }

    int _serverFd = -1;
    int _clientFd = -1;
    DataStore _store;
    std::unique_ptr<ClientHandler> _clientHandler;
    std::unique_ptr<CommandHandler> _cmdHandler;
};

// ─── Guards — CMD_USERS (not logged in) ──────────────────────────────────────

TEST_F(UsersCommandTest, Users_NotLoggedIn_ReturnsNotLoggedIn) {
    auto hdr = makeHeader(CommandCode::CMD_USERS);
    _cmdHandler->handle(_serverFd, hdr, nullptr);

    const auto resp = readResponse(0);
    EXPECT_EQ(resp.status_code,
              static_cast<uint16_t>(StatusCode::STATUS_ERROR_NOT_LOGGED_IN));
}

TEST_F(UsersCommandTest, Users_NotLoggedIn_CommandCodePreserved) {
    auto hdr = makeHeader(CommandCode::CMD_USERS);
    _cmdHandler->handle(_serverFd, hdr, nullptr);

    const auto resp = readResponse(0);
    EXPECT_EQ(resp.command_code,
              static_cast<uint16_t>(CommandCode::CMD_USERS));
}

TEST_F(UsersCommandTest, Users_NotLoggedIn_NoPayload) {
    auto hdr = makeHeader(CommandCode::CMD_USERS);
    _cmdHandler->handle(_serverFd, hdr, nullptr);

    const auto resp = readResponse(0);
    EXPECT_EQ(resp.payload_length, 0u);
}

// ─── Guards — CMD_USER (not logged in) ───────────────────────────────────────

TEST_F(UsersCommandTest, User_NotLoggedIn_ReturnsNotLoggedIn) {
    req_user_t req{};
    std::strncpy(req.user_uuid, "some-uuid", UUID_LENGTH - 1);

    auto hdr = makeHeader(CommandCode::CMD_USER, sizeof(req_user_t));
    _cmdHandler->handle(_serverFd, hdr,
                        reinterpret_cast<const uint8_t*>(&req));

    const auto resp = readResponse(0);
    EXPECT_EQ(resp.status_code,
              static_cast<uint16_t>(StatusCode::STATUS_ERROR_NOT_LOGGED_IN));
}

TEST_F(UsersCommandTest, User_NotLoggedIn_CommandCodePreserved) {
    req_user_t req{};
    std::strncpy(req.user_uuid, "some-uuid", UUID_LENGTH - 1);

    auto hdr = makeHeader(CommandCode::CMD_USER, sizeof(req_user_t));
    _cmdHandler->handle(_serverFd, hdr,
                        reinterpret_cast<const uint8_t*>(&req));

    const auto resp = readResponse(0);
    EXPECT_EQ(resp.command_code,
              static_cast<uint16_t>(CommandCode::CMD_USER));
}

// ─── CMD_USERS — iterate all users ───────────────────────────────────────────

TEST_F(UsersCommandTest, Users_SingleUser_ReturnsStatusOk) {
    doLogin("alice");

    auto hdr = makeHeader(CommandCode::CMD_USERS);
    _cmdHandler->handle(_serverFd, hdr, nullptr);

    const auto resp = readResponse(sizeof(resp_user_t));
    EXPECT_EQ(resp.status_code, static_cast<uint16_t>(StatusCode::STATUS_OK));
}

TEST_F(UsersCommandTest, Users_SingleUser_CommandCodePreserved) {
    doLogin("alice");

    auto hdr = makeHeader(CommandCode::CMD_USERS);
    _cmdHandler->handle(_serverFd, hdr, nullptr);

    const auto resp = readResponse(sizeof(resp_user_t));
    EXPECT_EQ(resp.command_code,
              static_cast<uint16_t>(CommandCode::CMD_USERS));
}

// ─── CMD_USERS — N * sizeof(resp_user_t) payload ─────────────────────────────

TEST_F(UsersCommandTest, Users_SingleUser_PayloadLengthIsOnceRespUserT) {
    doLogin("alice");

    auto hdr = makeHeader(CommandCode::CMD_USERS);
    _cmdHandler->handle(_serverFd, hdr, nullptr);

    const auto resp = readResponse(0);
    EXPECT_EQ(resp.payload_length, sizeof(resp_user_t));

    std::vector<uint8_t> buf(resp.payload_length);
    read(_clientFd, buf.data(), buf.size());
}

TEST_F(UsersCommandTest, Users_MultipleUsers_PayloadLengthMatchesCount) {
    doLogin("alice");
    addUserToStore("uuid-bob", "bob", false);
    addUserToStore("uuid-charlie", "charlie", true);

    auto hdr = makeHeader(CommandCode::CMD_USERS);
    _cmdHandler->handle(_serverFd, hdr, nullptr);

    const auto resp = readResponse(0);
    EXPECT_EQ(resp.payload_length, 3 * sizeof(resp_user_t));

    std::vector<uint8_t> buf(resp.payload_length);
    read(_clientFd, buf.data(), buf.size());
}

TEST_F(UsersCommandTest, Users_SingleUser_EntryContainsCorrectName) {
    doLogin("alice");

    auto hdr = makeHeader(CommandCode::CMD_USERS);
    _cmdHandler->handle(_serverFd, hdr, nullptr);

    readResponse(0);

    resp_user_t entry{};
    read(_clientFd, &entry, sizeof(entry));
    EXPECT_STREQ(entry.user_name, "alice");
}

TEST_F(UsersCommandTest, Users_SingleUser_EntryContainsNonEmptyUuid) {
    doLogin("alice");

    auto hdr = makeHeader(CommandCode::CMD_USERS);
    _cmdHandler->handle(_serverFd, hdr, nullptr);

    readResponse(0);

    resp_user_t entry{};
    read(_clientFd, &entry, sizeof(entry));
    EXPECT_GT(std::strlen(entry.user_uuid), 0u);
}

TEST_F(UsersCommandTest, Users_LoggedInUser_IsLoggedInFlagSet) {
    doLogin("alice");

    auto hdr = makeHeader(CommandCode::CMD_USERS);
    _cmdHandler->handle(_serverFd, hdr, nullptr);

    readResponse(0);

    resp_user_t entry{};
    read(_clientFd, &entry, sizeof(entry));
    EXPECT_EQ(entry.is_logged_in, 1);
}

TEST_F(UsersCommandTest, Users_DisconnectedUser_IsLoggedInFlagNotSet) {
    doLogin("alice");
    addUserToStore("uuid-bob", "bob", false);

    auto hdr = makeHeader(CommandCode::CMD_USERS);
    _cmdHandler->handle(_serverFd, hdr, nullptr);

    readResponse(0);

    std::vector<resp_user_t> entries(2);
    read(_clientFd, entries.data(), 2 * sizeof(resp_user_t));

    auto it = std::find_if(entries.begin(), entries.end(),
                           [](const resp_user_t& e) {
                               return std::strcmp(e.user_name, "bob") == 0;
                           });
    ASSERT_NE(it, entries.end());
    EXPECT_EQ(it->is_logged_in, 0);
}

TEST_F(UsersCommandTest, Users_MultipleUsers_AllEntriesPresent) {
    doLogin("alice");
    addUserToStore("uuid-bob", "bob", false);
    addUserToStore("uuid-charlie", "charlie", true);

    auto hdr = makeHeader(CommandCode::CMD_USERS);
    _cmdHandler->handle(_serverFd, hdr, nullptr);

    readResponse(0);

    std::vector<resp_user_t> entries(3);
    read(_clientFd, entries.data(), 3 * sizeof(resp_user_t));

    std::vector<std::string> names;
    for (const auto& e : entries)
        names.emplace_back(e.user_name);

    EXPECT_NE(std::find(names.begin(), names.end(), "alice"), names.end());
    EXPECT_NE(std::find(names.begin(), names.end(), "bob"), names.end());
    EXPECT_NE(std::find(names.begin(), names.end(), "charlie"), names.end());
}

// ─── CMD_USER — look up by uuid ──────────────────────────────────────────────

TEST_F(UsersCommandTest, User_UnknownUuid_ReturnsNotFound) {
    doLogin("alice");

    req_user_t req{};
    std::strncpy(req.user_uuid, "00000000-0000-0000-0000-000000000000",
                 UUID_LENGTH);

    auto hdr = makeHeader(CommandCode::CMD_USER, sizeof(req_user_t));
    _cmdHandler->handle(_serverFd, hdr,
                        reinterpret_cast<const uint8_t*>(&req));

    const auto resp = readResponse(0);
    EXPECT_EQ(resp.status_code,
              static_cast<uint16_t>(StatusCode::STATUS_ERROR_NOT_FOUND));
}

TEST_F(UsersCommandTest, User_UnknownUuid_CommandCodePreserved) {
    doLogin("alice");

    req_user_t req{};
    std::strncpy(req.user_uuid, "00000000-0000-0000-0000-000000000000",
                 UUID_LENGTH);

    auto hdr = makeHeader(CommandCode::CMD_USER, sizeof(req_user_t));
    _cmdHandler->handle(_serverFd, hdr,
                        reinterpret_cast<const uint8_t*>(&req));

    const auto resp = readResponse(0);
    EXPECT_EQ(resp.command_code,
              static_cast<uint16_t>(CommandCode::CMD_USER));
}

TEST_F(UsersCommandTest, User_UnknownUuid_NoPayloadOnError) {
    doLogin("alice");

    req_user_t req{};
    std::strncpy(req.user_uuid, "00000000-0000-0000-0000-000000000000",
                 UUID_LENGTH);

    auto hdr = makeHeader(CommandCode::CMD_USER, sizeof(req_user_t));
    _cmdHandler->handle(_serverFd, hdr,
                        reinterpret_cast<const uint8_t*>(&req));

    const auto resp = readResponse(0);
    EXPECT_EQ(resp.payload_length, 0u);
}

TEST_F(UsersCommandTest, User_KnownUuid_ReturnsStatusOk) {
    doLogin("alice");
    addUserToStore("uuid-bob", "bob", false);

    req_user_t req{};
    std::strncpy(req.user_uuid, "uuid-bob", UUID_LENGTH - 1);

    auto hdr = makeHeader(CommandCode::CMD_USER, sizeof(req_user_t));
    _cmdHandler->handle(_serverFd, hdr,
                        reinterpret_cast<const uint8_t*>(&req));

    const auto resp = readResponse(sizeof(resp_user_t));
    EXPECT_EQ(resp.status_code, static_cast<uint16_t>(StatusCode::STATUS_OK));
}

TEST_F(UsersCommandTest, User_KnownUuid_PayloadLengthIsOneRespUserT) {
    doLogin("alice");
    addUserToStore("uuid-bob", "bob", false);

    req_user_t req{};
    std::strncpy(req.user_uuid, "uuid-bob", UUID_LENGTH - 1);

    auto hdr = makeHeader(CommandCode::CMD_USER, sizeof(req_user_t));
    _cmdHandler->handle(_serverFd, hdr,
                        reinterpret_cast<const uint8_t*>(&req));

    const auto resp = readResponse(0);
    EXPECT_EQ(resp.payload_length, sizeof(resp_user_t));

    std::vector<uint8_t> buf(resp.payload_length);
    read(_clientFd, buf.data(), buf.size());
}

TEST_F(UsersCommandTest, User_KnownUuid_PayloadContainsCorrectName) {
    doLogin("alice");
    addUserToStore("uuid-bob", "bob", false);

    req_user_t req{};
    std::strncpy(req.user_uuid, "uuid-bob", UUID_LENGTH - 1);

    auto hdr = makeHeader(CommandCode::CMD_USER, sizeof(req_user_t));
    _cmdHandler->handle(_serverFd, hdr,
                        reinterpret_cast<const uint8_t*>(&req));

    readResponse(0);

    resp_user_t entry{};
    read(_clientFd, &entry, sizeof(entry));
    EXPECT_STREQ(entry.user_name, "bob");
}

TEST_F(UsersCommandTest, User_KnownUuid_PayloadContainsCorrectUuid) {
    doLogin("alice");
    addUserToStore("uuid-bob", "bob", false);

    req_user_t req{};
    std::strncpy(req.user_uuid, "uuid-bob", UUID_LENGTH - 1);

    auto hdr = makeHeader(CommandCode::CMD_USER, sizeof(req_user_t));
    _cmdHandler->handle(_serverFd, hdr,
                        reinterpret_cast<const uint8_t*>(&req));

    readResponse(0);

    resp_user_t entry{};
    read(_clientFd, &entry, sizeof(entry));
    EXPECT_STREQ(entry.user_uuid, "uuid-bob");
}

TEST_F(UsersCommandTest, User_KnownUuid_ConnectedUser_IsLoggedInFlagSet) {
    doLogin("alice");
    addUserToStore("uuid-bob", "bob", true);

    req_user_t req{};
    std::strncpy(req.user_uuid, "uuid-bob", UUID_LENGTH - 1);

    auto hdr = makeHeader(CommandCode::CMD_USER, sizeof(req_user_t));
    _cmdHandler->handle(_serverFd, hdr,
                        reinterpret_cast<const uint8_t*>(&req));

    readResponse(0);

    resp_user_t entry{};
    read(_clientFd, &entry, sizeof(entry));
    EXPECT_EQ(entry.is_logged_in, 1);
}

TEST_F(UsersCommandTest, User_KnownUuid_DisconnectedUser_IsLoggedInFlagNotSet) {
    doLogin("alice");
    addUserToStore("uuid-bob", "bob", false);

    req_user_t req{};
    std::strncpy(req.user_uuid, "uuid-bob", UUID_LENGTH - 1);

    auto hdr = makeHeader(CommandCode::CMD_USER, sizeof(req_user_t));
    _cmdHandler->handle(_serverFd, hdr,
                        reinterpret_cast<const uint8_t*>(&req));

    readResponse(0);

    resp_user_t entry{};
    read(_clientFd, &entry, sizeof(entry));
    EXPECT_EQ(entry.is_logged_in, 0);
}
