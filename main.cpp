#include <QApplication>
#include "calculator.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    Calculator w;
    w.setWindowTitle("Qt Calculator (no .ui)");
    w.resize(360, 520);
    w.show();
    return app.exec();
}
