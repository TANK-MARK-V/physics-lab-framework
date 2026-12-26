package table;

import columns.*;
import java.util.*;
import lab.Validation;
import lab.Exceptions.*;

public final class TableCalculator {
    private final int experiments;
    private final Table.Access key;
    private final List<FormulaColumn> pendingCols = new ArrayList<>();
    private final Map<String, Boolean> varsStates = new HashMap<>();
    private final Map<String, BaseColumn> sources = new HashMap<>();
    private final Map<String, Double> constants = new TreeMap<>();

    public TableCalculator(int experiments) {
        this(experiments, Collections.emptyMap(), Collections.emptyMap(), null);
    }

    public TableCalculator(int experiments, Map<String, Double> lab, Map<String, Double> local) {
        this(experiments, lab, local, null);
    }

    TableCalculator(int experiments, Map<String, Double> lab, Map<String, Double> local, Table.Access key) {
        Validation.experiments(experiments);
        this.experiments = experiments;
        this.key = key;
        constants.putAll(lab);
        local.forEach((var, n) -> {
            if (constants.put(var, n) != null) throw new CalculationError("Повторяется константа «" + var + "».");
        });
        constants.forEach((var, n) -> {
            Validation.number(n);
            varsStates.put(var, true);
        });
    }

    public void addCol(BaseColumn c) {
        if (c == null) throw new IllegalArgumentException("Не задана колонка.");
        if (varsStates.containsKey(c.getVar()))
            throw new CalculationError("Повторяется переменная «" + c.getVar() + "».");
        if (c.needsCalculation()) {
            if (!(c instanceof FormulaColumn)) throw new CalculationError("Неизвестный вид вычисляемой колонки.");
            c.replace(key, Collections.emptyList());
            pendingCols.add((FormulaColumn)c);
        }
        sources.put(c.getVar(), c);
        varsStates.put(c.getVar(), !c.needsCalculation());
    }

    private boolean canCalculate(FormulaColumn c) {
        for (String var : c.getFormula().getVars()) {
            BaseColumn source = sources.get(var);
            if (!varsStates.get(var) || source != null && source.getData().size() != experiments) return false;
        }
        return true;
    }

    private void compute(FormulaColumn c) {
        Map<String, Double> args = new HashMap<>();
        List<BaseColumn> inputs = new ArrayList<>();
        for (String v : c.getFormula().getVars()) {
            if (sources.containsKey(v)) inputs.add(sources.get(v));
            else args.put(v, constants.get(v));
        }
        // Публикуем результат только после последнего успешного опыта.
        FormulaColumn result = c.clone();
        for (int i = 0; i < experiments; ++i) {
            for (BaseColumn source : inputs) args.put(source.getVar(), source.get(i));
            try {
                result.calculate(args);
            } catch (RuntimeException e) {
                throw new CalculationError("Колонка «" + c.getVar() + "», опыт " + (i + 1) + ": " + e.getMessage());
            }
        }
        c.replace(key, result.getData());
    }

    public boolean tryCalculate() {
        for (FormulaColumn c : pendingCols)
            for (String v : c.getFormula().getVars())
                if (!varsStates.containsKey(v))
                    throw new CalculationError("Для колонки «" + c.getVar() + "» в таблице нет переменной «" + v + "».");
        while (!pendingCols.isEmpty()) {
            boolean progress = false;
            Iterator<FormulaColumn> it = pendingCols.iterator();
            while (it.hasNext()) {
                FormulaColumn c = it.next();
                if (!canCalculate(c)) continue;
                compute(c);
                varsStates.put(c.getVar(), true);
                it.remove();
                progress = true;
            }
            if (!progress) {
                StringBuilder vars = new StringBuilder();
                for (FormulaColumn c : pendingCols) vars.append(" ").append(c.getVar());
                throw new CyclicDependencyError("Циклическая зависимость. Остались колонки:" + vars);
            }
        }
        return true;
    }
}
