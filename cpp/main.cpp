#include "lab_master/console_lab_master.hpp"
#include <iostream>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    const auto input = GetConsoleCP();
    const auto output = GetConsoleOutputCP();
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif
    int status = 0;
    try {
        lab_comps::ConsoleLabMaster app;
        app.Run();
    } catch (const std::exception& e) {
        std::cerr << "Ошибка приложения. " << e.what() << '\n';
        status = 1;
    }
#ifdef _WIN32
    if (input) SetConsoleCP(input);
    if (output) SetConsoleOutputCP(output);
#endif
    return status;
}
