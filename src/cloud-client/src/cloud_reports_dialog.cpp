#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonArray>
#include <QSaveFile>
#include <QStandardPaths>
#include <QVBoxLayout>

#include <rbl_error.h>
#include <rbl_logger.h>
#include <rbl_utils.h>

#include <rgl_icon.h>
#include <rgl_message_box.h>
#include <rgl_text_browser_dialog.h>

#include "application.h"
#include "cloud_reports_dialog.h"

static const QString dateTimeFormat = QStringLiteral("yyyy-MM-dd HH:mm:ss");

//! Data roles of the tree items.
static constexpr int ReceivedRole = Qt::UserRole;
static constexpr int SizeRole = Qt::UserRole;
static constexpr int IdRole = Qt::UserRole;

//! Report item, sizes are sorted by their value and not by their text.
class CloudReportItem : public QTreeWidgetItem
{

    private:

        int sizeColumn;

    public:

        explicit CloudReportItem(int sizeColumn)
            : sizeColumn{sizeColumn}
        {
        }

        bool operator <(const QTreeWidgetItem &other) const override
        {
            if (this->treeWidget() && this->treeWidget()->sortColumn() == this->sizeColumn)
            {
                return this->data(this->sizeColumn,SizeRole).toLongLong() < other.data(this->sizeColumn,SizeRole).toLongLong();
            }
            return QTreeWidgetItem::operator <(other);
        }

};

