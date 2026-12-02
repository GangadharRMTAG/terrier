/**
 * @file      qml/Data/ActionData.qml
 * @brief     Accessor for action definitions (page URLs, names, icons) by action ID.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

import QtQuick
import Terrier

QtObject {
    /** @brief Action definitions by action ID (from the ActionDefinitions singleton). */
    property var actions: ActionDefinitions.actions

    /**
     * @brief Returns one field of an action definition.
     * @param actionID Action identifier, e.g. "BEAM".
     * @param field Field name ("name", "ligature" or "page").
     * @param defaultValue Value returned if the action or field is missing.
     * @return Field value or @p defaultValue.
     */
    function getValue(actionID, field, defaultValue) {
        if (actions[actionID] === undefined)
            return defaultValue

        if (actions[actionID][field] === undefined)
            return defaultValue

        return actions[actionID][field]
    }

    /**
     * @brief Changes one field of an existing action definition.
     * @param actionID Action identifier.
     * @param field Existing field name.
     * @param value New value.
     * @return @c true if the field existed and was changed.
     */
    function setValue(actionID, field, value) {
        return ActionDefinitions.setValue(actionID, field, value)
    }
}
