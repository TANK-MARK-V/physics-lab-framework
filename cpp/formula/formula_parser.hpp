#pragma once

#include "formula.hpp"

#include <string>
#include <vector>

namespace lab_comps {

class FormulaParser {
public:
    static Formula Parse(const std::string& expression, const AvailableVars& available,
                         int id = 0);
    static bool CheckVars(const std::vector<std::string>& vars, const AvailableVars& available);
};

} // namespace lab_comps