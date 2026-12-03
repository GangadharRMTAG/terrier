/**
 * @file      qml/Singletons/Styles.qml
 * @brief     Singleton centralising theme colors, fonts, sizes, icon glyphs, and scaling helpers.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

pragma Singleton
import QtQuick
import Terrier

Item {
    id: styles

    // =========================
    // BASIC SCALING (Simple)
    // =========================
    /** @brief Reserved flag for a reduced ("lite") UI variant. */
    readonly property bool isAppLite: false

    /**
     * @brief Design reference width that all size tokens and layout multipliers are based on.
     * @details The window starts at this size, so scaleWidth() is the identity at start-up.
     */
    readonly property int appWidth: 293
    /**
     * @brief Design reference height that all size tokens and layout multipliers are based on.
     * @details The window starts at this size, so scaleHeight() is the identity at start-up.
     */
    readonly property int appHeight: 471

    // =========================
    // FONT SIZES
    // =========================
    /** @brief Font sizes in pixels that do not scale with the window. */
    component FixedFontSizeTokens: QtObject {
        property int gradeSpec: 38
        property int largeHeader: 28
        property int passFailHeader: 22
        property int smallSubItem: 14
    }

    /**
     * @brief Font sizes in pixels.
     * @details The fixed values are design sizes; small, md, lg, xl and xs scale with the window height.
     */
    component FontSizeTokens: QtObject {
        property int radiationSize: 64
        property int title: 34
        property int header: 25
        property int section: 20
        property int pageSection: 18
        property int item: 16
        property int subItem: 14
        property int navButtonText: 16

        /** @brief Theme used to scale the window-relative sizes. */
        required property ThemeTokens theme

        property int small: theme.scaleHeight(14) // 14
        property int lg: theme.scaleHeight(18) //18
        property int xl: theme.scaleHeight(20) //20
        property int md: theme.scaleHeight(16) //16
        property int xs:  theme.scaleHeight(12)//12
    }


    // =========================
    // THEME COLORS
    // =========================
    /** @brief Theme colours, font families, light/dark switching and window scaling helpers. */
    component ThemeTokens: QtObject {
        /** @brief Colour tokens updated together with the theme by changeMode(). */
        required property ColorTokens colors
        /** @brief Figma design tokens; changeMode() switches their light/dark values too. */
        required property DesignTokens designTokens
        /** @brief Design reference width (appWidth). */
        required property int referenceWidth
        /** @brief Design reference height (appHeight). */
        required property int referenceHeight

        property color darkShade: "#18191B"
        property color shade: "#8EB1C7"


        property color pageBackground: "#F5F5F5"
        property color darkHighLight: "#113056"
        property color lightHighLight: "#8EB1C7"
        property string family
        property string familyCondensed
        property color cardBackground: "#FFFFFF"
        property color cardBackgroundColor: "#F7F9F9"
        property color burgerMenuBackgrond: "#FFFFFF"
        property color textColor: "#061D3E"
        property color secondaryTextColor: "#667895"
        property color inputBackground: "#FFFFFF"
        property color burgerMenuBackgrondColor: "#FFFFFF"
        property color tableBg: "#F7F9F9"
        property color tableHeader : "#F7F9F9"
        property color tableBorder: "#D5D9E0"
        property color tableTextColor: "#5C6475"
        property color tableHeaderActive : "#18191B"





        /**
         * @brief Switches all theme and colour tokens between light and dark mode.
         * @param darkMode @c true for the dark theme, @c false for the light theme.
         */
        function changeMode(darkMode: bool) {

            // Figma design tokens (bound to the mode, nothing else to update)
            designTokens.dark = darkMode

            // Theme
            pageBackground = darkMode ? "#0F1010" : "#F7F9F9"
            cardBackground = darkMode ? "#23252B" : "#FFFFFF"
            secondaryTextColor = darkMode ? "#D0D5DC" : "#667895"
            inputBackground = darkMode ? "#30343A" : "#FFFFFF"
            burgerMenuBackgrond = darkMode ? "#18191B" : "#FFFFFF"
            burgerMenuBackgrondColor = darkMode ? "#18191B" : "#FFFFFF"
            darkShade = darkMode ? "#F7F9F9"   : "#18191B"
            cardBackgroundColor = darkMode ? "#23252B" :"#F7F9F9"
            tableBg = darkMode ? "#23252B" : "#F7F9F9"
            tableHeader = darkMode ? "#3A3D45" : "#F7F9F9"
            tableBorder = darkMode ? "#F7F9F9" : "#D5D9E0"
            tableTextColor = darkMode ? "#F7F9F9" : "#5C6475"
            tableHeaderActive =darkMode ? "#FFFFFF" : "#18191B"



            // Colors
            colors.textDark = darkMode ? "#FFFFFF" : "#061D3E"
            colors.tableRowSeparator = darkMode ? "#454A50" : "#D7D7D7"
            colors.checkBoxBlack = darkMode ? "#FFFFFF" : "#333333"
            colors.tableHeaderBackground = darkMode ? "#30343A" : "#DCDDDE"
            colors.dropDownClose = darkMode ? "#30343A" : "#D8E3F0"
            colors.dropDownOpen = darkMode ? "#FFFFFF" : "#0C2340"
            colors.menuOpenBackground = darkMode ? "#0F1010" : "#FFFFFF"
            colors.slateGray = darkMode ? "#FFFFFF" : "#4A5568"
            colors.amber = darkMode ? "#FFFFFF" : "#FFFFFF"
            colors.mediumSeaGreen = darkMode ? "#FFFFFF" : "#3CB371"
            colors.checkBoxBlue = darkMode ? "#FFFFFF" : "#005CB9"
            colors.spinColor = darkMode ? "#FFFFFF" : "#7185a5"
            colors.radioRowColor = darkMode ? "#FFFFFF" : "#263b4d"
            colors.radioRow = darkMode ? "#FFFFFF" : "#0875c9"
            colors.textDim = darkMode ? "#FFFFFF" : "#A4ABB8"
            colors.dangerBackground = darkMode ? "#23252B"  : "#FFECE8"
            colors.lightModeRect = darkMode ? "#FFFFFF" : "#0875c9"
            colors.textColor = darkMode ? "#061D3E" : "#FFFFFF"
            colors.darkModeRect = darkMode ? "#0875c9" : "#FFFFFF"
            colors.textColorDarkMode = darkMode ? "#FFFFFF" : "#061D3E"
            colors.dividerGray = darkMode ? "#42474D" : "#E0E3E7"
            colors.comboBoxColor = darkMode ? "#2C3035" : "#005CB9"
            colors.powderBlue = darkMode ? "#30343A" : "#E8F0F6"
            colors.gunmetal = darkMode ? "#FFFFFF" :  "#2D3748"
            colors.richBlack =  darkMode ? "#FFFFFF" :  "#1A202C"
            colors.valGreen = darkMode ? "#FFFFFF" : "#008900"
            colors.pureBlackColor = darkMode ? "#FFFFFF" : "#000000"
            colors.darkCerulean = darkMode ? "#004890" : "#005CB9"
            colors.errorColor = darkMode ? "#FFFFFF" : "#D50000"
            colors.disabledGray =   darkMode ? "#454A50" : "#B0B6BD"
            colors.disabledBg =     darkMode ? "#26292E" : "#ECEEF0"
            colors.disabledText =   darkMode ? "#6E747D" : "#A0A6AD"
            colors.barvalue = darkMode ? "#FFFFFF" : "#18191B"
        }

        /** @brief Current window width, kept up to date by Main.qml. */
        property real liveWindowWidth: referenceWidth
        /** @brief Current window height, kept up to date by Main.qml. */
        property real liveWindowHeight: referenceHeight

        /**
         * @brief Scales a height designed for appHeight to the current window height.
         * @details Equivalent to <tt>mainWindow.height * (v / appHeight)</tt>, matching the
         * proportional-layout convention used throughout the app.
         * @param v Height in pixels at the reference resolution.
         * @return Height in pixels for the current window.
         */
        function scaleHeight(v: real): real {
            return v * (liveWindowHeight / referenceHeight)
        }

        /**
         * @brief Scales a width designed for appWidth to the current window width.
         * @details Equivalent to <tt>mainWindow.width * (v / appWidth)</tt>.
         * @param v Width in pixels at the reference resolution.
         * @return Width in pixels for the current window.
         */
        function scaleWidth(v: real): real {
            return v * (liveWindowWidth / referenceWidth)
        }
    }

    // =========================
    // COLORS
    // =========================
    /**
     * @brief Named colours used across the UI.
     * @details Many values are switched by ThemeTokens.changeMode() for the dark theme.
     */
    component ColorTokens: QtObject {

        // General
        property color lightBackground: "#F8FEFC"
        property color highlight: "#46A6D1"
        property color flatRect: "#113056"
        property color errorColor: "#D50000"
        property color valGreen: "#008900"

        // Text
        property color textDark: "#061D3E"
        property color textLight: "#F7F9F9"
        property color textDim: "#A4ABB8"
        property color radioDim: "#A4ABB8"
        property color pureBlack: "#18191B"
        property color pureBlackColor : "#000000"
        property color textColor: "#FFFFFF"
        property color textColorDarkMode: "#061D3E"

        // CheckBox
        property color checkBoxBlack: "#333333"
        property color checkBoxBlue: "#005CB9"
        property color loginBackground: "#005CB9"
        property color comboBoxColor: "#005CB9"

        // DropDown
        property color dropDownClose: "#D8E3F0"
        property color dropDownOpen: "#0C2340"

        // Table
        property color tableHeaderBackground: "#DCDDDE"
        property color tableRowSeparator: "#D7D7D7"

        // Status
        property color statusLightColorOK: "#00FF00"
        property color statusTextColor: "#303D5A"

        property color red: "red"
        property color yellow: "yellow"
        property color green: "green"
        property color darkCerulean: "#005CB9"
        property color lightBlue: "#ADD8E6"
        property color midnightBlue: "#001633"
        property color steelBlue: "#2E5C8A"
        property color cobaltBlue: "#002B5C"
        property color sapphireBlue: "#0A4CB3"
        property color denimBlue: "#14437F"
        property color prussianBlue: "#0E3262"
        property color aliceBlue: "#E8EEF2"
        property color transparent: "transparent"
        property color slateGray: "#4A5568"
        property color amber: "#E6A700"
        property color mediumSeaGreen: "#3CB371"
        property color gunmetal: "#2D3748"
        property color powderBlue: "#E8F0F6"
        property color coolGray: "#718096"
        property color ghostWhite: "#F7FAFC"
        property color gainsboro: "#E2E8F0"
        property color richBlack: "#1A202C"
        property color transparentWhite: "#22FFFFFF"
        property color ceruleanBlue: "#005AB6"
        property color oxfordBlue: "#001F44"
        property color dottedLine: "#66789580"


        property color warningOrange:  "#FE7637"
        property color triggerLockRed: "#D32F2F"
        property color successGreen:   "#2E7D32"
        property color borderGray:    "#D8DCE1"
        property color disabledGray:  "#B0B6BD"
        property color disabledBg:    "#ECEEF0"
        property color disabledText:  "#A0A6AD"
        property color dividerGray:   "#E0E3E7"
        property color dangerBackground : "#FFECE8"
        property color inputBorder : "#E0E0E0"
        property color dimGray: "#666666"

        property color menuOpenBackground:"#FFFFFF"
        property color maxColor: "#202b35"
        property color minColor: "#aaaaaa"
        property color spinColor : "#7185a5"
        property color radioRowColor: "#263b4d"
        property color radioRow: "#0875c9"
        property color lightModeRect: "#0875c9"
        property color darkModeRect: "#FFFFFF"
        property color white : "white"

        property color sectionBackground:"#eeeeee"

        //bar Color
        property color redbar: "#BF0000"
        property color orangebar: "#FF8624"
        property color greenbar: "#058B05"
        property color blackbar: "#0F1010"
        property color barvalue:"#18191B"
        property color greentext:"#007200"
        property color failRed: "#BF0000"
        property color passGreen: "#058B05"



    }



    // =========================
    // SIZES
    // =========================
    /** @brief Standard heights of common UI elements, in pixels. */
    component SizeTokens: QtObject {
        property int titleBarHeight: 74
        property int listItemHeight: 72
        property int sectionHeadingHeight: 58
        property int textInputHeight: 50
        property int accordionHeight: 50
        property int checkBoxHeight: 60
    }

    // =========================
    // MARGINS
    // =========================
    /** @brief Margins, height and spacing of list items, in pixels. */
    component ItemTokens: QtObject {
        property int topMargin: 20
        property int leftMargin: 20
        property int bottomMargin: 10
        property int height: 32
        property int spacing: 15
    }

    /** @brief Margins, height and spacing of nested list items, in pixels. */
    component SubItemTokens: QtObject {
        property int leftMargin: 20
        property int height: 32
        property int spacing: 10
    }

    /** @brief Text sizes used in drop-down lists, in pixels. */
    component DropDownTokens: QtObject {
        property int textSmall: 14
        property int textMedium: 16
        property int textLarge: 18
        property int textSize24: 24
    }

    // =========================
    // ICONS (Font Awesome glyphs)
    // =========================
    /** @brief Font Awesome glyphs (and plain characters) used as icons. */
    component IconTokens: QtObject {
        property string gear: ""
        property string bluetooth: ""
        property string notification: ""
        property string wifi: ""
        property string star: ""
        property string add: "+"
        property string play: ""
        property string crossmark: ""
        property string downarrow: ""
        property string uparrow:  ""
        property string target: ""
        property string chartline: ""
        property string hash: "#"
        property string gallery: ""
        property string reports: ""
        property string home: ""
        property string notes: ""
        property string spectrum: ""
        property string flatBtnIcon: ""
        property string rightArrow: ""
        property string radiation: ""
        property string up: "⌃"
        property string down: "⌄"
        property string menuDots: ""
        property string camera: ""
        property string lessthan:"‹"


    }

    /** @brief Icon glyphs for the user login types. */
    component LoginTypeTokens: QtObject {
        property string user: ""
        property string admi: ""
        property string fact: ""
    }

    /** @brief Font family names loaded by the singleton. */
    component FontTokens: QtObject {
        property string family
        property string awesome_6_pro_regular
    }

    // =========================
    // TOKEN INSTANCES
    // =========================
    /** @brief Non-scaling font sizes. */
    readonly property FixedFontSizeTokens fixedFontSize: FixedFontSizeTokens {}
    /** @brief Font sizes (some scale with the window height). */
    readonly property FontSizeTokens fontSize: FontSizeTokens {
        theme: styles.theme
    }
    /** @brief Theme colours, light/dark switching and scaling helpers. */
    readonly property ThemeTokens theme: ThemeTokens {
        referenceWidth: styles.appWidth
        referenceHeight: styles.appHeight
        family: notoSansFont.name
        familyCondensed: notoSansFont.name
        colors: styles.color
        designTokens: styles.tokens
    }
    /**
     * @brief Design tokens generated from the Terrier UI Figma file (qml/Tokens/DesignTokens.qml).
     * @details Preferred for new and migrated UI, e.g. @c Styles.tokens.contentBase or
     * @c Styles.tokens.spacingMd. Regenerate with script/generate_tokens.py; never edit by hand.
     */
    readonly property DesignTokens tokens: DesignTokens {}
    /** @brief Named colours. */
    readonly property ColorTokens color: ColorTokens {}
    /** @brief Standard element heights. */
    readonly property SizeTokens size: SizeTokens {}
    /** @brief List item metrics. */
    readonly property ItemTokens item: ItemTokens {}
    /** @brief Nested list item metrics. */
    readonly property SubItemTokens subItem: SubItemTokens {}
    /** @brief Drop-down text sizes. */
    readonly property DropDownTokens dropDown: DropDownTokens {}
    /** @brief Icon glyphs. */
    readonly property IconTokens icons: IconTokens {}
    /** @brief Login type glyphs. */
    readonly property LoginTypeTokens loginType: LoginTypeTokens {}
    /** @brief Loaded font families (Noto Sans, Font Awesome 6 Pro). */
    readonly property FontTokens font: FontTokens {
        family: notoSansFont.name
        awesome_6_pro_regular: awesome_6_pro_regular.name
    }

    FontLoader {
        id: notoSansFont
        source: "qrc:/NotoSans-Regular.ttf"
    }

    FontLoader {
        id: notoMonoFont
        source: "qrc:/NotoMono-Regular.ttf"
    }

    FontLoader {
        id: awesome_6_pro_regular
        source: "qrc:/Awesome_6_Pro_Regular.otf"
    }

}
