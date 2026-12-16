# TerrierApplication Technical Design

## 1. Purpose and scope

TerrierApplication is a Qt 6 desktop/embedded client for displaying XRF analysis
results and editing method-specific settings. The user interface is implemented in
QML, while C++ provides the application facade, view models, local UI state, and a
WebSocket transport to the middleware service.

The application does not own analysis persistence. It requests methods, test IDs,
test results, and settings from the middleware and adapts the responses for QML.

## 2. Architecture overview

The system follows a QML-facing MVVM structure:

- `main.cpp` starts `QApplication`, creates the QML engine, and loads `Main`
  from the `Terrier` QML module.
- `AppInterface` is the composition root, exposed to QML as the `AppInterface`
  singleton (`QML_SINGLETON`), which the QML engine creates on first use.
- `MiddlewareClient` owns the socket lifecycle, handshake, command serialization,
  JSON parsing, and reconnect timer.
- `RemoteAnalysisManager` translates middleware messages into `Model` objects and
  emits model-change signals.
- View models provide focused QML APIs for results, chemistry-table sorting,
  methods, and settings.
- QML pages render result history and settings screens from those APIs.

### Runtime boundaries

| Boundary | Responsibility |
| --- | --- |
| QML presentation | Navigation, user interaction, settings forms, chart/table rendering |
| C++ presentation layer | QML context, Qt models, UI state, data transformation |
| WebSocket transport | Middleware connection, protocol commands, JSON message handling |
| Middleware | Authentication, method selection, settings, test IDs, test results |

## 3. Class diagram

```mermaid
classDiagram
    direction LR

    class AppInterface {
        +resultsModel: TestResultListModel*
        +analysis: RemoteAnalysisManager*
        +chemistryTable: ChemistryTableVm*
        +methodListVm: MethodListVm*
        +settings: SettingsManager*
        +sortTable(role)
        +pushSetting(key)
    }

    class MiddlewareClient {
        +connectToServer()
        +sendCommand(MiddlewareCommand, params)
        +getResults(testId)
        +getLatestTestIds(count)
        +jsonReceived(json)
        +handshakeReady()
    }

    class RemoteAnalysisManager {
        +results() QList~Model*~
        +loadInitialData()
        +addOlderRecords()
        +addNewerRecords()
        +sortTable(role)
        +refreshBeamConfiguration()
        +setMultipleTestSettings(params)
        -applyMiddlewarePayload(payload)
        -pumpFetchQueue()
        -createModelFromTestResult(testResult)
    }

    class TestResultListModel {
        +rowCount(parent)
        +data(index, role)
        +roleNames()
    }

    class ChemistryTableVm {
        +sortTable(role)
        +resetSorting()
    }

    class MethodListVm {
        +methodNames: QStringList
        +methodId: QString
        +setCurrentMethod(name)
    }

    class SettingsManager {
        +get(key, path) QVariant
        +set(key, path, value)
        +apply(key, params)
        +json(key) QJsonObject
    }

    class Model {
        +testId: int
        +header: QString
        +subHeader: QString
        +table: QList~QVariantMap~
        +chartData: QList~quint32~
        +testInfo: QVariantList
    }

    AppInterface *-- MiddlewareClient
    AppInterface *-- RemoteAnalysisManager
    AppInterface *-- TestResultListModel
    AppInterface *-- ChemistryTableVm
    AppInterface *-- MethodListVm
    AppInterface *-- SettingsManager
    RemoteAnalysisManager --> MiddlewareClient : sends commands
    RemoteAnalysisManager o-- Model : owns result rows
    TestResultListModel --> RemoteAnalysisManager : reads results
    TestResultListModel --> RemoteAnalysisManager : pagination
    ChemistryTableVm --> RemoteAnalysisManager : sorting
    MethodListVm --> RemoteAnalysisManager : method selection
```

## 4. Result loading sequence

The initial data path starts after the WebSocket server acknowledges the controller
handshake. Test-result requests are serialized by `RemoteAnalysisManager` so the
next ID is requested only after the prior result has been processed.

