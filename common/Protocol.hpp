#pragma once

#include <netinet/in.h>

#include "Constants.hpp"

enum PacketType : uint8_t {
    PACKET_REQUEST = 0x01,
    PACKET_RESPONSE = 0x02,
    PACKET_EVENT = 0x03
};

enum CommandCode : uint16_t {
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

enum StatusCode : uint16_t {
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
typedef struct {
    uint16_t signature;
    uint8_t packet_type;
    uint8_t reserved;
    uint16_t command_code;
    uint16_t status_code;
    uint32_t payload_length;
} mtp_header_t;

// CMD_LOGIN
typedef struct {
    char user_name[MAX_NAME_LENGTH];
} req_login_t;

// CMD_USER
typedef struct {
    char user_uuid[UUID_LENGTH];
} req_user_t;

// CMD_SEND
typedef struct {
    char receiver_uuid[UUID_LENGTH];
    char body[MAX_BODY_LENGTH];
} req_send_t;

// CMD_MESSAGES
typedef struct {
    char user_uuid[UUID_LENGTH];
} req_messages_t;

// CMD_SUBSCRIBE / CMD_UNSUBSCRIBE
typedef struct {
    char team_uuid[UUID_LENGTH];
} req_subscribe_t;

// CMD_SUBSCRIBED
// payload_length == 0: "list users subscribed to this team"
// payload_length == UUID_LENGTH: "list all subscribed teams"
typedef struct {
    char team_uuid[UUID_LENGTH];
} req_subscribed_t;

// CMD_CREATE_TEAM
typedef struct {
    char name[MAX_NAME_LENGTH];
    char description[MAX_DESCRIPTION_LENGTH];
} req_create_team_t;

// CMD_CREATE_CHANNEL
typedef struct {
    char team_uuid[UUID_LENGTH];
    char name[MAX_NAME_LENGTH];
    char description[MAX_DESCRIPTION_LENGTH];
} req_create_channel_t;

// CMD_CREATE_THREAD
typedef struct {
    char team_uuid[UUID_LENGTH];
    char channel_uuid[UUID_LENGTH];
    char title[MAX_NAME_LENGTH];
    char body[MAX_BODY_LENGTH];
} req_create_thread_t;

// CMD_CREATE_REPLY
typedef struct {
    char team_uuid[UUID_LENGTH];
    char channel_uuid[UUID_LENGTH];
    char thread_uuid[UUID_LENGTH];
    char body[MAX_BODY_LENGTH];
} req_create_reply_t;

// CMD_LIST_CHANNELS
typedef struct {
    char team_uuid[UUID_LENGTH];
} req_list_channels_t;

// CMD_LIST_THREADS
typedef struct {
    char team_uuid[UUID_LENGTH];
    char channel_uuid[UUID_LENGTH];
} req_list_threads_t;

// CMD_LIST_REPLIES
typedef struct {
    char team_uuid[UUID_LENGTH];
    char channel_uuid[UUID_LENGTH];
    char thread_uuid[UUID_LENGTH];
} req_list_replies_t;

// CMD_INFO_TEAM
typedef struct {
    char team_uuid[UUID_LENGTH];
} req_info_team_t;

// CMD_INFO_CHANNEL
typedef struct {
    char team_uuid[UUID_LENGTH];
    char channel_uuid[UUID_LENGTH];
} req_info_channel_t;

// CMD_INFO_THREAD
typedef struct {
    char team_uuid[UUID_LENGTH];
    char channel_uuid[UUID_LENGTH];
    char thread_uuid[UUID_LENGTH];
} req_info_thread_t;
// CMD_LOGIN / CMD_INFO_USER response
typedef struct {
    char user_uuid[UUID_LENGTH];
    char user_name[MAX_NAME_LENGTH];
} resp_login_t;

// CMD_USER response
typedef struct {
    char user_uuid[UUID_LENGTH];
    char user_name[MAX_NAME_LENGTH];
    uint8_t is_logged_in;
} resp_user_t;

// Single message entry
typedef struct {
    char sender_uuid[UUID_LENGTH];
    uint64_t timestamp;
    char body[MAX_BODY_LENGTH];
} resp_message_t;

// Team entry
typedef struct {
    char uuid[UUID_LENGTH];
    char name[MAX_NAME_LENGTH];
    char description[MAX_DESCRIPTION_LENGTH];
} resp_team_t;

// Channel entry
typedef struct {
    char uuid[UUID_LENGTH];
    char name[MAX_NAME_LENGTH];
    char description[MAX_DESCRIPTION_LENGTH];
} resp_channel_t;

// Thread entry
typedef struct {
    char uuid[UUID_LENGTH];
    char creator_uuid[UUID_LENGTH];
    uint64_t timestamp;
    char title[MAX_NAME_LENGTH];
    char body[MAX_BODY_LENGTH];
} resp_thread_t;

// Reply entry
typedef struct {
    char uuid[UUID_LENGTH];
    char creator_uuid[UUID_LENGTH];
    uint64_t timestamp;
    char body[MAX_BODY_LENGTH];
} resp_reply_t;

// EVT_MESSAGE_RECEIVED
typedef struct {
    char sender_uuid[UUID_LENGTH];
    char body[MAX_BODY_LENGTH];
} evt_message_received_t;

// EVT_TEAM_CREATED -> resp_team_t

// EVT_CHANNEL_CREATED
typedef struct {
    char team_uuid[UUID_LENGTH];
    char uuid[UUID_LENGTH];
    char name[MAX_NAME_LENGTH];
    char description[MAX_DESCRIPTION_LENGTH];
} evt_channel_created_t;

// EVT_THREAD_CREATED
typedef struct {
    char team_uuid[UUID_LENGTH];
    char channel_uuid[UUID_LENGTH];
    char uuid[UUID_LENGTH];
    char creator_uuid[UUID_LENGTH];
    uint64_t timestamp;
    char title[MAX_NAME_LENGTH];
    char body[MAX_BODY_LENGTH];
} evt_thread_created_t;

// EVT_REPLY_CREATED
typedef struct {
    char team_uuid[UUID_LENGTH];
    char channel_uuid[UUID_LENGTH];
    char thread_uuid[UUID_LENGTH];
    char creator_uuid[UUID_LENGTH];
    char body[MAX_BODY_LENGTH];
} evt_reply_created_t;

// EVT_USER_LOGGED_IN / EVT_USER_LOGGED_OUT
typedef struct {
    char user_uuid[UUID_LENGTH];
    char user_name[MAX_NAME_LENGTH];
} evt_user_status_t;

#pragma pack(pop)

static mtp_header_t networkToHostHeader(mtp_header_t header) {
    header.signature = ntohs(header.signature);
    header.command_code = ntohs(header.command_code);
    header.status_code = ntohs(header.status_code);
    header.payload_length = ntohl(header.payload_length);

    return header;
}

static mtp_header_t hostToNetworkHeader(mtp_header_t header) {
    header.signature = htons(header.signature);
    header.command_code = htons(header.command_code);
    header.status_code = htons(header.status_code);
    header.payload_length = htonl(header.payload_length);

    return header;
}
