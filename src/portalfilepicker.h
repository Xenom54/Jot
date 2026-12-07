#pragma once

#include <QVariantMap>

#include "filepicker.h"

// The XDG desktop portal file chooser. (Follows Omacut, MIT, David Heinemeier
// Hansson.)
class PortalFilePicker : public FilePicker {
    Q_OBJECT

public:
    explicit PortalFilePicker(QObject *parent = nullptr);

    void openPdf(const QString &folder) override;
    void savePdf(const QUrl &suggestedUrl) override;

private slots:
    void handleResponse(uint response, const QVariantMap &results);

private:
    enum class Action {
        None,
        OpenPdf,
        Save
    };

    void requestFile(const QString &method, const QString &title,
                     QVariantMap options, Action action);
    bool connectToRequestPath(const QString &path);
    void clearPending();

    QString m_pendingPath;
    Action m_pendingAction = Action::None;
};
