#include "formula_column.hpp"

#include <iostream>
#include <utility>

namespace lab_comps {

FormulaColumn::FormulaColumn(std::string name, std::string var, int precision,
                             std::shared_ptr<Formula> formula)
    : BaseColumn(std::move(name), std::move(var), precision), m_formula(std::move(formula)) {
    if (!m_formula) throw std::invalid_argument("Формула не выбрана.");
}

std::string FormulaColumn::Describe() const {
    return BaseColumn::Describe() + " = " + m_formula->GetExpression();
}

std::unique_ptr<BaseColumn> FormulaColumn::Clone() const {
    return std::make_unique<FormulaColumn>(*this);
}

void FormulaColumn::Calculate(const Values& vars) {
    RequireDetached();
    m_data.push_back(m_formula->Evaluate(vars));
}

} // namespace lab_comps