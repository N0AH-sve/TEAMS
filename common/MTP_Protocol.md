# MyTeams Protocol (MTP)

## 1. Introduction

The MyTeams Protocol (MTP) is a binary application-layer protocol for
client-server communication in the My Teams project. It operates
over a TCP connection and supports request/response exchanges as well as
server-initiated event notifications.
 
----

## 2. Transport

- **Underlying protocol:** TCP
- **Connection:** Persistent. One TCP connection per client session.
- **Byte order:** All multibyte integers are in **network byte order**
  (big-endian).

---

## 3. Packet Format

Every MTP packet (request, response, or event) shares a common header:

```
 0                   1                   2                   3
 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|      Signature (0x4D54)       |  Packet Type  |    Reserved   |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|          Command Code         |          Status Code          |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                       Payload Length                          |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
```

### 3.1 Header Fields

| Field          | Size    | Description                                      |
|----------------|---------|--------------------------------------------------|
| Signature      | 2 bytes | Always `0x4D54` ("MT"). Identifies our protocol. |
| Packet Type    | 1 byte  | `0x01`: Request, `0x02`: Response, `0x03`: Event |
| Reserved       | 1 byte  | Always `0x00`. **Reserved for alignment.**       |
| Command Code   | 2 bytes | Identifies the command (`0x0000` in Events).     |
| Status Code    | 2 bytes | Reponse / Event status (`0x0000` in Requests).   |
| Payload Length | 4 bytes | Size of the payload.                             |

**Total header size: 12 bytes**

### 3.2 Reference Implementation (C/POSIX)

This section provides a reference structure and I/O routines for implementing MTP in C.

#### Packet Header Structure

```c
#include <stdint.h>
#include <string.h>

#define MTP_SIGNATURE 0x4D54  // "MT"
#define MTP_HEADER_SIZE 12

typedef enum {
    PACKET_TYPE_REQUEST  = 0x01,
    PACKET_TYPE_RESPONSE = 0x02,
    PACKET_TYPE_EVENT    = 0x03
} packet_type_t;

typedef enum {
    STATUS_OK                   = 0x0000,
    STATUS_ERROR_UNKNOWN        = 0x0001,
    STATUS_ERROR_NOT_LOGGED_IN  = 0x0002,
    STATUS_ERROR_ALREADY_LOGGED = 0x0003,
    STATUS_ERROR_NOT_FOUND      = 0x0004,
    STATUS_ERROR_ALREADY_EXISTS = 0x0005,
    STATUS_ERROR_NOT_SUBSCRIBED = 0x0006,
    STATUS_ERROR_UNAUTHORIZED   = 0x0007,
    STATUS_ERROR_BAD_REQUEST    = 0x0008
} status_code_t;

// Packed structure ensures no padding; compiler-dependent
// On GCC/Clang: __attribute__((packed))
// On MSVC: use #pragma pack()
typedef struct __attribute__((packed)) {
    uint16_t signature;       // Network byte order (big-endian)
    uint8_t  packet_type;     // 0x01, 0x02, or 0x03
    uint8_t  reserved;        // Must be 0x00
    uint16_t command_code;    // Network byte order
    uint16_t status_code;     // Network byte order
    uint32_t payload_length;  // Network byte order
} mtp_header_t;

// Example: Payload structure for CMD_LOGIN
typedef struct __attribute__((packed)) {
    uint32_t username_len;    // Network byte order
    char     username[256];   // Null-terminated or length-prefixed
} mtp_login_payload_t;
```

#### Sending a Packet with Buffering

```c
#include <unistd.h>
#include <errno.h>
#include <arpa/inet.h>  // htons, htonl

// Sends complete MTP packet; handles partial writes
int mtp_send_packet(int sock_fd, const mtp_header_t *header, 
                    const void *payload) {
    if (!header || payload == NULL) return -1;

    // Convert header to network byte order
    mtp_header_t net_header;
    net_header.signature      = htons(header->signature);
    net_header.packet_type    = header->packet_type;
    net_header.reserved       = header->reserved;
    net_header.command_code   = htons(header->command_code);
    net_header.status_code    = htons(header->status_code);
    net_header.payload_length = htonl(header->payload_length);

    // Send header
    uint32_t total_size = MTP_HEADER_SIZE + header->payload_length;
    uint32_t sent = 0;

    // Write header
    while (sent < MTP_HEADER_SIZE) {
        ssize_t n = write(sock_fd, (char*)&net_header + sent, 
                          MTP_HEADER_SIZE - sent);
        if (n < 0) {
            if (errno == EINTR) continue;  // Retry on signal
            return -1;
        }
        sent += n;
    }

    // Write payload
    uint32_t payload_sent = 0;
    while (payload_sent < header->payload_length) {
        ssize_t n = write(sock_fd, (char*)payload + payload_sent,
                          header->payload_length - payload_sent);
        if (n < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        payload_sent += n;
    }

    return 0;  // Success
}
```

#### Receiving a Packet with Buffering

