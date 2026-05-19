#ifndef ADMINWINDOW_H
#define ADMINWINDOW_H

#include <QDialog>
#include <QJsonObject>
#include "apitypes.h"

class AdminService;
class QTextEdit;
class QLineEdit;

class AdminWindow : public QDialog
{
    Q_OBJECT

public:
    explicit AdminWindow(AdminService *adminService, QWidget *parent = 0);

private slots:
    void loadUsers();
    void loadOnlineUsers();
    void loadActiveMeetings();
    void loadSystemStatus();
    void loadOperationLogs();
    void blacklistUser();
    void unblacklistUser();
    void disableUser();
    void enableUser();
    void kickUser();
    void onRawJsonLoaded(const ApiError &error, const QJsonObject &data);

private:
    AdminService *m_adminService;
    QTextEdit *m_output;
    QLineEdit *m_userIdEdit;
    QString m_currentTitle;
};

#endif
