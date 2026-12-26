package lab_master;

import columns.*;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.*;
import lab.*;
import table.Table;
import formula.Formula;

final class Console {
    private Console() {}
    @SuppressWarnings("serial") static final class EndOfInput extends RuntimeException {}
    @SuppressWarnings("serial") static final class Cancelled extends RuntimeException {}

    // Интерактивный ввод учитывает кодировку терминала. Файлы и каналы — UTF-8.
    private static final java.io.Console terminal = System.console();
    private static final BufferedReader input = new BufferedReader(
        new InputStreamReader(System.in, StandardCharsets.UTF_8));
    static final PrintWriter out = terminal != null ? terminal.writer()
        : new PrintWriter(new OutputStreamWriter(System.out, StandardCharsets.UTF_8), true);

    static String ask(String prompt) { return ask(prompt, false); }

    static String ask(String prompt, boolean allowEmpty) {
        out.print(prompt + " > ");
        out.flush();
        String text;
        try {
            text = terminal == null ? input.readLine() : terminal.readLine();
        } catch (IOException e) {
            throw new EndOfInput();
        }
        if (text == null) throw new EndOfInput();
        if (text.startsWith("\ufeff")) text = text.substring(1);
        text = text.trim();
        if (text.equals("!") || (!allowEmpty && text.isEmpty())) throw new Cancelled();
        return text;
    }

    static int number(String prompt, int low, int high) {
        String s = ask(prompt);
        try {
            int n = Integer.parseInt(s);
            if (n >= low && n <= high && !s.startsWith("+")) return n;
        } catch (NumberFormatException ignored) {
            // Одна подсказка для неверного формата и выхода за границы.
        }
        throw new IllegalArgumentException("Введите целое число от " + low + " до " + high + ".");
    }

    static int menu(String options, int last) {
        out.println(options);
        return number("Выбор", 0, last);
    }

    static int submenu(String options, int last) {
        int choice = menu(options + "   0  Назад", last);
        if (choice == 0) throw new Cancelled();
        return choice;
    }

    static void confirm(String action) {
        if (!ask(action + "  [1 — да, иначе отмена]").equals("1")) throw new Cancelled();
    }

    static double numericValue(String text) { return Numbers.parse(text.replace(',', '.')); }

    static List<Double> measurements(int count) {
        String text = ask("Чисел через пробел — " + count + " (дроби с точкой или запятой)");
        List<Double> values = new ArrayList<>();
        for (String token : text.split("\\s+")) values.add(numericValue(token));
        if (values.size() != count)
            throw new IllegalArgumentException("Ожидалось " + count + " значений, получено " + values.size() + ".");
        return values;
    }

    static String stateName(State state) {
        switch (state) {
            case Editing: return "Редактирование";
            case Working: return "Измерения и расчёт";
            case Signed: return "Подписано";
            default: throw new IllegalStateException("Неизвестное состояние.");
        }
    }

    static void printConstants(Map<String, Double> constants) {
        if (constants.isEmpty()) return;
        out.print("  Константы");
        constants.forEach((v, n) -> out.print("   " + v + " = " + Numbers.text(n)));
        out.println();
    }

    static void printFormulas(Lab lab) {
        for (Formula f : lab.getFormulas()) out.println("  Формула " + f.getId() + "   " + f.getExpression());
    }

    static int formulaId(Lab lab) {
        if (lab.getFormulas().isEmpty()) throw new IllegalArgumentException("Сначала добавьте формулу в пункте 4.");
        return number("Номер формулы", 1, Integer.MAX_VALUE);
    }

    static void columnList(Table table, boolean inputOnly) {
        for (BaseColumn c : table.getColumns()) {
            if (inputOnly && !(c instanceof InputColumn)) continue;
            String type = c instanceof InputColumn ? "измерение" : c instanceof ConstantColumn ? "задано"
                : "формула " + ((FormulaColumn)c).getFormula().getId();
            out.println("  " + c.getVar() + "   " + c.getName() + "  (" + type + ", знаков " + c.getPrecision()
                        + ")" + (c.getData().isEmpty() ? "  — нет данных" : ""));
        }
    }

    static void printRows(Table table, int first, int count) {
        int end = Math.min(first + count, table.getExperiments());
        StringBuilder[] lines = new StringBuilder[end - first + 1];
        lines[0] = new StringBuilder("  Опыт");
        for (int i = first; i < end; ++i)
            lines[i - first + 1] = new StringBuilder(String.format(Locale.ROOT, "%6d", i + 1));
        for (BaseColumn c : table.getColumns()) {
            List<String> cells = new ArrayList<>();
            cells.add(c.getVar());
            int width = c.getVar().length();
            for (int i = first; i < end; ++i) {
                String s = i < c.getData().size() ? Numbers.fixed(c.get(i), c.getPrecision()) : "-";
                width = Math.max(width, s.length());
                cells.add(s);
            }
            for (int i = 0; i < lines.length; ++i)
                lines[i].append(String.format("  %" + width + "s", cells.get(i)));
        }
        for (StringBuilder line : lines) out.println(line);
    }

    static void showTable(Table t) {
        out.println("\n" + t.getName() + "  |  " + stateName(t.getState()) + "  |  опытов " + t.getExperiments());
        printConstants(t.getConstants());
        if (t.getColumns().isEmpty()) {
            out.println("  Нет столбцов.");
            return;
        }
        columnList(t, false);
        printRows(t, 0, 20);
        if (t.getExperiments() > 20) out.println("  Показаны первые 20 опытов. Другие строки доступны в пункте 10.");
    }

    static void error(Exception e) { out.println("\nОшибка. " + e.getMessage()); }
}
