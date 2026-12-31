/*
    SPDX-FileCopyrightText: 2019 Roman Gilg <subdiff@gmail.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.kde.kitemmodels

import org.kde.kcmutils as KCM

ColumnLayout {
    id: root

    property KSortFilterProxyModel enabledOutputs
    property int selectedOutput

    signal reorder()

    Kirigami.FormAlignmentGroup {
        id: alignmentGroup
    }

    StackLayout {
        id: panelView
        currentIndex: root.selectedOutput

        Layout.fillWidth: true

        Repeater {
            id: panelsRepeater
            model: kcm.outputModel
            OutputPanel {
                id: outputPanel
                Kirigami.FormAlignmentGroup.group: alignmentGroup
                enabledOutputs: root.enabledOutputs
                onReorder: root.reorder()

                // StackLayout has no currentItem property and going via children[currentIndex]
                // is problematic because the Repater is also a child (BUG 527131).
                Binding {
                    target: panelView
                    property: "Layout.preferredHeight"
                    value: outputPanel.implicitHeight
                    when: outputPanel.StackLayout.isCurrentItem
                }
            }

            // "Since 6.5, inserting/removing a new Item at an index less than or equal to the current
            // index will increment/decrement the current index, but keep the current Item."
            // This causes BUG: 490586 and the following works around it:
            onItemAdded: panelView.currentIndex = Qt.binding(() => root.selectedOutput)
            onItemRemoved: panelView.currentIndex = Qt.binding(() => root.selectedOutput)
        }
    }

    Kirigami.Form {
        id: globalSettingsForm
        Kirigami.FormAlignmentGroup.group: alignmentGroup
        Layout.fillWidth: true
        visible: panelsRepeater.count > 0

        Kirigami.FormGroup {
            id: globalSettingsGroup
            title: i18nc("@title:group device-independent setting, currently only tearing", "Global settings")

            Kirigami.FormEntry {
                title: i18nc("@label", "Screen tearing:")
                contentItem: QQC2.CheckBox {
                    // Set the same limit as the device ComboBox
                    Layout.maximumWidth: Math.min(Math.ceil(implicitWidth), Kirigami.Units.gridUnit * 14)
                    text: i18nc("@option:check The thing being allowed in fullscreen windows is screen tearing", "Allow in fullscreen windows")
                    checked: kcm.tearingAllowed
                    onToggled: kcm.tearingAllowed = checked
                }
                trailingItems: Kirigami.ContextualHelpButton {
                    toolTipText: i18nc("@info:tooltip", "Screen tearing reduces latency with most displays. Note that not all graphics drivers support this setting.")
                }
            }

            Item {}
        }
    }
}