```c
// Receives complete MTP packet; handles partial reads
int mtp_recv_packet(int sock_fd, mtp_header_t *header, 
                    void **payload, uint32_t *payload_len) {
    if (!header || !payload || !payload_len) return -1;

    // Read header (12 bytes)
    uint8_t header_buf[MTP_HEADER_SIZE];
    uint32_t received = 0;

    while (received < MTP_HEADER_SIZE) {
        ssize_t n = read(sock_fd, header_buf + received, 
                         MTP_HEADER_SIZE - received);
        if (n < 0) {
            if (errno == EINTR) continue;  // Retry on signal
            return -1;
        }
        if (n == 0) return -1;  // Connection closed
        received += n;
    }

    // Parse header from network byte order
    header->signature      = ntohs(*(uint16_t*)(header_buf + 0));
    header->packet_type    = header_buf[2];
    header->reserved       = header_buf[3];
    header->command_code   = ntohs(*(uint16_t*)(header_buf + 4));
    header->status_code    = ntohs(*(uint16_t*)(header_buf + 6));
    header->payload_length = ntohl(*(uint32_t*)(header_buf + 8));

    // Validate signature
    if (header->signature != MTP_SIGNATURE) {
        return -1;  // Invalid signature; close connection
    }

    // Allocate payload buffer
    if (header->payload_length > 0) {
        *payload = malloc(header->payload_length);
        if (*payload == NULL) return -1;  // OOM

        // Read payload
        received = 0;
        while (received < header->payload_length) {
            ssize_t n = read(sock_fd, (char*)*payload + received,
                             header->payload_length - received);
            if (n < 0) {
                if (errno == EINTR) continue;
                free(*payload);
                *payload = NULL;
                return -1;
            }
            if (n == 0) {
                free(*payload);
                *payload = NULL;
                return -1;  // Unexpected disconnect
            }
            received += n;
        }
    } else {
        *payload = NULL;
    }

    *payload_len = header->payload_length;
    return 0;  // Success
}
```

---

## 4. Command codes

### 4.1 Authentication & Session

| Code   | Name       | Description            |
|--------|------------|------------------------|
| 0x0001 | CMD_LOGIN  | Log in with a username |
| 0x0002 | CMD_LOGOUT | Log out                |

### 4.2 User Queries

| Code   | Name      | Description                    |
|--------|-----------|--------------------------------|
| 0x0010 | CMD_USERS | List all users                 |
| 0x0011 | CMD_USER  | Get info about a specific user |

### 4.3 Direct Messaging

| Code   | Name         | Description                         |
|--------|--------------|-------------------------------------|
| 0x0020 | CMD_SEND     | Send a direct message to a user     |
| 0x0021 | CMD_MESSAGES | List messages exchanged with a user |

### 4.4 Team Subscription

| Code   | Name            | Description                          |
|--------|-----------------|--------------------------------------|
| 0x0030 | CMD_SUBSCRIBE   | Subscribe to a team                  |
| 0x0031 | CMD_SUBSCRIBED  | List subscribed teams / team members |
| 0x0032 | CMD_UNSUBSCRIBE | Unsubscribe from a team              |

### 4.5 Resource Management

| Code   | Name               | Description            |
|--------|--------------------|------------------------|
| 0x0040 | CMD_CREATE_TEAM    | Create a new team      |
| 0x0041 | CMD_CREATE_CHANNEL | Create a new channel   |
| 0x0042 | CMD_CREATE_THREAD  | Create a new thread    |
| 0x0043 | CMD_CREATE_REPLY   | Create a reply/comment |

### 4.6 Listing

| Code   | Name              | Description               |
|--------|-------------------|---------------------------|
| 0x0050 | CMD_LIST_TEAMS    | List all teams            |
| 0x0051 | CMD_LIST_CHANNELS | List channels in a team   |
| 0x0052 | CMD_LIST_THREADS  | List threads in a channel |
| 0x0053 | CMD_LIST_REPLIES  | List replies in a thread  |

### 4.7 Info

| Code   | Name             | Description           |
|--------|------------------|-----------------------|
| 0x0060 | CMD_INFO_USER    | Get current user info |
| 0x0061 | CMD_INFO_TEAM    | Get team details      |
| 0x0062 | CMD_INFO_CHANNEL | Get channel details   |
| 0x0063 | CMD_INFO_THREAD  | Get thread details    |

### 4.8 Server Events (server → client only)

| Code   | Name                 | Description               |
|--------|----------------------|---------------------------|
| 0x0100 | EVT_MESSAGE_RECEIVED | A DM was received         |
| 0x0101 | EVT_TEAM_CREATED     | A new team was created    |
| 0x0102 | EVT_CHANNEL_CREATED  | A new channel was created |
| 0x0103 | EVT_THREAD_CREATED   | A new thread was created  |
| 0x0104 | EVT_REPLY_CREATED    | A new reply was posted    |
| 0x0105 | EVT_USER_LOGGED_IN   | A user logged in          |
| 0x0106 | EVT_USER_LOGGED_OUT  | A user logged out         |

---

## 5. Status Codes

| Code   | Name                        | Description                                       |
|--------|-----------------------------|---------------------------------------------------|
| 0x0000 | STATUS_OK                   | Success                                           |
| 0x0001 | STATUS_ERROR_UNKNOWN        | Unknown or internal error                         |
| 0x0002 | STATUS_ERROR_NOT_LOGGED_IN  | Client must log in first                          |
| 0x0003 | STATUS_ERROR_ALREADY_LOGGED | Client is already logged in                       |
| 0x0004 | STATUS_ERROR_NOT_FOUND      | Requested resource does not exist (user/team/...) |
| 0x0005 | STATUS_ERROR_ALREADY_EXISTS | Resource already exists (duplicate name)          |
| 0x0006 | STATUS_ERROR_NOT_SUBSCRIBED | Client is not subscribed to the team              |
| 0x0007 | STATUS_ERROR_UNAUTHORIZED   | Action not permitted                              |
| 0x0008 | STATUS_ERROR_BAD_REQUEST    | Malformed packet or missing fields                |

 
---

