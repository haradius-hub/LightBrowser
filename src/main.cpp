// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/MainWindow.h"

#include <QApplication>
#include <QCoreApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName("LightBrowser");
    QCoreApplication::setOrganizationName("HaradiusHub");

    MainWindow window;
    window.show();
    return app.exec();
}
