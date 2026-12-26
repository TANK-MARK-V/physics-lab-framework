package lab_master;

import java.io.IOException;
import java.util.List;
import columns.*;
import formula.Formula;
import lab.Lab;
import lab.State;
import table.Table;
import static lab.State.*;
import static lab_master.Console.*;

public final class ConsoleLabView {
    private final Lab lab;
    private final LabStorage storage;
    private boolean dirty;

    public ConsoleLabView(Lab lab, LabStorage storage) {
        this.lab = lab;
        this.storage = storage;
    }

    private int buildMenu() {
        State state = lab.getState();
        out.println("\n" + lab.getName() + "  /  " + stateName(state));
        if (dirty) out.println("  Внимание! Есть несохранённые изменения.");
        if (state == Editing && lab.getTables().isEmpty())
            out.println("  Начните с таблицы (2), добавьте столбцы (3), затем задайте формулы (4).");
        if (state == Working) {
            for (Table t : lab.getTables())
                out.println("  " + t.getName() + " — " + (t.getState() == Signed ? "подписана"
                    : t.isReady() ? "готова к подписи" : "нужны данные или расчёт"));
        }
        out.println("  1  Просмотреть работу и результаты");
        if (state == Editing) {
            out.println("  2  Добавить таблицу          3  Столбцы таблицы\n"
                      + "  4  Формулы                   5  Константы работы\n"
                      + "  6  Константы таблицы         7  Изменить или удалить таблицу\n"
                      + "  8  Изменить описание         9  Начать измерения");
        } else if (state == Working) {
            out.println("  2  Ввести измерения          3  Рассчитать таблицу\n"
                      + "  4  Рассчитать все таблицы    5  Константы работы\n"
                      + "  6  Константы таблицы         7  Подписать таблицу\n"
                      + "  8  Подписать всю работу      9  Вернуться к редактированию");
        } else {
            out.println("  2  Выгрузить отчёт Markdown (обновляет файл отчёта работы)\n"
                      + "  3  Разблокировать работу");
        }
        boolean longTable = lab.getTables().stream().anyMatch(t -> t.getExperiments() > 20);
        if (longTable) out.println("  10 Просмотреть строки таблицы");
        int last = state == Signed ? 3 : 9;
        int choice = menu("  0  К списку работ", longTable ? 10 : last);
        if (choice > last && choice != 10) throw new IllegalArgumentException("Такого пункта в меню нет.");
        return choice;
    }

    private Table selectTable(boolean forChange) {
        List<Table> tables = lab.getTables();
        if (tables.isEmpty()) throw new IllegalArgumentException("Сначала добавьте таблицу.");
        int n = 0;
        for (Table t : tables)
            out.println("  " + (++n) + ". " + t.getName() + "  |  опытов " + t.getExperiments()
                        + "  |  " + stateName(t.getState()));
        Table t = tables.get(number("Номер таблицы", 1, n) - 1);
        if (forChange && lab.getState() == Working && t.getState() == Signed)
            throw new IllegalArgumentException("Таблица подписана. Для правок вернитесь к редактированию.");
        return t;
    }

    private void showResult() {
        out.println("\n" + lab.getName());
        if (!lab.getDescription().isEmpty()) out.println(lab.getDescription());
        printConstants(lab.getConstants());
        printFormulas(lab);
        lab.getTables().forEach(Console::showTable);
    }

    private void editTable(Table t) {
        int choice = submenu("  1  Переименовать   2  Изменить число опытов   3  Удалить", 3);
        if (choice == 1) t.setName(ask("Новое название таблицы"));
        else if (choice == 2) {
            int rows = number("Новое число опытов", 1, 100000);
            if (rows == t.getExperiments()) return;
            confirm("Измерения будут очищены. Заданные столбцы будут обрезаны или дополнены\n"
                  + "последним значением. Изменить число опытов?");
            t.setExperiments(rows);
        } else {
            confirm("Удалить таблицу «" + t.getName() + "» со всеми данными?");
            lab.removeTable(t.getName());
        }
    }

    private void editColumns(Table t) {
        columnList(t, false);
        int choice = submenu("  Добавить столбец\n"
                + "  1  Измерения   2  Заданные значения   3  Вычисление по формуле\n"
                + "  Изменить столбец\n"
                + "  4  Название и точность   5  Значения или формула   6  Удалить", 6);
        if (choice <= 3) {
            if (choice == 3 && lab.getFormulas().isEmpty())
                throw new IllegalArgumentException("Сначала добавьте формулу в пункте 4 меню работы.");
            String name = ask("Название с единицей измерения (например, Время, с)");
            String var = ask("Обозначение латиницей (например, t)");
            int digits = number("Знаков после запятой (0–15)", 0, 15);
            if (choice == 1) t.createInputColumn(name, var, digits);
            else if (choice == 2) t.createConstantColumn(name, var, digits, measurements(t.getExperiments()));
            else {
                printFormulas(lab);
                t.createFormulaColumn(name, var, digits, lab.getFormula(formulaId(lab)));
            }
            return;
        }
        String var = ask("Обозначение столбца");
        BaseColumn c = t.findColumn(var);
        if (c == null) throw new IllegalArgumentException("Столбец «" + var + "» не найден.");
        if (choice == 4) {
            String name = ask("Новое название (Enter — оставить прежнее)", true);
            t.editColumn(var, name.isEmpty() ? c.getName() : name, number("Знаков после запятой (0–15)", 0, 15));
        } else if (choice == 5) {
            if (c instanceof ConstantColumn) t.setConstantColumnData(var, measurements(t.getExperiments()));
            else if (c instanceof FormulaColumn) {
                printFormulas(lab);
                t.setColumnFormula(var, lab.getFormula(formulaId(lab)));
            } else throw new IllegalArgumentException("Для ввода измерений выберите пункт 9 в меню работы.");
        } else {
            confirm("Удалить столбец «" + var + "»?");
            t.removeColumn(var);
        }
    }

