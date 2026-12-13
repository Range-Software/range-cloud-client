#include <QString>
#include <QFileDialog>
#include <QThread>
#include <QMessageBox>

#include <rbl_error.h>
#include <rbl_logger.h>
#include <rbl_utils.h>

#include <rgl_application_settings_dialog.h>
#include <rgl_desktop_services.h>
#include <rgl_help_dialog.h>
#include <rgl_message_box.h>
#include <rgl_release_notes_dialog.h>
#include <rgl_software_manager_dialog.h>
#include <rgl_text_browser_dialog.h>

#include "application.h"
#include "action.h"
#include "cloud_ip_filter_dialog.h"
#include "cloud_actions_processes_dialog.h"
#include "cloud_report_submit_dialog.h"
#include "cloud_reports_dialog.h"
#include "cloud_session_manager_dialog.h"
#include "cloud_statistics_dialog.h"
#include "main_window.h"

Action::Action(RAction::Definition definition, QObject *parent)
    : RAction{definition,parent}
{
}

QString Action::getGroupName(GroupType groupType)
{
    switch (groupType)
    {
        case ACTION_GROUP_APPLICATION: return QObject::tr("Application");
        case ACTION_GROUP_SESSION:     return QObject::tr("Session");
        case ACTION_GROUP_VIEW:        return QObject::tr("View");
        case ACTION_GROUP_EDIT:        return QObject::tr("Edit");
        case ACTION_GROUP_DEBUG:       return QObject::tr("Debug");
        case ACTION_GROUP_CLOUD:       return QObject::tr("Cloud");
        default: return QString();
    }
}

QString Action::getName(Type type)
{
    switch (type)
    {
        case ACTION_APPLICATION_FOLDER_CERT:    return "application-folder_cert";
        case ACTION_APPLICATION_FOLDER_DATA:    return "application-folder_data";
        case ACTION_APPLICATION_FOLDER_LOG:     return "application-folder_log";
        case ACTION_APPLICATION_FOLDER_SESSION: return "application-folder_session";
        case ACTION_APPLICATION_FOLDER_TMP:     return "application-folder_tmp";
        case ACTION_APPLICATION_SETTINGS:      return "application-settings";
        case ACTION_APPLICATION_RIBBON_LAYOUT: return "application-ribbon_layout";
        case ACTION_APPLICATION_RIBBON_COMPACT: return "application-ribbon_compact";
        case ACTION_APPLICATION_UPDATE:        return "application-update";
        case ACTION_APPLICATION_ABOUT:         return "application-about";
        case ACTION_APPLICATION_ABOUT_QT:      return "application-about_qt";
        case ACTION_APPLICATION_LICENSE:       return "application-license";
        case ACTION_APPLICATION_RELEASE_NOTES: return "application-release_notes";
        case ACTION_APPLICATION_HELP:          return "application-help";
        case ACTION_APPLICATION_QUIT:          return "application-quit";
        case ACTION_CLOUD_SESSION_MANAGER:     return "cloud-manager";
        case ACTION_CLOUD_STATISTICS:          return "cloud-statistics";
        case ACTION_CLOUD_IP_FILTER:           return "cloud-ip_filter";
        case ACTION_CLOUD_REPORTS:             return "cloud-reports";
        case ACTION_CLOUD_REPORT_SUBMIT:       return "cloud-report_submit";
        case ACTION_CLOUD_ACTIONS_PROCESSES:   return "cloud-actions_processes";
        default: return QString();
    }
}

QList<Action::GroupType> Action::getGroupTypes(GroupTypeMask groupTypeMask)
{
    QList<Action::GroupType> groupTypes;

    if (groupTypeMask & ACTION_GROUP_APPLICATION) groupTypes.append(ACTION_GROUP_APPLICATION);
    if (groupTypeMask & ACTION_GROUP_SESSION) groupTypes.append(ACTION_GROUP_SESSION);
    if (groupTypeMask & ACTION_GROUP_VIEW) groupTypes.append(ACTION_GROUP_VIEW);
    if (groupTypeMask & ACTION_GROUP_EDIT) groupTypes.append(ACTION_GROUP_EDIT);
    if (groupTypeMask & ACTION_GROUP_DEBUG) groupTypes.append(ACTION_GROUP_DEBUG);
    if (groupTypeMask & ACTION_GROUP_CLOUD) groupTypes.append(ACTION_GROUP_CLOUD);

    return groupTypes;
}

