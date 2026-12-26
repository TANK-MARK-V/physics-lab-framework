package formula;

import java.nio.charset.StandardCharsets;
import java.util.*;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.regex.*;
import static formula.FormulaDetail.*;
import formula.Token.Kind;

public final class FormulaParser {
    private FormulaParser() {}
    private static final AtomicInteger lastId = new AtomicInteger();
    private static final Pattern NUMBER = Pattern.compile(
        "(?:[0-9]+(?:\\.[0-9]*)?|\\.[0-9]+)(?:[eE][+-]?[0-9]+)?");

    public static boolean checkVars(List<String> vars, Set<String> names) {
        return vars.stream().allMatch(v -> v.matches("[A-Za-z_][A-Za-z_0-9]*") && names.contains(v));
    }

    public static Formula parse(String expression, Set<String> names) {
        return parse(expression, names, 0);
    }

    public static Formula parse(String expression, Set<String> names, int id) {
        Reader reader = new Reader(expression, names);
        if (id == 0) id = lastId.incrementAndGet();
        if (id < 1 || id > 1_000_000_000)
            throw new IllegalArgumentException("Недопустимый идентификатор формулы.");
        return new Formula(id, expression, reader.vars, reader.code);
    }

    private static final class Reader {
        private final String source;
        private final Set<String> available;
        private final Set<String> vars = new LinkedHashSet<>();
        private final List<Token> code = new ArrayList<>();
        private int pos;

        Reader(String expression, Set<String> names) {
            source = expression;
            available = names;
            if (source.getBytes(StandardCharsets.UTF_8).length > 4096)
                error("Формула длиннее 4096 байт.");
            expression(1, 0);
            peek();
            if (pos != source.length()) error("Лишний символ или пропущен знак операции.");
        }

        private void error(String cause) {
            throw new IllegalArgumentException("Позиция " + (pos + 1) + ". " + cause);
        }

        private char peek() {
            while (pos < source.length() && " \t".indexOf(source.charAt(pos)) >= 0) ++pos;
            return pos < source.length() ? source.charAt(pos) : '\0';
        }

        private void operand(int depth) {
            char c = peek();
            if (c == '+' || c == '-') {
                ++pos;
                expression(3, depth + 1);
                if (c == '-') code.add(new Token(Kind.Unary, "-"));
                return;
            }
            if (digit(c) || c == '.') {
                Matcher match = NUMBER.matcher(source).region(pos, source.length());
                if (!match.lookingAt()) error("Некорректное число.");
                double n = Double.parseDouble(match.group());
                if (!Double.isFinite(n) || (n == 0 && match.group().split("[Ee]")[0].matches(".*[1-9].*")))
                    error("Некорректное число.");
                pos = match.end();
                code.add(new Token(n));
                return;
            }
            String name = "";
            if (letter(c)) {
                int begin = pos++;
                while (pos < source.length() && (letter(source.charAt(pos)) || digit(source.charAt(pos)))) ++pos;
                name = source.substring(begin, pos);
                if (peek() != '(') {
                    if (!available.contains(name)) error("Неизвестная переменная «" + name + "».");
                    vars.add(name);
                    code.add(new Token(Kind.Variable, name));
                    return;
                }
                if (!functions.containsKey(name)) error("Неизвестная функция «" + name + "».");
            }
            if (peek() != '(') error("Ожидалось число, имя или открывающая скобка.");
            ++pos;
            expression(1, depth + 1);
            if (peek() != ')') error("Ожидалась закрывающая скобка.");
            ++pos;
            if (!name.isEmpty()) code.add(new Token(Kind.Unary, name));
        }

        private void expression(int minPriority, int depth) {
            if (depth > 96) error("Превышена допустимая глубина выражения.");
            operand(depth);
            for (;;) {
                char op = peek();
                int priority = op == '+' || op == '-' ? 1 : op == '*' || op == '/' ? 2 : op == '^' ? 4 : 0;
                if (priority < minPriority) return;
                ++pos;
                // Степень связывается справа, остальные операции — слева.
                expression(priority + (op == '^' ? 0 : 1), depth + 1);
                code.add(new Token(Kind.Binary, String.valueOf(op)));
            }
        }
    }
}
