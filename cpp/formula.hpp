#pragma once

#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace lab_comps {

using Values = std::map<std::string, double>;
using AvailableVars = std::set<std::string>;

bool IsIdentifier(const std::string& name);

struct Token {
    enum class Kind { Number, Variable, Unary, Binary };
    Kind kind;
    std::string text;
    double number = 0;
};

// После разбора формула неизменна. Её можно использовать в нескольких таблицах.
class Formula {
    friend class FormulaParser;
    int m_id;
    std::string m_expression;
    std::vector<std::string> m_vars;
    std::vector<Token> m_postfix;

    Formula(int id, std::string expression, std::vector<std::string> vars,
            std::vector<Token> postfix)
        : m_id(id), m_expression(std::move(expression)), m_vars(std::move(vars)),
          m_postfix(std::move(postfix)) {}
public:
    Formula(const Formula&) = default;
    Formula(Formula&&) noexcept = default;
    Formula& operator=(const Formula&) = delete;
    Formula& operator=(Formula&&) = delete;
    int GetId() const noexcept { return m_id; }
    const std::string& GetExpression() const noexcept { return m_expression; }
    const std::vector<std::string>& GetVars() const noexcept { return m_vars; }
    const std::vector<Token>& GetPostfix() const noexcept { return m_postfix; }
    double Evaluate(const Values& vars) const;
};

class FormulaParser {
public:
    static Formula Parse(const std::string& expression, const AvailableVars& available,
                         int id = 0);
    static bool CheckVars(const std::vector<std::string>& vars, const AvailableVars& available);
};

} // namespace lab_comps