CloudReportsDialog::CloudReportsDialog(QWidget *parent)
    : QDialog(parent)
    , pendingRequest(NoRequest)
{
    this->cloudClient = qobject_cast<Application*>(Application::instance())->getCloudConnectionHandler()->createPrivateClient(this);
    this->cloudClient->setBlocking(false);

    QIcon closeIcon = RIcon::fromFile(":/icons/action/pixmaps/range-close.svg");
    QIcon downloadIcon = RIcon::fromFile(":/icons/cloud/pixmaps/range-download.svg");
    QIcon refreshIcon = RIcon::fromFile(":/icons/cloud/pixmaps/range-refresh.svg");
    QIcon removeIcon = RIcon::fromFile(":/icons/cloud/pixmaps/range-remove.svg");
    QIcon viewIcon = RIcon::fromFile(":/icons/file/pixmaps/range-open.svg");

    this->resize(900,500);

    this->setWindowTitle(tr("Cloud reports"));

    QVBoxLayout *mainLayout = new QVBoxLayout;
    this->setLayout(mainLayout);

    QHBoxLayout *filterLayout = new QHBoxLayout;
    mainLayout->addLayout(filterLayout);

    const QDate currentDate = QDate::currentDate();

    this->fromCheckBox = new QCheckBox(tr("From") + ":");
    filterLayout->addWidget(this->fromCheckBox);
    this->fromDateEdit = new QDateEdit(currentDate.addMonths(-1));
    this->fromDateEdit->setDisplayFormat("yyyy-MM-dd");
    this->fromDateEdit->setCalendarPopup(true);
    filterLayout->addWidget(this->fromDateEdit);

    this->toCheckBox = new QCheckBox(tr("To") + ":");
    filterLayout->addWidget(this->toCheckBox);
    this->toDateEdit = new QDateEdit(currentDate);
    this->toDateEdit->setDisplayFormat("yyyy-MM-dd");
    this->toDateEdit->setCalendarPopup(true);
    filterLayout->addWidget(this->toDateEdit);

    filterLayout->addWidget(new QLabel(tr("Type") + ":"));
    this->typeComboBox = new QComboBox;
    this->typeComboBox->addItem(tr("All types"));
    for (RReportRecord::Type type : { RReportRecord::User, RReportRecord::Crash, RReportRecord::Usage, RReportRecord::Unknown })
    {
        this->typeComboBox->addItem(CloudReportsDialog::getTypeName(type),int(type));
    }
    filterLayout->addWidget(this->typeComboBox);

    filterLayout->addWidget(new QLabel(tr("User") + ":"));
    this->userEdit = new QLineEdit;
    this->userEdit->setPlaceholderText(tr("All users"));
    this->userEdit->setClearButtonEnabled(true);
    filterLayout->addWidget(this->userEdit,1);

    filterLayout->addWidget(new QLabel(tr("Limit") + ":"));
    this->limitSpinBox = new QSpinBox;
    this->limitSpinBox->setRange(1,1000);
    this->limitSpinBox->setValue(100);
    filterLayout->addWidget(this->limitSpinBox);

    QTreeWidgetItem *headerItem = new QTreeWidgetItem;
    for (int type=ColumnReceived;type<NumberOfColumns;type++)
    {
        headerItem->setText(type,CloudReportsDialog::getColumnName(ColumnType(type)));
    }

    this->reportsTree = new QTreeWidget;
    this->reportsTree->setColumnCount(NumberOfColumns);
    this->reportsTree->setHeaderItem(headerItem);
    this->reportsTree->setRootIsDecorated(false);
    this->reportsTree->setUniformRowHeights(true);
    this->reportsTree->setSelectionMode(QAbstractItemView::ExtendedSelection);
    this->reportsTree->setSortingEnabled(true);
    this->reportsTree->sortByColumn(ColumnReceived,Qt::DescendingOrder);
    mainLayout->addWidget(this->reportsTree,1);

    this->messageLabel = new QLabel;
    this->messageLabel->setWordWrap(true);
    mainLayout->addWidget(this->messageLabel);

    QDialogButtonBox *buttonBox = new QDialogButtonBox;
    mainLayout->addWidget(buttonBox);

    this->refreshButton = new QPushButton(refreshIcon,tr("Refresh"));
    // Enter pressed in the filter applies the filter.
    this->refreshButton->setDefault(true);
    buttonBox->addButton(this->refreshButton,QDialogButtonBox::ResetRole);

    this->viewButton = new QPushButton(viewIcon,tr("View"));
    buttonBox->addButton(this->viewButton,QDialogButtonBox::ActionRole);

    this->downloadButton = new QPushButton(downloadIcon,tr("Download"));
    buttonBox->addButton(this->downloadButton,QDialogButtonBox::ActionRole);

    this->removeButton = new QPushButton(removeIcon,tr("Remove"));
    buttonBox->addButton(this->removeButton,QDialogButtonBox::ActionRole);

    QPushButton *closeButton = new QPushButton(closeIcon,tr("Close"));
    buttonBox->addButton(closeButton,QDialogButtonBox::RejectRole);

    QObject::connect(buttonBox,&QDialogButtonBox::rejected,this,&QDialog::reject);
    QObject::connect(this->refreshButton,&QPushButton::clicked,this,&CloudReportsDialog::onRefreshButtonClicked);
    QObject::connect(this->viewButton,&QPushButton::clicked,this,&CloudReportsDialog::onViewButtonClicked);
    QObject::connect(this->downloadButton,&QPushButton::clicked,this,&CloudReportsDialog::onDownloadButtonClicked);
    QObject::connect(this->removeButton,&QPushButton::clicked,this,&CloudReportsDialog::onRemoveButtonClicked);

    QObject::connect(this->fromCheckBox,&QCheckBox::toggled,this,&CloudReportsDialog::updateState);
    QObject::connect(this->toCheckBox,&QCheckBox::toggled,this,&CloudReportsDialog::updateState);
    QObject::connect(this->reportsTree,&QTreeWidget::itemSelectionChanged,this,&CloudReportsDialog::updateState);
    QObject::connect(this->reportsTree,&QTreeWidget::itemDoubleClicked,this,&CloudReportsDialog::onViewButtonClicked);

    QObject::connect(this->cloudClient,&RCloudClient::configurationChanged,this,&CloudReportsDialog::onClientConfigurationChanged);
    QObject::connect(this->cloudClient,&RCloudClient::reportListAvailable,this,&CloudReportsDialog::onReportListAvailable);
    QObject::connect(this->cloudClient,&RCloudClient::reportsAvailable,this,&CloudReportsDialog::onReportsAvailable);
    QObject::connect(this->cloudClient,&RCloudClient::reportsRemoved,this,&CloudReportsDialog::onReportsRemoved);
    QObject::connect(this->cloudClient,&RCloudClient::actionFailed,this,&CloudReportsDialog::onRequestFailed);
    QObject::connect(this->cloudClient,&RCloudClient::failed,this,&CloudReportsDialog::onRequestFailed);

    this->requestListReports();
}

