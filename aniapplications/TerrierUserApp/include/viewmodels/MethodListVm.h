/**
 * @file      include/viewmodels/MethodListVm.h
 * @brief     Declares the view-model for available and current methods.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

#ifndef METHODLISTVM_H
#define METHODLISTVM_H

#include <QObject>
#include <QtQml/qqmlregistration.h>
#include <QStringList>
#include <QJsonArray>

class RemoteAnalysisManager;

/**
 * @class MethodListVm
 * @brief View-model listing the analysis methods and tracking the current one.
 * @details Exposed to QML as @c AppInterface.methodListVm.
 */
class MethodListVm : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by AppInterface.methodListVm")

    Q_PROPERTY(QStringList methodNames READ methodNames NOTIFY methodListChanged)
    Q_PROPERTY(QString methodId READ methodId NOTIFY currentMethodChanged)
    Q_PROPERTY(QString methodFamily READ methodFamily NOTIFY currentMethodChanged)

public:
    /**
     * @brief Creates the view-model and subscribes to method list/current method updates.
     * @param manager Analysis manager providing the methods (not owned).
     * @param parent Optional QObject parent.
     */
    explicit MethodListVm(RemoteAnalysisManager *manager,
                          QObject *parent = nullptr);

    /**
     * @brief Returns the display names of the available methods.
     * @return Method names in middleware order.
     */
    QStringList methodNames() const;
    /**
     * @brief Returns the id of the current method.
     * @return Current method id (e.g. "alloyplus-...").
     */
    QString methodId() const;
    /**
     * @brief Returns the family of the current method.
     * @return Lower-case part of methodId() before the first '-'.
     */
    QString methodFamily() const;

    /**
     * @brief Asks the middleware to switch to the method with the given display name.
     * @param name Display name as returned by methodNames().
     */
    Q_INVOKABLE void setCurrentMethod(const QString &name);

signals:
    /**
     * @brief Emitted when the list of methods changes.
     */
    void methodListChanged();
    /**
     * @brief Emitted when the current method (id/family) changes.
     */
    void currentMethodChanged();

private slots:
    /**
     * @brief Rebuilds the method list from the middleware response.
     * @param methods Array of objects with "id" and "name".
     */
    void onMethodListReceived(const QJsonArray &methods);
    /**
     * @brief Updates the current method id reported by the middleware.
     * @param methodId New current method id.
     */
    void onCurrentMethodIdChanged(const QString &methodId);

private:
    /**
     * @brief Id and display name of one analysis method.
     */
    struct MethodInfo
    {
        QString id;  ///< Middleware method id.
        QString name;  ///< Display name.
    };

    /**
     * @brief Stores the current method id and emits currentMethodChanged() if it changed.
     * @param methodId New method id.
     */
    void setMethodId(const QString &methodId);

    RemoteAnalysisManager *m_manager = nullptr;  ///< Analysis manager (not owned).
    QList<MethodInfo> m_methods;  ///< Available methods.
    QString m_methodId;  ///< Current method id.
};

#endif // METHODLISTVM_H
