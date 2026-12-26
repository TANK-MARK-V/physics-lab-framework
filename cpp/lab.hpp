#pragma once

#include "table/table.hpp"

namespace lab_comps {

class Lab {
    friend class Table;
    friend class LabStorage;

    std::string m_name, m_description;
    std::vector<Table> m_tables;
    Values m_constants;
    std::vector<std::shared_ptr<Formula>> m_formulas;
    State m_state = State::Editing;

    void Require(State expected) const;
    void RequireMutableConstants() const;
    void CheckRemoval(const Table* source, const std::string& var) const;
    void CheckTables(bool requireSignature) const;

public:
    explicit Lab(const std::string& name, std::string description = {});
    Lab(const Lab&) = delete;
    Lab& operator=(const Lab&) = delete;
    Lab(Lab&& other) noexcept;
    Lab& operator=(Lab&& other) noexcept;

    const std::string& GetName() const { return m_name; }
    void SetName(const std::string& name);
    const std::string& GetDescription() const { return m_description; }
    void SetDescription(const std::string& description);
    State GetState() const { return m_state; }
    void StartWork();
    void FinishWork();
    void Sign();
    void SignAll();
    void Unlock();
    void RunCalculations();

    const Values& GetConstants() const { return m_constants; }
    void SetConstant(const std::string& var, double value);
    void RemoveConstant(const std::string& var);
    const std::vector<Table>& GetTables() const { return m_tables; }
    Table& AddTable(const std::string& name, int experiments);
    void RemoveTable(const std::string& name);
    Table* GetTable(const std::string& name);
    const Table* GetTable(const std::string& name) const;

    AvailableVars GetAvailableVars() const;
    const std::vector<std::shared_ptr<Formula>>& GetFormulas() const { return m_formulas; }
    std::shared_ptr<Formula> AddFormula(const std::string& expression, int id = 0);
    std::shared_ptr<Formula> GetFormula(int id) const;
    void RemoveFormula(int id);
};

} // namespace lab_comps
