#ifndef CLOUD_ACTIONS_PROCESSES_DIALOG_H
#define CLOUD_ACTIONS_PROCESSES_DIALOG_H

#include <QDialog>

#include <rcl_cloud_client.h>

class CloudActionsTree;
class CloudProcessesTree;

class CloudActionsProcessesDialog : public QDialog
{
    Q_OBJECT

    protected:

        //! Cloud client used to retrieve users and groups which can own actions and processes.
        RCloudClient *cloudClient;

        //! Actions tree.
        CloudActionsTree *actionsTree;
        //! Processes tree.
        CloudProcessesTree *processesTree;

    public:

        //! Constructor.
        explicit CloudActionsProcessesDialog(QWidget *parent = nullptr);

    private:

        //! Request lists of users and groups.
        void requestUsersAndGroups();

    protected slots:

        //! Cloud client configuratin has changed.
        void onClientConfigurationChanged();

};

#endif // CLOUD_ACTIONS_PROCESSES_DIALOG_H
