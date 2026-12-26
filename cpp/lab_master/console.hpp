#pragma once

#include "../formula/formula.hpp"
#include "../lab.hpp"
#include "../table/table.hpp"

#include <exception>
#include <string>
#include <vector>

namespace lab_comps::console {

struct EndOfInput {};
struct Cancelled {};

// Ввод-вывод
std::string ReadLine();
std::string Ask(const std::string& prompt, bool allowEmpty = false);
int Number(const std::string& prompt, int low, int high);
int Menu(const std::string& options, int last);
int Submenu(const std::string& options, int last);
void Confirm(const std::string& action);
double NumericValue(std::string text);
std::vector<double> Measurements(int count);

// Вывод предметной области
const char* StateName(State state);
void PrintConstants(const Values& constants);
void PrintFormulas(const Lab& lab);
int FormulaId(const Lab& lab);
void ColumnList(const Table& table, bool inputOnly = false);
void PrintRows(const Table& table, int first, int count);
void ShowTable(const Table& table);
void Error(const std::exception& e);

template<class Scope>
void EditConstants(Scope& scope) {
    PrintConstants(scope.GetConstants());
    const int action = scope.GetState() == State::Editing
        ? Submenu("  1  Задать значение   2  Удалить", 2)
        : Submenu("  1  Задать значение", 1);
    const auto var = Ask("Обозначение константы (например, g)");
    if (action == 1) {
        scope.SetConstant(var, NumericValue(Ask("Значение")));
    } else {
        Confirm("Удалить константу «" + var + "»?");
        scope.RemoveConstant(var);
    }
}

} // namespace lab_comps::console