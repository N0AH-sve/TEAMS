/*
** EPITECH PROJECT, 2026
** MyTeams
** File description:
** CommandHandler
*/

#include "CommandParser.hpp"

#include <cstring>
#include <iostream>

namespace client {

std::optional<std::string> CommandParser::extractQuoted(const std::string& line,
                                                        std::size_t& pos) {
    while (pos < line.size() && line.at(pos) == ' ') {
        ++pos;
    }
    if (pos >= line.size() || line.at(pos) != '"') {
        return std::nullopt;
    }
    ++pos;
    std::string result;
    while (pos < line.size() && line.at(pos) != '"') {
        if (line.at(pos) == '\\' && pos + 1 < line.size() &&
            line.at(pos + 1) == '"') {
            result += '"';
            pos += 2;
        } else {
            result += line.at(pos++);
        }
    }
    if (pos >= line.size()) {
        return std::nullopt;
    }
    ++pos;
    return result;
}

ParseResult CommandParser::parse(const std::string& line) {
    ParseResult res;
    if (line.empty() || line.at(0) != '/') {
        res.error = "error : no find character '/' at the beginning !!!!";
        return res;
    }
    std::size_t const spacePos = line.find(' ');
    res.command =
        (spacePos == std::string::npos) ? line : line.substr(0, spacePos);
    std::size_t pos = (spacePos == std::string::npos) ? line.size() : spacePos;
    while (pos < line.size() && line.at(pos) == ' ') {
        ++pos;
    }
    while (pos < line.size()) {
        while (pos < line.size() && line.at(pos) == ' ') {
            ++pos;
        }
        if (pos >= line.size()) {
            break;
        }
        auto arg = extractQuoted(line, pos);
        if (!arg.has_value()) {
            res.error = "need quotes around the arg(s)";
            return res;
        }
        res.args.push_back(std::move(*arg));
    }
    res.ok = true;
    return res;
}

}  // namespace client
