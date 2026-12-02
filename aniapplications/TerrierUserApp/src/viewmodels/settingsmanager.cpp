/**
 * @file      src/viewmodels/settingsmanager.cpp
 * @brief     Implementation of SettingsManager.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

#include "include/viewmodels/settingsmanager.h"

#include <QJsonArray>

/**
 * @brief Creates an empty settings manager.
 */
SettingsManager::SettingsManager(QObject *parent)
    : QObject(parent)
{
}

/**
 * @brief Splits a dot-separated path into its components.
 */
QStringList SettingsManager::parts(const QString &path)
{
    return path.split(QLatin1Char('.'), Qt::SkipEmptyParts);
}


/**
 * @brief Returns the beam configuration (beam times, method options, test end condition).
 */
QVariantMap SettingsManager::beamConfiguration() const
{
    return m_beamConfiguration;
}

/**
 * @brief Sets the beam configuration.
 */
void SettingsManager::setBeamConfiguration(const QVariantMap &settings)
{
    if (m_beamConfiguration == settings)
        return;
    m_beamConfiguration = settings;
    emit beamConfigurationChanged();
}


/**
 * @brief Walks
 */
QJsonValue SettingsManager::readPath(QJsonValue node, const QStringList &parts)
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
void SettingsManager::writePath(QJsonValue &node, const QStringList &parts, const QJsonValue &value)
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
 * @brief Returns the notes settings (when and how test notes are requested).
 */
QVariantMap SettingsManager::notesSettings() const
{
    return m_notesSettings;
}

/**
 * @brief Sets the notes settings.
 */
void SettingsManager::setNotesSettings(const QVariantMap &settings)
{
    if (m_notesSettings == settings)
        return;

    m_notesSettings = settings;

    emit notesSettingsChanged();
}

/**
 * @brief Returns the names of the available notes templates.
 */
QStringList SettingsManager::notesTemplateList() const
{
    return m_notesTemplateList;
}

/**
 * @brief Returns the names of the available PDF report templates.
 */
QStringList SettingsManager::pdfTemplateList() const
{
    return m_pdfTemplateList;

}

/**
 * @brief Returns the content of a notes template.
 */
QVariant SettingsManager::activeNotesTemplate(const QString &templateName) const
{
    return m_notesTemplates.value(templateName);
}

/**
 * @brief Sets the names of the available notes templates.
 */
void SettingsManager::setNotesTemplateList(const QStringList &list)
{
    if (m_notesTemplateList != list) {
        m_notesTemplateList = list;
        if (list.isEmpty())
            m_notesTemplates.clear();
    }

    emit notesTemplateListChanged();
}

/**
 * @brief Stores the content of a notes template and emits notesTemplateChanged().
 */
void SettingsManager::setNotesTemplate(const QString &templateName, const QVariant &templateData)
{
    if (templateName.isEmpty())
        return;

    m_notesTemplates.insert(templateName, templateData);
    emit notesTemplateChanged();
}

/**
 * @brief Sets the names of the available PDF report templates.
 */
void SettingsManager::setPdfTemplateList(const QStringList &list)
{
    m_pdfTemplateList = list;
    emit pdfTemplateListChanged();
}

/**
 * @brief Returns the method display settings (sigma, units, karat/fineness, ...).
 */
QVariantMap SettingsManager::methodDisplay() const
{
    return m_methodDisplay;
}

/**
 * @brief Sets the method display settings.
 */
void SettingsManager::setMethodDisplay(const QVariantMap &newMethodDisplay)
{
    if (m_methodDisplay == newMethodDisplay)
        return;
    m_methodDisplay = newMethodDisplay;
    emit methodDisplayChanged();
}

/**
 * @brief Returns the multiple test settings (repeat tests, averaging, batch).
 */
QVariantMap SettingsManager::multipleTestSettings() const
{
    return m_multipleTestSettings;
}

/**
 * @brief Sets the multiple test settings.
 */
void SettingsManager::setMultipleTestSettings(const QVariantMap &newMultipleTestSettings)
{
    if (m_multipleTestSettings == newMultipleTestSettings)
        return;
    m_multipleTestSettings = newMultipleTestSettings;
    emit multipleTestSettingsChanged();
}

/**
 * @brief Returns the batch mode templates.
 */
QVariantMap SettingsManager::batchModeTemplateList() const
{
    return m_batchModeTemplateList;
}

/**
 * @brief Sets the batch mode templates.
 */
void SettingsManager::setBatchModeTemplateList(const QVariantMap &newBatchModeTemplateList)
{
    if (m_batchModeTemplateList == newBatchModeTemplateList)
        return;
    m_batchModeTemplateList = newBatchModeTemplateList;
    emit batchModeTemplateListChanged();
}

/**
 * @brief Returns the user names offered on the login page.
 */
QStringList SettingsManager::userList() const
{
    return m_userList;
}

/**
 * @brief Sets the user names offered on the login page.
 */
void SettingsManager::setUserList(const QStringList &newUserList)
{
    if (m_userList == newUserList)
        return;
    m_userList = newUserList;
    emit userListChanged();
}

/**
 * @brief Returns the export settings (file type, template, destination).
 */
