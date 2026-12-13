#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include "AndroidFilePicker.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    // 桌面端仍由 QML 的 FileDialog 处理；Android 端用它绕过 FileDialog
    // 丢弃 content:// 选择的问题（见 AndroidFilePicker.h）。
    AndroidFilePicker androidFilePicker;

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("androidFilePicker", &androidFilePicker);
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);
    engine.loadFromModule("MarkQml", "Main");

    return app.exec();
}