## 6. Communication Flow

### 6.1 Request / Response

```
Client                          Server
  |                               |
  |--- [REQUEST: CMD_LOGIN] ----->|
  |                               |  (process)
  |<-- [RESPONSE: CMD_LOGIN] -----|
  |                               |
```

Every request from the client yields exactly **one** response from the
server for that command.

### 6.2 Server Events

At any time after login, the server **MIGHT** push event packets to the client.
The client **MUST** be prepared to receive an event anytime.

```
Client                          Server
  |                                |
  |----- [REQUEST: CMD_SEND] ----->|
  |                                |
  |<- [EVENT: EVT_THREAD_CREATED] -|  (unrelated event)
  |<---- [RESPONSE: CMD_SEND] -----|  (actual response)
  |                                |
```

The client identifies response vs event by checking their `packet_type`

### 6.3 Buffering

Since TCP is stream-oriented, implementations **MUST**:

1. Read the **12-byte header** first.
2. Validate `signature == 0x4D54`.
3. Read exactly `12 + payload_length` bytes.
4. Process the complete packet.

Partial reads and writes MUST be handled (loop on `read()`/`write()`
until all bytes are transferred or an error occurs).

List responses (CMD_LIST_*, CMD_USERS, CMD_MESSAGES, CMD_SUBSCRIBED) return a
single response packet whose payload contains zero or more fixed-size entries
concatenated back to back.
The number of entries is derived from payload_length / sizeof(entry).
An empty list is a valid response with payload_length == 0.

### 6.4 Client Event Loop (Asynchronous I/O)

The client must handle two input streams simultaneously:

1. **User input** from CLI (blocking, line-buffered)
2. **Network events** from server (asynchronous, non-blocking)

This requires non-blocking I/O or multiplexing (e.g., `select()`, `poll()`, or `epoll()`).

#### Event Loop Pseudocode

```c
// Simplified pseudocode; actual implementation uses select/poll/epoll
int client_event_loop(int socket_fd) {
    int stdin_fd = STDIN_FILENO;
    
    while (!should_exit) {
        // Set up multiplexing (select/poll)
        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(stdin_fd, &readfds);      // Watch stdin for user input
        FD_SET(socket_fd, &readfds);     // Watch socket for server events
        
        // Wait for activity on either fd (timeout optional)
        int activity = select(max(stdin_fd, socket_fd) + 1, 
                             &readfds, NULL, NULL, NULL);
        
        if (activity < 0) {
            perror("select()");
            return -1;
        }
        
        // Activity on stdin: user typed a command
        if (FD_ISSET(stdin_fd, &readfds)) {
            char *line = readline("> ");  // or fgets()
            if (line == NULL) {
                should_exit = 1;  // EOF
                continue;
            }
            
            // Parse and dispatch command locally
            command_t cmd = parse_command(line);
            
            // If it requires a network call, send request
            if (cmd.requires_network) {
                mtp_header_t req_header = build_request_header(cmd);
                mtp_send_packet(socket_fd, &req_header, cmd.payload);
                
                // Mark outstanding request: awaiting response
                pending_request = cmd.command_code;
            }
            
            free(line);
        }
        
        // Activity on socket: server sent response or event
        if (FD_ISSET(socket_fd, &readfds)) {
            mtp_header_t rx_header;
            void *rx_payload;
            uint32_t rx_len;
            
            int ret = mtp_recv_packet(socket_fd, &rx_header, 
                                      &rx_payload, &rx_len);
            if (ret < 0) {
                // Connection closed or error
                printf("Disconnected from server\n");
                should_exit = 1;
                continue;
            }
            
            // Dispatch based on packet type
            switch (rx_header.packet_type) {
                case PACKET_TYPE_RESPONSE:
                    // Handle response to our request
                    handle_response(&rx_header, rx_payload, rx_len);
                    pending_request = 0;  // Clear pending
                    break;
                    
                case PACKET_TYPE_EVENT:
                    // Handle unsolicited event from server
                    handle_event(&rx_header, rx_payload, rx_len);
                    break;
                    
                default:
                    printf("Unknown packet type: 0x%02x\n", rx_header.packet_type);
            }
            
            free(rx_payload);
        }
    }
    
    return 0;
}
```

#### Response vs. Event Handling

| Scenario | Packet Type | Action |
|----------|-------------|--------|
| User sent `/login "alice"`, waiting for reply | `PACKET_TYPE_RESPONSE` | Validate status code, display result to user |
| User sent `/send uuid message`, waiting, and Bob sends DM to user | `PACKET_TYPE_EVENT` (EVT_MESSAGE_RECEIVED) | Queue event, display notification, continue waiting for CMD_SEND response |
| User idle, teammate creates thread in subscribed channel | `PACKET_TYPE_EVENT` (EVT_THREAD_CREATED) | Display notification immediately |

#### Thread-Safe Implementation (if using threads)

If the client spawns separate threads for input and network I/O:

- **Input Thread:** Reads from `stdin`, queues commands to a thread-safe queue
- **Network Thread:** Sends queued requests, receives responses/events from socket
- **Main/UI Thread:** Displays results to user

Use **mutexes** to protect shared data structures (command queue, response buffer).

---

