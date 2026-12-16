# TerrierApplication Technical Design

Describes `aniapplications/TerrierUserApp` at commit `2bb6aa9` (December 2026).

## 1. Purpose and scope

TerrierApplication is a Qt 6 desktop/embedded client for displaying XRF analysis
results and editing method-specific settings. The user interface is implemented in
QML, while C++ provides the application facade, view models, session state, and a
WebSocket transport to the middleware service.

The application does not own analysis persistence. It requests methods, test IDs,
test results, and settings from the middleware and adapts the responses for QML.

It runs in two environments:

| Build | Connection | Differences |
| --- | --- | --- |
| Device (i.MX6, `PLAT_LINUX_IMX6`) | Connects to `127.0.0.1` by itself and keeps retrying | Virtual keyboard, GPU-drawn spectrum, no connection dialog |
| Desktop | The user enters the address in `ConnectionDialog` | No virtual keyboard |

## 2. Architecture overview

The system follows a QML-facing MVVM structure:

- `main.cpp` starts `QApplication`, creates the QML engine, and loads `Main`
  from the `Terrier` QML module.
- `AppInterface` is the composition root, exposed to QML as the `AppInterface`
  singleton (`QML_SINGLETON`), which the QML engine creates on first use. It
  creates, owns and wires every backend object.
- `MiddlewareClient` owns the socket lifecycle, handshake, command serialization,
  JSON parsing, and the connect and reconnect timers.
- `RemoteAnalysisManager` translates middleware messages into `Model` objects and
  signals. It owns the session: login state, permissions, results and paging.
- View models provide focused QML APIs for results, chemistry-table sorting,
  methods, and settings.
- QML pages render result history and settings screens from those APIs.

### Runtime boundaries

| Boundary | Responsibility |
| --- | --- |
| QML presentation | Navigation, user interaction, settings forms, chart/table rendering |
| C++ presentation layer | Qt models, settings cache, session state, data transformation |
| WebSocket transport | Middleware connection, protocol commands, JSON message handling |
| Middleware | Authentication, method selection, settings, test IDs, test results |

### QML structure and navigation

- `Main.qml` hosts the status bar, `MainApp`, the busy overlay, the connection
  dialog and, on the device, the virtual keyboard.
- `PageManager` keeps a stack of action IDs (for example `BEAM`) and shows the top
  one in a single `Loader`, so only the current page exists in memory.
- `ActionDefinitions` maps each action ID to its name, icon and page.
- `AppShell` gives components typed access to the window, the content area and the
  page manager. `Styles` holds the colours, fonts, sizes and icons.
- `RemoteAnalysisManager::hasActionPermission()` and `isActionDisabled()` decide
  which menu entries are shown and enabled for the logged-in user.

| Action ID | Page | | Action ID | Page |
| --- | --- | --- | --- | --- |
| `LOGN` | `LoginPage` | | `EXPO` | `ExportSettingPage` |
| `RSHY` | `RecentHistoryPage` | | `USEF` | `UserFactorPage` |
| `MDSP` | `MethodDisplay` | | `ELOR` | `ElementOrderPage` |
| `MUTT` | `MultipleTests` | | `ELSU` | `ElementSuite` |
| `BEAM` | `BeamConfiguration` | | `GMCH` | `GradeMatchPage` |
| `TSTF` | `NotesSettingsPage` | | `DSPL` | `ThemePage` |
| `TEST` | `TestingMenuPage` | | `MAME` | `MainMenuPage` |
| `INME` | `BurgerMenu` | | | |

## 3. Class diagram

The diagram shows the main members only; the headers document the full API.

