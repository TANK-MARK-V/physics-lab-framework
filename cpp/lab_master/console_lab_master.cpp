#include "console_lab_master.hpp"
#include "console.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace lab_comps {
using namespace lab_comps::console;

void ConsoleLabMaster::Greet() {
    std::cout << "\nФИЗИКА   /   Лабораторные работы\n"
                 "Изменения сохраняются автоматически. Введите ! для отмены действия.\n";
}

void ConsoleLabMaster::Farewell() {
    std::cout << "Работа с программой завершена.\n";
}

bool ConsoleLabMaster::ChooseProject() {
    std::cout << "\nПРОЕКТ\n";
    const int choice = Menu("  1  Открыть проект   2  Создать проект   3  Примеры   0  Выход", 3);
    if (!choice) return false;
    auto path = choice == 3 ? std::string("examples")
        : Ask(choice == 1 ? "Путь к папке проекта" : "Путь с именем новой папки проекта");
    if (path.size() >= 2 && path.front() == '"' && path.back() == '"')
        path = path.substr(1, path.size() - 2);
    if (path.empty()) throw Cancelled{};
    if (choice == 2) storage.CreateProject(path);
    else storage.OpenProject(path);
    cur_path = path;
    return true;
}

bool ConsoleLabMaster::ShowLabs() {
    std::cout << "\nЛАБОРАТОРНЫЕ РАБОТЫ   /   " << cur_path << '\n';
    if (labs.empty()) std::cout << "  Работ пока нет. Создайте первую работу в пункте 2.\n";
    for (std::size_t i = 0; i < labs.size(); ++i)
        std::cout << "  " << i + 1 << ". " << labs[i] << '\n';

    const int choice = Menu("\n  1  Открыть   2  Создать   3  Удалить   0  К выбору проекта", 3);
    if (!choice) return false;
    if (choice == 2) {
        const auto name = Ask("Название работы");
        if (std::find(labs.begin(), labs.end(), name) != labs.end())
            throw std::invalid_argument("Работа с таким названием уже есть в проекте.");
        const auto description = Ask("Описание (Enter — пропустить)", true);
        storage.SaveLabConfig(Lab(name, description));
        LoadProject();
        selected = name;
    } else {
        if (labs.empty()) throw std::invalid_argument("Список работ пуст.");
        const auto name = labs[Number("Номер работы", 1, static_cast<int>(labs.size())) - 1];
        if (choice == 1) {
            selected = name;
        } else {
            Confirm("Удалить работу «" + name + "»? Ранее выгруженные отчёты сохранятся.");
            storage.RemoveLab(name);
            LoadProject();
        }
    }
    return true;
}

} // namespace lab_comps
