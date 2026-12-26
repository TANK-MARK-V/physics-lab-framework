#include "lab.hpp"
#include "validation.hpp"
#include "formula/formula_parser.hpp"

#include <algorithm>
#include <utility>

namespace lab_comps {

Lab::Lab(const std::string& name, std::string description)
    : m_name(name), m_description(std::move(description)) {
    validate::Name(name);
}

Lab::Lab(Lab&& other) noexcept {
    *this = std::move(other);
}

Lab& Lab::operator=(Lab&& other) noexcept {
    if (&other == this) return *this;
    m_name = std::move(other.m_name);
    m_description = std::move(other.m_description);
    m_tables = std::move(other.m_tables);
    m_constants = std::move(other.m_constants);
    m_formulas = std::move(other.m_formulas);
    m_state = other.m_state;
    // После загрузки по значению таблицы связаны с новым адресом работы.
    for (auto& table : m_tables) table.m_owner = this;
    return *this;
}

void Lab::Require(State expected) const {
    if (m_state != expected)
        throw InvalidStateTransitionError("Действие недоступно в текущем состоянии работы.");
}

void Lab::SetName(const std::string& name) {
    Require(State::Editing);
    validate::Name(name);
    m_name = name;
}

void Lab::SetDescription(const std::string& description) {
    Require(State::Editing);
    m_description = description;
}

void Lab::StartWork() {
    Require(State::Editing);
    m_state = State::Working;
    for (auto& table : m_tables) table.StartWork();
}

void Lab::FinishWork() {
    Require(State::Working);
    m_state = State::Editing;
    for (auto& table : m_tables) {
        if (table.GetState() == State::Signed) table.Unlock();
        else table.FinishWork();
    }
}

void Lab::CheckTables(bool requireSignature) const {
    Require(State::Working);
    if (m_tables.empty()) throw LabNotReadyError("Нет таблиц для подписи.");
    std::string pending;
    for (const auto& table : m_tables) {
        if (requireSignature ? table.GetState() != State::Signed : !table.IsReady())
            pending += " «" + table.GetName() + "»";
    }
    if (!pending.empty()) {
        const std::string reason = requireSignature ? "Не подписаны таблицы:" :
                                                     "Не заполнены или не рассчитаны таблицы:";
        throw LabNotReadyError(reason + pending);
    }
}

void Lab::Sign() {
    CheckTables(true);
    m_state = State::Signed;
}

void Lab::SignAll() {
    // Сначала проверяются все таблицы. Ошибка в последней таблице
    // не должна привести к частичной подписи остальных.
    CheckTables(false);
    for (auto& table : m_tables)
        if (table.GetState() == State::Working) table.Sign();
    Sign();
}

void Lab::Unlock() {
    Require(State::Signed);
    m_state = State::Editing;
    for (auto& table : m_tables) table.Unlock();
}

void Lab::RunCalculations() {
    Require(State::Working);
    if (m_tables.empty()) throw CalculationError("Нет таблиц для расчёта.");
    for (auto& table : m_tables) {
        if (table.GetState() == State::Signed) continue;
        try {
            table.Calculate(m_constants);
        } catch (const CyclicDependencyError& e) {
            throw CyclicDependencyError("Таблица «" + table.GetName() + "». " + e.what());
        } catch (const CalculationError& e) {
            throw CalculationError("Таблица «" + table.GetName() + "». " + e.what());
        }
    }
}

void Lab::RequireMutableConstants() const {
    if (m_state == State::Signed ||
        std::ranges::any_of(m_tables, [](const auto& t) { return t.GetState() == State::Signed; }))
        throw InvalidStateTransitionError("Для изменения общих констант вернитесь к редактированию работы.");
}

void Lab::SetConstant(const std::string& var, double value) {
    RequireMutableConstants();
    validate::Variable(var);
    validate::Number(value);
    for (const auto& t : m_tables)
        if (t.GetConstants().contains(var) || t.FindColumn(var))
            throw std::invalid_argument("Имя «" + var + "» занято в таблице «" + t.GetName() + "».");
    m_constants.insert_or_assign(var, value);
    for (auto& t : m_tables) t.Invalidate();
}

void Lab::RemoveConstant(const std::string& var) {
    Require(State::Editing);
    if (!m_constants.contains(var)) throw std::invalid_argument("Константа не найдена.");
    CheckRemoval(nullptr, var);
    m_constants.erase(var);
}

// Сохранённая формула должна вновь пройти разбор при открытии работы.
// В разных таблицах одна и та же переменная может встречаться многократно.
void Lab::CheckRemoval(const Table* source, const std::string& var) const {
    for (const auto& f : m_formulas) {
        const auto& vars = f->GetVars();
        if (std::ranges::find(vars, var) == vars.end()) continue;
        if (source)
            for (const auto& t : m_tables)
                if (&t != source && (t.FindColumn(var) || t.GetConstants().contains(var))) return;
        throw std::invalid_argument("Переменная «" + var + "» нужна формуле №" +
                                    std::to_string(f->GetId()) + ". Сначала удалите эту формулу.");
    }
}

Table& Lab::AddTable(const std::string& name, int experiments) {
    Require(State::Editing);
    if (GetTable(name)) throw std::invalid_argument("Таблица с таким названием уже есть.");
    auto& table = m_tables.emplace_back(name, experiments);
    table.m_owner = this;
    return table;
}

void Lab::RemoveTable(const std::string& name) {
    Require(State::Editing);
    auto it = std::ranges::find(m_tables, name, &Table::GetName);
    if (it == m_tables.end()) throw std::invalid_argument("Таблица не найдена.");
    for (const auto& col : it->GetColumns()) CheckRemoval(&*it, col->GetVar());
    for (const auto& entry : it->GetConstants()) CheckRemoval(&*it, entry.first);
    m_tables.erase(it);
}

Table* Lab::GetTable(const std::string& name) {
    auto it = std::ranges::find(m_tables, name, &Table::GetName);
    return it == m_tables.end() ? nullptr : &*it;
}

const Table* Lab::GetTable(const std::string& name) const {
    auto it = std::ranges::find(m_tables, name, &Table::GetName);
    return it == m_tables.end() ? nullptr : &*it;
}

AvailableVars Lab::GetAvailableVars() const {
    AvailableVars vars;
    for (const auto& entry : m_constants) vars.emplace(entry.first);
    for (const auto& t : m_tables) {
        for (const auto& entry : t.GetConstants()) vars.emplace(entry.first);
        for (const auto& col : t.GetColumns()) vars.emplace(col->GetVar());
    }
    return vars;
}

std::shared_ptr<Formula> Lab::AddFormula(const std::string& expression, int id) {
    Require(State::Editing);
    if (id == 0) {
        // Идентификаторы ссылок локальны для файла конкретной работы.
        std::set<int> used;
        for (const auto& f : m_formulas) used.insert(f->GetId());
        id = 1;
        while (used.contains(id)) ++id;
    } else if (GetFormula(id)) {
        throw std::invalid_argument("Номер формулы уже занят.");
    }
    auto f = std::make_shared<Formula>(FormulaParser::Parse(expression, GetAvailableVars(), id));
    m_formulas.push_back(f);
    return f;
}

std::shared_ptr<Formula> Lab::GetFormula(int id) const {
    auto it = std::ranges::find(m_formulas, id, &Formula::GetId);
    return it == m_formulas.end() ? nullptr : *it;
}

void Lab::RemoveFormula(int id) {
    Require(State::Editing);
    auto it = std::ranges::find(m_formulas, id, &Formula::GetId);
    if (it == m_formulas.end()) throw std::invalid_argument("Формула не найдена.");
    for (const auto& t : m_tables) {
        for (const auto& col : t.GetColumns()) {
            auto* f = dynamic_cast<const FormulaColumn*>(col.get());
            if (f && f->GetFormula() == *it)
                throw std::invalid_argument("Формула используется в таблице «" + t.GetName() +
                                            "», колонка «" + f->GetVar() + "».");
        }
    }
    m_formulas.erase(it);
}

} // namespace lab_comps
