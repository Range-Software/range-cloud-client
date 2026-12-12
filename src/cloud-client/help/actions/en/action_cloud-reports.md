# Reports

List reports stored in the Cloud of the active session, show their content, download them to files and remove them.

The list can be limited by the first day (*From*) and the last day (*To*) when the Cloud received the report, by the *Type* of the report, by the *User* who submitted it and by the largest number of reports (*Limit*). A changed filter is applied with *Refresh*. If more reports match the filter than the limit allows, it is noted below the list.

The *type* tells where the report comes from:

- *User report* was submitted by a user, for example with **Submit report**
- *Crash report* comes from an application which has terminated unexpectedly
- *Usage report* was sent automatically by an application
- *Unknown* is shown for reports which do not state their type, such as those from older applications

The type is stated by the sender and the Cloud does not verify it.

The column *Comment* shows only the beginning of the comment. *View*, or a double click on a report, shows the whole report with its comment.

*Download* saves the selected reports as text files. One report is saved to a file of your choice. More reports are saved to a folder, each to a file named after the time of receipt and the ID of the report, and a file of the same name is overwritten.

*Remove* removes the selected reports from the Cloud after a confirmation. Removed reports cannot be restored, so download them first if they may still be needed.

Access to reports is controlled by the access rights of the actions `list-reports`, `report-download` and `report-remove` in the Cloud.
