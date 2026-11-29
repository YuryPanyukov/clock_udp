#include "clientwindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    
    QCoreApplication::setOrganizationName("YuryOrg");
    QCoreApplication::setApplicationName("ClockClient");

    ClientWindow w;
    w.show();
    return QApplication::exec();
}
