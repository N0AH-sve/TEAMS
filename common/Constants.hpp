#pragma once

#include <cstdint>

constexpr uint16_t MTP_SIGNATURE = 0x4D54;
constexpr auto MTP_MAX_PAYLOAD_LENGTH = 65535;
constexpr auto MTP_HEADER_LENGTH = 12;

constexpr auto UUID_LENGTH = 36;

constexpr auto MAX_NAME_LENGTH = 32;
constexpr auto MAX_DESCRIPTION_LENGTH = 255;
constexpr auto MAX_BODY_LENGTH = 512;
