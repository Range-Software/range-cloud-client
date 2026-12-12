#include <QDialogButtonBox>
#include <QFile>
#include <QFileDialog>
#include <QGroupBox>
#include <QStringDecoder>
#include <QVBoxLayout>

#include <rbl_error.h>
#include <rbl_logger.h>

#include <rcl_report_record.h>

#include <rgl_icon.h>
#include <rgl_message_box.h>

#include "application.h"
#include "cloud_report_submit_dialog.h"

//! Biggest file which can be loaded. Cloud accepts 1 MiB by default, but its limit can be configured.
static constexpr qint64 maxFileSize = 16 * 1024 * 1024;

CloudReportSubmitDialog::CloudReportSubmitDialog(QWidget *parent)
    : QDialog(parent)
    , requestPending(false)
{
    this->cloudClient = qobject_cast<Application*>(Application::instance())->getCloudConnectionHandler()->createPrivateClient(this);
    this->cloudClient->setBlocking(false);

    QIcon closeIcon = RIcon::fromFile(":/icons/action/pixmaps/range-close.svg");
    QIcon openIcon = RIcon::fromFile(":/icons/file/pixmaps/range-open.svg");
    QIcon submitIcon = RIcon::fromFile(":/icons/cloud/pixmaps/range-upload.svg");

    this->resize(700,500);

    this->setWindowTitle(tr("Submit report to Cloud"));

    QVBoxLayout *mainLayout = new QVBoxLayout;
    this->setLayout(mainLayout);

    QGroupBox *reportGroupBox = new QGroupBox(tr("Report"));
    mainLayout->addWidget(reportGroupBox,3);
    QVBoxLayout *reportLayout = new QVBoxLayout;
    reportGroupBox->setLayout(reportLayout);
    this->reportEdit = new QPlainTextEdit;
    this->reportEdit->setPlaceholderText(tr("Write the report or load it from a text file, for example a log."));
    reportLayout->addWidget(this->reportEdit);
    this->loadButton = new QPushButton(openIcon,tr("Load from file"));
    reportLayout->addWidget(this->loadButton,0,Qt::AlignLeft);

    QGroupBox *commentGroupBox = new QGroupBox(tr("Comment (optional)"));
    mainLayout->addWidget(commentGroupBox,1);
    QVBoxLayout *commentLayout = new QVBoxLayout;
    commentGroupBox->setLayout(commentLayout);
    this->commentEdit = new QPlainTextEdit;
    this->commentEdit->setTabChangesFocus(true);
    commentLayout->addWidget(this->commentEdit);

    this->messageLabel = new QLabel;
    this->messageLabel->setWordWrap(true);
    mainLayout->addWidget(this->messageLabel);

    QDialogButtonBox *buttonBox = new QDialogButtonBox;
    mainLayout->addWidget(buttonBox);

    QPushButton *closeButton = new QPushButton(closeIcon,tr("Close"));
    buttonBox->addButton(closeButton,QDialogButtonBox::RejectRole);

    this->submitButton = new QPushButton(submitIcon,tr("Submit"));
    buttonBox->addButton(this->submitButton,QDialogButtonBox::ApplyRole);

    QObject::connect(buttonBox,&QDialogButtonBox::rejected,this,&CloudReportSubmitDialog::reject);
    QObject::connect(this->loadButton,&QPushButton::clicked,this,&CloudReportSubmitDialog::onLoadButtonClicked);
    QObject::connect(this->submitButton,&QPushButton::clicked,this,&CloudReportSubmitDialog::onSubmitButtonClicked);

    QObject::connect(this->reportEdit,&QPlainTextEdit::textChanged,this,&CloudReportSubmitDialog::updateState);
    QObject::connect(this->commentEdit,&QPlainTextEdit::textChanged,this,&CloudReportSubmitDialog::updateState);

    QObject::connect(this->cloudClient,&RCloudClient::reportSubmitted,this,&CloudReportSubmitDialog::onReportSubmitted);
    QObject::connect(this->cloudClient,&RCloudClient::actionFailed,this,&CloudReportSubmitDialog::onRequestFailed);
    QObject::connect(this->cloudClient,&RCloudClient::failed,this,&CloudReportSubmitDialog::onRequestFailed);

    this->updateState();
}

void CloudReportSubmitDialog::reject()
{
    const bool isEmpty = (CloudReportSubmitDialog::textLength(this->reportEdit) == 0 &&
                          CloudReportSubmitDialog::textLength(this->commentEdit) == 0);
    if (isEmpty ||
        RMessageBox::question(this,
                              tr("Discard report?"),
                              tr("Submission of the report was not confirmed by Cloud. Close the window and discard the report?")) == RMessageBox::Yes)
    {
        QDialog::reject();
    }
}