void CloudReportsDialog::requestListReports()
{
    try
    {
        this->pendingRequest = ListRequest;
        this->requestedType = this->typeComboBox->currentData();
        this->messageLabel->setText(tr("Loading list of reports from Cloud..."));
        this->updateState();
        this->cloudClient->requestListReports(this->buildFilter());
    }
    catch (const RError &rError)
    {
        this->onRequestFailed();
        RLogger::error("Failed to request list of reports from Cloud. %s\n",rError.getMessage().toUtf8().constData());
        RMessageBox::critical(this,tr("Cloud transfer failed"),tr("Failed to request list of reports from Cloud."));
    }
}

void CloudReportsDialog::requestReportDownload(const QList<QUuid> &reportIds, RequestType requestType)
{
    try
    {
        this->pendingRequest = requestType;
        this->requestedIds = reportIds;
        this->messageLabel->setText(tr("Downloading reports from Cloud..."));
        this->updateState();
        if (reportIds.size() == 1)
        {
            this->cloudClient->requestReportDownload(reportIds.first());
        }
        else
        {
            this->cloudClient->requestReportDownload(QUuid(),CloudReportsDialog::buildIdsFilter(reportIds));
        }
    }
    catch (const RError &rError)
    {
        this->onRequestFailed();
        RLogger::error("Failed to request report download from Cloud. %s\n",rError.getMessage().toUtf8().constData());
        RMessageBox::critical(this,tr("Cloud transfer failed"),tr("Failed to request report download from Cloud."));
    }
}

void CloudReportsDialog::requestReportRemove(const QList<QUuid> &reportIds)
{
    // Request without any ID must never be sent, Cloud could take it for all reports.
    if (reportIds.isEmpty() || reportIds.contains(QUuid()))
    {
        return;
    }
    try
    {
        this->pendingRequest = RemoveRequest;
        this->requestedIds = reportIds;
        this->messageLabel->setText(tr("Removing reports from Cloud..."));
        this->updateState();
        if (reportIds.size() == 1)
        {
            this->cloudClient->requestReportRemove(reportIds.first());
        }
        else
        {
            this->cloudClient->requestReportRemove(QUuid(),CloudReportsDialog::buildIdsFilter(reportIds));
        }
    }
    catch (const RError &rError)
    {
        this->onRequestFailed();
        RLogger::error("Failed to request report removal from Cloud. %s\n",rError.getMessage().toUtf8().constData());
        RMessageBox::critical(this,tr("Cloud transfer failed"),tr("Failed to request report removal from Cloud."));
    }
}

QJsonObject CloudReportsDialog::buildIdsFilter(const QList<QUuid> &reportIds)
{
    QJsonArray idsArray;
    for (const QUuid &reportId : reportIds)
    {
        idsArray.append(reportId.toString(QUuid::WithoutBraces));
    }
    QJsonObject filterJson;
    filterJson["ids"] = idsArray;
    filterJson["limit"] = idsArray.size();
    return filterJson;
}

QJsonObject CloudReportsDialog::buildFilter() const
{
    QJsonObject filterJson;
    // Days are chosen in local time, Cloud may be in a different time zone.
    if (this->fromCheckBox->isChecked())
    {
        filterJson["from"] = this->fromDateEdit->date().startOfDay().toUTC().toString(Qt::ISODateWithMs);
    }
    if (this->toCheckBox->isChecked())
    {
        filterJson["to"] = this->toDateEdit->date().endOfDay().toUTC().toString(Qt::ISODateWithMs);
    }
    if (const QVariant type = this->typeComboBox->currentData(); type.isValid())
    {
        filterJson["type"] = RReportRecord::typeToKey(RReportRecord::Type(type.toInt()));
    }
    const QString user = this->userEdit->text().trimmed();
    if (!user.isEmpty())
    {
        filterJson["user"] = user;
    }
    filterJson["limit"] = this->limitSpinBox->value();
    return filterJson;
}

QList<QUuid> CloudReportsDialog::getSelectedReportIds() const
{
    QList<QUuid> reportIds;
    const QList<QTreeWidgetItem*> selectedItems = this->reportsTree->selectedItems();
    for (const QTreeWidgetItem *selectedItem : selectedItems)
    {
        reportIds.append(selectedItem->data(ColumnId,IdRole).toUuid());
    }
    return reportIds;
}

