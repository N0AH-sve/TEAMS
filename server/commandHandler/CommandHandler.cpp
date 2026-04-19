#include "CommandHandler.hpp"

#include <uuid/uuid.h>

#include <array>

#include "../clientHandler/ClientHandler.hpp"
#include "DataStore.hpp"
#include "Protocol.hpp"

CommandHandler::CommandHandler(DataStore& store, ClientHandler& handler)
    : _dataStore(store), _clientHandler(handler) {
    _initHandlers();
}

void CommandHandler::_initHandlers() {
    _handlers[CommandCode::CMD_LOGIN] =
        [this](int fd, const mtp_header_t& header, const uint8_t* payload) {
            _handleLogin(fd, header, payload);
        };
    _handlers[CommandCode::CMD_LOGOUT] = [this](int fd, const mtp_header_t&,
                                                const uint8_t*) {
        _handleLogout(fd);
    };
    _handlers[CommandCode::CMD_USERS] = [this](int fd, const mtp_header_t&,
                                               const uint8_t*) {
        _handleUsers(fd);
    };
    _handlers[CommandCode::CMD_USER] = [this](int fd, const mtp_header_t&,
                                              const uint8_t* payload) {
        _handleUser(fd, payload);
    };
    _handlers[CommandCode::CMD_SEND] = [this](int fd, const mtp_header_t&,
                                              const uint8_t* payload) {
        _handleSend(fd, payload);
    };
    _handlers[CommandCode::CMD_MESSAGES] = [this](int fd, const mtp_header_t&,
                                                  const uint8_t* payload) {
        _handleMessages(fd, payload);
    };
    _handlers[CommandCode::CMD_SUBSCRIBE] = [this](int fd, const mtp_header_t&,
                                                   const uint8_t* payload) {
        _handleSubscribe(fd, payload);
    };
    _handlers[CommandCode::CMD_SUBSCRIBED] =
        [this](int fd, const mtp_header_t& header, const uint8_t* payload) {
            _handleSubscribed(fd, header, payload);
        };
    _handlers[CommandCode::CMD_UNSUBSCRIBE] =
        [this](int fd, const mtp_header_t&, const uint8_t* payload) {
            _handleUnsubscribe(fd, payload);
        };
    _handlers[CommandCode::CMD_CREATE_TEAM] =
        [this](int fd, const mtp_header_t&, const uint8_t* payload) {
            _handleCreateTeam(fd, payload);
        };
    _handlers[CommandCode::CMD_CREATE_CHANNEL] =
        [this](int fd, const mtp_header_t&, const uint8_t* payload) {
            _handleCreateChannel(fd, payload);
        };
    _handlers[CommandCode::CMD_CREATE_THREAD] =
        [this](int fd, const mtp_header_t&, const uint8_t* payload) {
            _handleCreateThread(fd, payload);
        };
    _handlers[CommandCode::CMD_CREATE_REPLY] =
        [this](int fd, const mtp_header_t&, const uint8_t* payload) {
            _handleCreateReply(fd, payload);
        };
    _handlers[CommandCode::CMD_LIST_TEAMS] = [this](int fd, const mtp_header_t&,
                                                    const uint8_t*) {
        _handleListTeams(fd);
    };
    _handlers[CommandCode::CMD_LIST_CHANNELS] =
        [this](int fd, const mtp_header_t&, const uint8_t* payload) {
            _handleListChannels(fd, payload);
        };
    _handlers[CommandCode::CMD_LIST_THREADS] =
        [this](int fd, const mtp_header_t&, const uint8_t* payload) {
            _handleListThreads(fd, payload);
        };
    _handlers[CommandCode::CMD_LIST_REPLIES] =
        [this](int fd, const mtp_header_t&, const uint8_t* payload) {
            _handleListReplies(fd, payload);
        };
    _handlers[CommandCode::CMD_INFO_USER] = [this](int fd, const mtp_header_t&,
                                                   const uint8_t*) {
        _handleInfoUser(fd);
    };
    _handlers[CommandCode::CMD_INFO_TEAM] = [this](int fd, const mtp_header_t&,
                                                   const uint8_t* payload) {
        _handleInfoTeam(fd, payload);
    };
    _handlers[CommandCode::CMD_INFO_CHANNEL] =
        [this](int fd, const mtp_header_t&, const uint8_t* payload) {
            _handleInfoChannel(fd, payload);
        };
    _handlers[CommandCode::CMD_INFO_THREAD] =
        [this](int fd, const mtp_header_t&, const uint8_t* payload) {
            _handleInfoThread(fd, payload);
        };
}

