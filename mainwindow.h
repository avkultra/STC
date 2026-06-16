#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTableView>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFileDialog>
#include <QMessageBox>
#include <QMenu>
#include <QContextMenuEvent>
#include <QHeaderView>
#include "Controller\datacontroller.h"
#include "DataBase\database.h"
#include "ProgressDialog\progressdlg.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE


class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget* parent = nullptr);
    ~MainWindow();

protected:
    void contextMenuEvent(QContextMenuEvent *event) override;

private slots:
    void onImportClicked();
    void onClearClicked();
    void onImportStarted(int totalFiles);
    void onImportProgress(int success, int errors, const QStringList& errorFiles);
    void onImportFinished(int totalSuccess, int totalErrors, const QStringList& errorFiles);
    void onDataLoaded();
    void onErrorOccurred(const QString& error);

    void onDeleteAction();
    void onEditAction();
    void onExportJsonAction();
    void onExportXmlAction();

private:
    void setupUI();
    void setupConnections();
    void setupContextMenu();

    CDatabase* m_db;
    CTableDataModel* m_model;
    CDataController* m_controller;

    QTableView* m_tableView;
    QPushButton* m_importButton;
    QPushButton* m_clearButton;

    QMenu* m_contextMenu;
    QAction* m_deleteAction;
    QAction* m_editAction;
    QAction* m_exportJsonAction;
    QAction* m_exportXmlAction;

    CProgressDlg* m_progressDialog;
    int m_selectedRow;
    Ui::MainWindow* ui;
};


#endif // MAINWINDOW_H
