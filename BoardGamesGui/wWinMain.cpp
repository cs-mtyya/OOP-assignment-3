#include "GuiApp.h"

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    boardgui::Application app;
    if (!app.create(instance)) return 1;
    return app.run();
}
