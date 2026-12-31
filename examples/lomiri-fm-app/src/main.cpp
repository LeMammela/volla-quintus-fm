/*
 * Copyright (C) 2020-2021 Alberto Mardegan <mardy@users.sourceforge.net>
 *
 * This file is part of FMRadio.
 *
 * FMRadio is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * FMRadio is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with FMRadio.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <QDBusArgument>
#include <QDBusConnection>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlFileSelector>
#include <QQmlContext>

class Rds : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString stationName MEMBER m_stationName NOTIFY changed)
    Q_PROPERTY(QString radioText MEMBER m_radioText NOTIFY changed)

public:
    Rds()
    {
        QDBusConnection::sessionBus().connect(
            "com.lomiri.FMRadioService", "", "org.freedesktop.DBus.Properties",
            "PropertiesChanged", this, SLOT(propertiesChanged(QString,QVariantMap,QStringList)));
    }

Q_SIGNALS:
    void changed();

private Q_SLOTS:
    void propertiesChanged(const QString &interface, const QVariantMap &properties, const QStringList &)
    {
        if (interface != "com.lomiri.FMRadioService.Tuner" || !properties.contains("Metadata"))
            return;
        const auto metadata = qdbus_cast<QVariantMap>(properties.value("Metadata"));
        m_stationName = metadata.value("stationName").toString();
        m_radioText = metadata.value("radioText").toString();
        Q_EMIT changed();
    }

private:
    QString m_stationName;
    QString m_radioText;
};


int main(int argc, char *argv[])
{
    QGuiApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QGuiApplication app(argc, argv);

    app.setApplicationName("it.mardy.fmradio");
    app.setApplicationDisplayName("FM radio");
    app.setOrganizationName(QString());
    app.setOrganizationDomain("it.mardy.fmradio");
    app.setWindowIcon(QIcon(":/icons/fmradio"));

    QCoreApplication::addLibraryPath(QCoreApplication::applicationDirPath() + "/plugins");
    Rds rds;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("fmRds", &rds);
    if (!qgetenv("APP_ID").isEmpty()) {
        QQmlFileSelector::get(&engine)->setExtraSelectors({"ubuntu-touch"});
    }
    engine.load(QUrl("qrc:/main.qml"));

    return engine.rootObjects().isEmpty() ? 1 : app.exec();
}

#include "main.moc"
