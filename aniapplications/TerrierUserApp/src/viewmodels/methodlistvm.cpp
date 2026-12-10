/**
 * @file      src/viewmodels/methodlistvm.cpp
 * @brief     Implementation of MethodListVm.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

#include "include/viewmodels/methodlistvm.h"
#include "include/managers/remoteanalysismanager.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QLoggingCategory>

namespace {
Q_LOGGING_CATEGORY(lcMethods, "terrier.methods", QtInfoMsg)
} // namespace

/**
 * @brief Creates the view-model and subscribes to method list/current method updates.
 */
MethodListVm::MethodListVm(RemoteAnalysisManager *manager, QObject *parent)
    : QObject(parent)
    , m_manager(manager)
{
    connect(m_manager,
            &RemoteAnalysisManager::methodListReceived,
            this,
            &MethodListVm::onMethodListReceived);
    connect(m_manager,
            &RemoteAnalysisManager::currentMethodIdChanged,
            this,
            &MethodListVm::onCurrentMethodIdChanged);
}

/**
 * @brief Returns the display names of the available methods.
 */
QStringList MethodListVm::methodNames() const
{
    QStringList names;

    for (const MethodInfo &method : m_methods)
        names << method.name;

    return names;
}

/**
 * @brief Returns the id of the current method.
 */
QString MethodListVm::methodId() const
{
    return m_methodId;
}

/**
 * @brief Returns the family of the current method.
 */
QString MethodListVm::methodFamily() const
{
    const int dash = m_methodId.indexOf(QLatin1Char('-'));
    const QString family = dash >= 0 ? m_methodId.left(dash) : m_methodId;
    return family.toLower();
}

/**
 * @brief Stores the current method id and emits currentMethodChanged() if it changed.
 */
void MethodListVm::setMethodId(const QString &methodId)
{
    if (m_methodId == methodId)
        return;

    m_methodId = methodId;
    emit currentMethodChanged();
}

/**
 * @brief Updates the current method id reported by the middleware.
 */
void MethodListVm::onCurrentMethodIdChanged(const QString &methodId)
{
    setMethodId(methodId);
}

/**
 * @brief Rebuilds the method list from the middleware response.
 */
void MethodListVm::onMethodListReceived(const QJsonArray &methods)
{
    m_methods.clear();

    for (const QJsonValue &value : methods) {

        const QJsonObject obj = value.toObject();

        MethodInfo info;
        info.id   = obj.value(QStringLiteral("id")).toString();
        info.name = obj.value(QStringLiteral("name")).toString();

        m_methods.append(info);
    }

    emit methodListChanged();
}

/**
 * @brief Asks the middleware to switch to the method with the given display name.
 */
void MethodListVm::setCurrentMethod(const QString &name)
{
    for (const MethodInfo &method : m_methods) {

        if (method.name == name) {
            qCDebug(lcMethods) << "Selected method:" << method.name << "id:" << method.id;
            if (m_manager)
                m_manager->setCurrentMethod(method.id);

            return;
        }
    }

    qCWarning(lcMethods).noquote() << "Cannot select method" << name << "- not in the" << m_methods.size() << "known methods";
}
