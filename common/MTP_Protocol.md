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

## 10. Security Considerations

- No authentication beyond username is required.
- Unlogged clients **MUST NOT** receive user lists or events.
- Unsubscribed users **MUST NOT** receive team-specific events.
- The server **SHOULD** validate all UUID formats and string lengths before
  processing.