/**
 * @file      qml/Pages/ElementOrderPage.qml
 * @brief     Settings page to reorder elements and mark them measurable via drag and drop.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

pragma ComponentBehavior: Bound
import QtQuick
import Terrier
import "../Data/ElementData.js" as ElementData

SettingsPage {

    id: elementOrderPage
    title: qsTr("Element Order")
    objectName: "ElementOrderPage"

    /** @brief Skips the first 12 entries of the default element list when @c true. */
    property bool nominalChemistry: false
    /**
     * @brief Sets the measurable flag of every element row.
     * @param checkValue "Yes" or "No".
     */
    signal checkElements(var checkValue)

    pageData: AppInterface.settings.elementOrder

    ListModel {
        id: elementModel
    }

    currentPageData: {
        "customOrder": [],
        "excludeList": []
    }

    Connections {
        target: AppInterface.settings
        function onElementOrderChanged()
        {
            elementOrderPage.loadElementOrder()
        }
    }


    Column {
        anchors.fill: parent

        Header {
            id: header
            width: parent.width
            title: qsTr("Element Order")
            titleIcon: Styles.icons.target
            backgroundColor: Styles.color.white
            textColor: Styles.color.pureBlack
            onBackClicked: {
                elementOrderPage.saveChanges()
                AppShell.pageManager.popAction()
            }
            onCloseClicked: {
                elementOrderPage.saveChanges()
                AppShell.pageManager.popAction()
            }
        }

        ListView {
            id:listView

            /** @brief Current row index of the element being dragged, or -1. */
            property int dragFromIndex: -1
            width: parent.width
            height:parent.height -Styles.theme.scaleHeight(44)
            clip:true
            spacing:1
            model: elementModel
            delegate: MouseArea {
                id: mouseArea

                required property var model
                required property int index

                width: listView.width
                height: Styles.theme.scaleHeight(44)
                /** @brief Row index carried by the drag source. */
                property int mouseIndex: index

                drag.target: rect
                drag.axis: Drag.YAxis
                onPressed: listView.dragFromIndex = mouseArea.mouseIndex
                onCanceled: {
                    drag.target = undefined
                }
                onReleased: {
                    drag.target = undefined
                }
                Rectangle {
                    id: rect

                    anchors {
                        horizontalCenter: parent.horizontalCenter
                        verticalCenter: parent.verticalCenter
                    }

                    width: mouseArea.width - 5
                    height: mouseArea.height - 1

                    color: Styles.color.darkCerulean
                    border.width: 1
                    border.color: Styles.color.textLight

                    Rectangle {
                        id: chkBtn

                        width: Styles.theme.scaleWidth(20)
                        height: Styles.theme.scaleHeight(20)

                        anchors {
                            left: parent.left
                            leftMargin: Styles.theme.scaleWidth(10)
                            verticalCenter: parent.verticalCenter
                        }

                        radius: 2
                        color: Styles.color.white
                        border.width: 1
                        border.color: Styles.color.pureBlack
                        z: 10
                        Text {
                            anchors.centerIn: parent
                            text: "✓"
                            visible: mouseArea.model.measurable === "Yes"
                            color: Styles.color.darkCerulean
                            font.pixelSize:Styles.theme.scaleHeight(16)
                            font.bold: true
                        }

                        MouseArea {
                            anchors.fill: parent
                            onClicked: {
                                    if(elementModel.get(mouseArea.index).measurable === "Yes")
                                    {
                                        elementModel.setProperty(mouseArea.index,"measurable","No")
                                    }
                                    else
                                    {
                                        elementModel.setProperty(mouseArea.index,"measurable","Yes" )
                                }
                            }

                            Component.onCompleted: {
                                   elementOrderPage.checkElements.connect(selectElements)
                               }


                               /**
                                * @brief Sets this row's measurable flag (connected to checkElements).
                                * @param value "Yes" or "No".
                                */
                               function selectElements(value)
                               {
                                   elementModel.setProperty(mouseArea.index,"measurable",value)
                               }
                        }
                    }
                    AppText {
                        id: elementName

                        anchors {
                            left: chkBtn.right
                            leftMargin: Styles.theme.scaleWidth(10)
                            verticalCenter: parent.verticalCenter
                        }
                        text: mouseArea.model.symbol
                        color: Styles.color.textLight
                        font.pixelSize:Styles.theme.scaleHeight(16)
                    }
                    AppText {
                        id: dragHandle
                        width: Styles.theme.scaleWidth(50)
                        height: parent.height
                        anchors {
                            right: parent.right
                            rightMargin: Styles.theme.scaleWidth(5)
                        }
                        text: "≡"
                        color: Styles.color.textLight
                        font.pixelSize:Styles.theme.scaleHeight(24)
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }

                    Drag.active: mouseArea.drag.active
                    Drag.source: mouseArea
                    Drag.hotSpot.x:mouseArea.width / 2
                    Drag.hotSpot.y:mouseArea.height / 2

                    states: [
                        State {
                            when: rect.Drag.active

                            ParentChange {
                                target: rect
                                parent: listView
                            }

                            AnchorChanges {
                                target: rect
                                anchors.verticalCenter: undefined
                            }
                        }
                    ]
                }

                DropArea{
                    anchors.fill: mouseArea

                    onEntered: function(drag) {
                        listView.positionViewAtIndex( mouseArea.mouseIndex,ListView.Contain )

                        const to = mouseArea.mouseIndex
                        if (listView.dragFromIndex >= 0 && listView.dragFromIndex !== to) {
                            elementModel.move(listView.dragFromIndex, to, 1)
                            listView.dragFromIndex = to
                            listView.currentIndex = to
                        }
                    }
                }
            }

        }

    }

    /** @brief Loads the element order from the settings. */
    function loadElementOrder()
    {
        let data = AppInterface.settings.elementOrder
        updateElementOrder(data)
    }

    /**
     * @brief Fills the list from the device order, or from ElementData.js if none is set.
     * @param data Element order map with "customOrder" and "excludeList".
     */
    function updateElementOrder(data)
    {
        elementModel.clear()

        let elements = data ? (data.customOrder || []) : []
        let exclude = data ? (data.excludeList || []) : []

        if(elements.length > 0)
        {

            for(let j = 0; j < elements.length; j++)
            {
                elementModel.append({
                    "symbol": elements[j],
                    "measurable":exclude.indexOf(elements[j]) === -1? "Yes": "No"
                })
            }

            return
        }


        for(let i = nominalChemistry ? 12 : 0; i < 93; i++)
        {
            let element = ElementData.elements[i]

            elementModel.append({
                "symbol": element.symbol,
                "measurable":ElementData.elements[i].measurable
            })
        }
    }


    /**
     * @brief Returns the element symbols in their current order.
     * @return Array of element symbols.
     */
    function getCustomOrder()
    {
        let order=[]
        for(let i=0;i<elementModel.count;i++)
        {
            order.push(elementModel.get(i).symbol)
        }
        return order
    }

    /**
     * @brief Returns the symbols of elements marked as not measurable.
     * @return Array of element symbols.
     */
    function getExcludeList()
    {
        let list=[]
        for(let i=0;i<elementModel.count;i++)
        {
            let item =elementModel.get(i)
            if(item.measurable === "No")
            {
                list.push(item.symbol)
            }

        }
        return list
    }


    /** @brief Sends the edited element order and exclude list to the middleware. */
    function doSave()
    {
        let customOrderList = getCustomOrder()
        let excludeList = getExcludeList()
        currentPageData.customOrder = customOrderList
        currentPageData.excludeList = excludeList

        let data =
                {
            "customOrder":getCustomOrder(),
            "excludeList":getExcludeList()
        }
        AppInterface.settings.elementOrder=data
        AppInterface.analysis.setElementOrder(data)

    }


    Component.onCompleted:
    {
        loadElementOrder()
    }
}
