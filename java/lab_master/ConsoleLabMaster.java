package lab_master;

import java.io.IOException;
import lab.Lab;
import static lab_master.Console.*;

public final class ConsoleLabMaster extends LabMaster {
    @Override protected void greet() {
        out.println("\nФИЗИКА   /   Лабораторные работы\n"
                  + "Изменения сохраняются автоматически. Введите ! для отмены действия.");
    }

    @Override protected void farewell() { out.println("Работа с программой завершена."); }

    @Override protected boolean chooseProject() throws IOException {
        out.println("\nПРОЕКТ");
        int choice = menu("  1  Открыть проект   2  Создать проект   3  Примеры   0  Выход", 3);
        if (choice == 0) return false;
        String path = choice == 3 ? "examples" :
            ask(choice == 1 ? "Путь к папке проекта" : "Путь с именем новой папки проекта");
        if (path.length() >= 2 && path.startsWith("\"") && path.endsWith("\""))
            path = path.substring(1, path.length() - 1);
        if (path.isEmpty()) throw new Cancelled();
        if (choice == 2) storage.createProject(path);
        else storage.openProject(path);
        curPath = path;
        return true;
    }

    @Override protected boolean showLabs() throws IOException {
        out.println("\nЛАБОРАТОРНЫЕ РАБОТЫ   /   " + curPath);
        if (labs.isEmpty()) out.println("  Работ пока нет. Создайте первую работу в пункте 2.");
        for (int i = 0; i < labs.size(); ++i) out.println("  " + (i + 1) + ". " + labs.get(i));
        int choice = menu("\n  1  Открыть   2  Создать   3  Удалить   0  К выбору проекта", 3);
        if (choice == 0) return false;
        if (choice == 2) {
            String name = ask("Название работы");
            if (labs.contains(name)) throw new IllegalArgumentException("Работа с таким названием уже есть в проекте.");
            storage.saveLabConfig(new Lab(name, ask("Описание (Enter — пропустить)", true)));
            loadProject();
            selected = name;
        } else {
            if (labs.isEmpty()) throw new IllegalArgumentException("Список работ пуст.");
            String name = labs.get(number("Номер работы", 1, labs.size()) - 1);
            if (choice == 1) selected = name;
            else {
                confirm("Удалить работу «" + name + "»? Ранее выгруженные отчёты сохранятся.");
                storage.removeLab(name);
                loadProject();
            }
        }
        return true;
    }
}
