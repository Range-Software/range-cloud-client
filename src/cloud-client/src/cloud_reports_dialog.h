#ifndef CLOUD_REPORTS_DIALOG_H
#define CLOUD_REPORTS_DIALOG_H

#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QDialog>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTreeWidget>

#include <rcl_cloud_client.h>
#include <rcl_report_info.h>

//! Lists reports stored in Cloud, shows their content, downloads them to files and removes them.
class CloudReportsDialog : public QDialog
{
    Q_OBJECT

    protected:

        enum ColumnType
        {
            ColumnReceived = 0,
            ColumnReportType,
            ColumnUser,
            ColumnAddress,
            ColumnSize,
            ColumnComment,
            ColumnId,
            NumberOfColumns
        };

        //! Request which is waiting for reply.
        enum RequestType
        {
            NoRequest = 0,
            ListRequest,
            ViewRequest,
            DownloadRequest,
            RemoveRequest
        };

        RCloudClient *cloudClient;

        RequestType pendingRequest;
        //! Type of requested reports, invalid for all types.
        QVariant requestedType;
        //! IDs of reports being downloaded or removed.
        QList<QUuid> requestedIds;
        //! Destination of the download: file for a single report, directory for more reports.
        QString downloadPath;

        QCheckBox *fromCheckBox;
        QDateEdit *fromDateEdit;
        QCheckBox *toCheckBox;
        QDateEdit *toDateEdit;
        QComboBox *typeComboBox;
        QLineEdit *userEdit;
        QSpinBox *limitSpinBox;
        QTreeWidget *reportsTree;
        QLabel *messageLabel;
        QPushButton *refreshButton;
        QPushButton *viewButton;
        QPushButton *downloadButton;
        QPushButton *removeButton;

    public:

        //! Constructor.
        explicit CloudReportsDialog(QWidget *parent = nullptr);

    private:

        //! Request list of reports matching the filter.
        void requestListReports();

        //! Request content of given reports.
        void requestReportDownload(const QList<QUuid> &reportIds, RequestType requestType);

        //! Request removal of given reports.
        void requestReportRemove(const QList<QUuid> &reportIds);

        //! Build filter from widgets.
        QJsonObject buildFilter() const;

        //! Build filter which selects only given reports.
        static QJsonObject buildIdsFilter(const QList<QUuid> &reportIds);

        //! Return IDs of selected reports.
        QList<QUuid> getSelectedReportIds() const;

        //! Show content of the report.
        void showReport(const RReportInfo &reportInfo);

        //! Write downloaded reports to the chosen destination.
        void saveReports(const QList<RReportInfo> &reports);

        //! Update enabled state of widgets.
        void updateState();

        //! Return column name for given type.
        static QString getColumnName(ColumnType columnType);

        //! Return name of the report type.
        static QString getTypeName(RReportRecord::Type type);

        //! Return name of the file in which the report is stored.
        static QString buildFileName(const QUuid &reportId, const QDateTime &receivedDateTime);

        //! Return report with its details as a text.
        static QString buildText(const RReportInfo &reportInfo);

    protected slots:

        //! Refresh button was clicked.
        void onRefreshButtonClicked();

        //! View button was clicked.
        void onViewButtonClicked();

        //! Download button was clicked.
        void onDownloadButtonClicked();

        //! Remove button was clicked.
        void onRemoveButtonClicked();

        //! Cloud client configuration has changed.
        void onClientConfigurationChanged();

        //! List of reports is available.
        void onReportListAvailable(const QList<RReportInfo> &reports, bool truncated);

        //! Downloaded reports are available.
        void onReportsAvailable(const QList<RReportInfo> &reports, bool truncated);

        //! Reports were removed.
        void onReportsRemoved(const QList<QUuid> &reportIds, bool truncated);

        //! Request has failed.
        void onRequestFailed();

};

#endif // CLOUD_REPORTS_DIALOG_H