QList<RAction::Definition> Action::generateActionDefinitionList()
{
    QList<RAction::Definition> actionDef;

    actionDef.resize(ACTION_N_TYPES);

    actionDef[ACTION_SEPARATOR] = RAction::definition();
    Action::regDef(actionDef, ACTION_GROUP_APPLICATION, ACTION_APPLICATION_FOLDER_CERT, tr("Certificates"), tr("Open certificates folder in file browser."), "", ":/icons/file/pixmaps/range-open.svg", static_cast<PointerToMemberTrigger>(&Action::onFolderCert));
    Action::regDef(actionDef, ACTION_GROUP_APPLICATION, ACTION_APPLICATION_FOLDER_DATA, tr("Data"), tr("Open data folder in file browser."), "", ":/icons/file/pixmaps/range-open.svg", static_cast<PointerToMemberTrigger>(&Action::onFolderData));
    Action::regDef(actionDef, ACTION_GROUP_APPLICATION, ACTION_APPLICATION_FOLDER_LOG, tr("Logs"), tr("Open log folder in file browser."), "", ":/icons/file/pixmaps/range-open.svg", static_cast<PointerToMemberTrigger>(&Action::onFolderLog));
    Action::regDef(actionDef, ACTION_GROUP_APPLICATION, ACTION_APPLICATION_FOLDER_SESSION, tr("Sessions"), tr("Open session folder in file browser."), "", ":/icons/file/pixmaps/range-open.svg", static_cast<PointerToMemberTrigger>(&Action::onFolderSession));
    Action::regDef(actionDef, ACTION_GROUP_APPLICATION, ACTION_APPLICATION_FOLDER_TMP, tr("Temporary files"), tr("Open temporary files folder in file browser."), "", ":/icons/file/pixmaps/range-open.svg", static_cast<PointerToMemberTrigger>(&Action::onFolderTmp));
    Action::regDef(actionDef, ACTION_GROUP_APPLICATION, ACTION_APPLICATION_SETTINGS, tr("Application settings"), "", "Ctrl+A", ":/icons/application/pixmaps/range-settings.svg", static_cast<PointerToMemberTrigger>(&Action::onApplicationSettings), QAction::PreferencesRole);
    Action::regDef(actionDef, ACTION_GROUP_APPLICATION, ACTION_APPLICATION_RIBBON_LAYOUT, tr("Ribbon layout"), tr("Show commands in a ribbon instead of menus and tool bars."), "", ":/icons/application/pixmaps/range-ribbon_layout.svg", static_cast<PointerToMemberToggle>(&Action::onApplicationRibbonLayout));
    Action::regDef(actionDef, ACTION_GROUP_APPLICATION, ACTION_APPLICATION_RIBBON_COMPACT, tr("Compact ribbon"), tr("Show the ribbon in less vertical space, with smaller buttons and no group titles."), "", ":/icons/application/pixmaps/range-ribbon_compact.svg", static_cast<PointerToMemberToggle>(&Action::onApplicationRibbonCompact));
    Action::regDef(actionDef, ACTION_GROUP_APPLICATION, ACTION_APPLICATION_UPDATE, tr("Check for update"), "", "", ":/icons/application/pixmaps/range-update.svg", static_cast<PointerToMemberTrigger>(&Action::onUpdate));
    Action::regDef(actionDef, ACTION_GROUP_APPLICATION, ACTION_APPLICATION_ABOUT, tr("About"), "", "F1", ":/icons/application/pixmaps/range-about.svg", static_cast<PointerToMemberTrigger>(&Action::onAbout), QAction::AboutRole);
    Action::regDef(actionDef, ACTION_GROUP_APPLICATION, ACTION_APPLICATION_ABOUT_QT, tr("About Qt"), "", "", ":/icons/application/pixmaps/range-qt.svg", static_cast<PointerToMemberTrigger>(&Action::onAboutQt), QAction::AboutQtRole);
    Action::regDef(actionDef, ACTION_GROUP_APPLICATION, ACTION_APPLICATION_LICENSE, tr("License"), "", "", ":/icons/application/pixmaps/range-license.svg", static_cast<PointerToMemberTrigger>(&Action::onLicense));
    Action::regDef(actionDef, ACTION_GROUP_APPLICATION, ACTION_APPLICATION_RELEASE_NOTES, tr("Release notes"), "", "", ":/icons/application/pixmaps/range-release_notes.svg", static_cast<PointerToMemberTrigger>(&Action::onReleaseNotes));
    Action::regDef(actionDef, ACTION_GROUP_APPLICATION, ACTION_APPLICATION_HELP, tr("Help"), "", "Ctrl+H", ":/icons/application/pixmaps/range-help.svg", static_cast<PointerToMemberTrigger>(&Action::onHelp));
    Action::regDef(actionDef, ACTION_GROUP_APPLICATION, ACTION_APPLICATION_QUIT, tr("Quit"), "", "Q", ":/icons/application/pixmaps/range-quit.svg", static_cast<PointerToMemberTrigger>(&Action::onQuit), QAction::QuitRole);
    Action::regDef(actionDef, ACTION_GROUP_SESSION, ACTION_CLOUD_SESSION_MANAGER, tr("Session manager"), "", "Ctrl+M", ":/icons/session/pixmaps/range-session_manager.svg", static_cast<PointerToMemberTrigger>(&Action::onCloudSessionManager));
    Action::regDef(actionDef, ACTION_GROUP_SESSION, ACTION_CLOUD_STATISTICS, tr("Statistics"), "", "", ":/icons/session/pixmaps/range-statistics.svg", static_cast<PointerToMemberTrigger>(&Action::onCloudStatistics));
    Action::regDef(actionDef, ACTION_GROUP_SESSION, ACTION_CLOUD_IP_FILTER, tr("IP filter"), "", "", ":/icons/session/pixmaps/range-ip_filter.svg", static_cast<PointerToMemberTrigger>(&Action::onCloudIpFilter));
    Action::regDef(actionDef, ACTION_GROUP_SESSION, ACTION_CLOUD_REPORTS, tr("Reports"), tr("List, download and remove reports stored in Cloud."), "", ":/icons/session/pixmaps/range-reports.svg", static_cast<PointerToMemberTrigger>(&Action::onCloudReports));
    Action::regDef(actionDef, ACTION_GROUP_SESSION, ACTION_CLOUD_REPORT_SUBMIT, tr("Submit report"), tr("Submit a report to Cloud."), "", ":/icons/session/pixmaps/range-report_submit.svg", static_cast<PointerToMemberTrigger>(&Action::onCloudReportSubmit));
    Action::regDef(actionDef, ACTION_GROUP_SESSION, ACTION_CLOUD_ACTIONS_PROCESSES, tr("Actions and processes"), tr("Manage access rights to Cloud actions and processes and execute processes."), "", ":/icons/session/pixmaps/range-actions_processes.svg", static_cast<PointerToMemberTrigger>(&Action::onCloudActionsProcesses));

    return actionDef;
}

