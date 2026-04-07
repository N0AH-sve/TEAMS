#pragma once
#include <cstdint>
#include <string_view>

struct Arguments {
    uint16_t port;
};

class ArgumentParser {
  public:
    static Arguments parse(int argc, char** argv);

  private:
    static constexpr uint16_t MAX_PORT = 65535;
    static constexpr std::string_view HELP_MESSAGE =
        "USAGE: ./myteams_server port\n\n\nport is the port number on which "
        "the server socket listens.";
};
