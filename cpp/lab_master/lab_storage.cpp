#include "lab_storage.hpp"
#include "../formula/formula.hpp"
#include "../formula/formula_parser.hpp"


#include <algorithm>
#include <charconv>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <locale>
#include <set>
#include <stdexcept>
#include <string_view>
#include <type_traits>
#include <utility>

namespace lab_comps {
namespace {
namespace fs = std::filesystem;
using StorageError = std::runtime_error;

std::string Utf8(const fs::path& path) {
    auto u = path.u8string();
    return {u.begin(), u.end()};
}

fs::path ProjectPath(const std::string& path) {
    if (path.empty()) throw StorageError("Путь к проекту не указан.");
    return fs::absolute(fs::path(std::u8string(path.begin(), path.end()))).lexically_normal();
}

// Переименование в пределах одного каталога заменяет старую версию
// лишь после успешной записи и закрытия новой.
template<class Writer>
void WriteFile(const fs::path& path, Writer write) {
    auto tmp = path;
    tmp += ".tmp";
    if (fs::exists(fs::symlink_status(tmp)))
        throw StorageError("Найден временный файл. Проверьте его перед повторной записью: " + Utf8(tmp));
    try {
        std::ofstream out(tmp, std::ios::binary);
        out.imbue(std::locale::classic());
        if (!out) throw StorageError("Не удалось создать файл " + Utf8(tmp));
        write(out);
        out.close();
        if (!out) throw StorageError("Не удалось завершить запись " + Utf8(tmp));
        std::error_code ec;
        fs::rename(tmp, path, ec);
        if (ec) throw StorageError("Не удалось заменить файл " + Utf8(path));
    } catch (...) {
        std::error_code ignored;
        fs::remove(tmp, ignored);
        throw;
    }
}

class ConfigReader {
    std::ifstream in;
public:
    explicit ConfigReader(const fs::path& path) : in(path, std::ios::binary) {
        in.imbue(std::locale::classic());
        if (!in) throw StorageError("Не удалось открыть файл " + Utf8(path));
        if (in.peek() == 0xEF && (in.get() != 0xEF || in.get() != 0xBB || in.get() != 0xBF))
            throw StorageError("Некорректный заголовок UTF-8.");
    }

