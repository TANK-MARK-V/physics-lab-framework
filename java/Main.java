import lab_master.ConsoleLabMaster;

public final class Main {
    public static void main(String[] args) {
        try {
            new ConsoleLabMaster().run();
        } catch (RuntimeException e) {
            System.err.println("Ошибка приложения. " + e.getMessage());
            System.exit(1);
        }
    }
}
