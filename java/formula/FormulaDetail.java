package formula;

import java.util.HashMap;
import java.util.Map;
import java.util.function.DoubleUnaryOperator;

final class FormulaDetail {
    private FormulaDetail() {}
    static final Map<String, DoubleUnaryOperator> functions = new HashMap<>();

    static {
        functions.put("sin", Math::sin);
        functions.put("cos", Math::cos);
        functions.put("tan", Math::tan);
        functions.put("asin", Math::asin);
        functions.put("acos", Math::acos);
        functions.put("atan", Math::atan);
        functions.put("sqrt", Math::sqrt);
        functions.put("abs", Math::abs);
        functions.put("exp", Math::exp);
        functions.put("ln", Math::log);
        functions.put("log10", Math::log10);
    }

    static boolean letter(char c) {
        return c >= 'A' && c <= 'Z' || c >= 'a' && c <= 'z' || c == '_';
    }

    static boolean digit(char c) { return c >= '0' && c <= '9'; }
}
