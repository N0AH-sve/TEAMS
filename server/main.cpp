/*
** EPITECH PROJECT, 2026
** MyTeams
** File description:
** main
*/

#include <iostream>

#include "Server.hpp"
#include "argumentParser/ArgumentParser.hpp"
int main(const int argc, char** argv) {
    try {
        const auto [port] = ArgumentParser::parse(argc, argv);
        Server server(port);
        server.run();
    } catch (const std::exception& e) {
        std::cout << "myteams_server: " << e.what() << std::endl;
        return 84;
    }
}
