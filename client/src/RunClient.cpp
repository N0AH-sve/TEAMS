#include "RunClient.hpp"

#include <iostream>
#include <stdexcept>

#include "Client.hpp"

namespace client {

RunClient::RunClient(int argc, char** argv) {
    if (argv != nullptr) {
        _args.assign(argv, argv + argc);
    }
}

int RunClient::run() const {
    if (_args.size() == 2 && (_args[1] == "-h" || _args[1] == "--help")) { // NOLINT
        printUsage();
        return 0;
    }
    if (_args.size() != 3) {
        printUsage();
        return 84;
    }
    try {
        const std::string& ip = _args.at(1);
        int const port = std::stoi(_args.at(2));
        if (port <= 0 || port > 65535) {
            throw std::out_of_range("Invalid port range");
        }
        client::Client cli(ip, static_cast<uint16_t>(port));
        cli.run();
    } catch (const std::exception& e) {
        std::cout << "[ERROR] " << e.what() << std::endl;
        return 84;
    }
    return 0;
}

void RunClient::printUsage() const {
    std::cout << "USAGE: " << _args.front() << " ip port\n"
              << "\tip\tis the server ip address\n"
              << "\tport\tis the port number" << std::endl;
}
}  // namespace client
