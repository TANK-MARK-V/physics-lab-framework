package table;

import columns.*;
import formula.Formula;
import java.util.*;
import lab.*;
import lab.Exceptions.*;
import static lab.State.*;

public final class Table implements Iterable<Map<String, Double>> {
    public static final class Access { private Access() {} }
    private final Access key = new Access();
    private final Lab owner;
    private String name;
    private int experiments;
    private State state = Editing;
    private final List<BaseColumn> columns = new ArrayList<>();
    private final Map<String, BaseColumn> lookup = new HashMap<>();
    private final Map<String, Double> constants = new TreeMap<>();

    public Table(String name, int experiments) { this(name, experiments, null); }

    public Table(String name, int experiments, Lab owner) {
        this.owner = owner;
        setName(name);
        setExperiments(experiments);
    }

    public String getName() { return name; }
    public int getExperiments() { return experiments; }
    public State getState() { return state; }
    public Map<String, Double> getConstants() { return Collections.unmodifiableMap(constants); }
    public List<BaseColumn> getColumns() { return Collections.unmodifiableList(columns); }

    private void require(State expected) {
        if (state != expected)
            throw new InvalidStateTransitionError("Таблица «" + name + "»: действие недоступно в текущем состоянии.");
    }

    public void setName(String name) {
        require(Editing);
        Validation.name(name);
        if (owner != null && !name.equals(this.name) && owner.getTable(name) != null)
            throw new IllegalArgumentException("Таблица с таким названием уже есть.");
        this.name = name;
    }

    public void setExperiments(int rows) {
        require(Editing);
        Validation.experiments(rows);
        if (rows == experiments) return;
        for (BaseColumn c : columns) {
            List<Double> values = new ArrayList<>();
            if (c instanceof ConstantColumn) {
                values.addAll(c.getData().subList(0, Math.min(rows, experiments)));
                while (values.size() < rows) values.add(c.get(experiments - 1));
            }
            c.replace(key, values);
        }
        experiments = rows;
    }

    public void startWork() {
        require(Editing);
        if (owner != null) owner.require(Working);
        state = Working;
    }

    public void finishWork() {
        require(Working);
        if (owner != null) owner.require(Editing);
        invalidate();
        state = Editing;
    }

    public void sign() {
        require(Working);
        if (!isReady()) throw new LabNotReadyError("Таблица «" + name + "» ещё не заполнена или не рассчитана.");
        state = Signed;
    }

    public void unlock() {
        require(Signed);
        if (owner != null) owner.require(Editing);
        state = Editing;
        invalidate();
    }

    public boolean isReady() {
        return !columns.isEmpty() && columns.stream().allMatch(c -> c.getData().size() == experiments);
    }

    public void invalidate() {
        if (state == Signed) throw new InvalidStateTransitionError("Подписанная таблица доступна только для чтения.");
        for (BaseColumn c : columns) if (c.needsCalculation()) c.replace(key, Collections.emptyList());
    }

    private void validateVar(String var) {
        Validation.variable(var);
        if (lookup.containsKey(var) || owner != null && owner.getConstants().containsKey(var))
            throw new IllegalArgumentException("Имя «" + var + "» уже занято.");
    }

    private void validateFormula(Formula f) {
        if (f == null || owner != null && owner.getFormula(f.getId()) != f)
            throw new IllegalArgumentException("Выберите формулу этой работы.");
    }

    public void setConstant(String var, double value) {
        if (state == Signed) throw new InvalidStateTransitionError("Подписанная таблица доступна только для чтения.");
        validateVar(var);
        constants.put(var, Validation.number(value));
        invalidate();
    }

    public void removeConstant(String var) {
        require(Editing);
        if (!constants.containsKey(var)) throw new IllegalArgumentException("Константа не найдена.");
        if (owner != null) owner.checkRemoval(this, var);
        constants.remove(var);
    }

    public void createInputColumn(String name, String var, int digits) {
        insertColumnAt(columns.size(), new InputColumn(name, var, digits));
    }

    public void createConstantColumn(String name, String var, int digits, List<Double> values) {
        insertColumnAt(columns.size(), new ConstantColumn(name, var, digits, values));
    }

