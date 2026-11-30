#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QVBoxLayout>

#include <rbl_error.h>
#include <rbl_logger.h>

#include <rgl_icon.h>
#include <rgl_message_box.h>

#include "application.h"
#include "cloud_ip_filter_dialog.h"

CloudIpFilterDialog::CloudIpFilterDialog(QWidget *parent)
    : QDialog(parent)
    , ipFilterLoaded(false)
    , requestPending(false)
    , updatingWidgets(false)
{
    this->cloudClient = qobject_cast<Application*>(Application::instance())->getCloudConnectionHandler()->createPrivateClient(this);
    this->cloudClient->setBlocking(false);

    QIcon closeIcon = RIcon::fromFile(":/icons/action/pixmaps/range-close.svg");
    QIcon okIcon = RIcon::fromFile(":/icons/action/pixmaps/range-ok.svg");
    QIcon refreshIcon = RIcon::fromFile(":/icons/cloud/pixmaps/range-refresh.svg");

    this->resize(700,500);

    this->setWindowTitle(tr("Cloud IP filter"));

    QVBoxLayout *mainLayout = new QVBoxLayout;
    this->setLayout(mainLayout);

    QLabel *descriptionLabel = new QLabel(tr("Connections to Cloud are filtered by IP address of the client. "
                                             "A whitelisted address is always allowed and a blacklisted one is always blocked. "
                                             "Any other address is handled according to the mode."));
    descriptionLabel->setWordWrap(true);
    mainLayout->addWidget(descriptionLabel);

    QFormLayout *formLayout = new QFormLayout;
    mainLayout->addLayout(formLayout);

    this->modeComboBox = new QComboBox;
    this->modeComboBox->addItem(tr("Allow all addresses except blacklisted ones"),RHttpAccessFilter::BlockBlacklisted);
    this->modeComboBox->addItem(tr("Allow whitelisted addresses only"),RHttpAccessFilter::AllowWhitelistedOnly);
    formLayout->addRow(tr("Mode") + ":",this->modeComboBox);

    QHBoxLayout *listsLayout = new QHBoxLayout;
    mainLayout->addLayout(listsLayout,1);

    const QString placeholderText(tr("One IP address or subnet per line, for example:") + "\n192.168.1.10\n10.0.0.0/8\nfd00::/8");

    QGroupBox *whitelistGroupBox = new QGroupBox(tr("Whitelist - always allowed"));
    listsLayout->addWidget(whitelistGroupBox);
    QVBoxLayout *whitelistLayout = new QVBoxLayout;
    whitelistGroupBox->setLayout(whitelistLayout);
    this->whitelistEdit = new QPlainTextEdit;
    this->whitelistEdit->setPlaceholderText(placeholderText);
    whitelistLayout->addWidget(this->whitelistEdit);

    QGroupBox *blacklistGroupBox = new QGroupBox(tr("Blacklist - always blocked"));
    listsLayout->addWidget(blacklistGroupBox);
    QVBoxLayout *blacklistLayout = new QVBoxLayout;
    blacklistGroupBox->setLayout(blacklistLayout);
    this->blacklistEdit = new QPlainTextEdit;
    this->blacklistEdit->setPlaceholderText(placeholderText);
    blacklistLayout->addWidget(this->blacklistEdit);

    this->messageLabel = new QLabel;
    this->messageLabel->setWordWrap(true);
    mainLayout->addWidget(this->messageLabel);

    QDialogButtonBox *buttonBox = new QDialogButtonBox;
    mainLayout->addWidget(buttonBox);

    this->refreshButton = new QPushButton(refreshIcon,tr("Refresh"));
    buttonBox->addButton(this->refreshButton,QDialogButtonBox::ResetRole);

    QPushButton *closeButton = new QPushButton(closeIcon,tr("Close"));
    buttonBox->addButton(closeButton,QDialogButtonBox::RejectRole);

    this->applyButton = new QPushButton(okIcon,tr("Apply"));
    buttonBox->addButton(this->applyButton,QDialogButtonBox::ApplyRole);

    QObject::connect(buttonBox,&QDialogButtonBox::rejected,this,&CloudIpFilterDialog::reject);
    QObject::connect(this->refreshButton,&QPushButton::clicked,this,&CloudIpFilterDialog::onRefreshButtonClicked);
    QObject::connect(this->applyButton,&QPushButton::clicked,this,&CloudIpFilterDialog::onApplyButtonClicked);

    QObject::connect(this->modeComboBox,&QComboBox::currentIndexChanged,this,&CloudIpFilterDialog::onRulesEdited);
    QObject::connect(this->whitelistEdit,&QPlainTextEdit::textChanged,this,&CloudIpFilterDialog::onRulesEdited);
    QObject::connect(this->blacklistEdit,&QPlainTextEdit::textChanged,this,&CloudIpFilterDialog::onRulesEdited);

    QObject::connect(this->cloudClient,&RCloudClient::configurationChanged,this,&CloudIpFilterDialog::onClientConfigurationChanged);
    QObject::connect(this->cloudClient,&RCloudClient::ipFilterAvailable,this,&CloudIpFilterDialog::onIpFilterAvailable);
    QObject::connect(this->cloudClient,&RCloudClient::actionFailed,this,&CloudIpFilterDialog::onRequestFailed);
    QObject::connect(this->cloudClient,&RCloudClient::failed,this,&CloudIpFilterDialog::onRequestFailed);

    this->requestIpFilterInfo();
}

