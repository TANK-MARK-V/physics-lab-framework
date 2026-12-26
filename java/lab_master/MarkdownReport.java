package lab_master;

import java.io.*;
import java.util.Map;
import columns.*;
import table.Table;
import lab.Lab;

final class MarkdownReport {
    private MarkdownReport() {}

    private static String escape(String text) {
        StringBuilder s = new StringBuilder();
        for (char c : text.toCharArray()) {
            if (c == '\r' || c == '\n') c = ' ';
            if ("\\|*_`[]<>#~&!".indexOf(c) >= 0) s.append('\\');
            s.append(c);
        }
        return s.toString();
    }

    private static void constants(Writer out, Map<String, Double> values) throws IOException {
        for (Map.Entry<String, Double> e : values.entrySet())
            out.write("- `" + e.getKey() + " = " + Numbers.text(e.getValue()) + "`\n");
        out.write("\n");
    }

    static void write(Lab lab, Writer out) throws IOException {
        out.write("# " + escape(lab.getName()) + "\n\n**Лабораторная работа по физике** · Результаты подписаны\n\n");
        if (!lab.getDescription().isEmpty()) out.write(escape(lab.getDescription()) + "\n\n");
        if (!lab.getConstants().isEmpty()) {
            out.write("## Обозначения и константы работы\n\n");
            constants(out, lab.getConstants());
        }
        int index = 0;
        for (Table t : lab.getTables()) {
            out.write("## Таблица " + (++index) + ". " + escape(t.getName()) + "\n\n");
            if (!t.getConstants().isEmpty()) {
                out.write("**Условия опыта**\n\n");
                constants(out, t.getConstants());
            }
            out.write("| № |");
            for (BaseColumn c : t.getColumns())
                out.write(" " + escape(c.getName()) + " (`" + c.getVar() + "`) |");
            out.write("\n|---:|");
            for (int i = 0; i < t.getColumns().size(); ++i) out.write("---:|");
            out.write("\n");
            for (int i = 0; i < t.getExperiments(); ++i) {
                out.write("| " + (i + 1) + " |");
                for (BaseColumn c : t.getColumns()) out.write(" " + Numbers.fixed(c.get(i), c.getPrecision()) + " |");
                out.write("\n");
            }
            out.write("\n**Источники данных и формулы**\n\n");
            for (BaseColumn c : t.getColumns()) {
                out.write("- `" + c.getVar());
                if (c instanceof FormulaColumn)
                    out.write(" = " + ((FormulaColumn)c).getFormula().getExpression() + "`\n");
                else if (c instanceof InputColumn) out.write("` — измерено в ходе опыта\n");
                else out.write("` — задано для каждого опыта\n");
            }
            out.write("\n");
        }
    }
}