    private void editFormulas() {
        printFormulas(lab);
        if (submenu("  1  Добавить формулу   2  Удалить формулу", 2) == 1) {
            out.print("  Доступные обозначения");
            if (lab.getAvailableVars().isEmpty()) out.print(" отсутствуют");
            for (String var : lab.getAvailableVars()) out.print("  " + var);
            out.println("\n  Укажите правую часть равенства, например s / t или sqrt(x^2 + y^2).\n"
                      + "  Дроби пишите с точкой. Углы задавайте в радианах.\n"
                      + "  Функции   sqrt abs exp ln log10 sin cos tan asin acos atan");
            Formula f = lab.addFormula(ask("Выражение"));
            out.println("Добавлена формула " + f.getId() + ". Выберите её при создании вычисляемого столбца.");
        } else {
            int id = formulaId(lab);
            confirm("Удалить формулу " + id + "?");
            lab.removeFormula(id);
        }
    }

    private void editConstants(Table t) {
        printConstants(t == null ? lab.getConstants() : t.getConstants());
        int action = lab.getState() == Editing ? submenu("  1  Задать значение   2  Удалить", 2)
                                              : submenu("  1  Задать значение", 1);
        String var = ask("Обозначение константы (например, g)");
        if (action == 1) {
            double n = numericValue(ask("Значение"));
            if (t == null) lab.setConstant(var, n);
            else t.setConstant(var, n);
        } else {
            confirm("Удалить константу «" + var + "»?");
            if (t == null) lab.removeConstant(var);
            else t.removeConstant(var);
        }
    }

    private void editLab(int choice) {
        switch (choice) {
            case 2: lab.addTable(ask("Название таблицы"), number("Число опытов (1–100000)", 1, 100000)); break;
            case 3: editColumns(selectTable(true)); break;
            case 4: editFormulas(); break;
            case 7: editTable(selectTable(true)); break;
            case 8: lab.setDescription(ask("Новое описание (Enter — очистить)", true)); break;
            case 9: lab.startWork(); break;
        }
    }

    private void inputData() {
        Table t = selectTable(true);
        if (t.getColumns().stream().noneMatch(c -> c instanceof InputColumn))
            throw new IllegalArgumentException("В таблице нет столбцов для ввода измерений.");
        columnList(t, true);
        String var = ask("Обозначение столбца для ввода");
        BaseColumn c = t.findColumn(var);
        if (!(c instanceof InputColumn)) throw new IllegalArgumentException("Выберите обозначение из списка измерений.");
        if (!c.getData().isEmpty()) out.println("Введённые числа заменят предыдущие измерения.");
        t.setColumnData(var, measurements(t.getExperiments()));
    }

    private void work(int choice) {
        switch (choice) {
            case 2: inputData(); break;
            case 3:
                Table t = selectTable(true);
                dirty = true;
                t.calculate(lab.getConstants());
                out.println("Расчёт таблицы выполнен.");
                showTable(t);
                break;
            case 4:
                dirty = true;
                lab.runCalculations();
                out.println("Расчёт завершён.");
                showResult();
                break;
            case 7:
                selectTable(true).sign();
                out.println("Таблица подписана.");
                break;
            case 8:
                lab.signAll();
                out.println("Работа и все таблицы подписаны.");
                break;
            case 9:
                confirm("Снять подписи таблиц и очистить результаты расчёта? Измерения сохранятся.");
                lab.finishWork();
                break;
        }
    }

    private void saveChanges() {
        if (!dirty) return;
        try {
            storage.saveLabConfig(lab);
            dirty = false;
            out.println("Изменения сохранены.");
        } catch (IOException | RuntimeException e) {
            out.println("Сохранить работу не удалось. " + e.getMessage()
                      + "\nПри следующем действии программа повторит попытку.");
        }
    }

    public void run() {
        for (;;) {
            try {
                int choice = buildMenu();
                if (choice == 0) {
                    saveChanges();
                    if (dirty) confirm("Выйти с потерей несохранённых изменений?");
                    return;
                }
                if (choice == 1) showResult();
                else if (choice == 10) {
                    Table t = selectTable(false);
                    int start = number("Номер первого опыта", 1, t.getExperiments());
                    columnList(t, false);
                    printRows(t, start - 1, 20);
                } else if (lab.getState() == Signed && choice == 2) {
                    out.println("Отчёт сохранён в файле\n" + storage.exportLabReport(lab));
                } else {
                    if (choice == 5) editConstants(null);
                    else if (choice == 6) editConstants(selectTable(true));
                    else if (lab.getState() == Editing) editLab(choice);
                    else if (lab.getState() == Working) work(choice);
                    else {
                        confirm("Снять все подписи и очистить результаты расчёта? Измерения сохранятся.");
                        lab.unlock();
                    }
                    dirty = true;
                }
            } catch (Cancelled e) {
                out.println("Действие отменено.");
            } catch (EndOfInput e) {
                saveChanges();
                if (dirty) System.err.println("Внимание! Последние изменения не удалось записать.");
                throw e;
            } catch (IOException | RuntimeException e) {
                error(e);
            }
            saveChanges();
        }
    }
}
