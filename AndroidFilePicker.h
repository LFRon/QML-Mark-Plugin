#pragma once

#include <QObject>
#include <QUrl>

#ifdef Q_OS_ANDROID
#include <QtCore/private/qjnihelpers_p.h>
#endif

/// Android 端直接接管系统文件选择器的 activity result。
///
/// Qt 6.8 的 QtQuick.Dialogs.FileDialog 会把选择器返回的 content:// URI 当作
/// 不存在的本地文件丢弃（QQuickFileDialog::setSelectedFiles 会做存在性检查），
/// 因此这里绕过 FileDialog，把 URI 原样交给 QML；QFile 的 Android content
/// 文件引擎可以直接读取 content://。
/// @note 只在 UI 线程使用；fileSelected() 的参数可能是 content:// 或 file:// URL。
class AndroidFilePicker : public QObject
#ifdef Q_OS_ANDROID
    , public QtAndroidPrivate::ActivityResultListener
#endif
{
    Q_OBJECT

public:
    explicit AndroidFilePicker(QObject *parent = nullptr);
    ~AndroidFilePicker() override;

    /// 拉起系统文件选择器；结果通过 fileSelected() 或 selectionCanceled() 返回。
    Q_INVOKABLE void openMarkdownFile();

signals:
    void fileSelected(const QUrl &url);
    void selectionCanceled();

#ifdef Q_OS_ANDROID
protected:
    bool handleActivityResult(jint requestCode, jint resultCode, jobject data) override;
#endif

private:
    bool _isPicking = false;
};
