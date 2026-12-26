#include "lab_master.hpp"
#include "console_lab_view.hpp"

#include "console.hpp"

#include <iomanip>
#include <iostream>
#include <locale>
#include <sstream>
#include <stdexcept>

namespace lab_comps {

using namespace lab_comps::console;

void LabMaster::Run() {
    Greet();
    try {
        for (;;) {
            try {
                if (!ChooseProject()) break;
                LoadProject();
                for (;;) {
                    try {
                        selected.clear();
                        if (!ShowLabs()) break;
                        if (!selected.empty()) OpenSelectedLab();
                    } catch (const Cancelled&) {
                        std::cout << "Действие отменено.\n";
                    } catch (const std::exception& e) {
                        Error(e);
                    }
                }
            } catch (const Cancelled&) {
                std::cout << "Выбор проекта отменён.\n";
            } catch (const std::exception& e) {
                Error(e);
            }
        }
    } catch (const EndOfInput&) {
        std::cout << "\nВвод завершён.\n";
    }
    Farewell();
}

void LabMaster::LoadProject() {
    labs = storage.ListLabs();
}

void LabMaster::OpenSelectedLab() {
    Lab lab = storage.LoadLabConfig(selected);
    ConsoleLabView(lab, storage).Run();
}

} // namespace lab_comps
