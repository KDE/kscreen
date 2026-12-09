/*
    Work sponsored by the LiMux project of the city of Munich:
    SPDX-FileCopyrightText: 2018 Kai Uwe Broulik <kde@broulik.de>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PlasmaComponents3
import org.kde.plasma.extras as PlasmaExtras
import org.kde.plasma.private.inhibition

ColumnLayout {
    id: root

    property alias checked: presentationModeSwitch.checked

    spacing: Kirigami.Units.smallSpacing

    InhibitionControl {
        id: inhibitionControl
    }

    PlasmaComponents3.Switch {
        id: presentationModeSwitch
        Layout.fillWidth: true
        // Remove spacing between checkbox and the explanatory label below
        Layout.bottomMargin: -root.spacing
        text: i18n("Enable Presentation Mode")

        onToggled: {
            // disable Switch while job is running
            enabled = false;

            const service = pmSource.serviceForSource("PowerDevil"); // qmllint disable unqualified

            if (checked) {
                const op = service.operationDescription("beginSuppressingScreenPowerManagement");
                op.reason = i18n("User enabled presentation mode");

                const job = service.startOperationCall(op);
                job.finished.connect(job => {
                    enabled = true;
                });
            } else {
                const op = service.operationDescription("stopSuppressingScreenPowerManagement");

                const job = service.startOperationCall(op);
                job.finished.connect(job => {
                    enabled = true;
                });
            }
        }
    }

    PlasmaExtras.DescriptiveLabel {
        Layout.fillWidth: true
        Layout.leftMargin: presentationModeSwitch.indicator.width + presentationModeSwitch.spacing
        font: Kirigami.Theme.smallFont
        text: i18n("This will prevent your screen and computer from turning off automatically.")
        wrapMode: Text.WordWrap
    }

    InhibitionHint {
        Layout.fillWidth: true
        Layout.leftMargin: presentationModeSwitch.indicator.width + presentationModeSwitch.spacing

        iconSource: inhibitionControl.requestedInhibitions.length > 0 ? inhibitionControl.requestedInhibitions[0].icon || "" : ""
        text: {
            const inhibitions = inhibitionControl.requestedInhibitions;
            const inhibition = inhibitions[0];
            if (inhibitions.length > 1) {
                return i18ncp("Some Application and n others enforce presentation mode",
                              "%2 and %1 other application are enforcing presentation mode.",
                              "%2 and %1 other applications are enforcing presentation mode.",
                              inhibitions.length - 1, inhibition.prettyName) // plural only works on %1
            } else if (inhibitions.length === 1) {
                if (!inhibition.reason) {
                    return i18nc("Some Application enforce presentation mode",
                                 "%1 is enforcing presentation mode.", inhibition.prettyName)
                } else {
                    return i18nc("Some Application enforce presentation mode: Reason provided by the app",
                                 "%1 is enforcing presentation mode: %2", inhibition.prettyName, inhibition.reason)
                }
            } else {
                return "";
            }
        }
    }
}
