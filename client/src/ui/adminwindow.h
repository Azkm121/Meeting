#ifndef ADMINWINDOW_H
#define ADMINWINDOW_H

#include <QDialog>
#include <QJsonObject>
#include "apitypes.h"

class AdminService;
class QTextEdit;

class AdminWindow : public QDialog
{
    Q_OBJECT

public:
    explicit AdminWindow(AdminService *adminService, QWidget *parent = 0);

private slots:
    void loadOnlineUsers();
    void loadActiveMeetings();
    void loadSystemStatus();
    void loadOperationLogs();
    void onRawJsonLoaded(const ApiError &error, const QJsonObject &data);

private:
    AdminService *m_adminService;
    QTextEdit *m_output;
    QString m_currentTitle;
};

#endif
