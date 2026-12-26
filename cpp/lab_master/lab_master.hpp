#pragma once

#include "lab_storage.hpp"

#include <string>
#include <vector>

namespace lab_comps {

// Шаблонный метод Run задаёт порядок работы. В памяти находится только
// выбранная лабораторная работа, а для остальных хранятся их названия.
class LabMaster {
protected:
    LabStorage storage;
    std::string cur_path;
    std::vector<std::string> labs;
    std::string selected;

    virtual void Greet() {}
    virtual void Farewell() {}
    virtual bool ChooseProject() = 0;
    virtual bool ShowLabs() = 0;
    void LoadProject();
    void OpenSelectedLab();

public:
    virtual ~LabMaster() = default;
    void Run();
};

} // namespace lab_comps