## 7. Client Command-to-Protocol Mapping

This section shows how each CLI command translates to protocol messages.
The client maintains a local context (`team_uuid`, `channel_uuid`,
`thread_uuid`) set by `/use`.

| CLI Command                          | Protocol Command   | Client Resolves Context? |
|--------------------------------------|--------------------|--------------------------|
| `/login "name"`                      | CMD_LOGIN          | No                       |
| `/logout`                            | CMD_LOGOUT         | No                       |
| `/users`                             | CMD_USERS          | No                       |
| `/user "uuid"`                       | CMD_USER           | No                       |
| `/send "uuid" "msg"`                 | CMD_SEND           | No                       |
| `/messages "uuid"`                   | CMD_MESSAGES       | No                       |
| `/subscribe "uuid"`                  | CMD_SUBSCRIBE      | No                       |
| `/subscribed`                        | CMD_SUBSCRIBED     | No (empty payload)       |
| `/subscribed "uuid"`                 | CMD_SUBSCRIBED     | No (with team_uuid)      |
| `/unsubscribe "uuid"`                | CMD_UNSUBSCRIBE    | No                       |
| `/use` (no args)                     | Local only         | Yes (clears context)     |
| `/use "t"`                           | Local only         | Yes (sets team)          |
| `/use "t" "c"`                       | Local only         | Yes (sets team+channel)  |
| `/use "t" "c" "th"`                  | Local only         | Yes (sets all)           |
| `/create "n" "d"` (no context)       | CMD_CREATE_TEAM    | Yes                      |
| `/create "n" "d"` (team set)         | CMD_CREATE_CHANNEL | Yes (includes team_uuid) |
| `/create "t" "m"` (team+channel set) | CMD_CREATE_THREAD  | Yes (includes UUIDs)     |
| `/create "body"` (all set)           | CMD_CREATE_REPLY   | Yes (includes UUIDs)     |
| `/list` (no context)                 | CMD_LIST_TEAMS     | Yes                      |
| `/list` (team set)                   | CMD_LIST_CHANNELS  | Yes                      |
| `/list` (team+channel set)           | CMD_LIST_THREADS   | Yes                      |
| `/list` (all set)                    | CMD_LIST_REPLIES   | Yes                      |
| `/info` (no context)                 | CMD_INFO_USER      | Yes                      |
| `/info` (team set)                   | CMD_INFO_TEAM      | Yes                      |
| `/info` (team+channel set)           | CMD_INFO_CHANNEL   | Yes                      |
| `/info` (all set)                    | CMD_INFO_THREAD    | Yes                      |

### 7.1 Adding New Commands: Step-by-Step Guide

To extend MTP with a new command, follow these 4 mandatory steps:

#### Step 1: Define Command Code

Add a new command code to the protocol specification. Command codes MUST be unique and assigned
sequentially within their category (see Section 4).

**Example:** Add `CMD_UPDATE_PROFILE` (0x0070) for updating user metadata.

```c
// In MTP_Protocol.md, add to appropriate section:
// 4.7 Info
// | 0x0070 | CMD_UPDATE_PROFILE | Update user profile metadata |

// In code (Protocol.hpp or constants):
#define CMD_UPDATE_PROFILE 0x0070
```

#### Step 2: Define Request/Response Payload Structure

Document and implement the binary layout of request and response payloads for your command.

```c
// Request payload for CMD_UPDATE_PROFILE
typedef struct __attribute__((packed)) {
    uint32_t status_text_len;
    char     status_text[512];
    uint8_t  avatar_id;
    uint8_t  reserved[3];  // Padding for alignment
} mtp_update_profile_request_t;

// Response payload (empty on success, error details on failure)
// Status code in header indicates success/failure
typedef struct __attribute__((packed)) {
    uint32_t new_revision;  // Timestamp or version number
} mtp_update_profile_response_t;
```

**Best practice:** Keep structures naturally aligned and document padding explicitly.

#### Step 3: Implement Server Handler

On the server side, add a **switch case** in the command dispatcher and create a dedicated handler function.

```c
// In CommandHandler.cpp (or equivalent)

// Main dispatch function
void handle_command(int client_fd, mtp_header_t *header, 
                    void *payload, uint32_t payload_len) {
    switch (header->command_code) {
        case CMD_LOGIN:
            handle_login(client_fd, payload, payload_len);
            break;
        // ... existing cases ...
        case CMD_UPDATE_PROFILE:
            handle_update_profile(client_fd, payload, payload_len);
            break;
        default:
            send_error_response(client_fd, header->command_code, 
                              STATUS_ERROR_UNKNOWN);
    }
}

// Handler function (in separate file, e.g., CommandHandler_users.cpp)
void handle_update_profile(int client_fd, void *payload, uint32_t payload_len) {
    // 1. Validate payload size
    if (payload_len < sizeof(mtp_update_profile_request_t)) {
        send_error_response(client_fd, CMD_UPDATE_PROFILE, 
                          STATUS_ERROR_BAD_REQUEST);
        return;
    }
    
    mtp_update_profile_request_t *req = (mtp_update_profile_request_t *)payload;
    
    // 2. Check authentication (user must be logged in)
    user_t *user = get_logged_in_user(client_fd);
    if (user == NULL) {
        send_error_response(client_fd, CMD_UPDATE_PROFILE, 
                          STATUS_ERROR_NOT_LOGGED_IN);
        return;
    }
    
    // 3. Validate inputs and update data store
    if (strlen(req->status_text) > 512) {
        send_error_response(client_fd, CMD_UPDATE_PROFILE, 
                          STATUS_ERROR_BAD_REQUEST);
        return;
    }
    
    user->status = strdup(req->status_text);
    user->avatar_id = req->avatar_id;
    
    // 4. Build and send response
    mtp_header_t resp_header = {
        .signature = MTP_SIGNATURE,
        .packet_type = PACKET_TYPE_RESPONSE,
        .reserved = 0x00,
        .command_code = CMD_UPDATE_PROFILE,
        .status_code = STATUS_OK,
        .payload_length = sizeof(mtp_update_profile_response_t)
    };
    
    mtp_update_profile_response_t resp = {
        .new_revision = time(NULL)
    };
    
    mtp_send_packet(client_fd, &resp_header, &resp);
    
    // 5. Optional: broadcast event to interested clients
    // broadcast_event(EVT_USER_PROFILE_UPDATED, user_uuid, ...);
}
```

