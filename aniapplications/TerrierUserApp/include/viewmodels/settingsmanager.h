/**
 * @file      include/viewmodels/settingsmanager.h
 * @brief     Declares the QML-accessible settings manager.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

#ifndef SETTINGSMANAGER_H
#define SETTINGSMANAGER_H

#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QtQml/qqmlregistration.h>
#include <QVariant>
#include <QVariantMap>

/**
 * @class SettingsManager
 * @brief QML-facing holder of all settings received from the middleware.
 * @details Exposed to QML as @c AppInterface.settings. AppInterface fills it from
 * RemoteAnalysisManager signals; settings pages bind to its properties and write
 * changes back through the analysis manager. Every setter emits its change signal
 * only when the value actually changes.
 */
class SettingsManager : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by AppInterface.settings")

    Q_PROPERTY(QVariantMap beamConfiguration READ beamConfiguration WRITE setBeamConfiguration NOTIFY beamConfigurationChanged)
    Q_PROPERTY(QVariantMap elementOrder READ elementOrder WRITE setElementOrder NOTIFY elementOrderChanged)
    Q_PROPERTY(QVariantMap exportSettings READ exportSettings WRITE setExportSettings NOTIFY exportSettingsChanged)
    Q_PROPERTY(QVariantMap notesSettings READ notesSettings WRITE setNotesSettings NOTIFY notesSettingsChanged)
    Q_PROPERTY(QStringList notesTemplateList READ notesTemplateList WRITE setNotesTemplateList NOTIFY notesTemplateListChanged)
    Q_PROPERTY(QStringList exportTemplateList READ exportTemplateList WRITE setExportTemplateList NOTIFY exportTemplateListChanged)
    Q_PROPERTY(QStringList pdfTemplateList READ pdfTemplateList WRITE setPdfTemplateList NOTIFY pdfTemplateListChanged)
    Q_PROPERTY(QVariantMap methodDisplay READ methodDisplay WRITE setMethodDisplay NOTIFY methodDisplayChanged)
    Q_PROPERTY(QVariantMap multipleTestSettings READ multipleTestSettings WRITE setMultipleTestSettings  NOTIFY multipleTestSettingsChanged)
    Q_PROPERTY(QVariantMap batchModeTemplateList READ batchModeTemplateList WRITE setBatchModeTemplateList NOTIFY batchModeTemplateListChanged)
    Q_PROPERTY(QStringList userList READ userList WRITE setUserList NOTIFY userListChanged)
    Q_PROPERTY(QStringList userFactorTemplateList READ userFactorTemplateList WRITE setUserFactorTemplateList NOTIFY userFactorTemplateListChanged)
    Q_PROPERTY(QString activeUserFactor READ activeUserFactor WRITE  setActiveUserFactor NOTIFY currentUserFactorChanged)
    Q_PROPERTY(QVariantMap sampleRegionTable READ sampleRegionTable WRITE  setSampleRegionTable NOTIFY sampleRegionTableChanged)
    Q_PROPERTY(QVariantMap regionsOfInterest READ regionsOfInterest WRITE setRegionsOfInterest NOTIFY regionsOfInterestChanged)
    Q_PROPERTY(QVariantMap gradeMatchSettings READ gradeMatchSettings WRITE setGradeMatchSettings NOTIFY gradeMatchSettingsChanged)
    Q_PROPERTY(QVariantMap gradeListByBase READ gradeListByBase WRITE setGradeListByBase NOTIFY gradeListByBaseChanged)
    Q_PROPERTY(QVariantMap gradeLibraries READ gradeLibraries WRITE setGradeLibraries NOTIFY gradeLibrariesChanged)
    Q_PROPERTY(QVariantMap trampLibraries READ trampLibraries WRITE setTrampLibraries NOTIFY trampLibrariesChanged)
