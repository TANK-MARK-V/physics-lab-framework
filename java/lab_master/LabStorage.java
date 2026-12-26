package lab_master;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;
import columns.*;
import formula.*;
import lab.*;
import lab.Exceptions.*;
import table.Table;
import static lab.State.*;

public final class LabStorage {
    private Path projectRoot;

    private static Path projectPath(String path) throws IOException {
        if (path.isEmpty()) throw new IOException("Путь к проекту не указан.");
        return Paths.get(path).toAbsolutePath().normalize();
    }

    private interface Writer { void write(BufferedWriter out) throws IOException; }

    private static void writeFile(Path file, Writer writer) throws IOException {
        Path tmp = file.resolveSibling(file.getFileName() + ".tmp");
        try {
            Files.createFile(tmp);
        } catch (FileAlreadyExistsException e) {
            throw new IOException("Найден временный файл. Проверьте его перед повторной записью: " + tmp);
        }
        try {
            try (BufferedWriter out = Files.newBufferedWriter(tmp, StandardCharsets.UTF_8)) {
                writer.write(out);
            }
            try {
                Files.move(tmp, file, StandardCopyOption.ATOMIC_MOVE, StandardCopyOption.REPLACE_EXISTING);
            } catch (AtomicMoveNotSupportedException e) {
                Files.move(tmp, file, StandardCopyOption.REPLACE_EXISTING);
            }
        } catch (IOException | RuntimeException e) {
            Files.deleteIfExists(tmp);
            throw e;
        }
    }

    public void createProject(String path) throws IOException {
        Path root = projectPath(path);
        Files.createDirectories(root);
        try (DirectoryStream<Path> dir = Files.newDirectoryStream(root)) {
            if (dir.iterator().hasNext()) throw new IOException("Для нового проекта выберите пустой каталог.");
        }
        writeFile(root.resolve("project.txt"), out -> out.write("PHYSICS_PROJECT 1\n"));
        projectRoot = root;
    }

    public void openProject(String path) throws IOException {
        Path root = projectPath(path);
        if (!Files.isDirectory(root)) throw new IOException("Каталог проекта не найден.");
        catalog(root);
        projectRoot = root;
    }

    private static Map<String, Path> catalog(Path root) throws IOException {
        if (root == null) throw new IOException("Сначала откройте проект.");
        try (ConfigReader marker = new ConfigReader(root.resolve("project.txt"))) {
            marker.expect("PHYSICS_PROJECT");
            marker.expect("1");
            marker.finish();
        }
        Map<String, Path> files = new TreeMap<>();
        try (DirectoryStream<Path> dir = Files.newDirectoryStream(root)) {
            for (Path path : dir) {
                if (!path.getFileName().toString().matches("lab-[0-9]+\\.txt")) continue;
                if (!Files.isRegularFile(path, LinkOption.NOFOLLOW_LINKS))
                    throw new IOException("Ожидался обычный файл " + path);
                try (ConfigReader in = new ConfigReader(path)) {
                    String name = in.header();
                    if (files.put(name, path) != null) throw new IOException("Дублируется имя работы «" + name + "».");
                }
            }
        }
        return files;
    }

    public List<String> listLabs() throws IOException { return new ArrayList<>(catalog(projectRoot).keySet()); }

    private static Path reportPath(Path file) {
        String name = file.getFileName().toString();
        return file.resolveSibling("report-" + name.substring(4, name.length() - 4) + ".md");
    }

    private Path configPath(String name, boolean create) throws IOException {
        Path path = catalog(projectRoot).get(name);
        if (path != null) return path;
        if (!create) throw new IOException("Работа «" + name + "» не найдена.");
        for (int n = 1; ; ++n) {
            path = projectRoot.resolve("lab-" + n + ".txt");
            if (Files.notExists(path, LinkOption.NOFOLLOW_LINKS)
                    && Files.notExists(reportPath(path), LinkOption.NOFOLLOW_LINKS)) return path;
        }
    }

