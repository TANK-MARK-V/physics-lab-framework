package formula;

public final class Token {
    public enum Kind { Number, Variable, Unary, Binary }
    public final Kind kind;
    public final String text;
    public final double number;

    Token(Kind kind, String text) {
        this.kind = kind;
        this.text = text;
        number = 0;
    }

    Token(double value) {
        kind = Kind.Number;
        text = "";
        number = value;
    }
}