```mermaid
classDiagram
    direction LR

    class AppInterface {
        +isIMXBuild: bool
        +resultsModel: TestResultListModel*
        +analysis: RemoteAnalysisManager*
        +chemistryTable: ChemistryTableVm*
        +methodListVm: MethodListVm*
        +settings: SettingsManager*
        +connectToMiddleware(address)
        +addRecordto()
        +removeRecord()
        +setSpectrumPoints(series, counts)
        +middlewareConnected()
        +connectionErrorOccurred(error)
    }

    class MiddlewareClient {
        +setServerUrl(url)
        +setRetryInitialConnection(enabled)
        +connectToServer()
        +disconnectFromServer()
        +sendCommand(MiddlewareCommand, params)
        +login(user, password)
        +setCurrentMethod(methodId)
        +handshakeReady()
        +jsonReceived(json)
        +errorOccurred(error)
        -sendFrame(command)
        -scheduleReconnect()
        -onConnectTimeout()
    }

    class RemoteAnalysisManager {
        +userType: QString
        +isLoggedIn: bool
        +results() QList~Model*~
        +login(user, password)
        +logout()
        +addOlderRecords()
        +addNewerRecords()
        +sortTable(role)
        +hasActionPermission(actionId)
        +isActionDisabled(actionId)
        -applyMiddlewarePayload(payload)
        -applyTestResult(params)
        -pumpFetchQueue()
        -finishPagingBatch()
    }

    class TestResultListModel {
        +rowCount(parent)
        +data(index, role)
        +roleNames()
    }

    class ChemistryTableVm {
        +lastSortedColumn: int
        +currentOrder: int
        +sortTable(role)
        +resetSorting()
    }

    class MethodListVm {
        +methodNames: QStringList
        +methodId: QString
        +methodFamily: QString
        +setCurrentMethod(name)
    }

    class SettingsManager {
        +beamConfiguration: QVariantMap
        +exportSettings: QVariantMap
        +notesSettings: QVariantMap
        +gradeMatchSettings: QVariantMap
        +userList: QStringList
        +activeNotesTemplate(name)
    }

    class Model {
        +testId: int
        +header: QString
        +subHeader: QString
        +table: QList~QVariantMap~
        +chartData: QList~quint32~
        +testInfo: QVariantList
        +gradeMatch: QVariantList
        +fromJsonObject(object)
    }

    AppInterface *-- MiddlewareClient
    AppInterface *-- RemoteAnalysisManager
    AppInterface *-- TestResultListModel
    AppInterface *-- ChemistryTableVm
    AppInterface *-- MethodListVm
    AppInterface *-- SettingsManager
    RemoteAnalysisManager --> MiddlewareClient : sends commands
    RemoteAnalysisManager *-- Model : owns results
    TestResultListModel --> RemoteAnalysisManager : reads results
    ChemistryTableVm --> RemoteAnalysisManager : sorting
    MethodListVm --> RemoteAnalysisManager : method selection
```

`AppInterface` copies every received setting from `RemoteAnalysisManager` signals
into `SettingsManager`, which has 19 properties and does not know the transport.

## 4. Connection and middleware protocol

### Connection lifecycle

`AppInterface::connectToMiddleware()` accepts an IP address, `host:port`, or a
`ws://` / `wss://` URL. A bare address becomes `ws://<address>:7860`.

```mermaid
stateDiagram-v2
    [*] --> Disconnected
    Disconnected --> Connecting : connectToServer()
    Connecting --> Handshaking : socket open, greeting sent
    Handshaking --> Ready : "Server ready"
    Connecting --> Failed : error or no answer in 10 s
    Handshaking --> Failed : link lost or no answer in 10 s
    Ready --> Waiting : link lost
    Failed --> Waiting : retry allowed
    Failed --> Disconnected : retry not allowed
    Waiting --> Connecting : after 3 s
    Ready --> Disconnected : disconnectFromServer()
```

- **Limit per attempt:** connecting plus handshake may take 10 s; the attempt is
  then aborted and reported as an error.
- **Retry allowed:** after the first successful handshake, always. Before it, only
  on the device, whose address is fixed and whose middleware may start later
  (`setRetryInitialConnection()`). On the desktop a mistyped address is not retried.
- **New address:** `disconnectFromServer()` stops both timers and aborts a pending
  attempt, so a corrected address is used at once.
- **One gate for traffic:** every command passes through `sendFrame()`, which drops
  it with a warning unless the handshake has completed.

### Commands

Requests are JSON objects `{commandId, id, params}` sent as binary frames. The
answer carries the same `commandId`. The numbers are named in `enum class
MiddlewareCommand` (`include/transport/middlewarecommand.h`).

