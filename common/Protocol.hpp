#pragma once

#include <netinet/in.h>

#include <cstdint>

#include "Constants.hpp"
#include "Socket.hpp"

enum class PacketType : uint8_t {
    PACKET_REQUEST = 0x01,
    PACKET_RESPONSE = 0x02,
    PACKET_EVENT = 0x03
};

enum class CommandCode : uint16_t {
    CMD_LOGIN = 0x0001,
    CMD_LOGOUT = 0x0002,

    CMD_USERS = 0x0010,
    CMD_USER = 0x0011,

    CMD_SEND = 0x0020,
    CMD_MESSAGES = 0x0021,

    CMD_SUBSCRIBE = 0x0030,
    CMD_SUBSCRIBED = 0x0031,
    CMD_UNSUBSCRIBE = 0x0032,

    CMD_CREATE_TEAM = 0x0040,
    CMD_CREATE_CHANNEL = 0x0041,
    CMD_CREATE_THREAD = 0x0042,
    CMD_CREATE_REPLY = 0x0043,

    CMD_LIST_TEAMS = 0x0050,
    CMD_LIST_CHANNELS = 0x0051,
    CMD_LIST_THREADS = 0x0052,
    CMD_LIST_REPLIES = 0x0053,

    CMD_INFO_USER = 0x0060,
    CMD_INFO_TEAM = 0x0061,
    CMD_INFO_CHANNEL = 0x0062,
    CMD_INFO_THREAD = 0x0063,

    EVT_MESSAGE_RECEIVED = 0x0100,
    EVT_TEAM_CREATED = 0x0101,
    EVT_CHANNEL_CREATED = 0x0102,
    EVT_THREAD_CREATED = 0x0103,
    EVT_REPLY_CREATED = 0x0104,
    EVT_USER_LOGGED_IN = 0x0105,
    EVT_USER_LOGGED_OUT = 0x0106
};

// NOLINTNEXTLINE(performance-enum-size)
enum class StatusCode : uint16_t {
    STATUS_OK = 0x0000,
    STATUS_ERROR_UNKNOWN = 0x0001,
    STATUS_ERROR_NOT_LOGGED_IN = 0x0002,
    STATUS_ERROR_ALREADY_LOGGED = 0x0003,
    STATUS_ERROR_NOT_FOUND = 0x0004,
    STATUS_ERROR_ALREADY_EXISTS = 0x0005,
    STATUS_ERROR_NOT_SUBSCRIBED = 0x0006,
    STATUS_ERROR_UNAUTHORIZED = 0x0007,
    STATUS_ERROR_BAD_REQUEST = 0x0008
};

#pragma pack(push, 1)
// NOLINTBEGIN(modernize-avoid-c-arrays, cppcoreguidelines-avoid-c-arrays)
struct mtp_header_t {
    uint16_t signature;
    uint8_t packet_type;
    uint8_t reserved;
    uint16_t command_code;
    uint16_t status_code;
    uint32_t payload_length;
};

// CMD_LOGIN
struct req_login_t {
    char user_name[MAX_NAME_LENGTH];
};

// CMD_USER
struct req_user_t {
    char user_uuid[UUID_LENGTH];
};

// CMD_SEND
struct req_send_t {
    char receiver_uuid[UUID_LENGTH];
    char body[MAX_BODY_LENGTH];
};

// CMD_MESSAGES
struct req_messages_t {
    char user_uuid[UUID_LENGTH];
};

// CMD_SUBSCRIBE / CMD_UNSUBSCRIBE
struct req_subscribe_t {
    char team_uuid[UUID_LENGTH];
};

// CMD_SUBSCRIBED
// payload_length == 0: "list users subscribed to this team"
// payload_length == UUID_LENGTH: "list all subscribed teams"
struct req_subscribed_t {
    char team_uuid[UUID_LENGTH];
};

// CMD_CREATE_TEAM
struct req_create_team_t {
    char name[MAX_NAME_LENGTH];
    char description[MAX_DESCRIPTION_LENGTH];
};

// CMD_CREATE_CHANNEL
struct req_create_channel_t {
    char team_uuid[UUID_LENGTH];
    char name[MAX_NAME_LENGTH];
    char description[MAX_DESCRIPTION_LENGTH];
};

// CMD_CREATE_THREAD
struct req_create_thread_t {
    char team_uuid[UUID_LENGTH];
    char channel_uuid[UUID_LENGTH];
    char title[MAX_NAME_LENGTH];
    char body[MAX_BODY_LENGTH];
};

// CMD_CREATE_REPLY
struct req_create_reply_t {
    char team_uuid[UUID_LENGTH];
    char channel_uuid[UUID_LENGTH];
    char thread_uuid[UUID_LENGTH];
    char body[MAX_BODY_LENGTH];
};