void CloudIpFilterDialog::reject()
{
    if (this->confirmDiscard())
    {
        QDialog::reject();
    }
}

void CloudIpFilterDialog::requestIpFilterInfo()
{
    try
    {
        this->requestPending = true;
        this->updateState();
        this->cloudClient->requestIpFilterInfo();
    }
    catch (const RError &rError)
    {
        this->requestPending = false;
        this->updateState();
        RLogger::error("Failed to request IP filter from Cloud. %s\n",rError.getMessage().toUtf8().constData());
        RMessageBox::critical(this,tr("Cloud transfer failed"),tr("Failed to request IP filter rules from Cloud."));
    }
}

void CloudIpFilterDialog::requestIpFilterUpdate(const RHttpAccessFilter &ipFilter)
{
    try
    {
        this->requestPending = true;
        this->updateState();
        this->cloudClient->requestIpFilterUpdate(ipFilter.toJson());
    }
    catch (const RError &rError)
    {
        this->requestPending = false;
        this->updateState();
        RLogger::error("Failed to request IP filter update in Cloud. %s\n",rError.getMessage().toUtf8().constData());
        RMessageBox::critical(this,tr("Cloud transfer failed"),tr("Failed to update IP filter rules in Cloud."));
    }
}

void CloudIpFilterDialog::setWidgets(const RHttpAccessFilter &ipFilter)
{
    // Single addresses are shown without the prefix length the filter adds to them.
    auto toText = [](const QStringList &entries) -> QString
    {
        QStringList lines;
        lines.reserve(entries.size());
        for (const QString &entry : entries)
        {
            QString line(entry);
            if (line.endsWith(QStringLiteral("/32")) && !line.contains(':'))
            {
                line.chop(3);
            }
            else if (line.endsWith(QStringLiteral("/128")))
            {
                line.chop(4);
            }
            lines.append(line);
        }
        return lines.join('\n');
    };

    this->updatingWidgets = true;
    this->modeComboBox->setCurrentIndex(this->modeComboBox->findData(ipFilter.getMode()));
    this->whitelistEdit->setPlainText(toText(ipFilter.getWhitelist()));
    this->blacklistEdit->setPlainText(toText(ipFilter.getBlacklist()));
    this->updatingWidgets = false;
}

RHttpAccessFilter CloudIpFilterDialog::buildIpFilter() const
{
    RHttpAccessFilter ipFilter;
    ipFilter.setMode(RHttpAccessFilter::Mode(this->modeComboBox->currentData().toInt()));
    ipFilter.setWhitelist(CloudIpFilterDialog::readEntries(this->whitelistEdit));
    ipFilter.setBlacklist(CloudIpFilterDialog::readEntries(this->blacklistEdit));
    return ipFilter;
}

bool CloudIpFilterDialog::isModified() const
{
    if (!this->ipFilterLoaded)
    {
        return false;
    }
    try
    {
        const RHttpAccessFilter ipFilter = this->buildIpFilter();
        return (ipFilter.getMode() != this->ipFilter.getMode() ||
                ipFilter.getWhitelist() != this->ipFilter.getWhitelist() ||
                ipFilter.getBlacklist() != this->ipFilter.getBlacklist());
    }
    catch (const RError &)
    {
        return true;
    }
}

bool CloudIpFilterDialog::confirmDiscard()
{
    if (!this->isModified())
    {
        return true;
    }
    return (RMessageBox::question(this,
                                  tr("Discard changes?"),
                                  tr("IP filter rules were changed but not applied. Discard the changes?")) == RMessageBox::Yes);
}