| Command | Purpose |
| --- | --- |
| 101, 110 | One test result; IDs of the latest tests |
| 301, 317 | Login; user list |
| 403 | Pushed by the middleware: permissions, element order, regions of interest |
| 614 | Batch mode templates |
| 701, 703 | Method list; select the method |
| 722, 723, 725 | Grade libraries; grades by base; tramp libraries |
| 738, 739 | Write / read method display |
| 744, 745 | Read / write grade match |
| 747, 748 | Read / write multiple tests |
| 750, 751, 755, 756, 757 | User factors: list, read one, write one, activate, read active |
| 769, 788 | Read / write notes settings |
| 771, 772 | Read / write beam configuration (test times) |
| 779, 780, 781, 818 | Read / write export settings; export templates; PDF templates |
| 785, 789, 790 | Notes templates: write one, list, read one |
| 792 | Write element order |

## 5. Login and result loading sequence

After the handshake the application only requests the user list. Everything else
waits for a successful login: a rejected PIN sends no further command. Test-result
requests are serialized, so the next ID is requested only after the prior answer
was processed or timed out.

```mermaid
sequenceDiagram
    autonumber
    actor User
    participant QML as QML pages
    participant App as AppInterface
    participant Analysis as RemoteAnalysisManager
    participant Socket as MiddlewareClient
    participant Middleware

    QML->>App: connectToMiddleware(address)
    App->>Socket: setServerUrl() and connectToServer()
    Socket->>Middleware: Open WebSocket
    Socket->>Middleware: "Hi i am a controller"
    Middleware-->>Socket: "Server ready"
    Socket-->>Analysis: handshakeReady()
    Analysis->>Middleware: 317 user list
    Middleware-->>QML: User names for LoginPage

    User->>QML: Selects user, enters PIN
    QML->>Analysis: login(user, PIN)
    Analysis->>Middleware: 301 login
    alt PIN rejected
        Middleware-->>Analysis: 301 with error code
        Analysis-->>QML: invalidPassword()
    else PIN accepted
        Middleware-->>Analysis: 301 with user type
        Analysis-->>QML: loginSuccessful(), opens RecentHistoryPage
        Analysis->>Middleware: 701 method list
        Analysis->>Middleware: 110 latest 25 test IDs
        Middleware-->>Analysis: Method list
        Analysis->>Middleware: 703 select the first method
        Note over Socket,Middleware: 1.5 s later all method settings are requested
        Middleware-->>Analysis: Test IDs
        loop Each queued test ID
            Analysis->>Middleware: 101 test result
            Middleware-->>Analysis: Result
            Analysis->>Analysis: Create Model, insert newest first
            Analysis-->>QML: Rows inserted through TestResultListModel
        end
    end
```

For brevity the diagram omits `MiddlewareClient` for commands after the handshake;
all of them pass through it.

- The first result ends the busy state (`initialDataReady()`); the others load
  while it is shown. A device without tests ends it as well.
- An unanswered result request is skipped after 5 s.
- Login selects the **first method in the list**, which may change the method that
  was active on the device.

### Logout

`logout()` clears the results, fetch queue, paging state, sorting, user type and
permissions. Results and test lists that arrive afterwards are ignored until the
next successful login.

## 6. Settings flow

1. A settings page requests its current settings from `AppInterface.analysis`, for
   example with `refreshBeamConfiguration()`.
2. `RemoteAnalysisManager` forwards the request through `MiddlewareClient` and
   emits the answer as a signal.
3. `AppInterface::wireLegacySignals()` copies the value into `SettingsManager`,
   whose property the page is bound to as `pageData`.
4. The page fills its controls and remembers their values as the unchanged state.
5. Whenever the page is left, by its header buttons or otherwise, `PageManager`
   calls `saveChanges()`. It first takes over the text of the field being edited and
   then calls the page's `doSave()`, only if something was edited. `doSave()` updates the cache and sends the write command.

### Rules of the `SettingsPage` base

Opening and closing a page must never write to the device. `SettingsPage.qml`
enforces this for all settings pages:

| Rule | Implementation |
| --- | --- |
| Nothing is saved before the settings have arrived | `_savedState` stays empty until `pageData` was received |
| Changes are found by comparing the page with itself | `dirty()` compares `editedData()` now and after loading, because the middleware sends some settings in another layout than it accepts |
| Edits are not overwritten by late answers | New `pageData` is ignored while the page has unsaved changes |
| Settings are not saved to another method | `saveChanges()` refuses if the method changed since loading |

A new settings page sets `pageData` and `currentPageData`, fills its controls in
`onDataLoaded` and implements `doSave()`. A page whose edits are not all in
`currentPageData` overrides `editedData()` or `dirty()`, as the notes, user factor
and element order pages do.

