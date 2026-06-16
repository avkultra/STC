#include "mainwindow.h"

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , m_selectedRow(-1)
{
    // Инициализация БД
    m_db = new CDatabase(this);
    if (!m_db->initialize())
    {
        QMessageBox::critical(this, "Ошибка", "Не удалось инициализировать базу данных");
        exit(1);
    }

    // Инициализация модели и контроллера
    m_model = new CTableDataModel(this);
    m_controller = new CDataController(m_db, m_model, this);

    setupUI();
    setupConnections();
    setupContextMenu();

    // Загрузка данных
    m_controller->loadData();

    setWindowTitle("Тестовое задание Кузьмичёва А.В.");
    resize(900, 600);
}

MainWindow::~MainWindow()
{
}

void MainWindow::setupUI()
{
    QWidget* centralWidget = new QWidget(this);
    QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);

    // Кнопки управления
    QHBoxLayout* buttonLayout = new QHBoxLayout();

    m_importButton = new QPushButton("Импорт из папки", this);
    m_clearButton = new QPushButton("Очистить таблицу", this);

    buttonLayout->addWidget(m_importButton);
    buttonLayout->addWidget(m_clearButton);
    buttonLayout->addStretch();

    mainLayout->addLayout(buttonLayout);

    // Таблица
    m_tableView = new QTableView(this);
    m_tableView->setModel(m_model);
    m_tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableView->setAlternatingRowColors(true);
    m_tableView->horizontalHeader()->setStretchLastSection(true);
    m_tableView->setSortingEnabled(true);

    mainLayout->addWidget(m_tableView);

    setCentralWidget(centralWidget);
}

void MainWindow::setupConnections()
{

    connect(m_importButton, &QPushButton::clicked, this, &MainWindow::onImportClicked);
    connect(m_clearButton, &QPushButton::clicked, this, &MainWindow::onClearClicked);

    connect(m_controller, &CDataController::importStarted, this, &MainWindow::onImportStarted);
    connect(m_controller, &CDataController::importProgress, this, &MainWindow::onImportProgress);
    connect(m_controller, &CDataController::importFinished, this, &MainWindow::onImportFinished);
    connect(m_controller, &CDataController::dataLoaded, this, &MainWindow::onDataLoaded);
    connect(m_controller, &CDataController::errorOccurred, this, &MainWindow::onErrorOccurred);
}

void MainWindow::setupContextMenu()
{
    m_contextMenu = new QMenu(this);

    m_deleteAction = new QAction("Удалить", this);
    m_editAction = new QAction("Редактировать", this);
    m_exportJsonAction = new QAction("Экспорт в JSON", this);
    m_exportXmlAction = new QAction("Экспорт в XML", this);

    connect(m_deleteAction, &QAction::triggered, this, &MainWindow::onDeleteAction);
    connect(m_editAction, &QAction::triggered, this, &MainWindow::onEditAction);
    connect(m_exportJsonAction, &QAction::triggered, this, &MainWindow::onExportJsonAction);
    connect(m_exportXmlAction, &QAction::triggered, this, &MainWindow::onExportXmlAction);

    m_contextMenu->addAction(m_editAction);
    m_contextMenu->addAction(m_deleteAction);
    m_contextMenu->addSeparator();
    m_contextMenu->addAction(m_exportJsonAction);
    m_contextMenu->addAction(m_exportXmlAction);
}

void MainWindow::contextMenuEvent(QContextMenuEvent* event)
{
    QModelIndex index = m_tableView->indexAt(event->pos());
    if (index.isValid())
    {
        m_selectedRow = index.row();
        m_contextMenu->exec(event->globalPos());
    }
}

void MainWindow::onImportClicked()
{
    QString folderPath = QFileDialog::getExistingDirectory(this, "Выберите папку с файлами"
                                                           ,QDir::homePath()
                                                           ,QFileDialog::ShowDirsOnly);

    if (!folderPath.isEmpty())
    {
        m_controller->importFromFolder(folderPath);
    }
}

void MainWindow::onClearClicked()
{
    QMessageBox::StandardButton reply = QMessageBox::question(this, "Подтверждение",
                                                              "Вы действительно хотите очистить все данные?",
                                                              QMessageBox::Yes | QMessageBox::No);

    if (reply == QMessageBox::Yes)
    {
        m_controller->deleteAllRecords();
    }
}

void MainWindow::onImportStarted(int totalFiles)
{
    m_progressDialog = new CProgressDlg(this);
    m_progressDialog->setMaximum(totalFiles);
    connect(m_progressDialog, &CProgressDlg::cancelled, m_controller, []()
    {

    });
    m_progressDialog->show();
}

void MainWindow::onImportProgress(int success, int errors, const QStringList& errorFiles)
{
    if (m_progressDialog)
    {
        m_progressDialog->updateProgress(success, errors, errorFiles);
    }
}

void MainWindow::onImportFinished(int totalSuccess, int totalErrors, const QStringList& errorFiles)
{
    if (m_progressDialog)
    {
        m_progressDialog->complete(totalSuccess, totalErrors);
        m_progressDialog->deleteLater();
        m_progressDialog = nullptr;
    }

    QString message = QString("Импорт завершен!\n"
                              "Успешно импортировано: %1 записей\n"
                              "Ошибок: %2").arg(totalSuccess).arg(totalErrors);

    if (totalErrors > 0)
    {
        message += "\n\nФайлы с ошибками:\n" + errorFiles.join("\n");
    }

    QMessageBox::information(this, "Импорт завершен", message);
}

void MainWindow::onDataLoaded()
{
    m_tableView->resizeColumnsToContents();
}

void MainWindow::onErrorOccurred(const QString& error)
{
    QMessageBox::critical(this, "Ошибка", error);
}

void MainWindow::onDeleteAction()
{
    if (m_selectedRow >= 0)
    {
        TDataRecord record = m_model->getRecord(m_selectedRow);

        QMessageBox::StandardButton reply = QMessageBox::question(this, "Подтверждение"
                                                                  ,"Удалить выбранную запись?"
                                                                  ,QMessageBox::Yes | QMessageBox::No);

        if (reply == QMessageBox::Yes)
        {
            m_controller->deleteRecord(record.i_id);
        }
    }
}

void MainWindow::onEditAction()
{
    if (m_selectedRow >= 0)
    {
        m_tableView->edit(m_tableView->currentIndex());
    }
}

void MainWindow::onExportJsonAction()
{
    if (m_selectedRow >= 0)
    {
        QString filePath = QFileDialog::getSaveFileName(this, "Сохранить как JSON",
                                                        QDir::homePath() + "/record.json",
                                                        "JSON Files (*.json)");

        if (!filePath.isEmpty())
        {
            m_controller->exportToJson(m_selectedRow, filePath);
            QMessageBox::information(this, "Экспорт", "Запись экспортирована в JSON");
        }
    }
}

void MainWindow::onExportXmlAction()
{
    if (m_selectedRow >= 0)
    {
        QString filePath = QFileDialog::getSaveFileName(this, "Сохранить как XML",
                                                        QDir::homePath() + "/record.xml",
                                                        "XML Files (*.xml)");

        if (!filePath.isEmpty())
        {
            m_controller->exportToXml(m_selectedRow, filePath);
            QMessageBox::information(this, "Экспорт", "Запись экспортирована в XML");
        }
    }
}
