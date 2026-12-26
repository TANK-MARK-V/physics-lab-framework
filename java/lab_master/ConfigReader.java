package lab_master;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;
import lab.State;

/** Последовательное чтение токенов и строк в кавычках формата PHYSICS_LAB 1. */
final class ConfigReader implements Closeable {
    private final Reader in;
    private int ch;

    ConfigReader(Path file) throws IOException {
        in = Files.newBufferedReader(file, StandardCharsets.UTF_8);
        try {
            ch = in.read();
            if (ch == 0xfeff) ch = in.read();
        } catch (IOException e) {
            close();
            throw e;
        }
    }

    public void close() throws IOException { in.close(); }

    private void skip() throws IOException {
        while (ch >= 0 && Character.isWhitespace(ch)) ch = in.read();
    }

    String get() throws IOException {
        skip();
        if (ch < 0) throw new IOException("Запись оборвана.");
        StringBuilder s = new StringBuilder();
        while (ch >= 0 && !Character.isWhitespace(ch)) {
            s.append((char)ch);
            ch = in.read();
        }
        return s.toString();
    }

    void expect(String field) throws IOException {
        if (!get().equals(field)) throw new IOException("Ожидалось поле «" + field + "».");
    }

    String text() throws IOException {
        skip();
        if (ch != '"') throw new IOException("Ожидалась строка в кавычках.");
        StringBuilder s = new StringBuilder();
        while ((ch = in.read()) != '"') {
            if (ch == '\\') ch = in.read();
            if (ch < 0) throw new IOException("Строка оборвана.");
            s.append((char)ch);
        }
        ch = in.read();
        return s.toString();
    }

    int integer() throws IOException {
        String token = get();
        try {
            if (!token.matches("-?[0-9]+")) throw new NumberFormatException();
            return Integer.parseInt(token);
        } catch (NumberFormatException e) {
            throw new IOException("Ожидалось целое число.");
        }
    }

    int count() throws IOException {
        int n = integer();
        if (n < 0 || n > 100000) throw new IOException("Недопустимое количество элементов.");
        return n;
    }

    double number() throws IOException {
        String token = get();
        if (token.startsWith("+")) throw new IOException("Ожидалось число.");
        return Numbers.parse(token);
    }

    State readState() throws IOException {
        switch (get()) {
            case "editing": return State.Editing;
            case "working": return State.Working;
            case "signed": return State.Signed;
            default: throw new IOException("Неизвестное состояние работы или таблицы.");
        }
    }

    Map<String, Double> constants() throws IOException {
        expect("constants");
        Map<String, Double> result = new TreeMap<>();
        for (int n = count(); n > 0; --n) {
            expect("constant");
            String name = get();
            if (result.put(name, number()) != null) throw new IOException("Повтор константы " + name);
        }
        return result;
    }

    String header() throws IOException {
        expect("PHYSICS_LAB");
        expect("1");
        expect("name");
        String name = text();
        if (name.isEmpty()) throw new IOException("Имя работы отсутствует.");
        return name;
    }

    void finish() throws IOException {
        skip();
        if (ch != -1) throw new IOException("Лишние данные в конце файла.");
    }
}
