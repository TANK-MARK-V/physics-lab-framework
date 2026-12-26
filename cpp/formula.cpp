#include "formula.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <stdexcept>
#include <atomic>

namespace lab_comps {
namespace {
using Kind = Token::Kind;
using Function = double (*)(double);
const std::map<std::string, Function> functions{
    {"sin", std::sin}, {"cos", std::cos}, {"tan", std::tan},
    {"asin", std::asin}, {"acos", std::acos}, {"atan", std::atan},
    {"sqrt", std::sqrt}, {"abs", std::fabs}, {"exp", std::exp},
    {"ln", std::log}, {"log10", std::log10}
};

bool Letter(char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_';
}

bool Digit(char c) { return c >= '0' && c <= '9'; }

// Выражение разбирается один раз. При обходе операции записываются после операндов.
class Reader {
    const std::string& source;
    const AvailableVars& available;
    AvailableVars used;
    std::size_t pos = 0;

    [[noreturn]] void Error(const std::string& cause) const {
        throw std::invalid_argument("Позиция " + std::to_string(pos + 1) + ". " + cause);
    }

    char Peek() {
        while (pos < source.size() && (source[pos] == ' ' || source[pos] == '\t')) ++pos;
        return pos < source.size() ? source[pos] : '\0';
    }

    void Operand(unsigned depth) {
        char c = Peek();
        if (c == '+' || c == '-') {
            ++pos;
            Expression(3, depth + 1);
            if (c == '-') code.push_back({Kind::Unary, "-"});
            return;
        }
        if (Digit(c) || c == '.') {
            double number = 0;
            const auto first = source.data();
            const auto result = std::from_chars(first + pos, first + source.size(), number);
            if (result.ec != std::errc{} || !std::isfinite(number)) Error("Некорректное число.");
            pos = static_cast<std::size_t>(result.ptr - first);
            code.push_back({Kind::Number, {}, number});
            return;
        }

        std::string name;
        if (Letter(c)) {
            const auto begin = pos++;
            while (pos < source.size() && (Letter(source[pos]) || Digit(source[pos]))) ++pos;
            name = source.substr(begin, pos - begin);
            if (Peek() != '(') {
                if (!available.contains(name)) Error("Неизвестная переменная «" + name + "».");
                if (used.insert(name).second) vars.push_back(name);
                code.push_back({Kind::Variable, name});
                return;
            }
            if (!functions.contains(name)) Error("Неизвестная функция «" + name + "».");
        }

        if (Peek() != '(') Error("Ожидалось число, имя или открывающая скобка.");
        ++pos;
        Expression(1, depth + 1);
        if (Peek() != ')') Error("Ожидалась закрывающая скобка.");
        ++pos;
        if (!name.empty()) code.push_back({Kind::Unary, name});
    }

    void Expression(int minPriority, unsigned depth) {
        if (depth > 96) Error("Превышена допустимая глубина выражения.");
        Operand(depth);
        for (;;) {
            const char op = Peek();
            int priority = 0;
            if (op == '+' || op == '-') priority = 1;
            if (op == '*' || op == '/') priority = 2;
            if (op == '^') priority = 4;
            if (priority < minPriority) return;
            ++pos;
            // Степень связывается справа. Остальные бинарные операции — слева.
            Expression(priority + (op == '^' ? 0 : 1), depth + 1);
            code.push_back({Kind::Binary, std::string(1, op)});
        }
    }

public:
    std::vector<std::string> vars;
    std::vector<Token> code;

    Reader(const std::string& expression, const AvailableVars& names)
        : source(expression), available(names) {
        if (source.size() > 4096) Error("Формула длиннее 4096 байт.");
        Expression(1, 0);
        Peek();
        if (pos != source.size()) Error("Лишний символ или пропущен знак операции.");
    }
};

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
        std::all_of(name.begin() + 1, name.end(), [](char c) { return Letter(c) || Digit(c); });
}

bool FormulaParser::CheckVars(const std::vector<std::string>& vars, const AvailableVars& names) {
    return std::all_of(vars.begin(), vars.end(), [&](const auto& v) {
        return IsIdentifier(v) && names.contains(v);
    });
}

Formula FormulaParser::Parse(const std::string& expression, const AvailableVars& names, int id) {
    Reader reader(expression, names);
    // Явные номера относятся только к своей работе, автономные получают счётчик.
    static std::atomic<unsigned long long> lastId{0};
    constexpr int maxId = 1'000'000'000;
    const auto number = id ? static_cast<unsigned long long>(id) : ++lastId;
    if (number > maxId)
        throw std::invalid_argument("Недопустимый идентификатор формулы.");
    return Formula(static_cast<int>(number), expression, std::move(reader.vars), std::move(reader.code));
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
            if (it == vars.end()) throw std::invalid_argument("Нет значения «" + token.text + "».");
            stack.push_back(it->second);
            break;
        }
        case Kind::Unary:
            stack.back() = token.text == "-" ? -stack.back() : functions.at(token.text)(stack.back());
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
