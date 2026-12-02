qt_add_executable(SettingsManagerLoadTest
    main.cpp
    ../../settingsmanagerprocess.cpp
)

qt_add_resources(SettingsManagerLoadTest "settings"
    PREFIX "/settings"
    BASE "../../settings"
    FILES
        ../../settings/global/factory.json
)

qt_add_resources(SettingsManagerLoadTest "messages"
    PREFIX "/messages"
    BASE "../../../Common/json"
    FILES
        ../../../Common/json/Login.json
)

target_link_libraries(SettingsManagerLoadTest
    PRIVATE
        Qt::Core
        Qt::WebSockets
        Common
)

add_test(NAME SettingsManagerLoadTest COMMAND SettingsManagerLoadTest)
