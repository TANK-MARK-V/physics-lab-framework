package lab_master;

import java.io.IOException;
import java.util.List;
import static lab_master.Console.*;

public abstract class LabMaster {
    protected final LabStorage storage = new LabStorage();
    protected String curPath;
    protected List<String> labs;
    protected String selected;

    protected void greet() {}
    protected void farewell() {}
    protected abstract boolean chooseProject() throws IOException;
    protected abstract boolean showLabs() throws IOException;

    protected void loadProject() throws IOException { labs = storage.listLabs(); }

    protected void openSelectedLab() throws IOException {
        new ConsoleLabView(storage.loadLabConfig(selected), storage).run();
    }

    public final void run() {
        greet();
        try {
            for (;;) {
                try {
                    if (!chooseProject()) break;
                    loadProject();
                    for (;;) {
                        try {
                            selected = null;
                            if (!showLabs()) break;
                            if (selected != null) openSelectedLab();
                        } catch (Cancelled e) {
                            out.println("Действие отменено.");
                        } catch (EndOfInput e) {
                            throw e;
                        } catch (IOException | RuntimeException e) {
                            error(e);
                        }
                    }
                } catch (Cancelled e) {
                    out.println("Выбор проекта отменён.");
                } catch (EndOfInput e) {
                    throw e;
                } catch (IOException | RuntimeException e) {
                    error(e);
                }
            }
        } catch (EndOfInput e) {
            out.println("\nВвод завершён.");
        }
        farewell();
        out.flush();
    }
}
