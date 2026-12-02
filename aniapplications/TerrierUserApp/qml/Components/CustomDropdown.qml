/**
 * @file      qml/Components/CustomDropdown.qml
 * @brief     Application-styled drop-down selector with a popup list.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Terrier

Item {
    id: root
    /** @brief Options shown in the list (array of strings). */
    property var    model:        []
    /** @brief Index of the selected option. */
    property int    currentIndex: 0
    /** @brief Text shown when nothing is selected. */
    property string placeholder:  "Select…"
    /** @brief Shows the open/close arrow. */
    property bool isArrow: isArrow
    /** @brief Shows the user icon before the selected text. */
    property bool showUser: true
    /**
     * @brief Emitted when the user picks an option.
     * @param index Index of the picked option.
     */
    signal activated(int index)
    /** @brief Text of the selected option, or the placeholder. */
    readonly property string currentText:(model && model.length > 0 && currentIndex >= 0) ? model[currentIndex] : placeholder

    Rectangle {
        id: headerRect
        anchors.fill: parent
        radius: 10
        color:Styles.color.menuOpenBackground

        border.color: Styles.color.inputBorder
        border.width: 1

        RowLayout {
            anchors {
                fill:         parent
                leftMargin:   14
                rightMargin:  12
            }
            spacing: 10

            AppText {
                text:  Styles.loginType.user
                color: Styles.color.dimGray
                visible: root.showUser
                font {
                    family:    Styles.font.awesome_6_pro_regular
                    pixelSize: Styles.fontSize.md
                }
            }

            AppText {
                id: headerLabel
                Layout.fillWidth:  true
                Layout.fillHeight: true
                text:              root.currentText
                color:             Styles.color.textDark
                font.pixelSize:    Styles.fontSize.md
                verticalAlignment: Text.AlignVCenter
                elide:             Text.ElideRight
            }

            AppText {
                id: chevron
                visible: root.isArrow
                text:  popup.visible ? Styles.icons.uparrow : Styles.icons.downarrow
                color: Styles.color.dimGray
                font {
                    family:    Styles.font.awesome_6_pro_regular
                    pixelSize: Styles.fontSize.md
                }
                Behavior on rotation { NumberAnimation { duration: 150 } }
            }
        }

        MouseArea {
            anchors.fill: parent
            onClicked:    popup.visible ? popup.close() : popup.open()
        }
    }

    Popup {
        id: popup
        parent:  root
        x:       0
        y:       headerRect.height + 4
        width:   headerRect.width
        height:  Math.min(contentCol.implicitHeight + 16, 320)
        padding:       0
        modal:         false
        closePolicy:   Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent
        clip:          true
        enter:  Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 120 } }
        exit:   Transition { NumberAnimation { property: "opacity"; from: 1; to: 0; duration: 100 } }
        background: Rectangle {
            radius:       10
            color:   Styles.theme.cardBackground
            border.color: Styles.color.inputBorder
            border.width: 1
            layer.enabled: true
            layer.effect: null
            Rectangle {
                anchors { fill: parent; margins: -1 }
                radius:  parent.radius + 1
                color:   Styles.color.transparent
                border.color: Qt.rgba(0, 0, 0, 0.12)
                border.width: 2
                z: -1
            }
        }
        ScrollView {
            anchors.fill:              parent
            contentWidth:              availableWidth
            ScrollBar.vertical.policy: ScrollBar.AsNeeded
            clip:                      true
            Column {
                id:    contentCol
                width: popup.width
                Repeater {
                    model: root.model
                    delegate: Rectangle {
                        id: itemRect

                        required property var modelData
                        required property int index

                        width:  contentCol.width
                        color: (index === root.currentIndex) ? Styles.color.darkCerulean : (itemMouse.containsMouse ? Styles.color.powderBlue : Styles.color.transparent)
                        height: headerRect.height
                        Rectangle {
                            visible:      itemRect.index > 0
                            anchors {
                                top:   parent.top
                                left:  parent.left
                                right: parent.right
                                leftMargin:  16
                                rightMargin: 16
                            }
                            height: 1
                            color:  (itemRect.index === root.currentIndex || itemRect.index - 1 === root.currentIndex) ? Styles.color.transparent : Styles.color.dividerGray
                        }

                        AppText {
                            anchors {
                                verticalCenter: parent.verticalCenter
                                left:           parent.left
                                leftMargin:     20
                            }
                            text:       itemRect.modelData
                            font.pixelSize: Styles.fixedFontSize.passFailHeader
                            color: (itemRect.index === root.currentIndex) ? Styles.color.textLight : Styles.color.textDark
                        }

                        MouseArea {
                            id:           itemMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: {
                                root.currentIndex = itemRect.index
                                root.activated(itemRect.index)
                                popup.close()
                            }
                        }
                    }
                }
            }
        }
    }
}