    public void removeLab(String name) throws IOException { Files.delete(configPath(name, false)); }

    public void saveLabConfig(Lab lab) throws IOException {
        saveLabConfig(lab, configPath(lab.getName(), true));
    }

    public Lab loadLabConfig(String name) throws IOException { return loadLabFile(configPath(name, false)); }

    public String exportLabReport(Lab lab) throws IOException {
        Path path = reportPath(configPath(lab.getName(), false));
        exportLabReport(lab, path);
        return path.toString();
    }

    private static String quote(String s) {
        return "\"" + s.replace("\\", "\\\\").replace("\"", "\\\"") + "\"";
    }

    private static void writeConstants(BufferedWriter out, Map<String, Double> values) throws IOException {
        out.write("constants " + values.size() + "\n");
        for (Map.Entry<String, Double> e : values.entrySet())
            out.write("constant " + e.getKey() + " " + Numbers.text(e.getValue()) + "\n");
    }

    public static void saveLabConfig(Lab lab, Path file) throws IOException {
        writeFile(file, out -> {
            out.write("PHYSICS_LAB 1\nname " + quote(lab.getName()) + "\ndescription " + quote(lab.getDescription())
                    + "\nstate " + lab.getState().name().toLowerCase(Locale.ROOT) + "\n");
            writeConstants(out, lab.getConstants());
            out.write("formulas " + lab.getFormulas().size() + "\n");
            Set<String> names = lab.getAvailableVars();
            for (Formula f : lab.getFormulas()) {
                if (!FormulaParser.checkVars(f.getVars(), names))
                    throw new IOException("Формула содержит неизвестные переменные.");
                out.write("formula " + f.getId() + " " + quote(f.getExpression()) + "\n");
            }
            out.write("tables " + lab.getTables().size() + "\n");
            for (Table t : lab.getTables()) {
                out.write("table " + quote(t.getName()) + " " + t.getExperiments() + " "
                        + t.getState().name().toLowerCase(Locale.ROOT) + "\n");
                writeConstants(out, t.getConstants());
                out.write("columns " + t.getColumns().size() + "\n");
                for (BaseColumn c : t.getColumns()) {
                    out.write(c.getType() + " " + quote(c.getName()) + " " + c.getVar() + " " + c.getPrecision());
                    if (c instanceof FormulaColumn) out.write(" " + ((FormulaColumn)c).getFormula().getId());
                    out.write("\ndata " + c.getData().size());
                    for (double n : c.getData()) out.write(" " + Numbers.text(n));
                    out.write("\n");
                }
            }
            out.write("end\n");
        });
    }

    private static final class ColumnRecord {
        String type, name, var;
        int precision, formulaId;
        List<Double> data = new ArrayList<>();
    }

    private static final class TableRecord {
        String name;
        int rows;
        State state;
        Map<String, Double> constants;
        List<ColumnRecord> columns = new ArrayList<>();
    }

    private static TableRecord readTable(ConfigReader in, Set<String> available) throws IOException {
        in.expect("table");
        TableRecord t = new TableRecord();
        t.name = in.text();
        t.rows = in.count();
        t.state = in.readState();
        t.constants = in.constants();
        available.addAll(t.constants.keySet());
        in.expect("columns");
        for (int n = in.count(); n > 0; --n) {
            ColumnRecord c = new ColumnRecord();
            c.type = in.get();
            c.name = in.text();
            c.var = in.get();
            c.precision = in.integer();
            if (c.type.equals("formula")) {
                c.formulaId = in.integer();
                if (c.formulaId <= 0) throw new IOException("Неверная ссылка на формулу.");
            } else if (!c.type.equals("input") && !c.type.equals("constant")) {
                throw new IOException("Неизвестный тип колонки.");
            }
            available.add(c.var);
            in.expect("data");
            int count = in.count();
            if (count != t.rows && (count != 0 || c.type.equals("constant") || t.state == Signed))
                throw new IOException("Неверное число значений в колонке " + c.var);
            for (int i = 0; i < count; ++i) c.data.add(in.number());
            t.columns.add(c);
        }
        return t;
    }

