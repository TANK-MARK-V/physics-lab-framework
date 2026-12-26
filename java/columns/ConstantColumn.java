package columns;

import java.util.List;

public final class ConstantColumn extends BaseColumn {
    public ConstantColumn(String name, String var, int digits, List<Double> values) {
        super(name, var, digits);
        setData(values);
    }

    public String getType() { return "constant"; }
    public String describe() { return super.describe() + " [задано]"; }

    public ConstantColumn clone() {
        return new ConstantColumn(getName(), getVar(), getPrecision(), getData());
    }
}
