#include "formula_parser.hpp"
#include "formula_detail.hpp"

#include <algorithm>
#include <atomic>
#include <charconv>
#include <cmath>
#include <stdexcept>

namespace lab_comps {

using detail::Digit;
using detail::Functions;
using detail::Letter;
using Kind = Token::Kind;

namespace {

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
            if (result.ec != std::errc{} || !std::isfinite(number))
                Error("Некорректное число.");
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
                if (!available.contains(name))
                    Error("Неизвестная переменная «" + name + "».");
                if (used.insert(name).second) vars.push_back(name);
                code.push_back({Kind::Variable, name});
                return;
            }
            if (!Functions().contains(name))
                Error("Неизвестная функция «" + name + "».");
        }

        if (Peek() != '(')
            Error("Ожидалось число, имя или открывающая скобка.");
        ++pos;
        Expression(1, depth + 1);
        if (Peek() != ')')
            Error("Ожидалась закрывающая скобка.");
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
        if (pos != source.size())
            Error("Лишний символ или пропущен знак операции.");
    }
};

} // namespace

bool FormulaParser::CheckVars(const std::vector<std::string>& vars,
                              const AvailableVars& names) {
    return std::all_of(vars.begin(), vars.end(), [&](const auto& v) {
        return IsIdentifier(v) && names.contains(v);
    });
}

Formula FormulaParser::Parse(const std::string& expression,
                             const AvailableVars& names, int id) {
    Reader reader(expression, names);
    // Явные номера относятся только к своей работе, автономные получают счётчик.
    static std::atomic<unsigned long long> lastId{0};
    constexpr int maxId = 1'000'000'000;
    const auto number = id ? static_cast<unsigned long long>(id) : ++lastId;
    if (number > maxId)
        throw std::invalid_argument("Недопустимый идентификатор формулы.");
    return Formula(static_cast<int>(number), expression,
                   std::move(reader.vars), std::move(reader.code));
}

} // namespace lab_comps