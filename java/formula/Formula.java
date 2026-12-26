package formula;

import java.util.*;
import static formula.FormulaDetail.functions;

/** Одна неизменяемая формула может использоваться в нескольких таблицах. */
public final class Formula {
    private final int id;
    private final String expression;
    private final List<String> vars;
    private final List<Token> postfix;

    Formula(int id, String expression, Collection<String> vars, List<Token> code) {
        this.id = id;
        this.expression = expression;
        this.vars = Collections.unmodifiableList(new ArrayList<>(vars));
        postfix = Collections.unmodifiableList(new ArrayList<>(code));
    }

    public int getId() { return id; }
    public String getExpression() { return expression; }
    public List<String> getVars() { return vars; }
    public List<Token> getPostfix() { return postfix; }

    private static double binary(String op, double a, double b) {
        switch (op) {
            case "+": return a + b;
            case "-": return a - b;
            case "*": return a * b;
            case "/":
                if (b == 0) throw new ArithmeticException("Деление на ноль.");
                return a / b;
            case "^":
                if (a == 0 && b <= 0) throw new ArithmeticException("Недопустимая степень нуля.");
                return Math.pow(a, b);
            default: throw new IllegalStateException("Неизвестная операция.");
        }
    }

    public double evaluate(Map<String, Double> values) {
        double[] stack = new double[postfix.size()];
        int size = 0;
        for (Token token : postfix) {
            switch (token.kind) {
                case Number:
                    stack[size++] = token.number;
                    break;
                case Variable:
                    Double value = values.get(token.text);
                    if (value == null)
                        throw new IllegalArgumentException("Нет значения «" + token.text + "».");
                    stack[size++] = value;
                    break;
                case Unary:
                    double x = stack[size - 1];
                    stack[size - 1] = token.text.equals("-") ? -x : functions.get(token.text).applyAsDouble(x);
                    break;
                case Binary:
                    double b = stack[--size];
                    stack[size - 1] = binary(token.text, stack[size - 1], b);
                    break;
            }
            if (!Double.isFinite(stack[size - 1]))
                throw new ArithmeticException("Недопустимый аргумент или переполнение при вычислении «"
                                              + token.text + "».");
        }
        if (size != 1) throw new IllegalStateException("Нарушена структура формулы.");
        return stack[0];
    }
}
