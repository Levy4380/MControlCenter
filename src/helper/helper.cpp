/* Copyright (C) 2022  Dmitry Serov
 *
 * This file is part of MControlCenter.
 *
 * MControlCenter is free software: you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation, either version 3 of
 * the License, or (at your option) any later version.
 *
 * MControlCenter is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with MControlCenter. If not, see <https://www.gnu.org/licenses/>.
 */

#include "helper.h"
#include <QFile>
#include "msi-ec.h"
#include "readwrite.h"
#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusError>
#include <QProcess>
#include <QTimer>

ReadWrite rw;

void Helper::quit() const {
    QTimer::singleShot(0, QCoreApplication::instance(), &QCoreApplication::quit);
}

QByteArray Helper::getData() const {
    return rw.readFromFile();
}

void Helper::putValue(const int &address, const int &value) const {
    if (value >= 0 && value <= 255)
        rw.writeToFile(address, value);
    else
        fprintf(stderr, "tried to input invalid value. Address: %d, value: %d\n", address, value);
}

bool Helper::isEcSysModuleLoaded() const {
    if (rw.isEcSys()) {
        return true;
    }
    if (rw.isAcpiEc()) {
        fprintf(stderr, "%s\n", qPrintable("The acpi_ec kernel module is loaded"));
        return true;
    }
    fprintf(stderr, "%s\n", qPrintable("The ec_sys kernel module is not loaded"));
    return false;
}

bool Helper::loadEcSysModule() const {
    fprintf(stderr, "%s\n", qPrintable("Trying to load the ec_sys kernel module"));
    auto *process = new QProcess();
    process->start("sh", QStringList() << "-c" << "/usr/sbin/modprobe ec_sys write_support=1 2>&1");
    process->waitForFinished(1000);
    if (QByteArray output = process->readAllStandardOutput(); output != "")
        fprintf(stderr, "%s", qPrintable(output));
    if (isEcSysModuleLoaded())
        return true;
    return false;
}

// Fork Levy4380: en kernels con ec_sys integrado (Debian: CONFIG_ACPI_EC_DEBUGFS=y)
// modprobe no hace nada y la escritura queda apagada, así que la curva y el modo
// avanzado de ventiladores fallaban en silencio. El parámetro se puede activar en
// caliente: el helper corre como root y lo enciende al arrancar.
static void enableEcSysWrite() {
    QFile param("/sys/module/ec_sys/parameters/write_support");
    if (!param.exists())
        return;
    if (param.open(QIODevice::ReadOnly) && param.readAll().trimmed() == "Y")
        return;
    param.close();
    if (param.open(QIODevice::WriteOnly) && param.write("Y") == 1)
        fprintf(stderr, "%s\n", "ec_sys: escritura activada");
    else
        fprintf(stderr, "%s\n", "ec_sys: no se pudo activar la escritura");
}

int main(int argc, char *argv[]) {
    QCoreApplication a(argc, argv);
    enableEcSysWrite();

    QObject obj;
    auto *helper = new Helper(&obj);
    QObject::connect(&a, &QCoreApplication::aboutToQuit, helper, &Helper::aboutToQuit);
    helper->setProperty("value", "initial value");
    QDBusConnection::systemBus().registerObject("/", &obj);

    QObject objMsiEc;
    auto *helperMsiEc = new MsiEc(&objMsiEc);
    QDBusConnection::systemBus().registerObject("/msi_ec", &objMsiEc);

    if (!QDBusConnection::systemBus().registerService(SERVICE_NAME)) {
        fprintf(stderr, "%s\n", qPrintable(QDBusConnection::systemBus().lastError().message()));
        exit(1);
    }

    return QCoreApplication::exec();
}
