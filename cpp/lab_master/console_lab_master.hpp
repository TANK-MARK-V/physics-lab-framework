#pragma once

#include "lab_master.hpp"

#include <string>
#include <vector>

namespace lab_comps {

class ConsoleLabMaster final : public LabMaster {
protected:
    void Greet() override;
    void Farewell() override;
    bool ChooseProject() override;
    bool ShowLabs() override;
};


} // namespace lab_comps