void Action::regDef(QList<Definition> &actionDefinition, GroupType groupType, Type type, const QString &text, const QString &description, const QString &shortCut, const QString &icon, PointerToMemberTrigger triggerSlot, MenuRole menuRole)
{
    actionDefinition[type] = RAction::definition(Action::getGroupName(groupType),
                                                 Action::getName(type),
                                                 text,
                                                 description,
                                                 shortCut,
                                                 icon,
                                                 triggerSlot,
                                                 menuRole);
}

void Action::regDef(QList<Definition> &actionDefinition, GroupType groupType, Type type, const QString &text, const QString &description, const QString &shortCut, const QString &icon, PointerToMemberToggle toggleSlot, MenuRole menuRole)
{
    actionDefinition[type] = RAction::definition(Action::getGroupName(groupType),
                                                 Action::getName(type),
                                                 text,
                                                 description,
                                                 shortCut,
                                                 icon,
                                                 toggleSlot,
                                                 menuRole);
}

void Action::openFolder(const QString &dirPath)
{
    if (!RDesktopServices::openDirectory(dirPath))
    {
        RMessageBox::warning(Application::instance()->getMainWindow(),
                             tr("Failed to open folder"),
                             tr("Failed to open folder") + ": <tt>" + dirPath + "</tt>");
    }
}

void Action::onHelp()
{
    R_LOG_TRACE_IN;

    QMap<QString,QString> topics;

    topics.insert("general",tr("General"));
    topics.insert("tutorials",tr("Tutorials"));

    RHelpDialog *helpDialog = new RHelpDialog(tr("Help"),topics,Application::instance()->getMainWindow());
    helpDialog->setModal(false);
    helpDialog->show();

    R_LOG_TRACE_OUT;
}

void Action::onQuit()
{
    R_LOG_TRACE_IN;
    Application::instance()->getMainWindow()->close();
    R_LOG_TRACE_OUT;
}

void Action::onFolderCert()
{
    R_LOG_TRACE_IN;
    Action::openFolder(RApplicationSettings::getCertDir());
    R_LOG_TRACE_OUT;
}

void Action::onFolderData()
{
    R_LOG_TRACE_IN;
    Action::openFolder(RApplicationSettings::getDataDir());
    R_LOG_TRACE_OUT;
}

void Action::onFolderLog()
{
    R_LOG_TRACE_IN;
    Action::openFolder(RApplicationSettings::getLogDir());
    R_LOG_TRACE_OUT;
}

void Action::onFolderSession()
{
    R_LOG_TRACE_IN;
    Action::openFolder(RApplicationSettings::getSessionDir());
    R_LOG_TRACE_OUT;
}

void Action::onFolderTmp()
{
    R_LOG_TRACE_IN;
    Action::openFolder(RApplicationSettings::getTmpDir());
    R_LOG_TRACE_OUT;
}