void CloudIpFilterDialog::updateState()
{
    const bool editable = this->ipFilterLoaded && !this->requestPending;

    this->modeComboBox->setEnabled(editable);
    this->whitelistEdit->setReadOnly(!editable);
    this->blacklistEdit->setReadOnly(!editable);
    this->refreshButton->setEnabled(!this->requestPending);

    QString message;
    bool valid = true;

    if (!this->ipFilterLoaded)
    {
        valid = false;
        message = this->requestPending
                ? tr("Loading IP filter rules from Cloud...")
                : tr("IP filter rules could not be loaded from Cloud. Rules can be changed only after they are loaded.");
    }
    else
    {
        const QList<QPair<QString,const QPlainTextEdit*>> lists = {
            { tr("Whitelist"), this->whitelistEdit },
            { tr("Blacklist"), this->blacklistEdit }
        };
        for (const auto &list : lists)
        {
            for (const QString &entry : CloudIpFilterDialog::readEntries(list.second))
            {
                try
                {
                    RHttpAccessFilter::parseSubnet(entry);
                }
                catch (const RError &)
                {
                    valid = false;
                    message = tr("%1: \"%2\" is not a valid IP address or subnet.").arg(list.first,entry);
                    break;
                }
            }
            if (!valid)
            {
                break;
            }
        }

        if (valid && this->modeComboBox->currentData().toInt() == RHttpAccessFilter::AllowWhitelistedOnly)
        {
            if (CloudIpFilterDialog::readEntries(this->whitelistEdit).isEmpty())
            {
                // Would block every client. Cloud refuses it anyway, because it blocks this one too.
                valid = false;
                message = tr("Whitelist is empty, these rules would block every client.");
            }
            else
            {
                message = tr("Only whitelisted addresses can connect to Cloud. Clients on the Cloud server, such as cloud-tool, connect from 127.0.0.1 or ::1.");
            }
        }
    }

    this->messageLabel->setText(message);
    this->messageLabel->setVisible(!message.isEmpty());
    this->applyButton->setEnabled(editable && valid && this->isModified());
}

QStringList CloudIpFilterDialog::readEntries(const QPlainTextEdit *textEdit)
{
    QStringList entries;
    const QStringList lines = textEdit->toPlainText().split('\n');
    for (const QString &line : lines)
    {
        const QString entry = line.trimmed();
        if (!entry.isEmpty())
        {
            entries.append(entry);
        }
    }
    return entries;
}

void CloudIpFilterDialog::onRefreshButtonClicked()
{
    if (this->confirmDiscard())
    {
        this->requestIpFilterInfo();
    }
}

void CloudIpFilterDialog::onApplyButtonClicked()
{
    RHttpAccessFilter ipFilter;
    try
    {
        ipFilter = this->buildIpFilter();
    }
    catch (const RError &rError)
    {
        RMessageBox::warning(this,tr("Invalid IP filter rules"),rError.getMessage());
        return;
    }

    if (ipFilter.getMode() == RHttpAccessFilter::AllowWhitelistedOnly)
    {
        // Cloud refuses rules which would block this client, but not those blocking other clients.
        const QString question = tr("Only whitelisted addresses will be able to connect to Cloud. "
                                    "Every other client will be refused, including cloud-tool and scripts on the Cloud server unless 127.0.0.1 or ::1 is whitelisted.")
                               + "<br/><br/>" + tr("Apply the IP filter rules?");
        if (RMessageBox::question(this,tr("Apply IP filter rules?"),question) != RMessageBox::Yes)
        {
            return;
        }
    }

    this->requestIpFilterUpdate(ipFilter);
}

void CloudIpFilterDialog::onRulesEdited()
{
    if (!this->updatingWidgets)
    {
        this->updateState();
    }
}

void CloudIpFilterDialog::onClientConfigurationChanged()
{
    // Rules of another Cloud must not be applied to this one.
    this->ipFilterLoaded = false;
    this->ipFilter = RHttpAccessFilter();
    this->setWidgets(this->ipFilter);
    this->requestIpFilterInfo();
}

void CloudIpFilterDialog::onIpFilterAvailable(const QJsonObject &ipFilterJson)
{
    this->requestPending = false;
    try
    {
        this->ipFilter = RHttpAccessFilter().updated(ipFilterJson);
        this->ipFilterLoaded = true;
        this->setWidgets(this->ipFilter);
    }
    catch (const RError &rError)
    {
        RLogger::error("Invalid IP filter rules received from Cloud. %s\n",rError.getMessage().toUtf8().constData());
        this->ipFilterLoaded = false;
        this->ipFilter = RHttpAccessFilter();
        this->setWidgets(this->ipFilter);
    }
    this->updateState();
}

void CloudIpFilterDialog::onRequestFailed()
{
    // Cloud connection handler reports the error.
    this->requestPending = false;
    this->updateState();
}
