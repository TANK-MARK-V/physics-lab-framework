#include "table_calculator.hpp"
#include "../validation.hpp"

#include <algorithm>
#include <utility>

namespace lab_comps {

TableCalculator::TableCalculator(int experiments, Values labConstants,
                                 const Values& tableConstants)
    : m_experiments(experiments), m_constants(std::move(labConstants)) {
    validate::Experiments(experiments);
    for (const auto& [var, value] : tableConstants)
        if (!m_constants.emplace(var, value).second)
            throw CalculationError("Повторяется константа «" + var + "».");
    for (const auto& [var, value] : m_constants) {
        validate::Number(value);
        m_varsStates.emplace(var, true);
    }
}

void TableCalculator::AddCol(BaseColumn* col) {
    if (!col) throw std::invalid_argument("Не задана колонка.");
    if (!m_fromTable) col->RequireDetached();
    if (m_varsStates.contains(col->GetVar()))
        throw CalculationError("Повторяется переменная «" + col->GetVar() + "».");

    // Источники проверены в Table::Calculate. Вычисляемые колонки
    // при новом запуске нужно пересчитать даже при совпадении размеров.
    if (col->NeedsCalculation()) {
        auto* formula = dynamic_cast<FormulaColumn*>(col);
        if (!formula) throw CalculationError("Неизвестный вид вычисляемой колонки.");
        formula->m_data.clear();
        m_pendingCols.push_back(formula);
    } else {
        m_readyCols.push_back(col);
    }
    m_sources.emplace(col->GetVar(), col);
    m_varsStates.emplace(col->GetVar(), !col->NeedsCalculation());
}

bool TableCalculator::CanCalculate(const FormulaColumn& col) const {
    return std::ranges::all_of(col.GetFormula()->GetVars(), [&](const auto& var) {
        auto found = m_sources.find(var);
        return m_varsStates.at(var) &&
               (found == m_sources.end() || found->second->GetData().size() == m_experiments);
    });
}

void TableCalculator::Compute(FormulaColumn& col) {
    // Собираем только аргументы данной формулы. Константы копируем один раз,
    // построчно меняются лишь значения, связанные с колонками.
    Values arguments;
    std::vector<std::pair<double*, const BaseColumn*>> inputs;
    for (const auto& var : col.GetFormula()->GetVars()) {
        if (auto it = m_sources.find(var); it != m_sources.end())
            inputs.emplace_back(&arguments[var], it->second);
        else
            arguments.emplace(var, m_constants.at(var));
    }

    // Запись атомарна для одной колонки. При ошибке на любом опыте ранее
    // завершённые колонки остаются, а частичный результат не публикуется.
    FormulaColumn result(col);
    result.m_data.reserve(m_experiments);
    for (std::size_t row = 0; row < m_experiments; ++row) {
        for (auto [argument, source] : inputs) *argument = source->Get(row);
        try {
            result.Calculate(arguments);
        } catch (const std::exception& e) {
            throw CalculationError("Колонка «" + col.GetVar() + "», опыт " +
                                   std::to_string(row + 1) + ": " + e.what());
        }
    }
    col.m_data.swap(result.m_data);
}

bool TableCalculator::TryCalculate() {
    // Отличаем опечатку или переменную из другой таблицы от цикла.
    for (auto* col : m_pendingCols)
        for (const auto& var : col->GetFormula()->GetVars())
            if (!m_varsStates.contains(var))
                throw CalculationError("Для колонки «" + col->GetVar() +
                                       "» в таблице нет переменной «" + var + "».");

    while (!m_pendingCols.empty()) {
        bool progress = false;
        for (auto it = m_pendingCols.begin(); it != m_pendingCols.end();) {
            FormulaColumn& col = **it;
            if (!CanCalculate(col)) {
                ++it;
                continue;
            }
            Compute(col);
            m_readyCols.push_back(&col);
            m_varsStates.at(col.GetVar()) = true;
            it = m_pendingCols.erase(it);
            progress = true;
        }
        if (!progress) {
            std::string vars;
            for (auto* col : m_pendingCols) vars += " " + col->GetVar();
            throw CyclicDependencyError("Циклическая зависимость. Остались колонки:" + vars);
        }
    }
    return true;
}

} // namespace lab_comps
