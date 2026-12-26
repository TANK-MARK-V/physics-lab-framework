#include "base_column.hpp"

#include <iostream>
#include <utility>

namespace lab_comps {

BaseColumn::BaseColumn(std::string name, std::string var, int precision)
    : m_name(std::move(name)), m_var(std::move(var)), m_precision(precision) {
    validate::Name(m_name);
    validate::Variable(m_var);
    validate::Precision(m_precision);
}

// Копия получает собственный ID и не связана с исходной таблицей.
BaseColumn::BaseColumn(const BaseColumn& other)
    : m_name(other.m_name), m_var(other.m_var), m_precision(other.m_precision),
      m_data(other.m_data) {}

void BaseColumn::RequireDetached() const {
    if (m_bound)
        throw InvalidStateTransitionError("Изменяйте колонку через методы таблицы.");
}

void BaseColumn::SetData(std::vector<double> data) {
    RequireDetached();
    for (double value : data) validate::Number(value);
    m_data = std::move(data);
}

BaseColumn::Cell& BaseColumn::Cell::operator=(double value) {
    m_column.RequireDetached();
    validate::Number(value);
    m_column.m_data.at(m_index) = value;
    return *this;
}

void BaseColumn::SetName(const std::string& name) {
    RequireDetached();
    validate::Name(name);
    m_name = name;
}

void BaseColumn::SetPrecision(int precision) {
    RequireDetached();
    validate::Precision(precision);
    m_precision = precision;
}

std::string BaseColumn::Describe() const {
    return m_var + " (" + m_name + ")";
}

} // namespace lab_comps