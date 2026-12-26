#include "formula.hpp"
#include "formula_detail.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace lab_comps {

using detail::Digit;
using detail::Functions;
using detail::Letter;
using Kind = Token::Kind;

namespace {

double Binary(char op, double a, double b) {
    switch (op) {
    case '+': return a + b;
    case '-': return a - b;
    case '*': return a * b;
    case '/':
        if (b == 0) throw std::domain_error("Деление на ноль.");
        return a / b;
    case '^':
        if (a == 0 && b <= 0) throw std::domain_error("Недопустимая степень нуля.");
        return std::pow(a, b);
    default: throw std::logic_error("Неизвестная операция.");
    }
}

} // namespace

bool IsIdentifier(const std::string& name) {
    return !name.empty() && Letter(name.front()) &&
        std::all_of(name.begin() + 1, name.end(),
                    [](char c) { return Letter(c) || Digit(c); });
}

double Formula::Evaluate(const Values& vars) const {
    std::vector<double> stack;
    stack.reserve(m_postfix.size());
    for (const auto& token : m_postfix) {
        switch (token.kind) {
        case Kind::Number:
            stack.push_back(token.number);
            break;
        case Kind::Variable: {
            auto it = vars.find(token.text);
            if (it == vars.end())
                throw std::invalid_argument("Нет значения «" + token.text + "».");
            stack.push_back(it->second);
            break;
        }
        case Kind::Unary:
            stack.back() = token.text == "-"
                ? -stack.back()
                : Functions().at(token.text)(stack.back());
            break;
        case Kind::Binary: {
            const double b = stack.back();
            stack.pop_back();
            stack.back() = Binary(token.text.front(), stack.back(), b);
            break;
        }
        }
        if (!std::isfinite(stack.back()))
            throw std::domain_error("Недопустимый аргумент или переполнение при вычислении «"
                                    + token.text + "».");
    }
    if (stack.size() != 1) throw std::logic_error("Нарушена структура формулы.");
    return stack.back();
}

} // namespace lab_comps