### Method change

Selecting a method (`setCurrentMethod()`) clears the cached beam, notes, method
display, multiple test and export settings, sends command 703 and requests the new
settings after 1.5 s. If the method changes again within that time, only the last
refresh is sent.

## 7. Result-model behavior

- `RemoteAnalysisManager` owns each `Model` instance, newest first.
- `TestResultListModel` exposes each result as QML roles: `header`, `subHeader`,
  `dateSubHeader`, `table`, `chartData`, `testInfo`, `gradeMatch`,
  `gradeMatchMessage`, `testErrorInfo`, and `userFactorName`.
- `ChemistryTableVm` delegates sorting to the manager, which sorts the chemistry
  table of each loaded result. The current sorting is also applied to results that
  arrive later.
- `SpectrumChart.qml` displays `chartData`, while `NotesPanel.qml` displays
  `testInfo`.

### Paging window

- At most 25 results are kept (`m_pageSize`). Near the end of the list, swiping
  requests 5 more (`triggerThreshold`); when the batch is complete,
  `finishPagingBatch()` trims the opposite end back to 25.
- Results that the middleware sends by itself are inserted as well, and the oldest
  ones are dropped.
- If the user has paged away from the newest results, a new one is only noted, so
  that the list has no gap. It is loaded when the user pages back.

## 8. Embedded performance and security

- **On-demand overlays:** the image, notes and spectrum overlays of a result are
  created by a `Loader` only while they are shown.
- **Spectrum:** `AppInterface::setSpectrumPoints()` replaces all points in one
  update. On the device the curve is drawn with OpenGL, without software
  antialiasing.
- **Permissions:** they are indexed once per update, not searched on each lookup.
- **Icon font:** it contains only the icons in use. Run
  `script/subset_icon_font.py` after adding an icon to `Styles.icons`; otherwise
  the icon shows as a blank box.
- **PIN protection:** logs show `***` instead of the password. Plain `ws://` sends
  the PIN unencrypted, so connecting to a remote address logs a warning. With the
  CMake option `TERRIER_REQUIRE_TLS_FOR_REMOTE` remote `ws://` addresses are refused.

### Logging

The categories `terrier.app`, `terrier.transport`, `terrier.analysis` and
`terrier.methods` log from *info* level. For debug output of one of them:

```
QT_LOGGING_RULES="terrier.transport.debug=true"
```

## 9. Build and deployment

The project builds with CMake only:

- `CMakeLists.txt` requires Qt 6.5+ `Core`, `Quick`, `Qml`, `Charts`, `Network`,
  and `WebSockets`, and builds a C++17 executable. Without a given build type it
  uses `Release`.
- `qt_add_qml_module` packages all QML/JS files as the `Terrier` QML module and
  registers the C++ types (`AppInterface` singleton, view models) with it.
- `qml/fonts/fonts.qrc` and `qml/images/resource.qrc` package fonts and images
  into the executable.
- The ARM Yocto toolchain defines `PLAT_LINUX_IMX6`. On Linux the executable is
  installed to `/opt/TerrierApplication/bin`.
- `script/build.bat` builds and packages the Windows version.

| CMake option | Default | Effect |
| --- | --- | --- |
| `TERRIER_BUILD_TESTS` | `ON` | Builds the unit tests (host builds only) |
| `TERRIER_REQUIRE_TLS_FOR_REMOTE` | `OFF` | Refuses unencrypted connections to remote devices |

## 10. Tests

The QTest suites run on the host with `ctest`:

| Suite | Covers |
| --- | --- |
| `ModelTest` | `Model` properties and JSON conversion |
| `SettingsManagerTest` | Settings properties and their change signals |
| `MiddlewareClientTest` | Handshake, command frames, retrying, PIN hidden in logs |
| `RemoteAnalysisManagerTest` | Login, logout, loading, paging window, permissions |
| `SettingsPagesTest` | The real pages against a simulated device: no write without an edit, complete write after one |

`SettingsPagesTest` must be extended when a settings page is added.

## 11. Open points

- The settings pages are verified against a simulated device; a check on a real
  device is still to be done.
- The OpenGL spectrum and the automatic first connection have not been tested on
  the i.MX6 yet.
- After a lost connection the link is restored, but the application does not log in
  again or reload settings by itself.
