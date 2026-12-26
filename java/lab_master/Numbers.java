package lab_master;

import java.math.*;
import java.util.regex.Pattern;

final class Numbers {
    private Numbers() {}
    private static final Pattern DECIMAL = Pattern.compile(
        "[+-]?(?:[0-9]+(?:\\.[0-9]*)?|\\.[0-9]+)(?:[eE][+-]?[0-9]+)?");

    static double parse(String token) {
        if (DECIMAL.matcher(token).matches()) {
            double n = Double.parseDouble(token);
            if (Double.isFinite(n) && (n != 0 || !token.split("[Ee]")[0].matches(".*[1-9].*"))) return n;
        }
        throw new IllegalArgumentException("Недопустимое число «" + token + "».");
    }

    static String text(double value) {
        if (value == 0) return Double.doubleToRawLongBits(value) < 0 ? "-0" : "0";
        BigDecimal n = BigDecimal.valueOf(value).stripTrailingZeros();
        String plain = n.toPlainString();
        int exp = n.precision() - n.scale() - 1;
        String scientific = n.movePointLeft(exp).stripTrailingZeros().toPlainString()
                + (exp < 0 ? "e-" : "e+") + (Math.abs(exp) < 10 ? "0" : "") + Math.abs(exp);
        return plain.length() <= scientific.length() ? plain : scientific;
    }

    // Округление двоичного значения только при выводе, как у fixed в C++.
    static String fixed(double value, int digits) {
        String sign = Double.doubleToRawLongBits(value) < 0 ? "-" : "";
        return sign + new BigDecimal(Math.abs(value)).setScale(digits, RoundingMode.HALF_EVEN).toPlainString();
    }
}