void CloudReportSubmitDialog::updateState()
{
    const int reportLength = CloudReportSubmitDialog::textLength(this->reportEdit);
    const int commentLength = CloudReportSubmitDialog::textLength(this->commentEdit);

    this->reportEdit->setReadOnly(this->requestPending);
    this->commentEdit->setReadOnly(this->requestPending);
    this->loadButton->setEnabled(!this->requestPending);
    this->submitButton->setEnabled(!this->requestPending && reportLength > 0);

    // Limits can be configured in Cloud, so exceeding the default ones is only a warning.
    QString message;
    if (this->requestPending)
    {
        message = tr("Submitting report to Cloud...");
    }
    else if (reportLength > int(RReportRecord::defaultMaxReportLength))
    {
        message = tr("Report has %1 characters. By default Cloud accepts at most %2.").arg(reportLength).arg(RReportRecord::defaultMaxReportLength);
    }
    else if (commentLength > int(RReportRecord::defaultMaxCommentLength))
    {
        message = tr("Comment has %1 characters. By default Cloud accepts at most %2.").arg(commentLength).arg(RReportRecord::defaultMaxCommentLength);
    }
    this->messageLabel->setText(message);
    this->messageLabel->setVisible(!message.isEmpty());
}

int CloudReportSubmitDialog::textLength(const QPlainTextEdit *textEdit)
{
    // Document always ends with a paragraph separator.
    return textEdit->document()->characterCount() - 1;
}

void CloudReportSubmitDialog::onLoadButtonClicked()
{
    const QString fileName = QFileDialog::getOpenFileName(this,
                                                          tr("Load report from file"),
                                                          RApplicationSettings::getLogDir(),
                                                          tr("Text files") + " (*.txt *.log);;" + tr("All files") + " (*)");
    if (fileName.isEmpty())
    {
        return;
    }

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly))
    {
        RLogger::error("Failed to open the file \'%s\'. %s\n",fileName.toUtf8().constData(),file.errorString().toUtf8().constData());
        RMessageBox::critical(this,tr("Failed to load file"),tr("Failed to read file:") + "<pre>" + fileName.toHtmlEscaped() + "</pre>");
        return;
    }
    const QByteArray data = file.read(maxFileSize + 1);
    if (file.error() != QFileDevice::NoError)
    {
        RLogger::error("Failed to read the file \'%s\'. %s\n",fileName.toUtf8().constData(),file.errorString().toUtf8().constData());
        RMessageBox::critical(this,tr("Failed to load file"),tr("Failed to read file:") + "<pre>" + fileName.toHtmlEscaped() + "</pre>");
        return;
    }
    if (data.size() > maxFileSize)
    {
        RMessageBox::warning(this,tr("Failed to load file"),tr("The file is too big to be submitted as a report."));
        return;
    }

    QStringDecoder decoder(QStringDecoder::Utf8,QStringDecoder::Flag::Stateless);
    const QString text = decoder.decode(data);
    if (decoder.hasError() || text.contains(QChar::Null))
    {
        RMessageBox::warning(this,tr("Failed to load file"),tr("The file is not a text file in UTF-8 encoding."));
        return;
    }

    if (CloudReportSubmitDialog::textLength(this->reportEdit) > 0 &&
        RMessageBox::question(this,tr("Replace report?"),tr("Replace the written report with content of the file?")) != RMessageBox::Yes)
    {
        return;
    }
    this->reportEdit->setPlainText(text);
}

void CloudReportSubmitDialog::onSubmitButtonClicked()
{
    RReportRecord reportRecord;
    reportRecord.setType(RReportRecord::User);
    reportRecord.setReport(this->reportEdit->toPlainText());
    reportRecord.setComment(this->commentEdit->toPlainText());

    try
    {
        this->requestPending = true;
        this->updateState();
        this->cloudClient->requestReportSubmit(reportRecord);
    }
    catch (const RError &rError)
    {
        this->requestPending = false;
        this->updateState();
        RLogger::error("Failed to submit report to Cloud. %s\n",rError.getMessage().toUtf8().constData());
        RMessageBox::critical(this,tr("Cloud transfer failed"),tr("Failed to submit report to Cloud."));
    }
}

void CloudReportSubmitDialog::onReportSubmitted(const QString &response)
{
    this->requestPending = false;
    // Response holds ID of the stored report.
    RMessageBox::information(this,tr("Report submitted"),"<p>" + response.toHtmlEscaped() + "</p>");
    this->accept();
}

void CloudReportSubmitDialog::onRequestFailed()
{
    // Cloud connection handler reports the error. Report is kept, so that it can be submitted again.
    if (this->requestPending)
    {
        this->requestPending = false;
        this->updateState();
    }
}