QVariantMap SettingsManager::exportSettings() const
{
    return m_exportSettings;
}

/**
 * @brief Sets the export settings.
 */
void SettingsManager::setExportSettings(const QVariantMap &newExportSettings)
{
    if (m_exportSettings == newExportSettings)
        return;
    m_exportSettings = newExportSettings;
    emit exportSettingsChanged();
}

/**
 * @brief Returns the names of the available export (CSV) templates.
 */
QStringList SettingsManager::exportTemplateList() const
{
    return m_exportTemplateList;
}

/**
 * @brief Sets the names of the available export templates.
 */
void SettingsManager::setExportTemplateList(const QStringList &newExportTemplateList)
{
    m_exportTemplateList = newExportTemplateList;
    emit exportTemplateListChanged();
}

/**
 * @brief Returns the names of the available user factor templates.
 */
QStringList SettingsManager::userFactorTemplateList() const
{
    return m_userFactorTemplateList;
}


/**
 * @brief Sets the names of the available user factor templates.
 */
void SettingsManager::setUserFactorTemplateList(const QStringList &newUserFactorTemplateList)
{
    if (m_userFactorTemplateList == newUserFactorTemplateList)
        return;
    m_userFactorTemplateList = newUserFactorTemplateList;
    emit userFactorTemplateListChanged();
}


/**
 * @brief Returns the name of the active user factor template.
 */
QString SettingsManager::activeUserFactor() const
{
    return m_activeUserFactor;
}

/**
 * @brief Sets the name of the active user factor template.
 */
void SettingsManager::setActiveUserFactor(const QString &newActiveUserFactor)
{
    if (m_activeUserFactor == newActiveUserFactor)
        return;
    m_activeUserFactor = newActiveUserFactor;
    emit currentUserFactorChanged();
}


/**
 * @brief Returns the sample region table of the selected user factor template.
 */
QVariantMap SettingsManager::sampleRegionTable() const
{
    return m_sampleRegionTable;
}

/**
 * @brief Sets the sample region table.
 */
void SettingsManager::setSampleRegionTable(const QVariantMap &newSampleRegionTable)
{
    m_sampleRegionTable = newSampleRegionTable;
    emit sampleRegionTableChanged();
}

/**
 * @brief Returns the element display order and measurable flags.
 */
QVariantMap SettingsManager::elementOrder() const
{
    return m_elementOrder;
}

/**
 * @brief Sets the element display order.
 */
void SettingsManager::setElementOrder(const QVariantMap &newElementOrder)
{
    if (m_elementOrder == newElementOrder)
        return;
    m_elementOrder = newElementOrder;
    emit elementOrderChanged();
}


/**
 * @brief Returns the regions of interest (elements analysed per beam).
 */
QVariantMap SettingsManager::regionsOfInterest() const
{
    return m_regionsOfInterest;
}

/**
 * @brief Sets the regions of interest.
 */
void SettingsManager::setRegionsOfInterest(const QVariantMap &newRegionsOfInterest)
{
    if (m_regionsOfInterest == newRegionsOfInterest)
        return;
    m_regionsOfInterest = newRegionsOfInterest;
    emit regionsOfInterestChanged();
}

/**
 * @brief Returns the grade match settings.
 */
QVariantMap SettingsManager::gradeMatchSettings() const
{
    return m_gradeMatchSettings;
}

/**
 * @brief Sets the grade match settings.
 */
void SettingsManager::setGradeMatchSettings(const QVariantMap &newGradeMatchSettings)
{
    if (m_gradeMatchSettings == newGradeMatchSettings)
        return;
    m_gradeMatchSettings = newGradeMatchSettings;
    emit gradeMatchSettingsChanged();
}

/**
 * @brief Returns the grade names grouped by base material.
 */
QVariantMap SettingsManager::gradeListByBase() const
{
    return m_gradeListByBase;
}

/**
 * @brief Sets the grade names grouped by base material.
 */
void SettingsManager::setGradeListByBase(const QVariantMap &newGradeListByBase)
{
    if (m_gradeListByBase == newGradeListByBase)
        return;
    m_gradeListByBase = newGradeListByBase;
    emit gradeListByBaseChanged();
}


/**
 * @brief Returns the available grade libraries.
 */
QVariantMap SettingsManager::gradeLibraries() const
{
    return m_gradeLibraries;
}

/**
 * @brief Sets the available grade libraries.
 */
void SettingsManager::setGradeLibraries(const QVariantMap &newGradeLibraries)
{
    if (m_gradeLibraries == newGradeLibraries)
        return;
    m_gradeLibraries = newGradeLibraries;
    emit gradeLibrariesChanged();
}

/**
 * @brief Returns the available tramp element libraries.
 */
QVariantMap SettingsManager::trampLibraries() const
{
    return m_trampLibraries;
}

/**
 * @brief Sets the available tramp element libraries.
 */
void SettingsManager::setTrampLibraries(const QVariantMap &newTrampLibraries)
{
    if (m_trampLibraries == newTrampLibraries)
        return;
    m_trampLibraries = newTrampLibraries;
    emit trampLibrariesChanged();
}