void Action::onApplicationSettings()
{
    R_LOG_TRACE_IN;
    RApplicationSettingsDialog applicationSettingsDialog(Application::instance()->getApplicationSettings(),Application::instance()->getMainWindow());
    applicationSettingsDialog.exec();
    R_LOG_TRACE_OUT;
}

void Action::onApplicationRibbonLayout(bool checked)
{
    R_LOG_TRACE_IN;
    qobject_cast<MainWindow*>(Application::instance()->getMainWindow())->setRibbonLayout(checked);
    R_LOG_TRACE_OUT;
}

void Action::onApplicationRibbonCompact(bool checked)
{
    R_LOG_TRACE_IN;
    qobject_cast<MainWindow*>(Application::instance()->getMainWindow())->setRibbonCompact(checked);
    R_LOG_TRACE_OUT;
}

void Action::onUpdate()
{
    R_LOG_TRACE_IN;
    RSoftwareManagerDialog softwareManagerDialog(Application::instance()->getApplicationSettings(),Application::instance()->getMainWindow());
    softwareManagerDialog.exec();
    R_LOG_TRACE_OUT;
}

void Action::onAbout()
{
    R_LOG_TRACE_IN;
    QString title = tr("About");
    QString body = QString("<h1>%1</h1>").arg(RVendor::name())
                 + QString("<h2>%1</h2>").arg(RVendor::description())
                 + QString("%1<br/>").arg(RVendor::version().toString())
                 + QString("%1 &copy; %2<br/>").arg(RVendor::author().toHtmlEscaped(),QString::number(RVendor::year()))
                 + QString("<a href=\"mailto:%1\">%1</a><br/>").arg(RVendor::email())
                 + QString("<a href=\"%1\">%1</a>").arg(RVendor::www());

    QMessageBox::about(Application::instance()->getMainWindow(),title,body);
    R_LOG_TRACE_OUT;
}

void Action::onAboutQt()
{
    R_LOG_TRACE_IN;
    QMessageBox::aboutQt(Application::instance()->getMainWindow(),tr("About Qt"));
    R_LOG_TRACE_OUT;
}

void Action::onLicense()
{
    R_LOG_TRACE_IN;
    QString licenseFileName(Application::instance()->getApplicationSettings()->findLicenseFileName());

    try
    {
        QFile file(licenseFileName);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        {
            throw RError(RError::Type::OpenFile,R_ERROR_REF,"Failed to open the file \'%s\'.",licenseFileName.toUtf8().constData());
        }
        QString licenseText(file.readAll());
        file.close();

        RTextBrowserDialog textBrowserDialog(tr("License"),
                                            licenseFileName,
                                            licenseText,
                                            Application::instance()->getMainWindow());
        textBrowserDialog.exec();
    }
    catch (const RError &RError)
    {
        RLogger::error("Failed to display license from file \'%s\'. %s\n",licenseFileName.toUtf8().constData(),RError.getMessage().toUtf8().constData());
    }
    catch (...)
    {
        RLogger::error("Failed to display license from file \'%s\'.\n",licenseFileName.toUtf8().constData());
    }
    R_LOG_TRACE_OUT;
}

void Action::onReleaseNotes()
{
    R_LOG_TRACE_IN;
    RReleaseNotesDialog releaseNotesDialog(Application::instance()->getMainWindow());
    releaseNotesDialog.exec();
    R_LOG_TRACE_OUT;
}

void Action::onCloudSessionManager()
{
    R_LOG_TRACE_IN;
    CloudSessionManagerDialog dialog(Application::instance()->getCloudSessionManager(),
                                     Application::instance()->getCloudConnectionHandler(),
                                     Application::instance()->getApplicationSettings(),
                                     Application::instance()->getMainWindow());
    dialog.exec();
    R_LOG_TRACE_OUT;
}

void Action::onCloudStatistics()
{
    R_LOG_TRACE_IN;
    CloudStatisticsDialog dialog(Application::instance()->getMainWindow());
    dialog.exec();
    R_LOG_TRACE_OUT;
}

void Action::onCloudIpFilter()
{
    R_LOG_TRACE_IN;
    CloudIpFilterDialog dialog(Application::instance()->getMainWindow());
    dialog.exec();
    R_LOG_TRACE_OUT;
}

void Action::onCloudReports()
{
    R_LOG_TRACE_IN;
    CloudReportsDialog dialog(Application::instance()->getMainWindow());
    dialog.exec();
    R_LOG_TRACE_OUT;
}

void Action::onCloudReportSubmit()
{
    R_LOG_TRACE_IN;
    CloudReportSubmitDialog dialog(Application::instance()->getMainWindow());
    dialog.exec();
    R_LOG_TRACE_OUT;
}

void Action::onCloudActionsProcesses()
{
    R_LOG_TRACE_IN;
    CloudActionsProcessesDialog dialog(Application::instance()->getMainWindow());
    dialog.exec();
    R_LOG_TRACE_OUT;
}