    public void createConstantColumn(String name, String var, int digits, double value) {
        createConstantColumn(name, var, digits, Collections.nCopies(experiments, value));
    }

    public void createFormulaColumn(String name, String var, int digits, Formula f) {
        insertColumnAt(columns.size(), new FormulaColumn(name, var, digits, f));
    }

    public void insertColumnAt(int index, BaseColumn c) {
        require(Editing);
        if (c == null || index < 0 || index > columns.size())
            throw new IllegalArgumentException("Некорректная вставка колонки.");
        String var = c.getVar();
        validateVar(var);
        if (constants.containsKey(var)) throw new IllegalArgumentException("Имя занято константой таблицы.");
        if (c instanceof FormulaColumn) {
            validateFormula(((FormulaColumn)c).getFormula());
            c.setData(Collections.emptyList());
        } else if (c instanceof ConstantColumn) {
            Validation.data(c.getData(), experiments);
        } else if (c instanceof InputColumn) {
            if (!c.getData().isEmpty()) throw new InvalidStateTransitionError("Вводите измерения после начала работы.");
        } else throw new IllegalArgumentException("Неизвестный тип колонки.");
        c.bind(key);
        columns.add(index, c);
        lookup.put(var, c);
    }

    public void removeColumn(String var) {
        require(Editing);
        BaseColumn c = column(var);
        if (owner != null) owner.checkRemoval(this, var);
        lookup.remove(var);
        columns.remove(c);
    }

    public void editColumn(String var, String name, int digits) {
        require(Editing);
        column(var).edit(key, name, digits);
    }

    public void setConstantColumnData(String var, List<Double> data) {
        require(Editing);
        BaseColumn c = column(var);
        if (!(c instanceof ConstantColumn)) throw new IllegalArgumentException("Выберите колонку заданных значений.");
        Validation.data(data, experiments);
        c.replace(key, data);
    }

    public void setColumnFormula(String var, Formula f) {
        require(Editing);
        BaseColumn c = column(var);
        if (!(c instanceof FormulaColumn)) throw new IllegalArgumentException("Выберите вычисляемую колонку.");
        validateFormula(f);
        ((FormulaColumn)c).setFormula(key, f);
    }

    public void setColumnData(String var, List<Double> data) {
        require(Working);
        BaseColumn c = column(var);
        if (!(c instanceof InputColumn))
            throw new IllegalArgumentException("Ввод доступен только для колонок измерений.");
        Validation.data(data, experiments);
        c.replace(key, data);
        invalidate();
    }

    public BaseColumn findColumn(String var) { return lookup.get(var); }

    public BaseColumn findColumn(int id) {
        for (BaseColumn c : columns) if (c.getId() == id) return c;
        return null;
    }

    private BaseColumn column(String var) {
        BaseColumn c = findColumn(var);
        if (c == null) throw new IllegalArgumentException("Колонка «" + var + "» не найдена.");
        return c;
    }

    public void calculate() { calculate(Collections.emptyMap()); }

    public void calculate(Map<String, Double> labConstants) {
        require(Working);
        if (columns.isEmpty()) throw new CalculationError("Таблица «" + name + "» не содержит колонок.");
        if (owner != null && !owner.getConstants().equals(labConstants))
            throw new CalculationError("Для расчёта передайте текущие константы работы.");
        StringBuilder empty = new StringBuilder();
        for (BaseColumn c : columns)
            if (c instanceof InputColumn && c.getData().isEmpty()) empty.append(" ").append(c.getVar());
        if (empty.length() > 0) throw new EmptyInputError("Таблица «" + name + "». Не заполнены колонки:" + empty);
        TableCalculator calc = new TableCalculator(experiments, labConstants, constants, key);
        columns.forEach(calc::addCol);
        calc.tryCalculate();
    }

    @Override public Iterator<Map<String, Double>> iterator() {
        return new Iterator<Map<String, Double>>() {
            private int index;
            public boolean hasNext() { return index < experiments; }
            public Map<String, Double> next() {
                if (!hasNext()) throw new NoSuchElementException();
                Map<String, Double> row = new TreeMap<>();
                for (BaseColumn c : columns)
                    if (index < c.getData().size()) row.put(c.getVar(), c.get(index));
                ++index;
                return Collections.unmodifiableMap(row);
            }
        };
    }
}