public:
    /**
     * @brief Creates an empty settings manager.
     * @param parent Optional QObject parent.
     */
    explicit SettingsManager(QObject *parent = nullptr);


    /**
     * @brief Returns the beam configuration (beam times, method options, test end condition).
     * @return Beam configuration map.
     */
    QVariantMap beamConfiguration() const;
    /**
     * @brief Sets the beam configuration.
     * @param settings New beam configuration map.
     */
    void setBeamConfiguration(const QVariantMap &settings);

    /**
     * @brief Returns the notes settings (when and how test notes are requested).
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
     * @brief Returns the names of the available PDF report templates.
     * @return Template names.
     */
    QStringList pdfTemplateList() const;
    /**
     * @brief Sets the names of the available notes templates.
     * @param list New template names.
     */
    void setNotesTemplateList(const QStringList &list);

    /**
     * @brief Sets the names of the available PDF report templates.
     * @param list New template names.
     */
    void setPdfTemplateList(const QStringList &list);

    /**
     * @brief Returns the content of a notes template.
     * @param templateName Template name.
     * @return Template data, or an invalid QVariant if it has not been received.
     */
    Q_INVOKABLE QVariant activeNotesTemplate(const QString &templateName) const;
    /**
     * @brief Stores the content of a notes template and emits notesTemplateChanged().
     * @param templateName Template name.
     * @param templateData Template data.
     */
    Q_INVOKABLE void setNotesTemplate(const QString &templateName, const QVariant &templateData);

    /**
     * @brief Returns the method display settings (sigma, units, karat/fineness, ...).
     * @return Method display map.
     */
    QVariantMap methodDisplay() const;
    /**
     * @brief Sets the method display settings.
     * @param newMethodDisplay New method display map.
     */
    void setMethodDisplay(const QVariantMap &newMethodDisplay);

    /**
     * @brief Returns the multiple test settings (repeat tests, averaging, batch).
     * @return Multiple test settings map.
     */
    QVariantMap multipleTestSettings() const;
    /**
     * @brief Sets the multiple test settings.
     * @param newMultipleTestSettings New multiple test settings map.
     */
    void setMultipleTestSettings(const QVariantMap &newMultipleTestSettings);

    /**
     * @brief Returns the batch mode templates.
     * @return Map containing the "templates" list.
     */
    QVariantMap batchModeTemplateList() const;
    /**
     * @brief Sets the batch mode templates.
     * @param newBatchModeTemplateList New batch mode template map.
     */
    void setBatchModeTemplateList(const QVariantMap &newBatchModeTemplateList);
    /**
     * @brief Returns the user names offered on the login page.
     * @return User names.
     */
    QStringList userList() const;
    /**
     * @brief Sets the user names offered on the login page.
     * @param newUserList New user names.
     */
    void setUserList(const QStringList &newUserList);

    /**
     * @brief Returns the export settings (file type, template, destination).
     * @return Export settings map.
     */
    QVariantMap exportSettings() const;
    /**
     * @brief Sets the export settings.
     * @param newExportSettings New export settings map.
     */
    Q_INVOKABLE void setExportSettings(const QVariantMap &newExportSettings);

    /**
     * @brief Returns the names of the available export (CSV) templates.
     * @return Template names.
     */
    QStringList exportTemplateList() const;
    /**
     * @brief Sets the names of the available export templates.
     * @param newExportTemplateList New template names.
     */
    void setExportTemplateList(const QStringList &newExportTemplateList);

    /**
     * @brief Returns the names of the available user factor templates.
     * @return Template names.
     */
    QStringList userFactorTemplateList() const;
    /**
     * @brief Sets the names of the available user factor templates.
     * @param newUserFactorTemplateList New template names.
     */
    void setUserFactorTemplateList(const QStringList &newUserFactorTemplateList);

    /**
     * @brief Returns the name of the active user factor template.
     * @return Active template name.
     */
    QString activeUserFactor() const;
    /**
     * @brief Sets the name of the active user factor template.
     * @param newActiveUserFactor New active template name.
     */
    void setActiveUserFactor(const QString &newActiveUserFactor);

    /**
     * @brief Returns the sample region table of the selected user factor template.
     * @return Sample region table map.
     */
    QVariantMap sampleRegionTable() const;
    /**
     * @brief Sets the sample region table.
     * @param newSampleRegionTable New sample region table map.
     */
    void setSampleRegionTable(const QVariantMap &newSampleRegionTable);

    /**
     * @brief Returns the element display order and measurable flags.
     * @return Element order map.
     */
    QVariantMap elementOrder() const;
    /**
     * @brief Sets the element display order.
     * @param newElementOrder New element order map.
     */
    void setElementOrder(const QVariantMap &newElementOrder);

    /**
     * @brief Returns the regions of interest (elements analysed per beam).
     * @return Regions of interest map.
     */
    QVariantMap regionsOfInterest() const;
    /**
     * @brief Sets the regions of interest.
     * @param newRegionsOfInterest New regions of interest map.
     */
    void setRegionsOfInterest(const QVariantMap &newRegionsOfInterest);

    /**
     * @brief Returns the grade match settings.
     * @return Grade match settings map.
     */
    QVariantMap gradeMatchSettings() const;
    /**
     * @brief Sets the grade match settings.
     * @param newGradeMatchSettings New grade match settings map.
     */
    void setGradeMatchSettings(const QVariantMap &newGradeMatchSettings);

    /**
     * @brief Returns the grade names grouped by base material.
     * @return Map of base name to grade list.
     */
    QVariantMap gradeListByBase() const;
    /**
     * @brief Sets the grade names grouped by base material.
     * @param newGradeListByBase New grade list map.
     */
    void setGradeListByBase(const QVariantMap &newGradeListByBase);

    /**
     * @brief Returns the available grade libraries.
     * @return Grade libraries map.
     */
    QVariantMap gradeLibraries() const;
    /**
     * @brief Sets the available grade libraries.
     * @param newGradeLibraries New grade libraries map.
     */
    void setGradeLibraries(const QVariantMap &newGradeLibraries);

    /**
     * @brief Returns the available tramp element libraries.
     * @return Tramp libraries map.
     */
    QVariantMap trampLibraries() const;
    /**
     * @brief Sets the available tramp element libraries.
     * @param newTrampLibraries New tramp libraries map.
     */
    void setTrampLibraries(const QVariantMap &newTrampLibraries);