void CloudReportsDialog::showReport(const RReportInfo &reportInfo)
{
    const QString description = tr("Report from %1 received %2")
                                    .arg("<b>" + reportInfo.getUser().toHtmlEscaped() + "</b>",
                                         "<b>" + reportInfo.getReceivedDateTime().toLocalTime().toString(dateTimeFormat) + "</b>");
    RTextBrowserDialog textBrowserDialog(tr("Report"),description,CloudReportsDialog::buildText(reportInfo),this);
    textBrowserDialog.exec();
}

void CloudReportsDialog::saveReports(const QList<RReportInfo> &reports)
{
    const bool singleFile = (this->requestedIds.size() == 1);
    int nSaved = 0;
    QStringList failedFiles;

    for (const RReportInfo &reportInfo : reports)
    {
        // Only reports which were asked for have a destination.
        if (!this->requestedIds.contains(reportInfo.getId()))
        {
            continue;
        }

        const QString filePath = singleFile
                               ? this->downloadPath
                               : QDir(this->downloadPath).filePath(CloudReportsDialog::buildFileName(reportInfo.getId(),reportInfo.getReceivedDateTime()));

        const QByteArray data = CloudReportsDialog::buildText(reportInfo).toUtf8();
        QSaveFile file(filePath);
        if (file.open(QIODevice::WriteOnly) && file.write(data) == data.size() && file.commit())
        {
            RLogger::info("Report was saved to file \'%s\'\n",filePath.toUtf8().constData());
            nSaved++;
        }
        else
        {
            RLogger::error("Failed to save report to file \'%s\'. %s\n",
                           filePath.toUtf8().constData(),
                           file.errorString().toUtf8().constData());
            failedFiles.append(filePath);
        }
    }

    this->messageLabel->setText(tr("Saved reports: %1 of %2").arg(nSaved).arg(this->requestedIds.size()));

    if (!failedFiles.isEmpty())
    {
        RMessageBox::critical(this,
                              tr("Failed to save reports"),
                              tr("Failed to write files:") + "<pre>" + failedFiles.join('\n').toHtmlEscaped() + "</pre>");
    }
    else if (nSaved < this->requestedIds.size())
    {
        RMessageBox::warning(this,
                             tr("Reports are missing"),
                             tr("Cloud did not return all selected reports. Refresh the list or select fewer reports at once."));
    }
}

void CloudReportsDialog::updateState()
{
    const bool idle = (this->pendingRequest == NoRequest);
    const qsizetype nSelected = this->reportsTree->selectedItems().size();

    this->fromDateEdit->setEnabled(this->fromCheckBox->isChecked());
    this->toDateEdit->setEnabled(this->toCheckBox->isChecked());
    this->refreshButton->setEnabled(idle);
    this->viewButton->setEnabled(idle && nSelected == 1);
    this->downloadButton->setEnabled(idle && nSelected > 0);
    this->removeButton->setEnabled(idle && nSelected > 0);
}

QString CloudReportsDialog::getColumnName(ColumnType columnType)
{
    switch (columnType)
    {
        case ColumnReceived:   return tr("Received");
        case ColumnReportType: return tr("Type");
        case ColumnUser:       return tr("User");
        case ColumnAddress:    return tr("Address");
        case ColumnSize:       return tr("Size");
        case ColumnComment:    return tr("Comment");
        case ColumnId:         return tr("ID");
        default:                return QString();
    }
}

QString CloudReportsDialog::getTypeName(RReportRecord::Type type)
{
    switch (type)
    {
        case RReportRecord::User:  return tr("User report");
        case RReportRecord::Crash: return tr("Crash report");
        case RReportRecord::Usage: return tr("Usage report");
        default:                   return tr("Unknown");
    }
}

QString CloudReportsDialog::buildFileName(const QUuid &reportId, const QDateTime &receivedDateTime)
{
    return QString("report-%1-%2.txt").arg(receivedDateTime.toLocalTime().toString("yyyyMMdd-HHmmss"),
                                           reportId.toString(QUuid::WithoutBraces));
}

