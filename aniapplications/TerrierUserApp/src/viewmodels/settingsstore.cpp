/**
 * @file      src/viewmodels/settingsstore.cpp
 * @brief     Implementation of SettingsStore.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

#include "include/viewmodels/settingsstore.h"

#include <QJsonArray>

/**
 * @brief Creates an empty store.
 */
SettingsStore::SettingsStore(QObject *parent)
    : QObject(parent)
{
}

/**
 * @brief Splits a dot-separated path into its components.
 */
QStringList SettingsStore::parts(const QString &path)
{
    return path.split(QLatin1Char('.'), Qt::SkipEmptyParts);
}

/**
 * @brief Wraps incoming settings in their group object where the middleware omits it.
 */
QJsonObject SettingsStore::normalize(const QString &key, const QJsonObject &params)
{
    if (params.isEmpty())
        return params;

    if (key == QLatin1String(KeyMultipleTests)
        && !params.contains(QStringLiteral("multipleTests"))) {
        return QJsonObject{{QStringLiteral("multipleTests"), params}};
    }

    return params;
}

/**
 * @brief Replaces the settings object stored under
 */
void SettingsStore::apply(const QString &key, const QJsonObject &params)
{
    m_data.insert(key, params);
    emit settingsChanged(key);
}

/**
 * @brief Returns the settings object stored under
 */
QJsonObject SettingsStore::json(const QString &key) const
{
    return m_data.value(key);
}

/**
 * @brief Returns the beam configuration settings.
 */
QVariantMap SettingsStore::beamConfiguration() const
{
    return m_beamConfiguration;
}

/**
 * @brief Sets the beam configuration settings.
 */
void SettingsStore::setBeamConfiguration(const QVariantMap &settings)
{
    if (m_beamConfiguration == settings)
        return;
    m_beamConfiguration = settings;
    emit beamConfigurationChanged();
}

/**
 * @brief Reads a scalar value at a dot-separated path.
 */
QVariant SettingsStore::get(const QString &key, const QString &path) const
{
    const QJsonValue v = readPath(m_data.value(key), parts(path));
    if (v.isUndefined() || v.isNull() || v.isObject() || v.isArray())
        return {};
    return v.toVariant();
}

/**
 * @brief Writes a value at a dot-separated path, creating intermediate objects/arrays.
 */
void SettingsStore::set(const QString &key, const QString &path, const QVariant &value)
{
    const QStringList p = parts(path);
    if (p.isEmpty())
        return;

    QJsonValue root = m_data.value(key);
    writePath(root, p, QJsonValue::fromVariant(value));
    m_data.insert(key, root.toObject());
}

/**
 * @brief Returns the size of the array at
 */
int SettingsStore::count(const QString &key, const QString &arrayPath) const
{
    const QJsonValue v = arrayPath.isEmpty()
                             ? QJsonValue(m_data.value(key))
                             : readPath(m_data.value(key), parts(arrayPath));
    return v.isArray() ? v.toArray().size() : 0;
}

/**
 * @brief Checks whether a value exists.
 */
bool SettingsStore::has(const QString &key, const QString &path) const
{
    if (path.isEmpty())
        return m_data.contains(key) && !m_data.value(key).isEmpty();

    const QJsonValue v = readPath(m_data.value(key), parts(path));
    return !v.isUndefined() && !v.isNull();
}

/**
 * @brief Removes the settings group stored under
 */
void SettingsStore::clear(const QString &key)
{
    if (!m_data.remove(key))
        return;
    emit settingsChanged(key);
}

/**
 * @brief Removes all settings groups and the beam configuration.
 */
void SettingsStore::clearAll()
{
    const bool beamChanged = !m_beamConfiguration.isEmpty();
    if (m_data.isEmpty() && m_beamConfiguration.isEmpty())
        return;

    m_data.clear();
    m_beamConfiguration.clear();
    emit settingsChanged(QString());
    if (beamChanged)
        emit beamConfigurationChanged();
}

/**
 * @brief Walks
 */
QJsonValue SettingsStore::readPath(QJsonValue node, const QStringList &parts)
{
    for (const QString &part : parts) {
        bool ok = false;
        const int index = part.toInt(&ok);
        if (ok && node.isArray()) {
            const QJsonArray arr = node.toArray();
            if (index < 0 || index >= arr.size())
                return QJsonValue(QJsonValue::Undefined);
            node = arr.at(index);
        } else if (node.isObject()) {
            const QJsonObject obj = node.toObject();
            if (!obj.contains(part))
                return QJsonValue(QJsonValue::Undefined);
            node = obj.value(part);
        } else {
            return QJsonValue(QJsonValue::Undefined);
        }
    }
    return node;
}

/**
 * @brief Writes
 */
void SettingsStore::writePath(QJsonValue &node, const QStringList &parts, const QJsonValue &value)
{
    if (parts.isEmpty()) {
        node = value;
        return;
    }

    const QString head = parts.first();
    const QStringList rest = parts.mid(1);
    bool asIndex = false;
    const int index = head.toInt(&asIndex);

    if (asIndex) {
        QJsonArray arr = node.toArray();
        while (arr.size() <= index)
            arr.append(QJsonObject());
        if (rest.isEmpty()) {
            arr.replace(index, value);
        } else {
            QJsonValue child = arr.at(index);
            writePath(child, rest, value);
            arr.replace(index, child);
        }
        node = arr;
        return;
    }

    QJsonObject obj = node.toObject();
    if (rest.isEmpty()) {
        obj.insert(head, value);
        node = obj;
        return;
    }

    bool nextIndex = false;
    rest.first().toInt(&nextIndex);
    QJsonValue child = obj.contains(head)
                           ? obj.value(head)
                           : (nextIndex ? QJsonValue(QJsonArray()) : QJsonValue(QJsonObject()));
    writePath(child, rest, value);
    obj.insert(head, child);
    node = obj;
}

/**
 * @brief Returns the notes settings.
 */
QVariantMap SettingsStore::notesSettings() const
{
    return m_notesSettings;
}

/**
 * @brief Sets the notes settings.
 */
void SettingsStore::setNotesSettings(const QVariantMap &settings)
{
    if (m_notesSettings == settings)
        return;

    m_notesSettings = settings;

    emit notesSettingsChanged();
}

/**
 * @brief Returns the names of the available notes templates.
 */
QStringList SettingsStore::notesTemplateList() const
{
    return m_notesTemplateList;
}

/**
 * @brief Returns the content of a notes template.
 */
QVariant SettingsStore::activeNotesTemplate(const QString &templateName) const
{
    return m_notesTemplates.value(templateName);
}

/**
 * @brief Sets the names of the available notes templates.
 */
void SettingsStore::setNotesTemplateList(const QStringList &list)
{
    if (m_notesTemplateList != list) {
        m_notesTemplateList = list;
        if (list.isEmpty())
            m_notesTemplates.clear();
    }

    emit notesTemplateListChanged();
}

/**
 * @brief Stores the content of a notes template.
 */
void SettingsStore::setNotesTemplate(const QString &templateName, const QVariant &templateData)
{
    if (templateName.isEmpty())
        return;

    m_notesTemplates.insert(templateName, templateData);
    emit notesTemplateChanged();
}

/**
 * @brief Returns the method display settings.
 */
QVariantMap SettingsStore::methodDisplay() const
{
    return m_methodDisplay;
}

/**
 * @brief Sets the method display settings.
 */
void SettingsStore::setMethodDisplay(const QVariantMap &newMethodDisplay)
{
    if (m_methodDisplay == newMethodDisplay)
        return;
    m_methodDisplay = newMethodDisplay;
    emit methodDisplayChanged();
}
