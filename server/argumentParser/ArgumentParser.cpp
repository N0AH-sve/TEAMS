#include "../ArgumentParser.hpp"

#include <iostream>

Arguments ArgumentParser::parse(const int argc, char** argv) {
    if (argc != 2) {
        std::cout << HELP_MESSAGE << std::endl;
        exit(84);
    }

    const std::string arg = argv[1];
    if (arg == "-h" || arg == "--help") {
        std::cout << HELP_MESSAGE << std::endl;
        exit(0);
    }

    try {
        std::size_t pos = 0;
        const auto val = std::stoul(arg, &pos);
        if (pos != arg.size()) {
            throw std::invalid_argument("");
        }
        if (val > MAX_PORT) {
            throw std::out_of_range("");
        }
        return Arguments{.port = static_cast<uint16_t>(val)};
    } catch ([[maybe_unused]] const std::invalid_argument& e) {
        throw std::invalid_argument("Given port is not a number");
    } catch ([[maybe_unused]] const std::out_of_range& e) {
        throw std::out_of_range("Given port exceeds port range");
    }
}