// CMD_LIST_CHANNELS
struct req_list_channels_t {
    char team_uuid[UUID_LENGTH];
};

// CMD_LIST_THREADS
struct req_list_threads_t {
    char team_uuid[UUID_LENGTH];
    char channel_uuid[UUID_LENGTH];
};

// CMD_LIST_REPLIES
struct req_list_replies_t {
    char team_uuid[UUID_LENGTH];
    char channel_uuid[UUID_LENGTH];
    char thread_uuid[UUID_LENGTH];
};

// CMD_INFO_TEAM
struct req_info_team_t {
    char team_uuid[UUID_LENGTH];
};

// CMD_INFO_CHANNEL
struct req_info_channel_t {
    char team_uuid[UUID_LENGTH];
    char channel_uuid[UUID_LENGTH];
};

// CMD_INFO_THREAD
struct req_info_thread_t {
    char team_uuid[UUID_LENGTH];
    char channel_uuid[UUID_LENGTH];
    char thread_uuid[UUID_LENGTH];
};
// CMD_LOGIN / CMD_INFO_USER response
struct resp_login_t {
    char user_uuid[UUID_LENGTH];
    char user_name[MAX_NAME_LENGTH];
};

// CMD_USER response
struct resp_user_t {
    char user_uuid[UUID_LENGTH];
    char user_name[MAX_NAME_LENGTH];
    uint8_t is_logged_in;
};

// Single message entry
struct resp_message_t {
    char sender_uuid[UUID_LENGTH];
    uint64_t timestamp;
    char body[MAX_BODY_LENGTH];
};

// Team entry
struct resp_team_t {
    char uuid[UUID_LENGTH];
    char name[MAX_NAME_LENGTH];
    char description[MAX_DESCRIPTION_LENGTH];
};

// Channel entry
struct resp_channel_t {
    char uuid[UUID_LENGTH];
    char name[MAX_NAME_LENGTH];
    char description[MAX_DESCRIPTION_LENGTH];
};

// Thread entry
struct resp_thread_t {
    char uuid[UUID_LENGTH];
    char creator_uuid[UUID_LENGTH];
    uint64_t timestamp;
    char title[MAX_NAME_LENGTH];
    char body[MAX_BODY_LENGTH];
};

// Reply entry
struct resp_reply_t {
    char uuid[UUID_LENGTH];
    char thread_uuid[UUID_LENGTH];
    char creator_uuid[UUID_LENGTH];
    uint64_t timestamp;
    char body[MAX_BODY_LENGTH];
};

// EVT_MESSAGE_RECEIVED
struct evt_message_received_t {
    char sender_uuid[UUID_LENGTH];
    char body[MAX_BODY_LENGTH];
};

// EVT_TEAM_CREATED -> resp_team_t

// EVT_CHANNEL_CREATED
struct evt_channel_created_t {
    char team_uuid[UUID_LENGTH];
    char uuid[UUID_LENGTH];
    char name[MAX_NAME_LENGTH];
    char description[MAX_DESCRIPTION_LENGTH];
};

// EVT_THREAD_CREATED
struct evt_thread_created_t {
    char team_uuid[UUID_LENGTH];
    char channel_uuid[UUID_LENGTH];
    char uuid[UUID_LENGTH];
    char creator_uuid[UUID_LENGTH];
    uint64_t timestamp;
    char title[MAX_NAME_LENGTH];
    char body[MAX_BODY_LENGTH];
};

// EVT_REPLY_CREATED
struct evt_reply_created_t {
    char team_uuid[UUID_LENGTH];
    char channel_uuid[UUID_LENGTH];
    char thread_uuid[UUID_LENGTH];
    char creator_uuid[UUID_LENGTH];
    char body[MAX_BODY_LENGTH];
};

// EVT_USER_LOGGED_IN / EVT_USER_LOGGED_OUT
struct evt_user_status_t {
    char user_uuid[UUID_LENGTH];
    char user_name[MAX_NAME_LENGTH];
};

// NOLINTEND(modernize-avoid-c-arrays, cppcoreguidelines-avoid-c-arrays)
#pragma pack(pop)

inline mtp_header_t networkToHostHeader(mtp_header_t header) {
    header.signature = Socket::networkToHost16(header.signature);
    header.command_code = Socket::networkToHost16(header.command_code);
    header.status_code = Socket::networkToHost16(header.status_code);
    header.payload_length = Socket::networkToHost32(header.payload_length);

    return header;
}

inline mtp_header_t hostToNetworkHeader(mtp_header_t header) {
    header.signature = Socket::hostToNetwork16(header.signature);
    header.command_code = Socket::hostToNetwork16(header.command_code);
    header.status_code = Socket::hostToNetwork16(header.status_code);
    header.payload_length = Socket::hostToNetwork32(header.payload_length);

    return header;
}