    private static boolean sameResult(List<Double> a, List<Double> b) {
        if (a.size() != b.size()) return false;
        for (int i = 0; i < a.size(); ++i) {
            double x = a.get(i), y = b.get(i);
            if (Math.abs(x - y) > 1e-12 * Math.max(Math.abs(x), Math.abs(y))) return false;
        }
        return true;
    }

    private static void restoreData(Table table, TableRecord t, Map<String, Double> constants) throws IOException {
        boolean results = false, partial = false;
        for (ColumnRecord c : t.columns) {
            if (c.type.equals("input") && !c.data.isEmpty()) table.setColumnData(c.var, c.data);
            if (c.type.equals("formula")) {
                if (c.data.isEmpty()) partial = true;
                else results = true;
            }
        }
        if (results) {
            if (t.state == Editing) throw new IOException("В режиме правки остались результаты расчёта.");
            try {
                table.calculate(constants);
            } catch (CalculationError e) {
                if (!partial || t.state != Working) throw e;
            }
            for (ColumnRecord c : t.columns)
                if (c.type.equals("formula") && !sameResult(table.findColumn(c.var).getData(), c.data))
                    throw new IOException("Не подтверждён результат в таблице «" + t.name + "», колонка " + c.var);
        }
        if (t.state == Signed) table.sign();
    }

    public static Lab loadLabFile(Path file) throws IOException {
        try (ConfigReader in = new ConfigReader(file)) {
            String name = in.header();
            in.expect("description");
            Lab lab = new Lab(name, in.text());
            in.expect("state");
            State state = in.readState();
            in.constants().forEach(lab::setConstant);
            // Сначала собираем все имена. Формула может ссылаться на более позднюю колонку.
            Map<Integer, String> expressions = new LinkedHashMap<>();
            in.expect("formulas");
            for (int n = in.count(); n > 0; --n) {
                in.expect("formula");
                int id = in.integer();
                if (id <= 0 || expressions.put(id, in.text()) != null)
                    throw new IOException("Неверный или повторный номер формулы.");
            }
            Set<String> available = lab.getAvailableVars();
            List<TableRecord> records = new ArrayList<>();
            in.expect("tables");
            for (int n = in.count(); n > 0; --n) {
                TableRecord t = readTable(in, available);
                if (state != t.state && !(state == Working && t.state == Signed))
                    throw new IOException("Несовместимые состояния работы и таблицы.");
                records.add(t);
            }
            in.expect("end");
            in.finish();
            // При восстановлении столбцы с одним id ссылаются на один объект Formula.
            expressions.forEach((id, expr) -> lab.register(FormulaParser.parse(expr, available, id)));
            for (TableRecord t : records) {
                Table table = lab.addTable(t.name, t.rows);
                t.constants.forEach(table::setConstant);
                for (ColumnRecord c : t.columns) {
                    if (c.type.equals("input")) table.createInputColumn(c.name, c.var, c.precision);
                    else if (c.type.equals("constant")) table.createConstantColumn(c.name, c.var, c.precision, c.data);
                    else {
                        Formula f = lab.getFormula(c.formulaId);
                        if (f == null) throw new IOException("Ссылка на отсутствующую формулу.");
                        table.createFormulaColumn(c.name, c.var, c.precision, f);
                    }
                }
            }
            lab.startWork();
            for (TableRecord t : records) restoreData(lab.getTable(t.name), t, lab.getConstants());
            if (state == Editing) lab.finishWork();
            if (state == Signed) lab.sign();
            return lab;
        }
    }

    public static void exportLabReport(Lab lab, Path path) throws IOException {
        if (lab.getState() != Signed) throw new InvalidStateTransitionError("Сначала подпишите работу.");
        writeFile(path, out -> MarkdownReport.write(lab, out));
    }
}