#### Step 4: Implement Client Handler

On the client side, parse the CLI command and send the corresponding MTP request.

```c
// In CommandParser.cpp / CommandDispatcher.cpp

// Extend CLI command parser
if (strncmp(input, "/update-profile", 15) == 0) {
    // Parse: /update-profile "New status" avatar_id
    char *status_text = extract_quoted_arg(input, 1);
    uint8_t avatar_id = atoi(extract_arg(input, 2));
    
    if (status_text == NULL) {
        printf("Usage: /update-profile \"status\" avatar_id\n");
        return;
    }
    
    // Build MTP request
    mtp_header_t req_header = {
        .signature = MTP_SIGNATURE,
        .packet_type = PACKET_TYPE_REQUEST,
        .reserved = 0x00,
        .command_code = CMD_UPDATE_PROFILE,
        .status_code = 0x0000,
        .payload_length = sizeof(mtp_update_profile_request_t)
    };
    
    mtp_update_profile_request_t req_payload = {
        .status_text_len = strlen(status_text),
        .avatar_id = avatar_id
    };
    strncpy(req_payload.status_text, status_text, 511);
    
    // Send request to server
    if (mtp_send_packet(socket_fd, &req_header, &req_payload) < 0) {
        printf("Failed to send update-profile request\n");
        return;
    }
    
    // Mark as pending: event loop will handle response
    pending_request = CMD_UPDATE_PROFILE;
}

// Handle response in response handler
void handle_response(mtp_header_t *header, void *payload, uint32_t payload_len) {
    switch (header->command_code) {
        case CMD_UPDATE_PROFILE:
            if (header->status_code == STATUS_OK) {
                mtp_update_profile_response_t *resp = 
                    (mtp_update_profile_response_t *)payload;
                printf("Profile updated successfully (rev: %u)\n", resp->new_revision);
            } else {
                printf("Profile update failed: %s\n", 
                      status_code_to_string(header->status_code));
            }
            break;
        // ... other cases ...
    }
}
```

#### Summary Checklist

- [ ] Assign unique command code (Section 4)
- [ ] Document request/response payload structures
- [ ] Implement server handler with validation and error checking
- [ ] Implement client command parser
- [ ] Test request/response flow end-to-end
- [ ] Update protocol documentation
- [ ] Add test case for happy path and error cases

---

## 8. Error Handling

- If the server receives a packet with invalid `signature`, it MUST close the
  connection.
- If a client sends any command (except CMD_LOGIN) while not logged in,
  the server MUST respond with `STATUS_ERROR_NOT_LOGGED_IN`.
- If a client attempts to create/list resources in a team they are not
  subscribed to, the server MUST respond with `STATUS_ERROR_NOT_SUBSCRIBED`.
- If a referenced UUID does not exist, the server MUST respond with
  `STATUS_ERROR_NOT_FOUND`.

---

## 9. Persistence

The server **MUST** serialize its state to disk on shutdown (SIGINT) and
restore it on startup. The persistence format is implementation-defined
and outside the scope of this protocol specification.
 
---

## 10. Data Structures & Payload Reference

This section provides a comprehensive reference for all payload structures used across
MTP commands. Implementations should use these as a baseline for marshalling and unmarshalling.

### 10.1 Common Structures

```c
// UUID structure (used in most payloads)
typedef struct __attribute__((packed)) {
    uint8_t bytes[16];  // 128-bit UUID (RFC 4122 format or custom)
} uuid_t;

// Timestamp (8-byte Unix timestamp)
typedef struct __attribute__((packed)) {
    uint64_t seconds;   // Seconds since epoch (network byte order)
} timestamp_t;

// String field (variable length, length-prefixed)
typedef struct {
    uint32_t length;    // Network byte order, excludes null terminator
    char     data[];    // NULL-terminated or length-determined
} string_field_t;
```

### 10.2 Authentication Payloads

**CMD_LOGIN (0x0001)**

```c
// Request
typedef struct __attribute__((packed)) {
    uint32_t username_len;
    char     username[256];
} login_request_t;

// Response (on success)
typedef struct __attribute__((packed)) {
    uuid_t   user_uuid;
} login_response_t;
```

**CMD_LOGOUT (0x0002)**

```c
// Request: empty payload
// Response: empty payload
```

### 10.3 User Query Payloads

**CMD_USERS (0x0010)**

