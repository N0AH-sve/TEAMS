#pragma once

#include <algorithm>
#include <cstring>
#include <string>

namespace ch_helpers {

template <size_t N>
std::string toStdString(const char (&source)[N]) {
    return {source, strnlen(source, N - 1)};
}

template <size_t N>
void copyToFixedBuffer(char (&destination)[N], const std::string& source) {
    const auto length = std::min(source.size(), N - 1);
    if (length > 0) {
        std::memcpy(destination, source.data(), length);
    }
    destination[length] = '\0';
}

}  // namespace ch_helpers
