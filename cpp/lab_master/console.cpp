#include "console.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <iostream>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <iomanip>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace lab_comps::console {

// В классической консоли Windows чтение узких строк может терять кириллицу.
// Для файлов и каналов сохраняем обычный построчный ввод в UTF-8.
std::string ReadLine() {
#ifdef _WIN32
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode;
    if (GetConsoleMode(input, &mode)) {
        std::wstring line;
        do {
            wchar_t part[2048];
            DWORD count = 0;
            if (!ReadConsoleW(input, part, 2048, &count, nullptr) || !count || part[0] == 26)
                throw EndOfInput{};
            line.append(part, count);
        } while (line.back() != L'\n');
        const int length = static_cast<int>(line.size());
        const int size = WideCharToMultiByte(CP_UTF8, 0, line.data(), length, nullptr, 0, nullptr, nullptr);
        if (!size) throw std::runtime_error("Не удалось прочитать строку.");
        std::string utf8(size, '\0');
        WideCharToMultiByte(CP_UTF8, 0, line.data(), length, utf8.data(), size, nullptr, nullptr);
        return utf8;
    }
#endif
    std::string line;
    if (!std::getline(std::cin, line)) throw EndOfInput{};
    if (line.starts_with("\xEF\xBB\xBF")) line.erase(0, 3);
    return line;
}

std::string Ask(const std::string& prompt, bool allowEmpty) {
    std::cout << prompt << " > " << std::flush;
    std::string text = ReadLine();
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        if (allowEmpty) return {};
        throw Cancelled{};
    }
    text = text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
    if (text == "!") throw Cancelled{};
    return text;
}

int Number(const std::string& prompt, int low, int high) {
    const auto text = Ask(prompt);
    int number = 0;
    const auto end = text.data() + text.size();
    const auto [pos, error] = std::from_chars(text.data(), end, number);
    if (error != std::errc{} || pos != end || number < low || number > high)
        throw std::invalid_argument("Введите целое число от " + std::to_string(low)
                                    + " до " + std::to_string(high) + ".");
    return number;
}

int Menu(const std::string& options, int last) {
    std::cout << options << '\n';
    return Number("Выбор", 0, last);
}

int Submenu(const std::string& options, int last) {
    const int choice = Menu(options + "   0  Назад", last);
    if (!choice) throw Cancelled{};
    return choice;
}

void Confirm(const std::string& action) {
    if (Ask(action + "  [1 — да, иначе отмена]") != "1") throw Cancelled{};
}

double NumericValue(std::string text) {
    std::replace(text.begin(), text.end(), ',', '.');
    std::istringstream in(text);
    in.imbue(std::locale::classic());
    double value;
    if (!(in >> value) || !in.eof() || !std::isfinite(value))
        throw std::invalid_argument("Недопустимое число «" + text + "».");
    return value;
}

std::vector<double> Measurements(int count) {
    const auto text = Ask("Чисел через пробел — " + std::to_string(count)
                          + " (дроби с точкой или запятой)");
    std::istringstream in(text);
    std::vector<double> result;
    for (std::string token; in >> token;) result.push_back(NumericValue(token));
    if (result.size() != static_cast<std::size_t>(count))
        throw std::invalid_argument("Ожидалось " + std::to_string(count)
             + " значений, получено " + std::to_string(result.size()) + ".");
    return result;
}

const char* StateName(State state) {
    switch (state) {
        case State::Editing: return "Редактирование";
        case State::Working: return "Измерения и расчёт";
        case State::Signed:  return "Подписано";
    }
    throw std::logic_error("Неизвестное состояние.");
}

void PrintConstants(const Values& constants) {
    if (constants.empty()) return;
    std::ostringstream line;
    line << std::setprecision(15) << "  Константы";
    for (const auto& [var, value] : constants) line << "   " << var << " = " << value;
    std::cout << line.str() << '\n';
}

void PrintFormulas(const Lab& lab) {
    for (const auto& f : lab.GetFormulas())
        std::cout << "  Формула " << f->GetId() << "   " << f->GetExpression() << '\n';
}

int FormulaId(const Lab& lab) {
    if (lab.GetFormulas().empty())
        throw std::invalid_argument("Сначала добавьте формулу в пункте 4.");
    return Number("Номер формулы", 1, std::numeric_limits<int>::max());
}

void ColumnList(const Table& table, bool inputOnly) {
    for (const auto& col : table.GetColumns()) {
        const auto type = col->GetType();
        if (inputOnly && type != "input") continue;
        std::cout << "  " << col->GetVar() << "   " << col->GetName() << "  (";
        if (type == "input") std::cout << "измерение";
        else if (type == "constant") std::cout << "задано";
        else if (const auto* fc = dynamic_cast<const FormulaColumn*>(col.get()))
            std::cout << "формула " << fc->GetFormula()->GetId();
        std::cout << ", знаков " << col->GetPrecision() << ")";
        if (col->GetData().empty()) std::cout << "  — нет данных";
        std::cout << '\n';
    }
}

// Ширина определяется только видимыми числами и латинскими обозначениями.
// Подписи с единицами вынесены наверх, чтобы кириллица не сдвигала сетку.
void PrintRows(const Table& table, int first, int count) {
    const int end = std::min(first + count, table.GetExperiments());
    std::vector<std::ostringstream> lines(end - first + 1);
    lines[0] << "  Опыт";
    for (int i = first; i < end; ++i) lines[i - first + 1] << std::setw(6) << i + 1;
    for (const auto& col : table.GetColumns()) {
        std::vector<std::string> cells{col->GetVar()};
        std::size_t width = cells.front().size();
        const auto& data = col->GetData();
        for (int i = first; i < end; ++i) {
            std::ostringstream cell;
            if (static_cast<std::size_t>(i) < data.size())
                cell << std::fixed << std::setprecision(col->GetPrecision()) << data[i];
            else cell << '-';
            cells.push_back(cell.str());
            width = std::max(width, cells.back().size());
        }
        for (std::size_t i = 0; i < lines.size(); ++i)
            lines[i] << "  " << std::setw(static_cast<int>(width)) << cells[i];
    }
    for (const auto& line : lines) std::cout << line.str() << '\n';
}

void ShowTable(const Table& table) {
    std::cout << "\n" << table.GetName() << "  |  " << StateName(table.GetState())
              << "  |  опытов " << table.GetExperiments() << '\n';
    PrintConstants(table.GetConstants());
    if (table.GetColumns().empty()) {
        std::cout << "  Нет столбцов.\n";
        return;
    }
    ColumnList(table);
    constexpr int page = 20;
    PrintRows(table, 0, page);
    if (table.GetExperiments() > page)
        std::cout << "  Показаны первые " << page << " опытов. Другие строки доступны в пункте 10.\n";
}

void Error(const std::exception& e) {
    std::cout << "\nОшибка. " << e.what() << '\n';
}

} // namespace lab_comps::console