```c
// Request: empty payload

// Response: concatenated user entries (count = payload_length / sizeof(user_entry_t))
typedef struct __attribute__((packed)) {
    uuid_t   user_uuid;
    char     username[256];
    uint8_t  status;        // 0=offline, 1=online, 2=away
    uint8_t  reserved[3];
} user_entry_t;
```

**CMD_USER (0x0011)**

```c
// Request
typedef struct __attribute__((packed)) {
    uuid_t   target_uuid;
} user_query_request_t;

// Response
typedef struct __attribute__((packed)) {
    uuid_t       user_uuid;
    char         username[256];
    uint8_t      status;
    uint32_t     created_at;  // Timestamp
} user_query_response_t;
```

### 10.4 Messaging Payloads

**CMD_SEND (0x0020)**

```c
// Request
typedef struct __attribute__((packed)) {
    uuid_t   recipient_uuid;
    uint32_t message_len;
    char     message[];     // Variable length
} send_message_request_t;

// Response
typedef struct __attribute__((packed)) {
    uuid_t   message_uuid;
} send_message_response_t;
```

**CMD_MESSAGES (0x0021)**

```c
// Request
typedef struct __attribute__((packed)) {
    uuid_t   peer_uuid;
} list_messages_request_t;

// Response: concatenated message entries
typedef struct __attribute__((packed)) {
    uuid_t       message_uuid;
    uuid_t       sender_uuid;
    uuid_t       recipient_uuid;
    uint32_t     timestamp;
    uint32_t     text_len;
    char         text[];     // Variable length, padded
} message_entry_t;
```

### 10.5 Team & Subscription Payloads

**CMD_SUBSCRIBE (0x0030)**

```c
// Request
typedef struct __attribute__((packed)) {
    uuid_t   team_uuid;
} subscribe_request_t;

// Response: empty on success
```

**CMD_SUBSCRIBED (0x0031)**

```c
// Request: empty (lists all) or team_uuid (lists members)
typedef struct __attribute__((packed)) {
    uuid_t   team_uuid;     // Optional; if payload_length == 0, list all teams
} subscribed_request_t;

// Response: concatenated entries
typedef struct __attribute__((packed)) {
    uuid_t   team_uuid;
    char     team_name[256];
    char     description[512];
} subscribed_team_entry_t;

// Or if team_uuid provided:
typedef struct __attribute__((packed)) {
    uuid_t   user_uuid;
    char     username[256];
    uint8_t  role;          // 0=member, 1=admin, 2=owner
} team_member_entry_t;
```

### 10.6 Resource Creation Payloads

**CMD_CREATE_TEAM (0x0040)**

```c
// Request
typedef struct __attribute__((packed)) {
    uint32_t name_len;
    uint32_t desc_len;
    char     name[];        // Followed by description
} create_team_request_t;

// Response
typedef struct __attribute__((packed)) {
    uuid_t   team_uuid;
} create_team_response_t;
```

**CMD_CREATE_CHANNEL (0x0041)**

```c
// Request
typedef struct __attribute__((packed)) {
    uuid_t   team_uuid;
    uint32_t channel_name_len;
    uint32_t channel_desc_len;
    char     name[];        // Followed by description
} create_channel_request_t;

// Response
typedef struct __attribute__((packed)) {
    uuid_t   channel_uuid;
} create_channel_response_t;
```

**CMD_CREATE_THREAD (0x0042)**

```c
// Request
typedef struct __attribute__((packed)) {
    uuid_t   team_uuid;
    uuid_t   channel_uuid;
    uint32_t thread_title_len;
    uint32_t thread_body_len;
    char     title[];       // Followed by body
} create_thread_request_t;

// Response
typedef struct __attribute__((packed)) {
    uuid_t   thread_uuid;
} create_thread_response_t;
```

**CMD_CREATE_REPLY (0x0043)**

```c
// Request
typedef struct __attribute__((packed)) {
    uuid_t   team_uuid;
    uuid_t   channel_uuid;
    uuid_t   thread_uuid;
    uint32_t reply_body_len;
    char     body[];
} create_reply_request_t;

// Response
typedef struct __attribute__((packed)) {
    uuid_t   reply_uuid;
} create_reply_response_t;
```

### 10.7 Listing & Info Payloads

**CMD_LIST_TEAMS (0x0050), CMD_LIST_CHANNELS (0x0051), etc.**

Responses are concatenated entries of fixed size.

```c
// Teams
typedef struct __attribute__((packed)) {
    uuid_t   team_uuid;
    char     team_name[256];
} team_list_entry_t;

// Channels
typedef struct __attribute__((packed)) {
    uuid_t   channel_uuid;
    uuid_t   team_uuid;
    char     channel_name[256];
} channel_list_entry_t;

// Threads
typedef struct __attribute__((packed)) {
    uuid_t   thread_uuid;
    uuid_t   creator_uuid;
    char     title[512];
    uint32_t created_at;
} thread_list_entry_t;

// Replies
typedef struct __attribute__((packed)) {
    uuid_t   reply_uuid;
    uuid_t   author_uuid;
    uint32_t created_at;
    uint32_t body_len;
    char     body[];
} reply_list_entry_t;
```

**CMD_INFO_* (0x0060–0x0063)**

```c
// Responses vary; typically mirror list entries with additional fields
typedef struct __attribute__((packed)) {
    uuid_t   team_uuid;
    char     team_name[256];
    char     description[512];
    uuid_t   owner_uuid;
    uint32_t created_at;
    uint32_t member_count;
} team_info_response_t;
```

