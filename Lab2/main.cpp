#include <QApplication>
#include "window.h"
int main(int argc, char **argv) {
 QApplication app(argc, argv);
 EditorWindow window;
 if (app.arguments().size() > 1) window.loadFile(app.arguments().at(1));
 window.show();
 return app.exec();
}
