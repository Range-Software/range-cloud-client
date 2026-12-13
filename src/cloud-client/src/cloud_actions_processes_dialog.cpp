#include <QDialogButtonBox>
#include <QGroupBox>
#include <QPushButton>
#include <QSplitter>
#include <QVBoxLayout>

#include <rbl_error.h>
#include <rbl_logger.h>

#include <rgl_icon.h>

#include "application.h"
#include "cloud_actions_processes_dialog.h"
#include "cloud_actions_tree.h"
#include "cloud_processes_tree.h"

CloudActionsProcessesDialog::CloudActionsProcessesDialog(QWidget *parent)
    : QDialog(parent)
{
    this->cloudClient = qobject_cast<Application*>(Application::instance())->getCloudConnectionHandler()->createPrivateClient(this);
    this->cloudClient->setBlocking(false);

    QIcon closeIcon = RIcon::fromFile(":/icons/action/pixmaps/range-close.svg");

    this->resize(1000,600);

    this->setWindowTitle(tr("Cloud actions and processes"));

    QVBoxLayout *mainLayout = new QVBoxLayout;
    this->setLayout(mainLayout);

    QSplitter *splitter = new QSplitter(Qt::Horizontal);
    splitter->setChildrenCollapsible(false);
    mainLayout->addWidget(splitter,1);

    // Actions

    QGroupBox *actionsWidget = new QGroupBox(tr("Actions"));
    splitter->addWidget(actionsWidget);

    QVBoxLayout *actionsLayout = new QVBoxLayout;
    actionsWidget->setLayout(actionsLayout);

    this->actionsTree = new CloudActionsTree;
    actionsLayout->addWidget(this->actionsTree);

    // Processes

    QGroupBox *processesWidget = new QGroupBox(tr("Processes"));
    splitter->addWidget(processesWidget);

    QVBoxLayout *processesLayout = new QVBoxLayout;
    processesWidget->setLayout(processesLayout);

    this->processesTree = new CloudProcessesTree;
    processesLayout->addWidget(this->processesTree);

    QDialogButtonBox *buttonBox = new QDialogButtonBox;
    mainLayout->addWidget(buttonBox);

    QPushButton *closeButton = new QPushButton(closeIcon, tr("Close"));
    buttonBox->addButton(closeButton,QDialogButtonBox::AcceptRole);

    QObject::connect(buttonBox,&QDialogButtonBox::accepted,this,&QDialog::close);

    // Users and groups are offered when changing the owner of an action or a process.
    QObject::connect(this->cloudClient,&RCloudClient::userListAvailable,this->actionsTree,&CloudActionsTree::onUserListChanged);
    QObject::connect(this->cloudClient,&RCloudClient::groupListAvailable,this->actionsTree,&CloudActionsTree::onGroupListChanged);
    QObject::connect(this->cloudClient,&RCloudClient::userListAvailable,this->processesTree,&CloudProcessesTree::onUserListChanged);
    QObject::connect(this->cloudClient,&RCloudClient::groupListAvailable,this->processesTree,&CloudProcessesTree::onGroupListChanged);
    QObject::connect(this->cloudClient,&RCloudClient::configurationChanged,this,&CloudActionsProcessesDialog::onClientConfigurationChanged);

    this->requestUsersAndGroups();
}

void CloudActionsProcessesDialog::requestUsersAndGroups()
{
    try
    {
        this->cloudClient->requestListUsers();
        this->cloudClient->requestListGroups();
    }
    catch (const RError &rError)
    {
        RLogger::error("Failed to request list of users and user groups from Cloud. %s\n",rError.getMessage().toUtf8().constData());
    }
}

void CloudActionsProcessesDialog::onClientConfigurationChanged()
{
    this->requestUsersAndGroups();
}
