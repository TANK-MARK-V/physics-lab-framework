#pragma once

#include "../columns/base_column.hpp"
#include "../columns/constant_column.hpp"
#include "../columns/formula_column.hpp"
#include "../columns/input_column.hpp"


#include <iterator>
#include <list>
#include <map>

namespace lab_comps {

enum class State { Editing, Working, Signed };
class Lab;

class Table {
    friend class Lab;
    friend class LabStorage;

    std::string m_name;
    int m_experiments;
    std::list<std::unique_ptr<BaseColumn>> m_columns;
    std::map<std::string, BaseColumn*> m_lookup;
    Values m_constants;
    State m_state = State::Editing;
    Lab* m_owner = nullptr;

    void Require(State expected) const;
    void ValidateVar(const std::string& var) const;
    void ValidateFormula(const std::shared_ptr<Formula>& formula) const;
    void Invalidate();
    BaseColumn& Column(const std::string& var);

public:
    Table(const std::string& name, int experiments);
    Table(const Table&) = delete;
    Table& operator=(const Table&) = delete;
    Table(Table&&) noexcept = default;
    Table& operator=(Table&&) noexcept = default;

    const std::string& GetName() const { return m_name; }
    void SetName(const std::string& name);
    int GetExperiments() const { return m_experiments; }
    void SetExperiments(int experiments);
    State GetState() const { return m_state; }
    void StartWork();
    void FinishWork();
    void Sign();
    void Unlock();
    bool IsReady() const;

    const Values& GetConstants() const { return m_constants; }
    void SetConstant(const std::string& var, double value);
    void RemoveConstant(const std::string& var);
    const std::list<std::unique_ptr<BaseColumn>>& GetColumns() const { return m_columns; }
    void CreateInputColumn(const std::string& name, const std::string& var, int precision);
    void CreateConstantColumn(const std::string& name, const std::string& var,
                              int precision, std::vector<double> data);
    void CreateConstantColumn(const std::string& name, const std::string& var,
                              int precision, double value);
    void CreateFormulaColumn(const std::string& name, const std::string& var,
                             int precision, std::shared_ptr<Formula> formula);
    void InsertColumnAt(std::size_t index, std::unique_ptr<BaseColumn> col);
    void RemoveColumn(const std::string& var);
    void EditColumn(const std::string& var, const std::string& name, int precision);
    void SetConstantColumnData(const std::string& var, std::vector<double> data);
    void SetColumnFormula(const std::string& var, std::shared_ptr<Formula> formula);
    void SetColumnData(const std::string& var, std::vector<double> data);
    BaseColumn* FindColumn(const std::string& var);
    const BaseColumn* FindColumn(const std::string& var) const;
    BaseColumn* FindColumn(int id);
    const BaseColumn* FindColumn(int id) const;
    void Calculate(const Values& labConstants = {});

    class Iterator {
        const Table* m_table = nullptr;
        std::size_t m_index = 0;
        mutable Values m_row;
    public:
        using iterator_category = std::input_iterator_tag;
        using value_type = Values;
        using difference_type = std::ptrdiff_t;
        using reference = const Values&;
        using pointer = const Values*;

        Iterator() = default;
        Iterator(const Table& table, std::size_t index) : m_table(&table), m_index(index) {}
        reference operator*() const;
        pointer operator->() const { return &**this; }
        Iterator& operator++() { ++m_index; m_row.clear(); return *this; }
        Iterator operator++(int) { auto copy = *this; ++(*this); return copy; }
        bool operator==(const Iterator& other) const {
            return m_table == other.m_table && m_index == other.m_index;
        }
    };
    Iterator begin() const { return {*this, 0}; }
    Iterator end() const { return {*this, static_cast<std::size_t>(m_experiments)}; }
};

} // namespace lab_comps