### 10.8 Event Payloads

**EVT_MESSAGE_RECEIVED (0x0100)**

```c
typedef struct __attribute__((packed)) {
    uuid_t   sender_uuid;
    uuid_t   message_uuid;
    uint32_t timestamp;
    uint32_t message_len;
    char     message[];
} event_message_received_t;
```

**EVT_TEAM_CREATED (0x0101)**

```c
typedef struct __attribute__((packed)) {
    uuid_t   team_uuid;
    uuid_t   creator_uuid;
    char     team_name[256];
    uint32_t timestamp;
} event_team_created_t;
```

**EVT_USER_LOGGED_IN (0x0105)**

```c
typedef struct __attribute__((packed)) {
    uuid_t   user_uuid;
    char     username[256];
    uint32_t timestamp;
} event_user_logged_in_t;
```

---

## 11. Complete Example: Message Send Flow

This section traces a complete workflow from CLI command to event notification, demonstrating
the interplay between local context, request/response, and server-initiated events.

### 11.1 Scenario

**Setup:**
- **Alice** is logged in, context is set to a team (team_uuid: `T123`), channel (channel_uuid: `C456`).
- **Bob** is also logged in and subscribed to the same team/channel.
- **Alice** executes: `/send "bob-uuid" "Hello Bob!"`

**Expected outcome:**
- Alice receives a response confirming the message was sent.
- Bob receives an event (EVT_MESSAGE_RECEIVED) with the message details.
- A thread is created in the channel with Alice's message.

### 11.2 Sequence Diagram

```mermaid
sequenceDiagram
    participant UA as Alice's Client
    participant S as Server
    participant UB as Bob's Client

    UA->>UA: User types: /send "bob-uuid" "Hello Bob!"
    UA->>UA: Parse command, build CMD_SEND request
    
    Note over UA,S: STEP 1: Send Direct Message Request
    UA->>S: CMD_SEND request<br/>(recipient=bob-uuid, msg="Hello Bob!")
    
    Note over S: Server validates & processes
    S->>S: Lookup bob-uuid<br/>Create message in DB<br/>Create thread in channel<br/>Notify subscribed users
    
    Note over UA,S: STEP 2: Alice receives response
    S->>UA: RESPONSE: CMD_SEND<br/>(status=0x0000 OK, msg_uuid=M789)
    UA->>UA: Display: "Message sent!"
    
    Note over S,UB: STEP 3: Bob's client receives event (async)
    S->>UB: EVENT: EVT_MESSAGE_RECEIVED<br/>(sender=alice-uuid, msg="Hello Bob!", timestamp)
    UB->>UB: Display: "[Alice]: Hello Bob!"
    
    Note over S,UB: STEP 4: Other subscribed users notified
    S->>UB: EVENT: EVT_THREAD_CREATED<br/>(thread_uuid=TH999, channel_uuid=C456)
    UB->>UB: Display: "New message in #channel"
```

### 11.3 Detailed Packet Breakdown

#### Request Packet (Alice → Server)

```
Header:
  Signature:      0x4D54 (MT)
  Packet Type:    0x01 (Request)
  Reserved:       0x00
  Command Code:   0x0020 (CMD_SEND)
  Status Code:    0x0000 (Request, ignored)
  Payload Length: 0x0000004D (77 bytes)

Payload (example):
  recipient_uuid:    [16 bytes] = bob-uuid
  message_text_len:  0x0000000B (11 bytes, big-endian)
  message_text:      "Hello Bob!"
  timestamp:         [8 bytes] = server time (optional)
```

#### Response Packet (Server → Alice)

```
Header:
  Signature:      0x4D54
  Packet Type:    0x02 (Response)
  Reserved:       0x00
  Command Code:   0x0020 (CMD_SEND)
  Status Code:    0x0000 (STATUS_OK)
  Payload Length: 0x00000010 (16 bytes)

Payload:
  message_uuid:   [16 bytes] = M789 (unique identifier for message)
```

#### Event Packet 1: EVT_MESSAGE_RECEIVED (Server → Bob)

```
Header:
  Signature:      0x4D54
  Packet Type:    0x03 (Event)
  Reserved:       0x00
  Command Code:   0x0000 (Unused in events)
  Status Code:    0x0100 (EVT_MESSAGE_RECEIVED)
  Payload Length: 0x00000055 (85 bytes)

Payload:
  sender_uuid:    [16 bytes] = alice-uuid
  message_uuid:   [16 bytes] = M789
  message_text_len: 0x0000000B
  message_text:   "Hello Bob!"
  timestamp:      [8 bytes] = Unix timestamp
```

#### Event Packet 2: EVT_THREAD_CREATED (Server → Bob & Others)

```
Header:
  Signature:      0x4D54
  Packet Type:    0x03 (Event)
  Reserved:       0x00
  Command Code:   0x0000
  Status Code:    0x0103 (EVT_THREAD_CREATED)
  Payload Length: 0x00000040 (64 bytes)

Payload:
  team_uuid:      [16 bytes] = T123
  channel_uuid:   [16 bytes] = C456
  thread_uuid:    [16 bytes] = TH999
  creator_uuid:   [16 bytes] = alice-uuid
```

### 11.4 Client-Side Event Loop Processing

