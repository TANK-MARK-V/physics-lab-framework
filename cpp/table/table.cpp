#include "table.hpp"
#include "../lab.hpp"
#include "table_calculator.hpp"
#include "../validation.hpp"
#include "../exceptions.hpp"

#include <algorithm>
#include <utility>

namespace lab_comps {

Table::Table(const std::string& name, int experiments)
    : m_name(name), m_experiments(experiments) {
    validate::Name(name);
    validate::Experiments(experiments);
}

void Table::Require(State expected) const {
    if (m_state != expected)
        throw InvalidStateTransitionError("Таблица «" + m_name + "»: действие недоступно в текущем состоянии.");
}

void Table::SetName(const std::string& name) {
    Require(State::Editing);
    validate::Name(name);
    if (m_owner && name != m_name && m_owner->GetTable(name))
        throw std::invalid_argument("Таблица с таким названием уже есть.");
    m_name = name;
}

void Table::SetExperiments(int experiments) {
    Require(State::Editing);
    validate::Experiments(experiments);
    if (experiments == m_experiments) return;
    for (auto& col : m_columns)
        if (dynamic_cast<ConstantColumn*>(col.get()))
            col->m_data.reserve(experiments);
    for (auto& col : m_columns) {
        if (dynamic_cast<ConstantColumn*>(col.get()))
            col->m_data.resize(experiments, col->m_data.back());
        else
            col->m_data.clear();
    }
    m_experiments = experiments;
}

void Table::StartWork() {
    Require(State::Editing);
    if (m_owner) m_owner->Require(State::Working);
    m_state = State::Working;
}

void Table::FinishWork() {
    Require(State::Working);
    if (m_owner) m_owner->Require(State::Editing);
    Invalidate();
    m_state = State::Editing;
}

void Table::Sign() {
    Require(State::Working);
    if (!IsReady()) throw LabNotReadyError("Таблица «" + m_name + "» ещё не заполнена или не рассчитана.");
    m_state = State::Signed;
}

void Table::Unlock() {
    Require(State::Signed);
    if (m_owner) m_owner->Require(State::Editing);
    Invalidate();
    m_state = State::Editing;
}

bool Table::IsReady() const {
    return !m_columns.empty() && std::ranges::all_of(m_columns, [this](const auto& col) {
        return col->GetData().size() == static_cast<std::size_t>(m_experiments);
    });
}

void Table::Invalidate() {
    for (auto& col : m_columns)
        if (col->NeedsCalculation()) col->m_data.clear();
}

void Table::ValidateVar(const std::string& var) const {
    validate::Variable(var);
    if (m_lookup.contains(var) || (m_owner && m_owner->GetConstants().contains(var)))
        throw std::invalid_argument("Имя «" + var + "» уже занято.");
}

void Table::ValidateFormula(const std::shared_ptr<Formula>& formula) const {
    if (!formula || (m_owner && m_owner->GetFormula(formula->GetId()) != formula))
        throw std::invalid_argument("Выберите формулу этой работы.");
}

void Table::SetConstant(const std::string& var, double value) {
    if (m_state == State::Signed)
        throw InvalidStateTransitionError("Подписанная таблица доступна только для чтения.");
    ValidateVar(var);
    validate::Number(value);
    m_constants.insert_or_assign(var, value);
    Invalidate();
}

void Table::RemoveConstant(const std::string& var) {
    Require(State::Editing);
    if (!m_constants.contains(var)) throw std::invalid_argument("Константа не найдена.");
    if (m_owner) m_owner->CheckRemoval(this, var);
    m_constants.erase(var);
}

void Table::CreateInputColumn(const std::string& name, const std::string& var, int precision) {
    InsertColumnAt(m_columns.size(), std::make_unique<InputColumn>(name, var, precision));
}

void Table::CreateConstantColumn(const std::string& name, const std::string& var,
                                 int precision, std::vector<double> data) {
    InsertColumnAt(m_columns.size(),
                   std::make_unique<ConstantColumn>(name, var, precision, std::move(data)));
}

void Table::CreateConstantColumn(const std::string& name, const std::string& var,
                                 int precision, double value) {
    CreateConstantColumn(name, var, precision, std::vector<double>(m_experiments, value));
}

void Table::CreateFormulaColumn(const std::string& name, const std::string& var,
                                int precision, std::shared_ptr<Formula> formula) {
    InsertColumnAt(m_columns.size(),
                  std::make_unique<FormulaColumn>(name, var, precision, std::move(formula)));
}

void Table::InsertColumnAt(std::size_t index, std::unique_ptr<BaseColumn> col) {
    Require(State::Editing);
    if (!col || index > m_columns.size()) throw std::invalid_argument("Некорректная вставка колонки.");
    const auto& var = col->GetVar();
    ValidateVar(var);
    if (m_constants.contains(var))
        throw std::invalid_argument("Имя «" + var + "» занято константой таблицы.");

    if (auto* f = dynamic_cast<FormulaColumn*>(col.get())) {
        ValidateFormula(f->GetFormula());
        col->m_data.clear();
    } else if (dynamic_cast<ConstantColumn*>(col.get())) {
        validate::Data(col->GetData(), m_experiments);
    } else if (dynamic_cast<InputColumn*>(col.get())) {
        if (!col->GetData().empty())
            throw InvalidStateTransitionError("Вводите измерения после начала работы.");
    } else {
        throw std::invalid_argument("Неизвестный тип колонки.");
    }
    auto pos = index == m_columns.size() ? m_columns.end() :
               std::next(m_columns.begin(), static_cast<std::ptrdiff_t>(index));
    col->m_bound = true;
    auto inserted = m_columns.insert(pos, std::move(col));
    try {
        m_lookup.emplace(var, inserted->get());
    } catch (...) {
        m_columns.erase(inserted);
        throw;
    }
}

void Table::RemoveColumn(const std::string& var) {
    Require(State::Editing);
    auto& col = Column(var);
    if (m_owner) m_owner->CheckRemoval(this, var);
    m_lookup.erase(var);
    m_columns.erase(std::ranges::find_if(m_columns, [&](const auto& p) { return p.get() == &col; }));
}

void Table::EditColumn(const std::string& var, const std::string& name, int precision) {
    Require(State::Editing);
    auto& col = Column(var);
    validate::Name(name);
    validate::Precision(precision);
    col.m_name = name;
    col.m_precision = precision;
}

void Table::SetConstantColumnData(const std::string& var, std::vector<double> data) {
    Require(State::Editing);
    auto& col = Column(var);
    if (!dynamic_cast<ConstantColumn*>(&col))
        throw std::invalid_argument("Выберите колонку заданных значений.");
    validate::Data(data, m_experiments);
    col.m_data = std::move(data);
}

void Table::SetColumnFormula(const std::string& var, std::shared_ptr<Formula> formula) {
    Require(State::Editing);
    auto* col = dynamic_cast<FormulaColumn*>(&Column(var));
    if (!col) throw std::invalid_argument("Выберите вычисляемую колонку.");
    ValidateFormula(formula);
    col->m_formula = std::move(formula);
}

void Table::SetColumnData(const std::string& var, std::vector<double> data) {
    Require(State::Working);
    auto& col = Column(var);
    if (!dynamic_cast<InputColumn*>(&col))
        throw std::invalid_argument("Ввод доступен только для колонок измерений.");
    validate::Data(data, m_experiments);
    col.m_data = std::move(data);
    Invalidate();
}

BaseColumn& Table::Column(const std::string& var) {
    auto* col = FindColumn(var);
    if (!col) throw std::invalid_argument("Колонка «" + var + "» не найдена.");
    return *col;
}

BaseColumn* Table::FindColumn(const std::string& var) {
    const auto it = m_lookup.find(var);
    return it == m_lookup.end() ? nullptr : it->second;
}

const BaseColumn* Table::FindColumn(const std::string& var) const {
    const auto it = m_lookup.find(var);
    return it == m_lookup.end() ? nullptr : it->second;
}

BaseColumn* Table::FindColumn(int id) {
    auto it = std::ranges::find_if(m_columns, [id](const auto& col) { return col->GetId() == id; });
    return it == m_columns.end() ? nullptr : it->get();
}

const BaseColumn* Table::FindColumn(int id) const {
    auto it = std::ranges::find_if(m_columns, [id](const auto& col) { return col->GetId() == id; });
    return it == m_columns.end() ? nullptr : it->get();
}

void Table::Calculate(const Values& labConstants) {
    Require(State::Working);
    if (m_columns.empty()) throw CalculationError("Таблица «" + m_name + "» не содержит колонок.");
    if (m_owner && labConstants != m_owner->GetConstants())
        throw CalculationError("Для расчёта передайте текущие константы работы.");
    std::string empty;
    for (const auto& col : m_columns) {
        if (dynamic_cast<InputColumn*>(col.get()) && col->GetData().empty())
            empty += " " + col->GetVar();
    }
    if (!empty.empty())
        throw EmptyInputError("Таблица «" + m_name + "». Не заполнены колонки:" + empty);
    TableCalculator calc(m_experiments, labConstants, m_constants);
    calc.m_fromTable = true;
    for (const auto& col : m_columns) calc.AddCol(col.get());
    calc.TryCalculate();
}

Table::Iterator::reference Table::Iterator::operator*() const {
    if (!m_table || m_index >= static_cast<std::size_t>(m_table->GetExperiments()))
        throw std::out_of_range("Нет такой строки.");
    // В незаполненной таблице отсутствующее измерение не равно нулю.
    if (m_row.empty())
        for (const auto& col : m_table->GetColumns())
            if (m_index < col->GetData().size()) m_row.emplace(col->GetVar(), col->Get(m_index));
    return m_row;
}

} // namespace lab_comps
