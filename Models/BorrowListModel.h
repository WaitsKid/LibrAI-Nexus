#pragma once

#include <QAbstractListModel>
#include <QDateTime>
#include <QVariantList>
#include <QStringList>
#include <QVector>
#include <qqmlintegration.h>

class BorrowListModel : public QAbstractListModel
{
    Q_OBJECT
    QML_SINGLETON
    QML_NAMED_ELEMENT(BorrowListModel)

    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(QString mode READ mode NOTIFY modeChanged)

    Q_PROPERTY(int pendingCount READ pendingCount NOTIFY summaryChanged)
    Q_PROPERTY(int activeCount READ activeCount NOTIFY summaryChanged)
    Q_PROPERTY(int overdueCount READ overdueCount NOTIFY summaryChanged)
    Q_PROPERTY(int finishedCount READ finishedCount NOTIFY summaryChanged)

    Q_PROPERTY(int borrowRequestCount READ borrowRequestCount NOTIFY summaryChanged)
    Q_PROPERTY(int returnRequestCount READ returnRequestCount NOTIFY summaryChanged)
    Q_PROPERTY(int renewRequestCount READ renewRequestCount NOTIFY summaryChanged)

    Q_PROPERTY(int recordTotalCount READ recordTotalCount NOTIFY summaryChanged)
    Q_PROPERTY(int recordActiveCount READ recordActiveCount NOTIFY summaryChanged)
    Q_PROPERTY(int recordOverdueCount READ recordOverdueCount NOTIFY summaryChanged)
    Q_PROPERTY(int recordReturnedCount READ recordReturnedCount NOTIFY summaryChanged)

public:
    enum Roles {
        RecordIdRole = Qt::UserRole + 1,
        BookIdRole,
        UserIdRole,
        UserNameRole,
        UserAccountRole,
        IsbnRole,
        TitleRole,
        AuthorRole,
        CoverPathRole,
        LocationRole,
        RequestTimeRole,
        ApproveTimeRole,
        BorrowTimeRole,
        DueTimeRole,
        ReturnTimeRole,
        RawStatusRole,
        DisplayStatusRole,
        StatusTextRole,
        StatusToneRole,
        RenewCountRole,
        RejectReasonRole,
        DaysRemainingRole,
        OverdueDaysRole,
        RequestTypeRole,
        RequestTypeTextRole,
        AvailableCountRole,
        TotalCountRole,
        CanReturnRole,
        CanRenewRole,
        OperatorNameRole,
        CanAdminReturnRole
    };
    Q_ENUM(Roles)

    explicit BorrowListModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool busy() const;
    QString lastError() const;
    int count() const;
    QString mode() const;

    int pendingCount() const;
    int activeCount() const;
    int overdueCount() const;
    int finishedCount() const;

    int borrowRequestCount() const;
    int returnRequestCount() const;
    int renewRequestCount() const;

    int recordTotalCount() const;
    int recordActiveCount() const;
    int recordOverdueCount() const;
    int recordReturnedCount() const;

    Q_INVOKABLE void loadMine(const QString &statusFilter = QStringLiteral("all"),
                              const QString &searchText = QString());
    Q_INVOKABLE void loadAudit(const QString &typeFilter = QStringLiteral("all"),
                               const QString &searchText = QString());
    Q_INVOKABLE void loadRecords(const QString &statusFilter = QStringLiteral("all"),
                                 const QString &searchText = QString(),
                                 const QString &startDate = QString(),
                                 const QString &endDate = QString(),
                                 const QString &sortMode = QStringLiteral("latest"));
    Q_INVOKABLE void refresh();
    Q_INVOKABLE QVariantMap get(int row) const;
    Q_INVOKABLE void exportCurrentRecords(const QString &fileUrl);

signals:
    void busyChanged();
    void lastErrorChanged();
    void countChanged();
    void modeChanged();
    void summaryChanged();
    void refreshed();
    void refreshFailed(const QString &message);
    void exportSucceeded(const QString &filePath, const QString &message);
    void exportFailed(const QString &message);

private:
    struct BorrowItem {
        int recordId = 0;
        int bookId = 0;
        int userId = 0;
        QString userName;
        QString userAccount;
        QString isbn;
        QString title;
        QString author;
        QString coverPath;
        QString location;
        QString requestTime;
        QString approveTime;
        QString borrowTime;
        QString dueTime;
        QString returnTime;
        QString rawStatus;
        QString displayStatus;
        QString statusText;
        QString statusTone;
        int renewCount = 0;
        QString rejectReason;
        int daysRemaining = 0;
        int overdueDays = 0;
        QString requestType;
        QString requestTypeText;
        int availableCount = 0;
        int totalCount = 0;
        bool canReturn = false;
        bool canRenew = false;
        QString operatorName;
        bool canAdminReturn = false;
    };

    bool loadCurrentRows();
    bool loadMineRows();
    bool loadAuditRows();
    bool loadRecordRows();
    bool loadMineSummary();
    bool loadAuditSummary();
    bool loadRecordSummary();
    bool validateRecordDates();

    void setBusy(bool busy);
    void setLastError(const QString &message);
    void replaceItems(QVector<BorrowItem> items);
    void resetSummary();

    static QString normalizeCoverPath(const QString &path);
    static QString formatDateTime(const QVariant &value);
    static QString displayStatusFor(const QString &rawStatus, const QDateTime &dueTime);
    static QString statusTextFor(const QString &displayStatus);
    static QString statusToneFor(const QString &displayStatus);
    static QString requestTypeFor(const QString &rawStatus);
    static QString requestTypeTextFor(const QString &requestType);
    static QString csvCell(const QString &value);
    static QVariantMap toMap(const BorrowItem &item);

    QVector<BorrowItem> m_items;
    bool m_busy = false;
    QString m_lastError;
    QString m_mode = QStringLiteral("mine");
    QString m_filter = QStringLiteral("all");
    QString m_searchText;
    QString m_startDate;
    QString m_endDate;
    QString m_sortMode = QStringLiteral("latest");

    int m_pendingCount = 0;
    int m_activeCount = 0;
    int m_overdueCount = 0;
    int m_finishedCount = 0;
    int m_borrowRequestCount = 0;
    int m_returnRequestCount = 0;
    int m_renewRequestCount = 0;
    int m_recordTotalCount = 0;
    int m_recordActiveCount = 0;
    int m_recordOverdueCount = 0;
    int m_recordReturnedCount = 0;
};