QString CloudReportsDialog::buildText(const RReportInfo &reportInfo)
{
    // Not translated, so that files do not depend on language of the application.
    const RReportRecord &record = reportInfo.getRecord();
    const QString separator = QString(80,'-') + '\n';
    return "ID:       " + reportInfo.getId().toString(QUuid::WithoutBraces) + '\n'
         + "Type:     " + RReportRecord::typeToKey(record.getType()) + '\n'
         + "User:     " + reportInfo.getUser() + '\n'
         + "Address:  " + reportInfo.getAddress() + '\n'
         + "Created:  " + QDateTime::fromSecsSinceEpoch(record.getCreationDateTime()).toString(dateTimeFormat) + '\n'
         + "Received: " + reportInfo.getReceivedDateTime().toLocalTime().toString(dateTimeFormat) + '\n'
         + '\n' + "Comment\n" + separator + record.getComment() + '\n'
         + '\n' + "Report\n" + separator + record.getReport() + '\n';
}

void CloudReportsDialog::onRefreshButtonClicked()
{
    this->requestListReports();
}

void CloudReportsDialog::onViewButtonClicked()
{
    const QList<QUuid> reportIds = this->getSelectedReportIds();
    if (this->pendingRequest == NoRequest && reportIds.size() == 1)
    {
        this->requestReportDownload(reportIds,ViewRequest);
    }
}

void CloudReportsDialog::onDownloadButtonClicked()
{
    const QList<QUuid> reportIds = this->getSelectedReportIds();
    if (this->pendingRequest != NoRequest || reportIds.isEmpty())
    {
        return;
    }

    const QString defaultDirectory = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    QString path;
    if (reportIds.size() == 1)
    {
        const QDateTime receivedDateTime = this->reportsTree->selectedItems().constFirst()->data(ColumnReceived,ReceivedRole).toDateTime();
        path = QFileDialog::getSaveFileName(this,
                                            tr("Save report"),
                                            QDir(defaultDirectory).filePath(CloudReportsDialog::buildFileName(reportIds.first(),receivedDateTime)),
                                            tr("Text files") + " (*.txt)");
    }
    else
    {
        path = QFileDialog::getExistingDirectory(this,tr("Save reports to folder"),defaultDirectory);
    }
    if (path.isEmpty())
    {
        return;
    }

    this->downloadPath = path;
    this->requestReportDownload(reportIds,DownloadRequest);
}

void CloudReportsDialog::onRemoveButtonClicked()
{
    const QList<QUuid> reportIds = this->getSelectedReportIds();
    if (this->pendingRequest != NoRequest || reportIds.isEmpty())
    {
        return;
    }

    static constexpr qsizetype maxListed = 10;
    const QList<QTreeWidgetItem*> selectedItems = this->reportsTree->selectedItems();

    QString question = tr("Are you sure you want to remove selected reports from Cloud? Removed reports cannot be restored.");
    question += "<br/><br/>" + tr("Number of reports: %1").arg(reportIds.size()) + "<ul>";
    for (const QTreeWidgetItem *selectedItem : selectedItems.first(qMin(maxListed,selectedItems.size())))
    {
        question += "<li>" + selectedItem->text(ColumnReceived) + " " + selectedItem->text(ColumnUser).toHtmlEscaped()
                  + " <tt>" + selectedItem->text(ColumnId) + "</tt></li>";
    }
    if (selectedItems.size() > maxListed)
    {
        question += "<li>...</li>";
    }
    question += "</ul>";
    if (RMessageBox::question(this,tr("Remove reports?"),question) != RMessageBox::Yes)
    {
        return;
    }

    this->requestReportRemove(reportIds);
}

void CloudReportsDialog::onClientConfigurationChanged()
{
    // Reports of another Cloud can not be downloaded from this one.
    this->reportsTree->clear();
    this->requestListReports();
}

