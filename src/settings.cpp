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

#include <QSettings>
#include <sstream>
#include "settings.h"

// Config única para todo el equipo (fork Levy4380): la aplica el servicio de
// sistema al arrancar y al volver de la suspensión, y la edita la ventana.
// MCONTROLCENTER_CONFIG permite otra ruta (pruebas).
static QString configPath() {
    const QByteArray env = qgetenv("MCONTROLCENTER_CONFIG");
    return env.isEmpty() ? QStringLiteral("/etc/mcontrolcenter/MControlCenter.conf") : QString::fromLocal8Bit(env);
}

QSettings settings(configPath(), QSettings::IniFormat);

// Varias cuentas pueden tener la ventana abierta a la vez y todas escriben el
// mismo archivo: sync() vuelve a leerlo si otro proceso lo cambió, para no
// trabajar con una copia vieja en memoria.
QVariant Settings::getValue(const QString &key) {
    settings.sync();
    return settings.value(key);
}

QVector<int> Settings::getValueVector(const QString &key) {
    QVector<int> value;
    settings.sync();
    std::stringstream string_stream(settings.value(key).toString().toStdString());
    while (string_stream.good()) {
        std::string a;
        getline(string_stream, a, '|');
        value.append(std::stoi(a));
    }
    return value;
}

void Settings::setValue(const QString &key, const QVariant &value) {
    settings.sync();
    if (settings.value(key) == value)
        return;
    settings.setValue(key, value);
    settings.sync();
}

void Settings::setValue(const QString &key, const QVector<int> &value) {
    QString resValue;
    for (int i = 0; i < value.size(); i++) {
        resValue.append(QString::number(value[i]));
        if (i < value.size() - 1)
            resValue.append("|");
    }
    settings.sync();
    if (settings.value(key) == resValue)
        return;
    settings.setValue(key, resValue);
    settings.sync();
}

bool Settings::isValueExist(const QString &key) {
    settings.sync();
    if (settings.contains(key))
        return true;
    return false;
}