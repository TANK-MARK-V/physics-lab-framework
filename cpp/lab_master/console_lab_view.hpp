#pragma once

#include "lab_storage.hpp"
#include "../lab.hpp"

namespace lab_comps {

class ConsoleLabView {
public:
    ConsoleLabView(Lab& lab, LabStorage& storage) : lab_(lab), storage_(storage) {}
    void Run();

private:
    Lab& lab_;
    LabStorage& storage_;
    bool dirty_ = false;

    int BuildMenu() const;
    Table& SelectTable(bool forChange = true);
    void ShowResult() const;
    void EditLab(int choice);
    void EditTable(Table& table);
    void EditColumns(Table& table);
    void EditFormulas();
    void InputData();
    void Work(int choice);
    void SaveChanges();
};

} // namespace lab_comps
