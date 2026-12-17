/*
    Work sponsored by the LiMux project of the city of Munich:
    SPDX-FileCopyrightText: 2018 Kai Uwe Broulik <kde@broulik.de>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#include "kscreenapplet.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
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

QHash<QString, std::pair<QString, QString>> InhibitionInfo::s_applicationInfo;

KScreenApplet::KScreenApplet(QObject *parent, const KPluginMetaData &data, const QVariantList &args)
    : Plasma::Applet(parent, data, args)
{
    QDBusMessage msg = QDBusMessage::createMethodCall(u"org.kde.Solid.PowerManagement"_s,
                                                      u"/org/kde/Solid/PowerManagement/PolicyAgent"_s,
                                                      u"org.kde.Solid.PowerManagement.PolicyAgent"_s,
                                                      u"ListInhibitions"_s);

    QDBusPendingReply<QList<QStringList>> reply = QDBusConnection::sessionBus().asyncCall(msg);
    QDBusPendingCallWatcher *watcher = new QDBusPendingCallWatcher(reply);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, reply](QDBusPendingCallWatcher *watcher) {
        watcher->deleteLater();

        if (!reply.isValid()) {
            qWarning() << "Failed to query inhibitions:" << reply.error().message();
            return;
        }

        updateInhibitions(reply.value());
    });

    QDBusConnection::sessionBus().connect(u"org.kde.Solid.PowerManagement"_s,
                                          u"/org/kde/Solid/PowerManagement/PolicyAgent"_s,
                                          u"org.kde.Solid.PowerManagement.PolicyAgent"_s,
                                          u"InhibitionsChanged"_s,
                                          this,
                                          SLOT(updateInhibitions(const QList<QStringList> &)));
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

void KScreenApplet::updateInhibitions(const QList<QStringList> &inhibitions)
{
    m_inhibitions.clear();
    m_inhibitions.reserve(inhibitions.size());

    for (const auto &dbusInhibition : inhibitions) {
        const QString name = dbusInhibition.at(1);

        if (name == u"plasmashell" || name == u"plasmoidviewer") { // ignore our own inhibition
            continue;
        }

        InhibitionInfo info(dbusInhibition.at(0), dbusInhibition.at(1));
        m_inhibitions << info;
    }

    Q_EMIT inhibitionsChanged();
}

InhibitionInfo::InhibitionInfo(const QString &reason, const QString &name)
    : _reason(reason)
    , _name(name)
{
    if (s_applicationInfo.contains(name)) {
        const auto &info = s_applicationInfo.value(name);
        _name = info.first;
        _icon = info.second;
    } else {
        KService::Ptr service = KService::serviceByDesktopName(name);
        if (service) {
            _name = service->name();
            _icon = service->icon();

            s_applicationInfo.insert(name, std::pair(_name, _icon));
        } else {
            _icon = name.section(QLatin1Char('/'), -1).toLower();
            if (!QIcon::hasThemeIcon(_icon)) {
                _icon.clear();
            }
        }
    }
}

QString InhibitionInfo::reason() const
{
    return _reason;
}

QString InhibitionInfo::name() const
{
    return _name;
}

QString InhibitionInfo::icon() const
{
    return _icon;
}

#include "kscreenapplet.moc"

#include "moc_kscreenapplet.cpp"