void CloudReportsDialog::onReportListAvailable(const QList<RReportInfo> &reports, bool truncated)
{
    this->pendingRequest = NoRequest;

    const QList<QUuid> selectedIds = this->getSelectedReportIds();

    this->reportsTree->clear();

    QList<QTreeWidgetItem*> items;
    items.reserve(reports.size());
    for (const RReportInfo &reportInfo : reports)
    {
        // Cloud which does not know the report type ignores it in the filter and returns all types.
        if (this->requestedType.isValid() && reportInfo.getRecord().getType() != this->requestedType.toInt())
        {
            continue;
        }
        QTreeWidgetItem *item = new CloudReportItem(ColumnSize);
        item->setText(ColumnReceived,reportInfo.getReceivedDateTime().toLocalTime().toString(dateTimeFormat));
        item->setData(ColumnReceived,ReceivedRole,reportInfo.getReceivedDateTime());
        item->setText(ColumnReportType,CloudReportsDialog::getTypeName(reportInfo.getRecord().getType()));
        item->setText(ColumnUser,reportInfo.getUser());
        item->setText(ColumnAddress,reportInfo.getAddress());
        item->setText(ColumnSize,RUtil::readableBytes(reportInfo.getSize()));
        item->setData(ColumnSize,SizeRole,reportInfo.getSize());
        item->setText(ColumnComment,reportInfo.getRecord().getComment().simplified());
        item->setText(ColumnId,reportInfo.getId().toString(QUuid::WithoutBraces));
        item->setData(ColumnId,IdRole,reportInfo.getId());
        items.append(item);
    }
    this->reportsTree->addTopLevelItems(items);

    for (QTreeWidgetItem *item : std::as_const(items))
    {
        item->setSelected(selectedIds.contains(item->data(ColumnId,IdRole).toUuid()));
    }
    for (int column=ColumnReceived;column<ColumnComment;column++)
    {
        this->reportsTree->resizeColumnToContents(column);
    }
    this->reportsTree->setColumnWidth(ColumnComment,250);

    QString message = tr("Number of reports: %1").arg(items.size());
    if (truncated)
    {
        message += ". " + tr("More reports match the filter. Narrow the filter or increase the limit.");
    }
    this->messageLabel->setText(message);
    this->updateState();
}

void CloudReportsDialog::onReportsAvailable(const QList<RReportInfo> &reports, bool truncated)
{
    // Missing reports are found by their ID.
    Q_UNUSED(truncated);

    const RequestType requestType = this->pendingRequest;
    if (requestType != ViewRequest && requestType != DownloadRequest)
    {
        return;
    }
    this->pendingRequest = NoRequest;
    this->messageLabel->clear();
    this->updateState();

    if (requestType == DownloadRequest)
    {
        this->saveReports(reports);
    }
    else if (!reports.isEmpty())
    {
        this->showReport(reports.first());
    }
    else
    {
        RMessageBox::warning(this,tr("Report not found"),tr("The report is no longer stored in Cloud."));
    }
}

void CloudReportsDialog::onReportsRemoved(const QList<QUuid> &reportIds, bool truncated)
{
    // Reports which were not removed are found by their ID.
    Q_UNUSED(truncated);

    if (this->pendingRequest != RemoveRequest)
    {
        return;
    }
    this->pendingRequest = NoRequest;

    for (int i=this->reportsTree->topLevelItemCount()-1;i>=0;i--)
    {
        if (reportIds.contains(this->reportsTree->topLevelItem(i)->data(ColumnId,IdRole).toUuid()))
        {
            delete this->reportsTree->takeTopLevelItem(i);
        }
    }

    RLogger::info("Reports removed from Cloud: %d of %d\n",int(reportIds.size()),int(this->requestedIds.size()));
    this->messageLabel->setText(tr("Removed reports: %1 of %2").arg(reportIds.size()).arg(this->requestedIds.size()));
    this->updateState();

    if (reportIds.size() < this->requestedIds.size())
    {
        RMessageBox::warning(this,
                             tr("Reports were not removed"),
                             tr("Cloud did not remove all selected reports. Refresh the list to see which reports are still stored."));
    }
}

void CloudReportsDialog::onRequestFailed()
{
    // Cloud connection handler reports the error.
    if (this->pendingRequest == NoRequest)
    {
        return;
    }
    switch (this->pendingRequest)
    {
        case ListRequest:
            this->messageLabel->setText(tr("List of reports could not be loaded from Cloud."));
            break;
        case RemoveRequest:
            this->messageLabel->setText(tr("Removal of reports was not confirmed by Cloud. Refresh the list to see which reports are still stored."));
            break;
        default:
            this->messageLabel->setText(tr("Reports could not be downloaded from Cloud."));
            break;
    }
    this->pendingRequest = NoRequest;
    this->updateState();
}