mtp_header_t CommandHandler::_makeHeader(const PacketType packetType,
                                         const CommandCode command,
                                         const StatusCode status,
                                         const uint32_t payloadLength) {
    mtp_header_t header{};
    header.signature = MTP_SIGNATURE;
    header.packet_type = static_cast<uint8_t>(packetType);
    header.reserved = 0;
    header.command_code = static_cast<uint16_t>(command);
    header.status_code = static_cast<uint16_t>(status);
    header.payload_length = payloadLength;
    return header;
}

void CommandHandler::handle(const int fd, const mtp_header_t& header,
                            const uint8_t* payload) {
    const auto command = static_cast<CommandCode>(header.command_code);
    const auto handler = _handlers.find(command);

    if (handler == _handlers.end()) {
        const auto response = _makeHeader(PacketType::PACKET_RESPONSE, command,
                                          StatusCode::STATUS_ERROR_UNKNOWN, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    if (command != CommandCode::CMD_LOGIN &&
        command != CommandCode::CMD_LOGOUT && !_requireLoggedIn(fd, command)) {
        return;
    }

    handler->second(fd, header, payload);
}

void CommandHandler::onDisconnect(const int fd) { _doLogout(fd, false); }

bool CommandHandler::_requireLoggedIn(const int fd, const CommandCode cmd) {
    if (_fdToUuid.contains(fd)) {
        return true;
    }
    const auto response =
        _makeHeader(PacketType::PACKET_RESPONSE, cmd,
                    StatusCode::STATUS_ERROR_NOT_LOGGED_IN, 0);
    _clientHandler.get().send(fd, response, nullptr);
    return false;
}

void CommandHandler::_sendError(const int fd, const CommandCode cmd,
                                const StatusCode status) {
    const auto response =
        _makeHeader(PacketType::PACKET_RESPONSE, cmd, status, 0);
    _clientHandler.get().send(fd, response, nullptr);
}

std::string CommandHandler::_generateUuid() {
    uuid_t rawUuid;
    std::array<char, UUID_LENGTH> buf{};
    uuid_generate(&rawUuid[0]);
    uuid_unparse_lower(&rawUuid[0], buf.data());
    return {buf.data()};
}

bool CommandHandler::_requireSubscribed(const int fd, const CommandCode cmd,
                                        const std::string& teamUuid) {
    if (_dataStore.get().isInTeam(_fdToUuid.at(fd), teamUuid)) {
        return true;
    }
    _sendError(fd, cmd, StatusCode::STATUS_ERROR_NOT_SUBSCRIBED);
    return false;
}

void CommandHandler::_broadcastToLoggedIn(const int excludeFd,
                                          const mtp_header_t& header,
                                          const void* payload) {
    for (const auto& [fd, _] : _fdToUuid) {
        if (fd == excludeFd) {
            continue;
        }
        _clientHandler.get().send(fd, header, payload);
    }
}

void CommandHandler::_broadcastToTeamSubscribers(const int excludeFd,
                                                 const std::string& teamUuid,
                                                 const mtp_header_t& header,
                                                 const void* payload) {
    for (const auto& [fd, userUuid] : _fdToUuid) {
        if (fd == excludeFd) {
            continue;
        }
        if (_dataStore.get().isInTeam(userUuid, teamUuid)) {
            _clientHandler.get().send(fd, header, payload);
        }
    }
}
