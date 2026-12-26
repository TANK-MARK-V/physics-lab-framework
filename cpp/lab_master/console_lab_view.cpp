#include "console_lab_view.hpp"
#include "console.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>

namespace lab_comps {

using namespace lab_comps::console;

int ConsoleLabView::BuildMenu() const {
    std::cout << "\n" << lab_.GetName() << "  /  " << StateName(lab_.GetState()) << '\n';
    if (dirty_) std::cout << "  Внимание! Есть несохранённые изменения.\n";
    const auto state = lab_.GetState();
    if (state == State::Editing && lab_.GetTables().empty())
        std::cout << "  Начните с таблицы (2), добавьте столбцы (3), затем задайте формулы (4).\n";
    if (state == State::Working) {
        for (const auto& t : lab_.GetTables())
            std::cout << "  " << t.GetName() << " — "
                      << (t.GetState() == State::Signed ? "подписана"
                          : t.IsReady() ? "готова к подписи" : "нужны данные или расчёт") << '\n';
    }
    std::cout << "  1  Просмотреть работу и результаты\n";
    if (state == State::Editing) {
        std::cout << "  2  Добавить таблицу          3  Столбцы таблицы\n"
                     "  4  Формулы                   5  Константы работы\n"
                     "  6  Константы таблицы         7  Изменить или удалить таблицу\n"
                     "  8  Изменить описание         9  Начать измерения\n";
    } else if (state == State::Working) {
        std::cout << "  2  Ввести измерения          3  Рассчитать таблицу\n"
                     "  4  Рассчитать все таблицы    5  Константы работы\n"
                     "  6  Константы таблицы         7  Подписать таблицу\n"
                     "  8  Подписать всю работу      9  Вернуться к редактированию\n";
    } else {
        std::cout << "  2  Выгрузить отчёт Markdown (обновляет файл отчёта работы)\n"
                     "  3  Разблокировать работу\n";
    }
    const auto& tables = lab_.GetTables();
    const bool longTable = std::any_of(tables.begin(), tables.end(),
        [](const Table& t) { return t.GetExperiments() > 20; });
    if (longTable) std::cout << "  10 Просмотреть строки таблицы\n";
    const int last = state == State::Signed ? 3 : 9;
    const int choice = Menu("  0  К списку работ", longTable ? 10 : last);
    if (choice > last && choice != 10)
        throw std::invalid_argument("Такого пункта в меню нет.");
    return choice;
}

Table& ConsoleLabView::SelectTable(bool forChange) {
    const auto& tables = lab_.GetTables();
    if (tables.empty()) throw std::invalid_argument("Сначала добавьте таблицу.");
    for (std::size_t i = 0; i < tables.size(); ++i)
        std::cout << "  " << i + 1 << ". " << tables[i].GetName()
                  << "  |  опытов " << tables[i].GetExperiments()
                  << "  |  " << StateName(tables[i].GetState()) << '\n';
    const int n = Number("Номер таблицы", 1, static_cast<int>(tables.size()));
    const auto& item = tables[n - 1];
    if (forChange && lab_.GetState() == State::Working && item.GetState() == State::Signed)
        throw std::invalid_argument("Таблица подписана. Для правок вернитесь к редактированию.");
    return *lab_.GetTable(item.GetName());
}

void ConsoleLabView::ShowResult() const {
    std::cout << "\n" << lab_.GetName() << '\n';
    if (!lab_.GetDescription().empty()) std::cout << lab_.GetDescription() << '\n';
    PrintConstants(lab_.GetConstants());
    PrintFormulas(lab_);
    for (const auto& table : lab_.GetTables()) ShowTable(table);
}

void ConsoleLabView::EditTable(Table& table) {
    const int choice = Submenu("  1  Переименовать   2  Изменить число опытов   3  Удалить", 3);
    if (choice == 1) {
        table.SetName(Ask("Новое название таблицы"));
    } else if (choice == 2) {
        const int rows = Number("Новое число опытов", 1, 100000);
        if (rows == table.GetExperiments()) return;
        Confirm("Измерения будут очищены. Заданные столбцы будут обрезаны или дополнены\n"
                "последним значением. Изменить число опытов?");
        table.SetExperiments(rows);
    } else {
        const auto name = table.GetName();
        Confirm("Удалить таблицу «" + name + "» со всеми данными?");
        lab_.RemoveTable(name);
    }
}

void ConsoleLabView::EditColumns(Table& table) {
    ColumnList(table);
    const int choice = Submenu(
        "  Добавить столбец\n"
        "  1  Измерения   2  Заданные значения   3  Вычисление по формуле\n"
        "  Изменить столбец\n"
        "  4  Название и точность   5  Значения или формула   6  Удалить", 6);
    if (choice <= 3) {
        if (choice == 3 && lab_.GetFormulas().empty())
            throw std::invalid_argument("Сначала добавьте формулу в пункте 4 меню работы.");
        const auto name = Ask("Название с единицей измерения (например, Время, с)");
        const auto var = Ask("Обозначение латиницей (например, t)");
        const int digits = Number("Знаков после запятой (0–15)", 0, 15);
        if (choice == 1) {
            table.CreateInputColumn(name, var, digits);
        } else if (choice == 2) {
            table.CreateConstantColumn(name, var, digits, Measurements(table.GetExperiments()));
        } else {
            PrintFormulas(lab_);
            table.CreateFormulaColumn(name, var, digits, lab_.GetFormula(FormulaId(lab_)));
        }
        return;
    }
    const auto var = Ask("Обозначение столбца");
    const auto* col = table.FindColumn(var);
    if (!col) throw std::invalid_argument("Столбец «" + var + "» не найден.");
    if (choice == 4) {
        auto name = Ask("Новое название (Enter — оставить прежнее)", true);
        if (name.empty()) name = col->GetName();
        table.EditColumn(var, name, Number("Знаков после запятой (0–15)", 0, 15));
    } else if (choice == 5) {
        if (col->GetType() == "constant") {
            table.SetConstantColumnData(var, Measurements(table.GetExperiments()));
        } else if (col->GetType() == "formula") {
            PrintFormulas(lab_);
            table.SetColumnFormula(var, lab_.GetFormula(FormulaId(lab_)));
        } else {
            throw std::invalid_argument("Для ввода измерений выберите пункт 9 в меню работы.");
        }
    } else {
        Confirm("Удалить столбец «" + var + "»?");
        table.RemoveColumn(var);
    }
}

void ConsoleLabView::EditFormulas() {
    PrintFormulas(lab_);
    const int choice = Submenu("  1  Добавить формулу   2  Удалить формулу", 2);
    if (choice == 1) {
        std::cout << "  Доступные обозначения";
        const auto vars = lab_.GetAvailableVars();
        if (vars.empty()) std::cout << " отсутствуют";
        for (const auto& var : vars) std::cout << "  " << var;
        std::cout << "\n  Укажите правую часть равенства, например s / t или sqrt(x^2 + y^2).\n"
                     "  Дроби пишите с точкой. Углы задавайте в радианах.\n"
                     "  Функции   sqrt abs exp ln log10 sin cos tan asin acos atan\n";
        const auto formula = lab_.AddFormula(Ask("Выражение"));
        std::cout << "Добавлена формула " << formula->GetId()
                  << ". Выберите её при создании вычисляемого столбца.\n";
    } else {
        const int id = FormulaId(lab_);
        Confirm("Удалить формулу " + std::to_string(id) + "?");
        lab_.RemoveFormula(id);
    }
}

void ConsoleLabView::EditLab(int choice) {
    switch (choice) {
        case 2: {
            const auto name = Ask("Название таблицы");
            lab_.AddTable(name, Number("Число опытов (1–100000)", 1, 100000));
            break;
        }
        case 3: EditColumns(SelectTable()); break;
        case 4: EditFormulas(); break;
        case 7: EditTable(SelectTable()); break;
        case 8: lab_.SetDescription(Ask("Новое описание (Enter — очистить)", true)); break;
        case 9: lab_.StartWork(); break;
    }
}

void ConsoleLabView::InputData() {
    Table& table = SelectTable();
    const auto& cols = table.GetColumns();
    if (std::none_of(cols.begin(), cols.end(), [](const auto& c) { return c->GetType() == "input"; }))
        throw std::invalid_argument("В таблице нет столбцов для ввода измерений.");
    ColumnList(table, true);
    const auto var = Ask("Обозначение столбца для ввода");
    const auto* col = table.FindColumn(var);
    if (!col || col->GetType() != "input")
        throw std::invalid_argument("Выберите обозначение из списка измерений.");
    if (!col->GetData().empty()) std::cout << "Введённые числа заменят предыдущие измерения.\n";
    table.SetColumnData(var, Measurements(table.GetExperiments()));
}

void ConsoleLabView::Work(int choice) {
    switch (choice) {
        case 2: InputData(); break;
        case 3: {
            Table& table = SelectTable();
            dirty_ = true;
            table.Calculate(lab_.GetConstants());
            std::cout << "Расчёт таблицы выполнен.\n";
            ShowTable(table);
            break;
        }
        case 4:
            // Если одна формула дала ошибку, сохраняем успешно вычисленные столбцы.
            dirty_ = true;
            lab_.RunCalculations();
            std::cout << "Расчёт завершён.\n";
            ShowResult();
            break;
        case 7:
            SelectTable().Sign();
            std::cout << "Таблица подписана.\n";
            break;
        case 8:
            lab_.SignAll();
            std::cout << "Работа и все таблицы подписаны.\n";
            break;
        case 9:
            Confirm("Снять подписи таблиц и очистить результаты расчёта? Измерения сохранятся.");
            lab_.FinishWork();
            break;
    }
}

void ConsoleLabView::SaveChanges() {
    if (!dirty_) return;
    try {
        storage_.SaveLabConfig(lab_);
        dirty_ = false;
        std::cout << "Изменения сохранены.\n";
    } catch (const std::exception& e) {
        std::cout << "Сохранить работу не удалось. " << e.what()
                  << "\nПри следующем действии программа повторит попытку.\n";
    }
}

void ConsoleLabView::Run() {
    for (;;) {
        try {
            const int choice = BuildMenu();
            if (choice == 0) {
                SaveChanges();
                if (dirty_) Confirm("Выйти с потерей несохранённых изменений?");
                return;
            }
            if (choice == 1) {
                ShowResult();
            } else if (choice == 10) {
                const auto& table = SelectTable(false);
                const int start = Number("Номер первого опыта", 1, table.GetExperiments());
                ColumnList(table);
                PrintRows(table, start - 1, 20);
            } else if (lab_.GetState() == State::Signed && choice == 2) {
                const auto file = storage_.ExportLabReport(lab_);
                std::cout << "Отчёт сохранён в файле\n" << file << '\n';
            } else {
                if (choice == 5) EditConstants(lab_);
                else if (choice == 6) EditConstants(SelectTable());
                else if (lab_.GetState() == State::Editing) EditLab(choice);
                else if (lab_.GetState() == State::Working) Work(choice);
                else {
                    Confirm("Снять все подписи и очистить результаты расчёта? Измерения сохранятся.");
                    lab_.Unlock();
                }
                dirty_ = true;
            }
        } catch (const Cancelled&) {
            std::cout << "Действие отменено.\n";
        } catch (const std::exception& e) {
            Error(e);
        } catch (const EndOfInput&) {
            SaveChanges();
            if (dirty_) std::cerr << "Внимание! Последние изменения не удалось записать.\n";
            throw;
        }
        SaveChanges();
    }
}

} // namespace lab_comps
