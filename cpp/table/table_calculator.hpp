#pragma once

#include "../columns/base_column.hpp"
#include "../columns/formula_column.hpp"

namespace lab_comps {

class Table;

class TableCalculator {
    friend class Table;
    std::size_t m_experiments;
    std::vector<BaseColumn*> m_readyCols;
    std::vector<FormulaColumn*> m_pendingCols;
    std::map<std::string, bool> m_varsStates;
    std::map<std::string, BaseColumn*> m_sources;
    Values m_constants;
    bool m_fromTable = false;

    bool CanCalculate(const FormulaColumn& col) const;
    void Compute(FormulaColumn& col);

public:
    explicit TableCalculator(int experiments, Values labConstants = {},
                             const Values& tableConstants = {});
    void AddCol(BaseColumn* col);
    bool TryCalculate();
};

} // namespace lab_comps
