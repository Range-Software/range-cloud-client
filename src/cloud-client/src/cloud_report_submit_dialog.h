#ifndef CLOUD_REPORT_SUBMIT_DIALOG_H
#define CLOUD_REPORT_SUBMIT_DIALOG_H

#include <QDialog>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>

#include <rcl_cloud_client.h>

//! Submits a report, written by the user or loaded from a text file, to Cloud.
class CloudReportSubmitDialog : public QDialog
{
    Q_OBJECT

    protected:

        RCloudClient *cloudClient;

        //! Request is waiting for reply.
        bool requestPending;

        QPlainTextEdit *reportEdit;
        QPlainTextEdit *commentEdit;
        QLabel *messageLabel;
        QPushButton *loadButton;
        QPushButton *submitButton;

    public:

        //! Constructor.
        explicit CloudReportSubmitDialog(QWidget *parent = nullptr);

    protected:

        //! Ask whether report which was not submitted may be discarded.
        void reject() override;

    private:

        //! Update enabled state of widgets and message.
        void updateState();

        //! Return number of characters in the text edit.
        static int textLength(const QPlainTextEdit *textEdit);

    protected slots:

        //! Load button was clicked.
        void onLoadButtonClicked();

        //! Submit button was clicked.
        void onSubmitButtonClicked();

        //! Report was submitted.
        void onReportSubmitted(const QString &response);

        //! Request has failed.
        void onRequestFailed();

};

#endif // CLOUD_REPORT_SUBMIT_DIALOG_H
