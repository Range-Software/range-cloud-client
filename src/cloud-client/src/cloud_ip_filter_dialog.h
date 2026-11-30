#ifndef CLOUD_IP_FILTER_DIALOG_H
#define CLOUD_IP_FILTER_DIALOG_H

#include <QComboBox>
#include <QDialog>
#include <QJsonObject>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>

#include <rcl_cloud_client.h>
#include <rcl_http_access_filter.h>

class CloudIpFilterDialog : public QDialog
{
    Q_OBJECT

    protected:

        RCloudClient *cloudClient;

        //! Rules last received from Cloud.
        RHttpAccessFilter ipFilter;
        //! Rules were received from Cloud, so they can be edited and applied.
        bool ipFilterLoaded;
        //! Request is waiting for reply.
        bool requestPending;
        //! Widgets are being filled with received rules.
        bool updatingWidgets;

        QComboBox *modeComboBox;
        QPlainTextEdit *whitelistEdit;
        QPlainTextEdit *blacklistEdit;
        QLabel *messageLabel;
        QPushButton *refreshButton;
        QPushButton *applyButton;

    public:

        //! Constructor.
        explicit CloudIpFilterDialog(QWidget *parent = nullptr);

    protected:

        //! Ask whether unapplied changes may be discarded.
        void reject() override;

    private:

        //! Request IP filter rules.
        void requestIpFilterInfo();

        //! Request IP filter update with edited rules.
        void requestIpFilterUpdate(const RHttpAccessFilter &ipFilter);

        //! Fill widgets with given rules.
        void setWidgets(const RHttpAccessFilter &ipFilter);

        //! Build rules from widgets. Throws RError if any entry is invalid.
        RHttpAccessFilter buildIpFilter() const;

        //! Return true if widgets differ from rules last received from Cloud.
        bool isModified() const;

        //! Ask whether unapplied changes may be discarded. Return true if they may.
        bool confirmDiscard();

        //! Update enabled state of widgets and message.
        void updateState();

        //! Return entries of text edit, one per non-empty line.
        static QStringList readEntries(const QPlainTextEdit *textEdit);

    protected slots:

        //! Refresh button was clicked.
        void onRefreshButtonClicked();

        //! Apply button was clicked.
        void onApplyButtonClicked();

        //! Mode or one of the lists was edited.
        void onRulesEdited();

        //! Cloud client configuration has changed.
        void onClientConfigurationChanged();

        //! IP filter rules are available.
        void onIpFilterAvailable(const QJsonObject &ipFilterJson);

        //! Request has failed.
        void onRequestFailed();

};

#endif // CLOUD_IP_FILTER_DIALOG_H