signals:
    /**
     * @brief Emitted when a generic settings group changes.
     * @param key Key of the changed group.
     */
    void settingsChanged(const QString &key);
    /**
     * @brief Emitted when beamConfiguration changes.
     */
    void beamConfigurationChanged();
    /**
     * @brief Emitted when notesSettings changes.
     */
    void notesSettingsChanged();
    /**
     * @brief Emitted when notesTemplateList changes.
     */
    void notesTemplateListChanged();

    /**
     * @brief Emitted when pdfTemplateList changes.
     */
    void pdfTemplateListChanged();
    /**
     * @brief Emitted when the content of a notes template is stored.
     */
    void notesTemplateChanged();

    /**
     * @brief Emitted when methodDisplay changes.
     */
    void methodDisplayChanged();

    /**
     * @brief Emitted when multipleTestSettings changes.
     */
    void multipleTestSettingsChanged();

    /**
     * @brief Emitted when batchModeTemplateList changes.
     */
    void batchModeTemplateListChanged();
    /**
     * @brief Emitted when userList changes.
     */
    void userListChanged();

    /**
     * @brief Emitted when exportSettings changes.
     */
    void exportSettingsChanged();
    /**
     * @brief Emitted when exportTemplateList changes.
     */
    void exportTemplateListChanged();

    /**
     * @brief Emitted when userFactorTemplateList changes.
     */
    void userFactorTemplateListChanged();
    /**
     * @brief Emitted when activeUserFactor changes.
     */
    void currentUserFactorChanged();
    /**
     * @brief Emitted when sampleRegionTable changes.
     */
    void sampleRegionTableChanged();

    /**
     * @brief Emitted when elementOrder changes.
     */
    void elementOrderChanged();

    /**
     * @brief Emitted when regionsOfInterest changes.
     */
    void regionsOfInterestChanged();

    /**
     * @brief Emitted when gradeMatchSettings changes.
     */
    void gradeMatchSettingsChanged();

    /**
     * @brief Emitted when gradeListByBase changes.
     */
    void gradeListByBaseChanged();

    /**
     * @brief Emitted when gradeLibraries changes.
     */
    void gradeLibrariesChanged();

    /**
     * @brief Emitted when trampLibraries changes.
     */
    void trampLibrariesChanged();

private:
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
    QHash<QString, QJsonObject> m_data;  ///< Generic settings groups by key.
    QVariantMap m_beamConfiguration;  ///< Beam configuration.
    QVariantMap m_notesSettings;  ///< Notes settings.
    QStringList m_notesTemplateList;  ///< Notes template names.
    QHash<QString, QVariant> m_notesTemplates;  ///< Notes template content by name.
    QVariantMap m_methodDisplay;  ///< Method display settings.
    QVariantMap m_multipleTestSettings;  ///< Multiple test settings.
    QVariantMap m_batchModeTemplateList;  ///< Batch mode templates.
    QStringList m_userList;  ///< Login user names.
    QVariantMap m_exportSettings;  ///< Export settings.
    QStringList m_pdfTemplateList;  ///< PDF template names.
    QStringList m_exportTemplateList;  ///< Export template names.
    QStringList m_userFactorTemplateList;  ///< User factor template names.
    QString m_activeUserFactor;  ///< Active user factor template.
    QVariantMap m_sampleRegionTable;  ///< Sample region table.
    QVariantMap m_elementOrder;  ///< Element order.
    QVariantMap m_regionsOfInterest;  ///< Regions of interest.
    QVariantMap m_gradeMatchSettings;  ///< Grade match settings.
    QVariantMap m_gradeListByBase;  ///< Grades grouped by base.
    QVariantMap m_gradeLibraries;  ///< Grade libraries.
    QVariantMap m_trampLibraries;  ///< Tramp libraries.
};

#endif // SETTINGSMANAGER_H
