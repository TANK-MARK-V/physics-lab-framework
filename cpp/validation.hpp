#pragma once

#include "exceptions.hpp"
#include "formula/formula.hpp"

#include <cmath>

namespace lab_comps::validate {

inline void Name(const std::string& name) {
    if (name.find_first_not_of(" \t\r\n") == std::string::npos ||
        name.find_first_of("\r\n") != std::string::npos || name.find('\0') != std::string::npos)
        throw std::invalid_argument("Введите непустое название в одну строку.");
}

inline void Precision(int precision) {
    if (precision < 0 || precision > 15)
        throw InvalidPrecisionError("Число знаков после запятой должно быть от 0 до 15.");
}

inline void Variable(const std::string& var) {
    if (!IsIdentifier(var))
        throw std::invalid_argument("Некорректное имя переменной «" + var + "».");
}

inline void Experiments(int count) {
    if (count < 1 || count > 100000)
        throw std::invalid_argument("Число опытов должно быть от 1 до 100000.");
}

inline void Number(double value) {
    if (!std::isfinite(value))
        throw std::invalid_argument("Допускаются только конечные числа.");
}

inline void Data(const std::vector<double>& data, int count) {
    if (data.size() != static_cast<std::size_t>(count))
        throw std::invalid_argument("Ожидается значений: " + std::to_string(count) +
                                    ", получено: " + std::to_string(data.size()) + ".");
    for (double value : data) Number(value);
}

} // namespace lab_comps::validate
