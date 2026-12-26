package columns;

import java.util.*;
import java.util.concurrent.atomic.AtomicInteger;
import lab.Validation;
import lab.Exceptions.InvalidStateTransitionError;
import table.Table;

public abstract class BaseColumn {
    private static final AtomicInteger lastId = new AtomicInteger();
    private final int id = lastId.incrementAndGet();
    private final String var;
    private String name;
    private int precision;
    private List<Double> data = new ArrayList<>();
    private Table.Access owner;

    protected BaseColumn(String name, String var, int precision) {
        Validation.variable(var);
        this.var = var;
        setName(name);
        setPrecision(precision);
    }

    public abstract String getType();
    public abstract BaseColumn clone();
    public boolean needsCalculation() { return false; }
    public String describe() { return var + " (" + name + ")"; }
    @Override public String toString() { return describe(); }
    public int getId() { return id; }
    public String getName() { return name; }
    public String getVar() { return var; }
    public int getPrecision() { return precision; }
    public List<Double> getData() { return Collections.unmodifiableList(data); }
    public double get(int index) { return data.get(index); }

    // Ключ изменения привязанной колонки есть только у её таблицы.
    protected final void requireAccess(Table.Access key) {
        if (owner != key)
            throw new InvalidStateTransitionError("Изменяйте колонку через методы таблицы.");
    }

    public final void bind(Table.Access key) {
        requireAccess(null);
        owner = Objects.requireNonNull(key);
    }

    public void setData(List<Double> values) { replace(null, values); }

    public final void replace(Table.Access key, List<Double> values) {
        requireAccess(key);
        for (double value : values) Validation.number(value);
        data = new ArrayList<>(values);
    }

    protected final void append(double value) {
        requireAccess(null);
        data.add(Validation.number(value));
    }

    public void set(int index, double value) {
        requireAccess(null);
        data.set(index, Validation.number(value));
    }

    public void setName(String name) { edit(null, name, precision); }
    public void setPrecision(int digits) { edit(null, name, digits); }

    public final void edit(Table.Access key, String name, int digits) {
        requireAccess(key);
        Validation.name(name);
        Validation.precision(digits);
        this.name = name;
        precision = digits;
    }
}
