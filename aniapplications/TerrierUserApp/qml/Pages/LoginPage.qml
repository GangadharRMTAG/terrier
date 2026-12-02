/**
 * @file      qml/Pages/LoginPage.qml
 * @brief     Login page with user selection and PIN entry.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Terrier

Page {
    id: loginPage
    objectName: "LoginPage"

    /** @brief User names offered for login. */
    property var userList: AppInterface.settings.userList
    /** @brief Selected user (first user by default). */
    property string selectedUser: userList.length > 0 ? userList[0] : ""
    /** @c true while a login request is pending. */
    property bool busy: false
    /** @brief PIN entered in the four digit fields. */
    property string currentPassword: pin0.textValue + pin1.textValue + pin2.textValue + pin3.textValue

    background: Rectangle {
        color: Styles.theme.pageBackground
    }

    Component.onCompleted: {
        goPin("none", pin0, "pin0")
    }

    /** @brief Clears the four PIN digit fields. */
    function clearPasswordFields() {
        pin0.textValue = ""
        pin1.textValue = ""
        pin2.textValue = ""
        pin3.textValue = ""
    }

    /**
     * @brief Moves keyboard focus to another PIN digit field.
     * @param prevLabel Unused.
     * @param toField Field to focus.
     * @param nextLabel Unused.
     */
    function goPin(prevLabel, toField, nextLabel) {
        toField.textField.forceActiveFocus()
    }

    ColumnLayout {
        id: contentColumn
        anchors.horizontalCenter: parent.horizontalCenter
        width: parent.width * 0.9
        spacing: Styles.theme.scaleHeight(12)

        // --- Title -------------------------------------------------
        AppText {
            id: titleText
            Layout.alignment: Qt.AlignHCenter
            text: qsTr("Login")
            color: Styles.color.textDark
            font { bold: true; pixelSize: Styles.fontSize.xl }
        }

        // --- User picker --------------------------------------------
        CustomDropdown {
            id: userCombo
            Layout.preferredWidth: Styles.theme.scaleWidth(197)
            Layout.preferredHeight: Styles.theme.scaleHeight(40)
            Layout.alignment: Qt.AlignHCenter
            model: loginPage.userList
            isArrow: false
            currentIndex: Math.max(0, loginPage.userList.indexOf(loginPage.selectedUser))
            onActivated: (index) => {
                loginPage.selectedUser = loginPage.userList[index]
                loginPage.clearPasswordFields()
                loginPage.goPin("combo", pin0, "pin0")
            }
        }

        // --- Helper text ---------------------------------------------
        AppText {
            Layout.fillWidth: true
            text: qsTr("Login if you are a certificated user.")
            color: Styles.color.textDark
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            font { pixelSize: Styles.fontSize.small }
        }

        // --- 4-digit PIN entry -----------------------------------------
        Row {
            Layout.alignment: Qt.AlignHCenter
            spacing: Styles.theme.scaleHeight(8)

            TextInputField {
                id: pin0
                textWidth: Styles.theme.scaleWidth(40)
                textHeight: Styles.theme.scaleHeight(40)
                isPassword: TextInput.Password
                maximumLength: 1
                inputMethodHints: Qt.ImhDigitsOnly
                horizontalAlignment: TextInput.AlignHCenter
                bgRect.border.color: Styles.color.loginBackground
                bgRect.border.width: 2
                bgRect.radius: 10
                enabled: !loginPage.busy

                onTextValueChanged: if (textValue !== "") loginPage.goPin("pin0", pin1, "pin1")
                onClicked: { pin1.textValue = ""; pin2.textValue = ""; pin3.textValue = "" }
                KeyNavigation.right: pin1
            }
            TextInputField {
                id: pin1
                textWidth: Styles.theme.scaleWidth(40)
                textHeight: Styles.theme.scaleHeight(40)
                isPassword: TextInput.Password
                maximumLength: 1
                inputMethodHints: Qt.ImhDigitsOnly
                horizontalAlignment: TextInput.AlignHCenter
                bgRect.border.color: Styles.color.loginBackground
                bgRect.border.width: 2
                bgRect.radius: 10
                enabled: !loginPage.busy

                onActiveFocusChanged: if (activeFocus && pin0.textValue === "") loginPage.goPin("pin1", pin0, "pin0")
                onBackspacePressed: { textValue = ""; loginPage.goPin("pin1", pin0, "pin0") }
                onClicked: { textValue = ""; pin2.textValue = ""; pin3.textValue = "" }
                onTextValueChanged: if (textValue !== "") loginPage.goPin("pin1", pin2, "pin2")
                KeyNavigation.left: pin0
                KeyNavigation.right: pin2
            }
            TextInputField {
                id: pin2
                textWidth: Styles.theme.scaleWidth(40)
                textHeight: Styles.theme.scaleHeight(40)
                isPassword: TextInput.Password
                maximumLength: 1
                inputMethodHints: Qt.ImhDigitsOnly
                horizontalAlignment: TextInput.AlignHCenter
                bgRect.border.color: Styles.color.loginBackground
                bgRect.border.width: 2
                bgRect.radius: 10
                enabled: !loginPage.busy

                onActiveFocusChanged: if (activeFocus && pin1.textValue === "") loginPage.goPin("pin2", pin1, "pin1")
                onBackspacePressed: { textValue = ""; loginPage.goPin("pin2", pin1, "pin1") }
                onClicked: { textValue = ""; pin3.textValue = "" }
                onTextValueChanged: if (textValue !== "") loginPage.goPin("pin2", pin3, "pin3")
                KeyNavigation.left: pin1
                KeyNavigation.right: pin3
            }
            TextInputField {
                id: pin3
                textWidth: Styles.theme.scaleWidth(40)
                textHeight: Styles.theme.scaleHeight(40)
                isPassword: TextInput.Password
                maximumLength: 1
                inputMethodHints: Qt.ImhDigitsOnly
                horizontalAlignment: TextInput.AlignHCenter
                bgRect.border.color: Styles.color.loginBackground
                bgRect.border.width: 2
                bgRect.radius: 10
                enabled: !loginPage.busy

                onActiveFocusChanged: if (activeFocus && pin2.textValue === "") loginPage.goPin("pin3", pin2, "pin2")
                onBackspacePressed: { textValue = ""; loginPage.goPin("pin3", pin2, "pin2") }
                onClicked: { textValue = "" }
                KeyNavigation.left: pin2
            }
        }

        ParallelAnimation {
            id: wrong_PWD
            SequentialAnimation {
                RotationAnimator { target: pin0; to: 20;  direction: RotationAnimator.Clockwise;        duration: 50 }
                RotationAnimator { target: pin0; to: 340; direction: RotationAnimator.Counterclockwise; duration: 50 }
                RotationAnimator { target: pin0; to: 20;  direction: RotationAnimator.Clockwise;        duration: 50 }
                RotationAnimator { target: pin0; to: 0;   direction: RotationAnimator.Counterclockwise; duration: 50 }
            }
            SequentialAnimation {
                RotationAnimator { target: pin1; to: 20;  direction: RotationAnimator.Clockwise;        duration: 50 }
                RotationAnimator { target: pin1; to: 340; direction: RotationAnimator.Counterclockwise; duration: 50 }
                RotationAnimator { target: pin1; to: 20;  direction: RotationAnimator.Clockwise;        duration: 50 }
                RotationAnimator { target: pin1; to: 0;   direction: RotationAnimator.Counterclockwise; duration: 50 }
            }
            SequentialAnimation {
                RotationAnimator { target: pin2; to: 20;  direction: RotationAnimator.Clockwise;        duration: 50 }
                RotationAnimator { target: pin2; to: 340; direction: RotationAnimator.Counterclockwise; duration: 50 }
                RotationAnimator { target: pin2; to: 20;  direction: RotationAnimator.Clockwise;        duration: 50 }
                RotationAnimator { target: pin2; to: 0;   direction: RotationAnimator.Counterclockwise; duration: 50 }
            }
            SequentialAnimation {
                RotationAnimator { target: pin3; to: 20;  direction: RotationAnimator.Clockwise;        duration: 50 }
                RotationAnimator { target: pin3; to: 340; direction: RotationAnimator.Counterclockwise; duration: 50 }
                RotationAnimator { target: pin3; to: 20;  direction: RotationAnimator.Clockwise;        duration: 50 }
                RotationAnimator { target: pin3; to: 0;   direction: RotationAnimator.Counterclockwise; duration: 50 }
            }
        }

        Item {
            Layout.preferredHeight: Styles.theme.scaleHeight(5)
            Layout.fillWidth: true
        }

        Rectangle {
            id: pushShutdown
            objectName: "LoginPage.Login"

            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: Styles.theme.scaleWidth(147)
            Layout.preferredHeight: Styles.theme.scaleHeight(40)

            radius: 14
            color: Styles.color.darkCerulean

            AppText {
                anchors.centerIn: parent
                text: qsTr("Login")
                font {family: Styles.font.family; bold: true; pixelSize: Styles.fontSize.md}
                color: Styles.color.textLight
            }

            MouseArea {
                anchors.fill: parent
                onClicked: {
                    let selectedUser = userCombo.currentText
                    if (selectedUser !== "") {
                        AppInterface.analysis.login(selectedUser, loginPage.currentPassword)
                    }
                }
            }
        }


        Item {
            Layout.preferredHeight: Styles.theme.scaleHeight(5)
            Layout.fillWidth: true
        }

        // --- Caution radiation card ------------------------------------
        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: Styles.theme.scaleWidth(245)
            Layout.preferredHeight: Styles.theme.scaleHeight(150)
            radius: 16
            color: Styles.color.dangerBackground

            ColumnLayout {
                id: cautionColumn
                anchors.fill: parent
                anchors.margins: 20
                spacing: Styles.theme.scaleHeight(5)

                AppText {
                    Layout.alignment: Qt.AlignHCenter
                    text: Styles.icons.radiation
                    color: Styles.color.warningOrange
                    font { family: Styles.font.awesome_6_pro_regular; pixelSize: mainWindow.height * 0.1083 }
                }

                AppText {
                    Layout.alignment: Qt.AlignHCenter
                    text: qsTr("CAUTION RADIATION")
                    color: Styles.color.warningOrange
                    font { bold: true; pixelSize: Styles.fontSize.md }
                }

                AppText {
                    Layout.fillWidth: true
                    text: qsTr("This equipment produces ionizing radiation when energized!")
                    color: Styles.theme.darkShade
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    font { pixelSize: Styles.fontSize.xs; bold: true }
                }
            }
        }
    }

    Connections {
        target: AppInterface.analysis

        function onInvalidPassword() {
            console.log("Invalid password received")
            wrong_PWD.start()
            pin0.textValue = ""
            pin1.textValue = ""
            pin2.textValue = ""
            pin3.textValue = ""
            loginPage.goPin("invalid", pin0, "pin0")
        }

        function onLoginSuccessful(){
            mainWindow.isBusyIndicator = true
            mainWindow.pageManager.pushAction("RSHY")
        }
    }
}
