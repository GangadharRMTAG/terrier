/**
 * @file      qml/Data/UiDummyData.qml
 * @brief     Static sample content for navigation, settings, and favorites UI.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

import QtQuick
import Terrier

QtObject {
    id: uiData

    /** @brief Sample battery level. */
    property real batteryPercentage: 95

    /** @brief Product name. */
    property string brandName: "Terrier"

    /** @brief Sample navigation menu sections; the Methods section lists the real method names. */
    property var navMenuData: [
        {
            title: "Testing",
            icon: Styles.icons.target,
            expanded: true,
            children: [
                { title: "Methods Display" },
                { title: "Multiple Test" },
                { title: "Test Times" },
                { title: "Notes" },
                { title: "Match Scale" }
            ]
        },
        {
            title: "Method",
            icon: Styles.icons.reports,   // or any icon you prefer
            expanded: false,
            children: AppInterface.methodListVm.methodNames.map(function(name) {
                return { title: name }
            })
        },
        {
            title: "Results",
            icon: Styles.icons.chartline,
            expanded: false,
            children: [
                { title: "Recent Results" },
                { title: "Export Results" },
                { title: "Delete Results" }
            ]
        },
        {
            title: "Elements",
            icon: Styles.icons.hash,
            expanded: false,
            children: [
                { title: "Element List" },
                { title: "Element Limits" }
            ]
        },
        {
            title: "Display",
            icon: Styles.icons.gallery,
            expanded: false,
            children: [
                { title: "Brightness" },
                { title: "Theme" },
                { title: "Language" }
            ]
        },
        {
            title: "Reports",
            icon: Styles.icons.reports,
            expanded: false,
            children: [
                { title: "PDF Report" },
                { title: "CSV Export" }
            ]
        }
    ]
    /** @brief Sample settings menu sections. */
    property var settingsMenuData: [
        {
            title: "Advance Settings",
            icon: "",
            expanded: true,
            children: [
                { title: "Calibrations" },
                { title: "Instrument Settings" },
                { title: "Software Version" },
                { title: "Date & Time" }
            ]
        },
        {
            title: "Device Status",
            icon: "",
            expanded: false,
            children: [
                { title: "Battery Status" },
                { title: "Temperature" },
                { title: "Detector Status" }
            ]
        },
        {
            title: "Connectivity",
            icon: "",
            expanded: false,
            children: [
                { title: "Wi-Fi" },
                { title: "Bluetooth" },
                { title: "USB" }
            ]
        }
    ]

    /** @brief Title of the favorites panel. */
    property string favoritesTitle: "Alloy 25kV1Al"
    /** @brief Sample favorite cards. */
    property var favoritesData: [
        { label: "316", isAdd: false },
        { label: "25kV1AI", isAdd: false },
        { label: "ABC123", isAdd: false },
        { label: "123ABC", isAdd: false },
        { label: "Add", isAdd: true }
    ]
}
