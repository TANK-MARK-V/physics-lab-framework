package lab;

import java.util.*;
import formula.*;
import table.Table;
import lab.Exceptions.*;
import static lab.State.*;

public final class Lab {
    private String name, description;
    private final List<Table> tables = new ArrayList<>();
    private final Map<String, Double> constants = new TreeMap<>();
    private final List<Formula> formulas = new ArrayList<>();
    private State state = Editing;

    public Lab(String name) { this(name, ""); }

    public Lab(String name, String description) {
        setName(name);
        setDescription(description);
    }

    public String getName() { return name; }
    public String getDescription() { return description; }
    public List<Table> getTables() { return Collections.unmodifiableList(tables); }
    public List<Formula> getFormulas() { return Collections.unmodifiableList(formulas); }
    public Map<String, Double> getConstants() { return Collections.unmodifiableMap(constants); }
    public State getState() { return state; }

    public void require(State expected) {
        if (state != expected)
            throw new InvalidStateTransitionError("Действие недоступно в текущем состоянии работы.");
    }

    public void setName(String name) {
        require(Editing);
        Validation.name(name);
        this.name = name;
    }

    public void setDescription(String description) {
        require(Editing);
        this.description = Objects.requireNonNull(description);
    }

    public void startWork() {
        require(Editing);
        state = Working;
        for (Table t : tables) t.startWork();
    }

    public void finishWork() {
        require(Working);
        state = Editing;
        for (Table t : tables) {
            if (t.getState() == Signed) t.unlock();
            else t.finishWork();
        }
    }

    private void checkTables(boolean requireSignature) {
        require(Working);
        if (tables.isEmpty()) throw new LabNotReadyError("Нет таблиц для подписи.");
        StringBuilder pending = new StringBuilder();
        for (Table t : tables)
            if (requireSignature ? t.getState() != Signed : !t.isReady())
                pending.append(" «").append(t.getName()).append("»");
        if (pending.length() > 0) {
            String reason = requireSignature ? "Не подписаны таблицы:" : "Не заполнены или не рассчитаны таблицы:";
            throw new LabNotReadyError(reason + pending);
        }
    }

    public void sign() {
        checkTables(true);
        state = Signed;
    }

    public void signAll() {
        checkTables(false);
        for (Table t : tables) if (t.getState() == Working) t.sign();
        sign();
    }

    public void unlock() {
        require(Signed);
        state = Editing;
        for (Table t : tables) t.unlock();
    }

    public void runCalculations() {
        require(Working);
        if (tables.isEmpty()) throw new CalculationError("Нет таблиц для расчёта.");
        for (Table t : tables) {
            if (t.getState() == Signed) continue;
            try {
                t.calculate(constants);
            } catch (CyclicDependencyError e) {
                throw new CyclicDependencyError("Таблица «" + t.getName() + "». " + e.getMessage());
            } catch (CalculationError e) {
                throw new CalculationError("Таблица «" + t.getName() + "». " + e.getMessage());
            }
        }
    }

    public void setConstant(String var, double value) {
        if (state == Signed || tables.stream().anyMatch(t -> t.getState() == Signed))
            throw new InvalidStateTransitionError("Для изменения общих констант вернитесь к редактированию работы.");
        Validation.variable(var);
        Validation.number(value);
        for (Table t : tables)
            if (t.getConstants().containsKey(var) || t.findColumn(var) != null)
                throw new IllegalArgumentException("Имя «" + var + "» занято в таблице «" + t.getName() + "».");
        constants.put(var, value);
        for (Table t : tables) t.invalidate();
    }

    public void removeConstant(String var) {
        require(Editing);
        if (!constants.containsKey(var)) throw new IllegalArgumentException("Константа не найдена.");
        checkRemoval(null, var);
        constants.remove(var);
    }

    public void checkRemoval(Table source, String var) {
        for (Formula f : formulas) {
            if (!f.getVars().contains(var)) continue;
            if (source != null)
                for (Table t : tables)
                    if (t != source && (t.findColumn(var) != null || t.getConstants().containsKey(var))) return;
            throw new IllegalArgumentException("Переменная «" + var + "» нужна формуле №" + f.getId()
                                               + ". Сначала удалите эту формулу.");
        }
    }

    public Table addTable(String name, int rows) {
        require(Editing);
        if (getTable(name) != null) throw new IllegalArgumentException("Таблица с таким названием уже есть.");
        Table table = new Table(name, rows, this);
        tables.add(table);
        return table;
    }

    public void removeTable(String name) {
        require(Editing);
        Table t = getTable(name);
        if (t == null) throw new IllegalArgumentException("Таблица не найдена.");
        t.getColumns().forEach(c -> checkRemoval(t, c.getVar()));
        t.getConstants().keySet().forEach(v -> checkRemoval(t, v));
        tables.remove(t);
    }

    public Table getTable(String name) {
        for (Table t : tables) if (t.getName().equals(name)) return t;
        return null;
    }

    public Set<String> getAvailableVars() {
        Set<String> names = new TreeSet<>(constants.keySet());
        for (Table t : tables) {
            names.addAll(t.getConstants().keySet());
            t.getColumns().forEach(c -> names.add(c.getVar()));
        }
        return names;
    }

    public Formula addFormula(String expression) { return addFormula(expression, 0); }

    public Formula addFormula(String expression, int id) {
        require(Editing);
        if (id == 0) {
            Set<Integer> used = new HashSet<>();
            formulas.forEach(f -> used.add(f.getId()));
            id = 1;
            while (used.contains(id)) ++id;
        }
        return register(FormulaParser.parse(expression, getAvailableVars(), id));
    }

    // При загрузке набор допустимых имён уже собран по всем записям файла.
    public Formula register(Formula f) {
        require(Editing);
        if (getFormula(f.getId()) != null) throw new IllegalArgumentException("Номер формулы уже занят.");
        formulas.add(f);
        return f;
    }

    public Formula getFormula(int id) {
        for (Formula f : formulas) if (f.getId() == id) return f;
        return null;
    }

    public void removeFormula(int id) {
        require(Editing);
        Formula f = getFormula(id);
        if (f == null) throw new IllegalArgumentException("Формула не найдена.");
        for (Table t : tables)
            for (columns.BaseColumn c : t.getColumns())
                if (c instanceof columns.FormulaColumn && ((columns.FormulaColumn)c).getFormula() == f)
                    throw new IllegalArgumentException("Формула используется в таблице «" + t.getName()
                                                       + "», колонка «" + c.getVar() + "».");
        formulas.remove(f);
    }
}
