package columns;

public final class InputColumn extends BaseColumn {
    public InputColumn(String name, String var, int digits) { super(name, var, digits); }

    public String getType() { return "input"; }
    public String describe() { return super.describe() + " [ввод]"; }

    public InputColumn clone() {
        InputColumn copy = new InputColumn(getName(), getVar(), getPrecision());
        copy.setData(getData());
        return copy;
    }
}
