/*
    Work sponsored by the LiMux project of the city of Munich:
    SPDX-FileCopyrightText: 2018 Kai Uwe Broulik <kde@broulik.de>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#pragma once

#include <Plasma/Applet>

#include <KScreen/Types>

#include "common/osdaction.h"

#include <QQmlEngine>

struct OsdActionForeign : public QObject {
    Q_OBJECT
    QML_NAMED_ELEMENT(OsdAction)
    QML_UNCREATABLE("Only for enums")
    QML_EXTENDED_NAMESPACE(KScreen::OsdAction)
};

class InhibitionInfo
{
    Q_GADGET
    QML_VALUE_TYPE(inhibitionInfo)

    Q_PROPERTY(QString reason READ reason)
    Q_PROPERTY(QString name READ name)
    Q_PROPERTY(QString icon READ icon)

public:
    QString reason() const
    {
        return _reason;
    }
    QString name() const
    {
        return _name;
    }
    QString icon() const
    {
        return _icon;
    }

    QString _reason;
    QString _name;
    QString _icon;
};

class KScreenApplet : public Plasma::Applet
{
    Q_OBJECT

    /**
     * The number of currently connected (not necessarily enabled) outputs
     */
    Q_PROPERTY(int connectedOutputCount READ connectedOutputCount NOTIFY connectedOutputCountChanged FINAL)
    Q_PROPERTY(QVariant availableActions READ availableActions CONSTANT STORED false FINAL)
    Q_PROPERTY(QList<InhibitionInfo> inhibitions READ inhibitions NOTIFY inhibitionsChanged FINAL)

public:
    explicit KScreenApplet(QObject *parent, const KPluginMetaData &data, const QVariantList &args);
    ~KScreenApplet() override;

    void init() override;

    int connectedOutputCount() const;

    Q_INVOKABLE void applyLayoutPreset(KScreen::OsdAction::Action action);

    QVariant availableActions();

    QList<InhibitionInfo> inhibitions();
    Q_SIGNAL void inhibitionsChanged();

private Q_SLOTS:
    void updateInhibitions();

Q_SIGNALS:
    void connectedOutputCountChanged();

private:
    void checkOutputs();
    void populateApplicationData(const QString &name, QString *prettyName, QString *icon);

    KScreen::ConfigPtr m_screenConfiguration;
    int m_connectedOutputCount = 0;
    QList<InhibitionInfo> m_inhibitions;
    static QHash<QString, QPair<QString, QString>> m_applicationInfo; // <appname, <pretty name, icon>>
};
