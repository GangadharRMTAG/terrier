/**
 * @file      qml/Components/FavoritesPanel.qml
 * @brief     Dismissible panel of selectable favorite items.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

pragma ComponentBehavior: Bound
import QtQuick
import Terrier

Item {
    id: root

    /** @brief Title shown at the top of the panel. */
    property string favoritesTitle: "Alloy 25kV1Al"
    /** @brief Favorite cards: array of {label, isAdd}. */
    property var favoritesData: []

    /** @brief Emitted when the panel is dismissed. */
    signal closed()
    /**
     * @brief Emitted when a favorite card is clicked.
     * @param label Card label.
     * @param isAdd @c true for the "add favorite" card.
     */
    signal cardClicked(string label, bool isAdd)

    Rectangle {
        anchors.fill: parent
        color: Styles.theme.burgerMenuBackgrond
    }

    Column {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 12

        Item {
            width: parent.width
            height: 36

            AppText {
                anchors {
                    left: parent.left
                    verticalCenter: parent.verticalCenter
                }
                text: root.favoritesTitle
                color: Styles.color.richBlack
                font.pixelSize: Styles.fontSize.section
                font.bold: true
            }

            AppText {
                anchors {
                    right: parent.right
                    verticalCenter: parent.verticalCenter
                }
                text: Styles.icons.crossmark
                color: Styles.color.slateGray
                font.pixelSize: Styles.fontSize.pageSection
                font.family: Styles.font.awesome_6_pro_regular

                MouseArea {
                    anchors.fill: parent
                    anchors.margins: -8
                    onClicked: root.closed()
                }
            }
        }

        Flickable {
            width: parent.width
            height: parent.height - 48
            contentHeight: grid.implicitHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            Grid {
                id: grid
                width: parent.width
                columns: 3
                spacing: 12
                /** @brief Edge length of one square card. */
                property real cellSize: (width - spacing * (columns - 1)) / columns

                Repeater {
                    model: root.favoritesData

                    Rectangle {
                        id: favoriteCard
                        required property var modelData

                        width: grid.cellSize
                        height: grid.cellSize
                        radius: 10
                        color: Styles.color.dividerGray
                        border.color: Styles.color.gainsboro
                        border.width: 1

                        Column {
                            anchors.centerIn: parent
                            spacing: 10

                            AppText {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: favoriteCard.modelData.isAdd ? Styles.icons.add : Styles.icons.play
                                color: Styles.color.slateGray
                                font.pixelSize: favoriteCard.modelData.isAdd ? Styles.fontSize.title : Styles.fixedFontSize.largeHeader
                                font.family: Styles.font.awesome_6_pro_regular
                            }

                            AppText {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: favoriteCard.modelData.label
                                color: Styles.color.gunmetal
                                font.pixelSize: Styles.fontSize.subItem
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            onClicked: root.cardClicked(favoriteCard.modelData.label, !!modelData.isAdd)
                        }
                    }
                }
            }
        }
    }
}
