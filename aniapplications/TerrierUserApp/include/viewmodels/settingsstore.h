/**
 * @file      include/viewmodels/settingsstore.h
 * @brief     Declares the SettingsStore key/value settings container.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

#ifndef SETTINGSSTORE_H
#define SETTINGSSTORE_H

#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QVariant>
#include <QVariantMap>

/**
 * @class SettingsStore
 * @brief Generic key/path based store for middleware settings objects.
 * @details Each settings group is stored as a JSON object under a key and can be
 * read or written with dot-separated paths (array indices allowed, e.g.
 * "beams.0.min").
 * @note Not currently built into the application target; SettingsManager is used instead.
 */
class SettingsStore : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QVariantMap beamConfiguration READ beamConfiguration WRITE setBeamConfiguration NOTIFY beamConfigurationChanged)
    Q_PROPERTY(QVariantMap notesSettings READ notesSettings WRITE setNotesSettings NOTIFY notesSettingsChanged)
    Q_PROPERTY(QStringList notesTemplateList READ notesTemplateList WRITE setNotesTemplateList NOTIFY notesTemplateListChanged)
    Q_PROPERTY(QVariantMap methodDisplay READ methodDisplay WRITE setMethodDisplay NOTIFY methodDisplayChanged)

public:
    /**
     * @brief Store key of the multiple-tests settings group.
     */
    static constexpr const char *KeyMultipleTests = "multipleTests";
    /**
     * @brief Store key of the method-display settings group.
     */
    static constexpr const char *KeyMethodDisplay = "methodDisplay";

    /**
     * @brief Creates an empty store.
     * @param parent Optional QObject parent.
     */
    explicit SettingsStore(QObject *parent = nullptr);

    /**
     * @brief Replaces the settings object stored under @p key.
     * @param key Settings group key.
     * @param params New settings object.
     */
    void apply(const QString &key, const QJsonObject &params);
    /**
     * @brief Returns the settings object stored under @p key.
     * @param key Settings group key.
     * @return Stored object, or an empty object.
     */
    QJsonObject json(const QString &key) const;

    /**
     * @brief Returns the beam configuration settings.
     * @return Beam configuration map.
     */
    QVariantMap beamConfiguration() const;
    /**
     * @brief Sets the beam configuration settings.
     * @param settings New beam configuration map.
     */
    void setBeamConfiguration(const QVariantMap &settings);

    /**
     * @brief Reads a scalar value at a dot-separated path.
     * @param key Settings group key.
     * @param path Dot-separated path, e.g. "beams.0.min".
     * @return The scalar value, or an invalid QVariant if missing or not a scalar.
     */
    Q_INVOKABLE QVariant get(const QString &key, const QString &path) const;
    /**
     * @brief Writes a value at a dot-separated path, creating intermediate objects/arrays.
     * @param key Settings group key.
     * @param path Dot-separated path.
     * @param value Value to store.
     */
    Q_INVOKABLE void set(const QString &key, const QString &path, const QVariant &value);
    /**
     * @brief Returns the size of the array at @p arrayPath.
     * @param key Settings group key.
     * @param arrayPath Dot-separated path of the array (empty = group root).
     * @return Number of elements, or 0 if the value is not an array.
     */
    Q_INVOKABLE int count(const QString &key, const QString &arrayPath) const;
    /**
     * @brief Checks whether a value exists.
     * @param key Settings group key.
     * @param path Dot-separated path; empty checks for a non-empty group.
     * @return @c true if the value exists and is not null.
     */
    Q_INVOKABLE bool has(const QString &key, const QString &path = QString()) const;

    /**
     * @brief Removes the settings group stored under @p key.
     * @param key Settings group key.
     */
    Q_INVOKABLE void clear(const QString &key);
    /**
     * @brief Removes all settings groups and the beam configuration.
     */
    Q_INVOKABLE void clearAll();

    /**
     * @brief Returns the notes settings.
     * @return Notes settings map.
     */
    QVariantMap notesSettings() const;
    /**
     * @brief Sets the notes settings.
     * @param settings New notes settings map.
     */
    void setNotesSettings(const QVariantMap &settings);

    /**
     * @brief Returns the names of the available notes templates.
     * @return Template names.
     */
    QStringList notesTemplateList() const;
    /**
     * @brief Sets the names of the available notes templates.
     * @param list New template names.
     */
    void setNotesTemplateList(const QStringList &list);

    /**
     * @brief Returns the content of a notes template.
     * @param templateName Template name.
     * @return Template data, or an invalid QVariant if unknown.
     */
    Q_INVOKABLE QVariant activeNotesTemplate(const QString &templateName) const;
    /**
     * @brief Stores the content of a notes template.
     * @param templateName Template name.
     * @param templateData Template data.
     */
    Q_INVOKABLE void setNotesTemplate(const QString &templateName, const QVariant &templateData);

    /**
     * @brief Returns the method display settings.
     * @return Method display map.
     */
    QVariantMap methodDisplay() const;
    /**
     * @brief Sets the method display settings.
     * @param newMethodDisplay New method display map.
     */
    void setMethodDisplay(const QVariantMap &newMethodDisplay);

signals:
    /**
     * @brief Emitted when a settings group changes.
     * @param key Key of the changed group (empty after clearAll()).
     */
    void settingsChanged(const QString &key);
    /**
     * @brief Emitted when the beam configuration changes.
     */
    void beamConfigurationChanged();
    /**
     * @brief Emitted when the notes settings change.
     */
    void notesSettingsChanged();
    /**
     * @brief Emitted when the list of notes templates changes.
     */
    void notesTemplateListChanged();
    /**
     * @brief Emitted when the content of a notes template changes.
     */
    void notesTemplateChanged();

    /**
     * @brief Emitted when the method display settings change.
     */
    void methodDisplayChanged();

private:
    /**
     * @brief Wraps incoming settings in their group object where the middleware omits it.
     * @param key Settings group key.
     * @param params Settings as received.
     * @return Normalised settings object.
     */
    static QJsonObject normalize(const QString &key, const QJsonObject &params);
    /**
     * @brief Splits a dot-separated path into its components.
     * @param path Dot-separated path.
     * @return Path components (empty components skipped).
     */
    static QStringList parts(const QString &path);
    /**
     * @brief Walks @p parts from @p node through objects and arrays.
     * @param node Starting JSON value.
     * @param parts Path components (numeric parts index arrays).
     * @return The value found, or an undefined QJsonValue.
     */
    static QJsonValue readPath(QJsonValue node, const QStringList &parts);
    /**
     * @brief Writes @p value at @p parts below @p node, creating missing containers.
     * @param node JSON value to modify in place.
     * @param parts Path components (numeric parts index arrays).
     * @param value Value to write.
     */
    static void writePath(QJsonValue &node, const QStringList &parts, const QJsonValue &value);
    QHash<QString, QJsonObject> m_data;  ///< Settings groups by key.
    QVariantMap m_beamConfiguration;  ///< Beam configuration settings.
    QVariantMap m_notesSettings;  ///< Notes settings.
    QStringList m_notesTemplateList;  ///< Available notes template names.
    QHash<QString, QVariant> m_notesTemplates;  ///< Notes template content by name.
    QVariantMap m_methodDisplay;  ///< Method display settings.
};

#endif // SETTINGSSTORE_H
