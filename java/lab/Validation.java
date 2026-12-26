package lab;

import java.util.List;
import lab.Exceptions.InvalidPrecisionError;

public final class Validation {
    private Validation() {}

    public static void name(String name) {
        if (name.trim().isEmpty() || name.contains("\r") || name.contains("\n") || name.contains("\0"))
            throw new IllegalArgumentException("Введите непустое название в одну строку.");
    }

    public static void precision(int digits) {
        if (digits < 0 || digits > 15)
            throw new InvalidPrecisionError("Число знаков после запятой должно быть от 0 до 15.");
    }

    public static void variable(String var) {
        if (!var.matches("[A-Za-z_][A-Za-z_0-9]*"))
            throw new IllegalArgumentException("Некорректное имя переменной «" + var + "».");
    }

    public static void experiments(int n) {
        if (n < 1 || n > 100000)
            throw new IllegalArgumentException("Число опытов должно быть от 1 до 100000.");
    }

    public static double number(double n) {
        if (!Double.isFinite(n)) throw new IllegalArgumentException("Допускаются только конечные числа.");
        return n;
    }

    public static void data(List<Double> data, int count) {
        if (data.size() != count)
            throw new IllegalArgumentException("Ожидается значений: " + count + ", получено: " + data.size() + ".");
        for (double value : data) number(value);
    }
}
