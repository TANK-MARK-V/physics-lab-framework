#include "formula_detail.hpp"

#include <cmath>

namespace lab_comps::detail {

namespace {

const std::map<std::string, Function>& BuildFunctions() {
    static const std::map<std::string, Function> functions{
        {"sin", std::sin}, {"cos", std::cos}, {"tan", std::tan},
        {"asin", std::asin}, {"acos", std::acos}, {"atan", std::atan},
        {"sqrt", std::sqrt}, {"abs", std::fabs}, {"exp", std::exp},
        {"ln", std::log}, {"log10", std::log10}
    };
    return functions;
}

} // namespace

const std::map<std::string, Function>& Functions() {
    return BuildFunctions();
}

bool Letter(char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_';
}

bool Digit(char c) {
    return c >= '0' && c <= '9';
}

} // namespace lab_comps::detail