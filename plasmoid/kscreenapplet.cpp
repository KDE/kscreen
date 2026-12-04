/*
    Work sponsored by the LiMux project of the city of Munich:
    SPDX-FileCopyrightText: 2018 Kai Uwe Broulik <kde@broulik.de>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#include "kscreenapplet.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusReply>
#include <QMetaEnum>
#include <QQmlEngine> // for qmlRegisterType

#include <KService>

#include <KScreen/Config>
#include <KScreen/ConfigMonitor>
#include <KScreen/GetConfigOperation>
#include <KScreen/Mode>
#include <KScreen/Output>
#include <KScreen/SetConfigOperation>

#include <algorithm>

using namespace Qt::Literals;

K_PLUGIN_CLASS_WITH_JSON(KScreenApplet, "metadata.json")

QHash<QString, QPair<QString, QString>> KScreenApplet::m_applicationInfo;

KScreenApplet::KScreenApplet(QObject *parent, const KPluginMetaData &data, const QVariantList &args)
    : Plasma::Applet(parent, data, args)
{
    updateInhibitions();

    QDBusConnection::sessionBus().connect(u"org.kde.Solid.PowerManagement"_s,
                                          u"/org/kde/Solid/PowerManagement/PolicyAgent"_s,
                                          u"org.kde.Solid.PowerManagement.PolicyAgent"_s,
                                          u"InhibitionsChanged"_s,
                                          this,
                                          SLOT(updateInhibitions()));
}

KScreenApplet::~KScreenApplet() = default;

void KScreenApplet::init()
{
    connect(new KScreen::GetConfigOperation(KScreen::GetConfigOperation::NoEDID),
            &KScreen::ConfigOperation::finished,
            this,
            [this](KScreen::ConfigOperation *op) {
                m_screenConfiguration = qobject_cast<KScreen::GetConfigOperation *>(op)->config();

                KScreen::ConfigMonitor::instance()->addConfig(m_screenConfiguration);
                connect(KScreen::ConfigMonitor::instance(), &KScreen::ConfigMonitor::configurationChanged, this, &KScreenApplet::checkOutputs);

                checkOutputs();
            });
}

int KScreenApplet::connectedOutputCount() const
{
    return m_connectedOutputCount;
}

void KScreenApplet::applyLayoutPreset(KScreen::OsdAction::Action action)
{
    KScreen::OsdAction::applyAction(m_screenConfiguration, action);
}

void KScreenApplet::checkOutputs()
{
    if (!m_screenConfiguration) {
        return;
    }

    const int oldConnectedOutputCount = m_connectedOutputCount;

    const auto outputs = m_screenConfiguration->outputs();
    m_connectedOutputCount = std::count_if(outputs.begin(), outputs.end(), [](const KScreen::OutputPtr &output) {
        return output->isConnected();
    });

    if (m_connectedOutputCount != oldConnectedOutputCount) {
        emit connectedOutputCountChanged();
    }
}

QVariant KScreenApplet::availableActions()
{
    auto actions = KScreen::OsdAction::availableActions(m_screenConfiguration);
    QList<KScreen::OsdAction> ret;
    ret.reserve(actions.size() - 1);
    for (const auto &action : actions) {
        if (action.action != KScreen::OsdAction::NoAction) {
            ret.append(action);
        }
    }
    // Need to wrap it in a QVariant, otherwise QML doesn't like the return type
    return QVariant::fromValue(ret);
}

QList<InhibitionInfo> KScreenApplet::inhibitions()
{
    return m_inhibitions;
}

void KScreenApplet::populateApplicationData(const QString &name, QString *prettyName, QString *icon)
{
    if (m_applicationInfo.contains(name)) {
        const auto &info = m_applicationInfo.value(name);
        *prettyName = info.first;
        *icon = info.second;
    } else {
        KService::Ptr service = KService::serviceByStorageId(name + ".desktop"_L1);
        if (service) {
            *prettyName = service->name();
            *icon = service->icon();

            m_applicationInfo.insert(name, qMakePair(*prettyName, *icon));
        } else {
            *prettyName = name;
            *icon = name.section(QLatin1Char('/'), -1).toLower();
            if (!QIcon::hasThemeIcon(*icon)) {
                icon->clear();
            }
        }
    }
}

void KScreenApplet::updateInhibitions()
{
    QDBusMessage msg = QDBusMessage::createMethodCall(u"org.kde.Solid.PowerManagement"_s,
                                                      u"/org/kde/Solid/PowerManagement/PolicyAgent"_s,
                                                      u"org.kde.Solid.PowerManagement.PolicyAgent"_s,
                                                      u"ListInhibitions"_s);

    QDBusReply<QList<QStringList>> reply = QDBusConnection::sessionBus().call(msg);

    if (!reply.isValid()) {
        qWarning() << "Failed to query inhibitions:" << reply.error().message();
        return;
    }

    const auto dbusResult = reply.value();

    m_inhibitions.clear();
    m_inhibitions.reserve(dbusResult.size());

    for (const auto &dbusInhibition : dbusResult) {
        const QString name = dbusInhibition.at(1);

        if (name == u"plasmashell" || name == u"plasmoidviewer") { // ignore our own inhibition
            continue;
        }

        QString prettyName;
        QString icon;

        populateApplicationData(name, &prettyName, &icon);

        InhibitionInfo info{
            ._reason = dbusInhibition.at(0),
            ._name = prettyName,
            ._icon = icon,
        };
        m_inhibitions << info;
    }

    Q_EMIT inhibitionsChanged();
}

#include "kscreenapplet.moc"

#include "moc_kscreenapplet.cpp"
