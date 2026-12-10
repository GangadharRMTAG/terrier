/**
 * @file      include/transport/middlewarecommand.h
 * @brief     Command numbers of the middleware WebSocket protocol.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

#ifndef MIDDLEWARECOMMAND_H
#define MIDDLEWARECOMMAND_H

/**
 * @brief Command numbers sent as @c commandId in <tt>{commandId, id, params}</tt>.
 * @details The middleware answers a request with the same command number, so these
 * values identify both requests (MiddlewareClient) and responses (RemoteAnalysisManager).
 */
enum class MiddlewareCommand : int {
    Invalid = -1,                       ///< Message without a command number.
    GetTestResult = 101,                ///< Full result of one test.
    GetLatestTestIds = 110,             ///< Ids of the most recent tests.
    Login = 301,                        ///< Log a user in.
    GetUserList = 317,                  ///< List of user ids.
    CurrentSettingsDataChanged = 403,   ///< Pushed by the middleware: permissions, element order, regions of interest.
    GetBatchModeTemplateList = 614,     ///< Batch mode templates.
    GetMethodList = 701,                ///< Analysis methods.
    SetCurrentMethod = 703,             ///< Select the analysis method.
    GetGradeLibrariesList = 722,        ///< Grade libraries.
    GetGradeListByBase = 723,           ///< Grades grouped by base material.
    GetTrampLibrariesList = 725,        ///< Tramp libraries.
    SetMethodDisplay = 738,             ///< Write method display settings.
    GetMethodDisplay = 739,             ///< Method display settings.
    GetGradeMatchSettings = 744,        ///< Grade match settings.
    SetGradeMatchSettings = 745,        ///< Write grade match settings.
    GetMultipleTestSettings = 747,      ///< Multiple test settings.
    SetMultipleTestSettings = 748,      ///< Write multiple test settings.
    GetUserFactorTemplateList = 750,    ///< User factor templates.
    GetUserFactorTemplate = 751,        ///< One user factor template (sample region table).
    UpdateUserFactorTemplate = 755,     ///< Write the samples of a user factor template.
    SetActiveUserFactor = 756,          ///< Activate a user factor template.
    GetActiveUserFactor = 757,          ///< Active user factor template.
    GetNotesFieldSettings = 769,        ///< Notes field settings.
    GetTestTime = 771,                  ///< Beam configuration / test times.
    SetBeamConfiguration = 772,         ///< Write the beam configuration.
    GetExportSettings = 779,            ///< Export settings.
    SetExportSettings = 780,            ///< Write export settings.
    GetExportTemplateList = 781,        ///< Export (CSV/JSON) templates.
    UpdateTestInfoTemplate = 785,       ///< Create or update a notes (test info) template.
    SetNotesSettings = 788,             ///< Write notes settings.
    GetNotesTemplateList = 789,         ///< Notes templates.
    GetNotesTemplate = 790,             ///< One notes template.
    SetElementOrder = 792,              ///< Write the element display order.
    GetPdfTemplateList = 818            ///< PDF report templates.
};

#endif // MIDDLEWARECOMMAND_H
