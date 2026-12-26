#pragma once

#include "base_column.hpp"
#include <memory>
#include <string>

namespace lab_comps {

class FormulaColumn final : public BaseColumn {
    friend class Table;
    std::shared_ptr<Formula> m_formula;
public:
    FormulaColumn(std::string name, std::string var, int precision, std::shared_ptr<Formula> formula);
    std::string GetType() const override { return "formula"; }
    std::string Describe() const override;
    std::unique_ptr<BaseColumn> Clone() const override;
    bool NeedsCalculation() const override { return true; }
    std::shared_ptr<Formula> GetFormula() const { return m_formula; }
    void Calculate(const Values& vars);
};

} // namespace lab_comps