    template<class T> T Get() {
        std::string token;
        if (!(in >> token)) throw StorageError("Запись оборвана.");
        if constexpr (std::is_same_v<T, std::string>) {
            return token;
        } else {
            T value;
            const auto end = token.data() + token.size();
            const auto [pos, ec] = std::from_chars(token.data(), end, value);
            if (ec != std::errc{} || pos != end) throw StorageError("Ожидалось число.");
            return value;
        }
    }
    void Expect(const std::string& word) {
        if (Get<std::string>() != word) throw StorageError("Ожидалось поле «" + word + "».");
    }
    std::string Text() {
        std::string s;
        in >> std::ws;
        if (in.peek() != '"' || !(in >> std::quoted(s)))
            throw StorageError("Ожидалась строка в кавычках.");
        return s;
    }
    int Count() {
        int n = Get<int>();
        if (n < 0 || n > 100000) throw StorageError("Недопустимое количество элементов.");
        return n;
    }
    double Number() {
        double n = Get<double>();
        if (!std::isfinite(n)) throw StorageError("Требуется конечное число.");
        return n;
    }
    State ReadState() {
        const auto s = Get<std::string>();
        if (s == "editing") return State::Editing;
        if (s == "working") return State::Working;
        if (s == "signed") return State::Signed;
        throw StorageError("Неизвестное состояние работы или таблицы.");
    }
    Values Constants() {
        Expect("constants");
        Values values;
        for (int n = Count(); n > 0; --n) {
            Expect("constant");
            const auto key = Get<std::string>();
            if (!values.emplace(key, Number()).second)
                throw StorageError("Повтор константы " + key);
        }
        return values;
    }
    std::string Header() {
        Expect("PHYSICS_LAB");
        Expect("1");
        Expect("name");
        auto name = Text();
        if (name.empty()) throw StorageError("Имя работы отсутствует.");
        return name;
    }
    void Finish() {
        in >> std::ws;
        if (!in.eof() || in.bad()) throw StorageError("Лишние данные или ошибка чтения файла.");
    }
};

fs::path ReportPath(const fs::path& config) {
    return config.parent_path() / ("report-" + Utf8(config.stem()).substr(4) + ".md");
}

// Читаем только заголовки. Содержимое загружается по запросу.
std::map<std::string, fs::path> Catalog(const fs::path& root) {
    if (root.empty()) throw StorageError("Сначала откройте проект.");
    ConfigReader marker(root / "project.txt");
    marker.Expect("PHYSICS_PROJECT");
    marker.Expect("1");
    marker.Finish();
    std::map<std::string, fs::path> files;
    for (const auto& entry : fs::directory_iterator(root)) {
        const auto path = entry.path();
        auto stem = Utf8(path.stem());
        if (path.extension() != ".txt" || !stem.starts_with("lab-") || stem.size() == 4 ||
            stem.find_first_not_of("0123456789", 4) != std::string::npos) continue;
        if (!fs::is_regular_file(entry.symlink_status()))
            throw StorageError("Ожидался обычный файл " + Utf8(path));
        try {
            auto name = ConfigReader(path).Header();
            if (!files.emplace(name, path).second)
                throw StorageError("Дублируется имя работы «" + name + "».");
        } catch (const StorageError& e) {
            throw StorageError(Utf8(path.filename()) + ": " + e.what());
        }
    }
    return files;
}

const char* ConfigStateName(State state) {
    if (state == State::Signed) return "signed";
    if (state == State::Working) return "working";
    return "editing";
}

// Кратчайшая десятичная запись с точным обратным преобразованием в double.
std::string NumberText(double value) {
    char buffer[64];
    auto result = std::to_chars(buffer, buffer + sizeof buffer, value);
    if (result.ec != std::errc{} || !std::isfinite(value))
        throw StorageError("Неверное числовое значение.");
    return {buffer, result.ptr};
}

void WriteConstants(std::ostream& out, const Values& constants) {
    out << "constants " << constants.size() << '\n';
    for (const auto& [key, value] : constants)
        out << "constant " << key << ' ' << NumberText(value) << '\n';
}

struct ColumnRecord {
    std::string type, name, var;
    int precision, formulaId = 0;
    std::vector<double> data;
};

struct TableRecord {
    std::string name;
    int rows;
    State state;
    Values constants;
    std::vector<ColumnRecord> columns;
};

TableRecord ReadTable(ConfigReader& in, AvailableVars& available) {
    in.Expect("table");
    TableRecord t{in.Text(), in.Count(), in.ReadState(), in.Constants(), {}};
    for (const auto& [key, value] : t.constants) available.insert(key);
    in.Expect("columns");
    for (int n = in.Count(); n > 0; --n) {
        ColumnRecord c;
        c.type = in.Get<std::string>();
        c.name = in.Text();
        c.var = in.Get<std::string>();
        c.precision = in.Get<int>();
        if (c.type == "formula") {
            c.formulaId = in.Get<int>();
            if (c.formulaId <= 0) throw StorageError("Неверная ссылка на формулу.");
        } else if (c.type != "input" && c.type != "constant") {
            throw StorageError("Неизвестный тип колонки.");
        }
        available.insert(c.var);
        in.Expect("data");
        int count = in.Count();
        if (count != t.rows && (count || c.type == "constant" || t.state == State::Signed))
            throw StorageError("Неверное число значений в колонке " + c.var);
        for (int j = 0; j < count; ++j) c.data.push_back(in.Number());
        t.columns.push_back(std::move(c));
    }
    return t;
}

bool SameResult(double a, double b) {
    // Реализации математических функций на разных платформах могут
    // отличаться на несколько единиц младшего разряда.
    return a == b || std::abs(a - b) <= 1e-12 * std::max(std::abs(a), std::abs(b));
}

void RestoreData(Table& table, const TableRecord& t, const Values& labConstants) {
    bool hasResults = false;
    bool partial = false;
    for (const auto& c : t.columns) {
        if (c.type == "input" && !c.data.empty()) table.SetColumnData(c.var, c.data);
        if (c.type == "formula") {
            if (c.data.empty()) partial = true;
            else hasResults = true;
        }
    }
    if (hasResults) {
        if (t.state == State::Editing) throw StorageError("В режиме правки остались результаты расчёта.");
        // Рабочий черновик может содержать только те колонки,
        // которые успели рассчитаться до ошибки (UC-8).
        try {
            table.Calculate(labConstants);
        } catch (const CalculationError&) {
            if (!partial || t.state != State::Working) throw;
        }
        for (const auto& c : t.columns) {
            if (c.type != "formula") continue;
            const auto& actual = table.FindColumn(c.var)->GetData();
            if (!std::equal(actual.begin(), actual.end(), c.data.begin(), c.data.end(), SameResult))
                throw StorageError("Не подтверждён результат в таблице «" + t.name + "», колонка " + c.var);
        }
    }
    if (t.state == State::Signed) table.Sign();
}

std::string Markdown(const std::string& text) {
    std::string result;
    for (char c : text) {
        if (c == '\r' || c == '\n') c = ' ';
        if (std::string_view("\\|*_`[]<>#~&!").find(c) != std::string_view::npos)
            result += '\\';
        result += c;
    }
    return result;
}

void ReportConstants(std::ostream& out, const Values& values) {
    for (const auto& [var, value] : values)
        out << "- `" << var << " = " << NumberText(value) << "`\n";
    out << '\n';
}
} // namespace

void LabStorage::CreateProject(const std::string& path) {
    auto root = ProjectPath(path);
    std::error_code ec;
    fs::create_directories(root, ec);
    if (ec) throw StorageError("Не удалось создать каталог " + path);
    if (!fs::is_empty(root)) throw StorageError("Для нового проекта выберите пустой каталог.");
    WriteFile(root / "project.txt", [](std::ostream& out) { out << "PHYSICS_PROJECT 1\n"; });
    m_project_root = std::move(root);
}

void LabStorage::OpenProject(const std::string& path) {
    auto root = ProjectPath(path);
    if (!fs::is_directory(root)) throw StorageError("Каталог проекта не найден.");
    Catalog(root);
    m_project_root = std::move(root);
}

std::vector<std::string> LabStorage::ListLabs() const {
    std::vector<std::string> names;
    for (const auto& [name, path] : Catalog(m_project_root)) names.push_back(name);
    return names;
}

fs::path LabStorage::ConfigPath(const std::string& name, bool create) const {
    auto files = Catalog(m_project_root);
    if (auto it = files.find(name); it != files.end()) return it->second;
    if (!create) throw StorageError("Работа «" + name + "» не найдена.");
    for (std::size_t n = 1; ; ++n) {
        auto path = m_project_root / ("lab-" + std::to_string(n) + ".txt");
        if (!fs::exists(fs::symlink_status(path)) && !fs::exists(fs::symlink_status(ReportPath(path))))
            return path;
    }
}

void LabStorage::SaveLabConfig(const Lab& lab) const {
    SaveLabConfig(lab, ConfigPath(lab.GetName(), true));
}

Lab LabStorage::LoadLabConfig(const std::string& name) const {
    return LoadLabFile(ConfigPath(name, false));
}

void LabStorage::RemoveLab(const std::string& name) const {
    auto file = ConfigPath(name, false);
    std::error_code ec;
    if (!fs::remove(file, ec)) throw StorageError("Не удалось удалить работу «" + name + "».");
}

std::string LabStorage::ExportLabReport(const Lab& lab) const {
    auto path = ReportPath(ConfigPath(lab.GetName(), false));
    ExportLabReport(lab, path);
    return Utf8(path);
}

void LabStorage::SaveLabConfig(const Lab& lab, const fs::path& path) {
    WriteFile(path, [&](std::ostream& out) {
        out << "PHYSICS_LAB 1\nname " << std::quoted(lab.GetName())
            << "\ndescription " << std::quoted(lab.GetDescription())
            << "\nstate " << ConfigStateName(lab.GetState()) << '\n';
        WriteConstants(out, lab.GetConstants());
        out << "formulas " << lab.GetFormulas().size() << '\n';
        const auto available = lab.GetAvailableVars();
        for (const auto& f : lab.GetFormulas()) {
            if (!FormulaParser::CheckVars(f->GetVars(), available))
                throw StorageError("Формула содержит неизвестные переменные.");
            out << "formula " << f->GetId() << ' ' << std::quoted(f->GetExpression()) << '\n';
        }
        out << "tables " << lab.GetTables().size() << '\n';
        for (const auto& t : lab.GetTables()) {
            out << "table " << std::quoted(t.GetName()) << ' ' << t.GetExperiments()
                << ' ' << ConfigStateName(t.GetState()) << '\n';
            WriteConstants(out, t.GetConstants());
            out << "columns " << t.GetColumns().size() << '\n';
            for (const auto& c : t.GetColumns()) {
                out << c->GetType() << ' ' << std::quoted(c->GetName())
                    << ' ' << c->GetVar() << ' ' << c->GetPrecision();
                if (auto* f = dynamic_cast<const FormulaColumn*>(c.get()))
                    out << ' ' << f->GetFormula()->GetId();
                out << "\ndata " << c->GetData().size();
                for (double d : c->GetData()) out << ' ' << NumberText(d);
                out << '\n';
            }
        }
        out << "end\n";
    });
}

Lab LabStorage::LoadLabFile(const fs::path& path) {
    ConfigReader in(path);
    const auto name = in.Header();
    in.Expect("description");
    Lab lab(name, in.Text());
    in.Expect("state");
    State state = in.ReadState();
    for (const auto& [var, value] : in.Constants()) lab.SetConstant(var, value);

    // Первый проход собирает имена даже для ссылок на последующие столбцы.
    std::vector<std::pair<int, std::string>> expressions;
    std::set<int> ids;
    in.Expect("formulas");
    for (int n = in.Count(); n > 0; --n) {
        in.Expect("formula");
        int id = in.Get<int>();
        if (id <= 0 || !ids.insert(id).second) throw StorageError("Неверный или повторный номер формулы.");
        expressions.emplace_back(id, in.Text());
    }
    auto available = lab.GetAvailableVars();
    std::vector<TableRecord> records;
    in.Expect("tables");
    for (int n = in.Count(); n > 0; --n) {
        records.push_back(ReadTable(in, available));
        State ts = records.back().state;
        if (state != ts && !(state == State::Working && ts == State::Signed))
            throw StorageError("Несовместимые состояния работы и таблицы.");
    }
    in.Expect("end");
    in.Finish();

    // Второй проход восстанавливает общие объекты формул и порядок столбцов.
    for (const auto& [id, expr] : expressions) {
        auto formula = FormulaParser::Parse(expr, available, id);
        lab.m_formulas.push_back(std::make_shared<Formula>(std::move(formula)));
    }
    for (const auto& record : records) {
        auto& table = lab.AddTable(record.name, record.rows);
        for (const auto& [key, value] : record.constants) table.SetConstant(key, value);
        for (const auto& c : record.columns) {
            if (c.type == "input") table.CreateInputColumn(c.name, c.var, c.precision);
            else if (c.type == "constant") table.CreateConstantColumn(c.name, c.var, c.precision, c.data);
            else {
                if (!ids.contains(c.formulaId)) throw StorageError("Ссылка на отсутствующую формулу.");
                table.CreateFormulaColumn(c.name, c.var, c.precision, lab.GetFormula(c.formulaId));
            }
        }
    }
    lab.StartWork();
    for (const auto& record : records)
        RestoreData(*lab.GetTable(record.name), record, lab.GetConstants());
    if (state == State::Editing) lab.FinishWork();
    if (state == State::Signed) lab.Sign();
    return lab;
}

void LabStorage::ExportLabReport(const Lab& lab, const fs::path& path) {
    if (lab.GetState() != State::Signed)
        throw InvalidStateTransitionError("Сначала подпишите работу.");
    WriteFile(path, [&](std::ostream& out) {
        out << "# " << Markdown(lab.GetName()) << "\n\n"
            << "**Лабораторная работа по физике** · Результаты подписаны\n\n";
        if (!lab.GetDescription().empty()) out << Markdown(lab.GetDescription()) << "\n\n";
        if (!lab.GetConstants().empty()) {
            out << "## Обозначения и константы работы\n\n";
            ReportConstants(out, lab.GetConstants());
        }
        int index = 0;
        for (const auto& table : lab.GetTables()) {
            out << "## Таблица " << ++index << ". " << Markdown(table.GetName()) << "\n\n";
            if (!table.GetConstants().empty()) {
                out << "**Условия опыта**\n\n";
                ReportConstants(out, table.GetConstants());
            }
            out << "| № |";
            for (const auto& c : table.GetColumns())
                out << ' ' << Markdown(c->GetName()) << " (`" << c->GetVar() << "`) |";
            out << "\n|---:|";
            for (std::size_t i = 0; i < table.GetColumns().size(); ++i) out << "---:|";
            out << '\n';
            for (int i = 0; i < table.GetExperiments(); ++i) {
                out << "| " << i + 1 << " |";
                for (const auto& c : table.GetColumns())
                    out << ' ' << std::fixed << std::setprecision(c->GetPrecision()) << c->Get(i) << " |";
                out << '\n';
            }
            out << "\n**Источники данных и формулы**\n\n";
            for (const auto& c : table.GetColumns()) {
                out << "- `" << c->GetVar();
                if (auto* f = dynamic_cast<const FormulaColumn*>(c.get()))
                    out << " = " << f->GetFormula()->GetExpression() << "`\n";
                else if (c->GetType() == "input") out << "` — измерено в ходе опыта\n";
                else out << "` — задано для каждого опыта\n";
            }
            out << '\n';
        }
    });
}

} // namespace lab_comps