```c
// Alice's client sends CMD_SEND and waits for response
mtp_header_t req = {
    .signature = MTP_SIGNATURE,
    .packet_type = PACKET_TYPE_REQUEST,
    .command_code = CMD_SEND,
    .status_code = 0x0000,
    .payload_length = 77
};

// ... build payload with recipient UUID and message text ...

mtp_send_packet(alice_socket, &req, payload);
pending_request = CMD_SEND;  // Mark as pending

// Event loop continues; when select() returns, read from socket:
mtp_recv_packet(alice_socket, &rx_header, &rx_payload, &rx_len);

if (rx_header.packet_type == PACKET_TYPE_RESPONSE) {
    // Expected response to CMD_SEND
    if (rx_header.status_code == STATUS_OK) {
        // Extract message_uuid from payload
        uint8_t *msg_uuid = (uint8_t *)rx_payload;
        printf("Message sent! (UUID: %s)\n", uuid_to_string(msg_uuid));
    }
    pending_request = 0;  // Clear pending
}

// Meanwhile, Bob's client (running same event loop):
// It may receive EVT_MESSAGE_RECEIVED at any time via select()

mtp_recv_packet(bob_socket, &rx_header, &rx_payload, &rx_len);

if (rx_header.packet_type == PACKET_TYPE_EVENT) {
    switch (rx_header.status_code) {
        case EVT_MESSAGE_RECEIVED:
            // Parse payload: sender_uuid, message_text, timestamp
            handle_incoming_message(rx_payload, rx_len);
            break;
        case EVT_THREAD_CREATED:
            handle_thread_created(rx_payload, rx_len);
            break;
    }
}
```

### 11.5 Server-Side Command Handler

```c
void handle_send_message(int client_fd, void *payload, uint32_t payload_len) {
    // 1. Validate client is logged in
    user_t *sender = get_logged_in_user(client_fd);
    if (!sender) {
        send_error_response(client_fd, CMD_SEND, STATUS_ERROR_NOT_LOGGED_IN);
        return;
    }
    
    // 2. Parse request payload
    send_msg_request_t *req = (send_msg_request_t *)payload;
    
    // 3. Lookup recipient user
    user_t *recipient = datastore_find_user(req->recipient_uuid);
    if (!recipient) {
        send_error_response(client_fd, CMD_SEND, STATUS_ERROR_NOT_FOUND);
        return;
    }
    
    // 4. Create message and thread
    message_t *msg = message_create(sender->uuid, recipient->uuid, 
                                    req->message_text, time(NULL));
    
    // 5. Store in data model (team/channel/thread)
    thread_t *thread = channel_get_or_create_thread(sender_current_team, 
                                                    sender_current_channel,
                                                    msg->uuid, 
                                                    req->message_text);
    
    // 6. Send response to sender (Alice)
    mtp_header_t resp_header = {
        .signature = MTP_SIGNATURE,
        .packet_type = PACKET_TYPE_RESPONSE,
        .command_code = CMD_SEND,
        .status_code = STATUS_OK,
        .payload_length = 16  // message_uuid
    };
    mtp_send_packet(client_fd, &resp_header, msg->uuid);
    
    // 7. Broadcast EVT_MESSAGE_RECEIVED to recipient if logged in
    client_t *recipient_session = find_logged_in_client(recipient->uuid);
    if (recipient_session) {
        mtp_header_t evt_header = {
            .signature = MTP_SIGNATURE,
            .packet_type = PACKET_TYPE_EVENT,
            .command_code = 0x0000,
            .status_code = EVT_MESSAGE_RECEIVED,
            .payload_length = 50  // sender_uuid + msg_uuid + text...
        };
        // ... build event payload ...
        mtp_send_packet(recipient_session->socket_fd, &evt_header, 
                       evt_payload);
    }
    
    // 8. Broadcast EVT_THREAD_CREATED to all subscribed users in channel
    broadcast_to_channel_subscribers(sender_current_channel, 
                                     EVT_THREAD_CREATED, thread);
}
```

### 11.6 Error Scenarios

#### Scenario A: Recipient User Not Found

```
Alice sends: /send "invalid-uuid" "Hello"

Request:  CMD_SEND (recipient=invalid-uuid)
Response: RESPONSE with STATUS_ERROR_NOT_FOUND
Display:  "User not found"
```

#### Scenario B: Recipient Not Logged In

```
Alice sends: /send "bob-uuid" "Hello" (Bob is offline)

Request:  CMD_SEND (recipient=bob-uuid)
Response: RESPONSE with STATUS_OK (message is queued/stored)
Display:  "Message sent (delivered when recipient logs in)"
Note:     Server may notify Bob via persistent store or on next login
```

#### Scenario C: Alice Sends Multiple Messages While Response Pending

```
Alice types:  /send "bob-uuid" "Msg1"
             (waiting for response...)
             /send "bob-uuid" "Msg2"
             (another request before first response arrives)

Timeline (using event loop):
  1. select() detects stdin readable → parse "Msg1" → send CMD_SEND #1
  2. select() detects stdin readable → parse "Msg2" → send CMD_SEND #2
  3. select() detects socket readable → recv RESPONSE to #1 → display "Msg1 sent"
  4. select() detects socket readable → recv RESPONSE to #2 → display "Msg2 sent"

Note: Pending request tracking must use a queue, not a single variable!
```

---

## 13. Security Considerations

- No authentication beyond username is required.
- Unlogged clients **MUST NOT** receive user lists or events.
- Unsubscribed users **MUST NOT** receive team-specific events.
- The server **SHOULD** validate all UUID formats and string lengths before
  processing.