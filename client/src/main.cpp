/*
** EPITECH PROJECT, 2026
** MyTeams
** File description:
** main
*/

#include <cstdlib>
#include <iostream>
#include <stdexcept>

#include "Client.hpp"
#include "RunClient.hpp"

int main(const int argc, char* argv[]) {
    try {
        client::RunClient const app(argc, argv);
        return app.run();
    } catch (std::exception& e) {
        return 84;
    } catch (...) {
        return 84;
    }
}