```mermaid
sequenceDiagram
    autonumber
    participant Main as main.cpp
    participant App as AppInterface
    participant Socket as MiddlewareClient
    participant Middleware
    participant Analysis as RemoteAnalysisManager
    participant Results as TestResultListModel
    participant QML as RecentHistoryPage

    Main->>App: Construct with QQmlApplicationEngine
    App->>Socket: connectToServer()
    Socket->>Middleware: Open WebSocket
    Middleware-->>Socket: Connected
    Socket->>Middleware: "Hi i am a controller"
    Middleware-->>Socket: "Server ready"
    Socket-->>Analysis: handshakeReady()
    Analysis->>Socket: loginFactory()
    Socket->>Middleware: command 301 (login)
    Socket->>Middleware: command 701 (method list)
    Middleware-->>Socket: command 301 response
    Socket-->>Analysis: jsonReceived(payload)
    Analysis->>Socket: getLatestTestIds(pageSize)
    Socket->>Middleware: command 110
    Middleware-->>Socket: test IDs
    Socket-->>Analysis: jsonReceived(payload)
    loop Each queued test ID
        Analysis->>Socket: getResults(testId)
        Socket->>Middleware: command 101
        Middleware-->>Socket: test result
        Socket-->>Analysis: jsonReceived(payload)
        Analysis->>Analysis: Create Model and insert by test ID
        Analysis-->>Results: rowsAboutToBeInserted / rowsInserted
        Results-->>QML: Qt model update
    end
```

## 5. Settings flow

1. A settings page requests current middleware settings through an
   `analysis.refresh...()` method.
2. `RemoteAnalysisManager` forwards the request through `MiddlewareClient`.
3. The matching middleware response is emitted by the manager.
4. `AppInterface::wireLegacySignals()` copies the received value into
   `SettingsManager`.
5. The QML page edits a local page copy, validates it, then sends the changed
   data back through the relevant `RemoteAnalysisManager::set...()` method.

`SettingsManager` also supports hierarchical QML reads and writes using dot-separated
paths, such as `multipleTests.repeatTests.count`.

## 6. Result-model behavior

- `RemoteAnalysisManager` owns each `Model` instance.
- `TestResultListModel` exposes each result as QML roles: `header`, `subHeader`,
  `dateSubHeader`, `table`, `chartData`, and `testInfo`.
- `ChemistryTableVm` delegates sorting to the manager, which sorts the chemistry
  table of each loaded result.
- `SpectrumChart.qml` displays `chartData`, while `NotesPanel.qml` displays
  `testInfo`.

## 7. Build and deployment

The project builds with CMake only:

- `CMakeLists.txt` requires Qt 6.5+ `Core`, `Quick`, `Qml`, `Charts`, `Network`,
  and `WebSockets`, and builds a C++17 executable.
- `qt_add_qml_module` packages all QML/JS files as the `Terrier` QML module and
  registers the C++ types (`AppInterface` singleton, view models) with it.
- `qml/fonts/fonts.qrc` and `qml/images/resource.qrc` package fonts and images
  into the executable.

The runtime WebSocket endpoint is currently configured in `MiddlewareClient` as
`ws://192.168.31.71:7860`.

## 8. Design tokens (Figma)

Colours, spacing, corner radii and the type scale come from the variables in
the "Terrier UI" Figma file (key `i9y2mSe81ovnN0QclwNxsG`):

```text
Figma variables ──export-tokens.js──► design/tokens/figma-tokens.json
                ──generate_tokens.py──► qml/Tokens/DesignTokens.qml ──► Styles.tokens
```

| Figma collection      | Content                              | QML example                          |
|-----------------------|--------------------------------------|--------------------------------------|
| `Theme`               | Semantic colours, Light / Dark modes | `Styles.tokens.contentBase`          |
| `Tokens-XRF-Specific` | Tolerance bar, pass/fail text        | `Styles.tokens.toleranceBarRedFill`  |
| `Measurements`        | `spacing/`, `radius/`, `font/`       | `Styles.tokens.spacingMd`, `fontSizeTextSm` |
| `Colors (EvC)`        | Primitive palette                    | Not exposed; semantic tokens resolve to it |

Names are the Figma path in camelCase (`fill/accent/subtle` → `fillAccentSubtle`).
Colour tokens switch with `Styles.theme.changeMode()`, which sets
`Styles.tokens.dark`. Measurements are design-size pixels; wrap them in
`Styles.theme.scaleWidth()` / `scaleHeight()` like other sizes.

To update after a design change:

1. Run `script/figma/export-tokens.js` against the Figma file, either through
   the Figma MCP server's `use_figma` tool or as a Figma development plugin. It
   is read-only.
2. Save the returned object as `design/tokens/figma-tokens.json`.
3. Run `python script/generate_tokens.py`, then review the diff.
   `python script/generate_tokens.py --check` fails when the QML file is stale.

`DesignTokens.qml` is generated: never edit it by hand. The older hand-written
`Styles.color` / `Styles.theme` values remain until each screen is migrated to
`Styles.tokens`. Use only `Styles.tokens` in new code.

