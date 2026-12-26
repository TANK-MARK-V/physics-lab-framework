package columns;

import java.util.Map;
import formula.Formula;
import table.Table;

public final class FormulaColumn extends BaseColumn {
    private Formula formula;

    public FormulaColumn(String name, String var, int digits, Formula formula) {
        super(name, var, digits);
        setFormula(null, formula);
    }

    public String getType() { return "formula"; }
    public String describe() { return super.describe() + " = " + formula.getExpression(); }
    public boolean needsCalculation() { return true; }
    public Formula getFormula() { return formula; }

    public void setFormula(Table.Access key, Formula f) {
        requireAccess(key);
        if (f == null) throw new IllegalArgumentException("Формула не выбрана.");
        formula = f;
    }

    public FormulaColumn clone() {
        FormulaColumn copy = new FormulaColumn(getName(), getVar(), getPrecision(), formula);
        copy.setData(getData());
        return copy;
    }

    public void calculate(Map<String, Double> vars) {
        requireAccess(null);
        append(formula.evaluate(vars));
    }
}
