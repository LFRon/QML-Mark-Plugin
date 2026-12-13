#include "AndroidFilePicker.h"

#ifdef Q_OS_ANDROID
#include <QJniObject>

namespace {
constexpr jint kOpenDocumentRequestCode = 0x4D44;
constexpr jint kActivityResultOk = -1;

QJniObject resultUri(jobject data)
{
    if (!data)
        return {};

    const QJniObject intent = QJniObject::fromLocalRef(data);
    const QJniObject uri = intent.callObjectMethod("getData", "()Landroid/net/Uri;");
    if (uri.isValid())
        return uri;

    // 部分选择器把单选结果放在 ClipData 而不是 Intent.data 里。
    const QJniObject clipData =
        intent.callObjectMethod("getClipData", "()Landroid/content/ClipData;");
    if (!clipData.isValid() || clipData.callMethod<jint>("getItemCount") < 1)
        return {};

    const QJniObject item = clipData.callObjectMethod(
        "getItemAt", "(I)Landroid/content/ClipData$Item;", 0);
    return item.callObjectMethod("getUri", "()Landroid/net/Uri;");
}
} // namespace
#endif

AndroidFilePicker::AndroidFilePicker(QObject *parent)
    : QObject(parent)
{
#ifdef Q_OS_ANDROID
    // 注册一次、常驻；结果分发期间持锁，不能在 handleActivityResult 里注销。
    QtAndroidPrivate::registerActivityResultListener(this);
#endif
}

AndroidFilePicker::~AndroidFilePicker()
{
#ifdef Q_OS_ANDROID
    QtAndroidPrivate::unregisterActivityResultListener(this);
#endif
}

void AndroidFilePicker::openMarkdownFile()
{
#ifdef Q_OS_ANDROID
    if (_isPicking)
        return;
    _isPicking = true;

    const QJniObject action = QJniObject::fromString(
        QStringLiteral("android.intent.action.OPEN_DOCUMENT"));
    const QJniObject intent("android/content/Intent", "(Ljava/lang/String;)V", action.object());
    if (!intent.isValid()) {
        _isPicking = false;
        emit selectionCanceled();
        return;
    }

    const QJniObject openable =
        QJniObject::fromString(QStringLiteral("android.intent.category.OPENABLE"));
    intent.callObjectMethod("addCategory", "(Ljava/lang/String;)Landroid/content/Intent;",
                            openable.object());
    const QJniObject mimeType = QJniObject::fromString(QStringLiteral("*/*"));
    intent.callObjectMethod("setType", "(Ljava/lang/String;)Landroid/content/Intent;",
                            mimeType.object());

    // 结果只投递给已注册的监听者；监听在构造时注册一次，避免与结果分发互斥锁重入。
    const QJniObject activity = QtAndroidPrivate::activity();
    activity.callMethod<void>(
        "startActivityForResult", "(Landroid/content/Intent;I)V",
        intent.object(), kOpenDocumentRequestCode);
#endif
}

#ifdef Q_OS_ANDROID
bool AndroidFilePicker::handleActivityResult(jint requestCode, jint resultCode, jobject data)
{
    if (requestCode != kOpenDocumentRequestCode)
        return false;

    _isPicking = false;

    const QJniObject uri = resultCode == kActivityResultOk ? resultUri(data) : QJniObject();
    if (!uri.isValid()) {
        emit selectionCanceled();
        return true;
    }

    const QJniObject uriString = uri.callObjectMethod("toString", "()Ljava/lang/String;");
    emit fileSelected(QUrl(uriString.toString()));
    return true;
}
#endif
