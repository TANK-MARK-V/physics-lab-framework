#pragma once

#include "../exceptions.hpp"
#include "../formula/formula.hpp"
#include "../validation.hpp"

#include <atomic>
#include <memory>
#include <ostream>
#include <string>
#include <vector>

namespace lab_comps {

class BaseColumn {
    friend class Table;
    friend class TableCalculator;

    inline static std::atomic<int> m_lastId{0};
    const int m_id = ++m_lastId;
    bool m_bound = false;

protected:
    void RequireDetached() const;
    std::string m_name, m_var;
    int m_precision;
    std::vector<double> m_data;
    BaseColumn(const BaseColumn& other);
    BaseColumn& operator=(const BaseColumn&) = delete;

public:
    BaseColumn(std::string name, std::string var, int precision);
    virtual ~BaseColumn() = default;
    virtual std::string GetType() const = 0;
    virtual std::string Describe() const;
    virtual std::unique_ptr<BaseColumn> Clone() const = 0;
    virtual bool NeedsCalculation() const { return false; }

    int GetId() const { return m_id; }
    const std::string& GetName() const { return m_name; }
    const std::string& GetVar() const { return m_var; }
    int GetPrecision() const { return m_precision; }
    const std::vector<double>& GetData() const { return m_data; }
    double Get(std::size_t i) const { return m_data.at(i); }
    void SetData(std::vector<double> data);
    void SetName(const std::string& name);
    void SetPrecision(int precision);

    // Объект-заместитель не выдаёт наружу ссылку на изменяемую ячейку
    // таблицы. Запись измерений проходит через Table::SetColumnData.
    class Cell {
        BaseColumn& m_column;
        std::size_t m_index;
    public:
        Cell(BaseColumn& column, std::size_t i) : m_column(column), m_index(i) {}
        operator double() const { return m_column.Get(m_index); }
        Cell& operator=(double value);
        Cell& operator=(const Cell& other) { return *this = static_cast<double>(other); }
    };

    double operator[](std::size_t i) const { return Get(i); }
    Cell operator[](std::size_t i) { (void)m_data.at(i); return {*this, i}; }
};

inline std::ostream& operator<<(std::ostream& out, const BaseColumn& col) {
    return out << col.Describe();
}

} // namespace lab_comps