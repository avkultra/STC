#include "Controller\datacontroller.h"
#include <QDir>
#include <QFileInfo>
#include <QDebug>

CDataController::CDataController(CDatabase* db, CTableDataModel* model, QObject* parent)
    : QObject(parent)
    , m_db(db)
    , m_model(model)
{
    m_workerThread = new QThread(this);
    m_worker = new CImportWorker(db);
    m_worker->moveToThread(m_workerThread);


    connect(m_workerThread, &QThread::finished, m_worker, &QObject::deleteLater);
    connect(this, &CDataController::startImport, m_worker, &CImportWorker::importFiles);
    connect(m_worker, &CImportWorker::finished, this, &CDataController::onImportFinished);
    connect(m_worker, &CImportWorker::progress, this, &CDataController::importProgress);
    connect(m_db, &CDatabase::databaseError, this, &CDataController::onDatabaseError);

    m_workerThread->start();
}

CDataController::~CDataController()
{
    m_workerThread->quit();
    m_workerThread->wait();
}

void CDataController::loadData()
{
    // Загружаем данные из БД в отдельном потоке
    QFuture<QVector<TDataRecord>> future = QtConcurrent::run([this]()
    {
        return m_db->getAllRecords();
    });

    QFutureWatcher<QVector<TDataRecord>>* watcher = new QFutureWatcher<QVector<TDataRecord>>(this);
    connect(watcher, &QFutureWatcher<QVector<TDataRecord>>::finished, this, [this, watcher]()
    {
        m_model->loadData(watcher->result());
        emit dataLoaded();
        watcher->deleteLater();
    });

    watcher->setFuture(future);
}

void CDataController::importFromFolder(const QString& folderPath)
{
    QDir dir(folderPath);
    if (!dir.exists())
    {
        emit errorOccurred("Папка не существует");
        return;
    }

    // Ищем JSON и XML файлы
    QStringList filters = {"*.json", "*.xml"};
    QStringList filePaths = dir.entryList(filters, QDir::Files | QDir::NoDotAndDotDot)
                                .replaceInStrings(QRegularExpression("^(.*)$"), dir.path() + "/\\1");

    if (filePaths.isEmpty())
    {
        emit errorOccurred("В папке нет JSON/XML файлов");
        return;
    }

    emit importStarted(filePaths.size());
    emit startImport(filePaths);
}

void CDataController::deleteRecord(int id)
{
   auto future = QtConcurrent::run([this, id]()
    {
        bool success = m_db->deleteRecord(id);
        if (success)
        {
            // Обновляем модель
            QMetaObject::invokeMethod(this, [this]()
            {
                loadData();
            });
        }
    });

    Q_UNUSED(future);
}

void CDataController::deleteAllRecords()
{
    auto future = QtConcurrent::run([this]()
    {
        bool success = m_db->deleteAllRecords();
        if (success)
        {
            QMetaObject::invokeMethod(this, [this]()
            {
                m_model->clearData();
            });
        }
    });

    Q_UNUSED(future);
}

void CDataController::exportToJson(int row, const QString &filePath)
{
    TDataRecord record = m_model->getRecord(row);
    if (record.i_id == 0)
    {
        emit errorOccurred("Неверная запись");
        return;
    }

    auto future =  QtConcurrent::run([record, filePath]()
    {
        JsonParser::exportRecord(record, filePath);
    });
    Q_UNUSED(future);
}

void CDataController::exportToXml(int row, const QString& filePath)
{
    TDataRecord record = m_model->getRecord(row);
    if (record.i_id == 0)
    {
        emit errorOccurred("Неверная запись");
        return;
    }

    auto future = QtConcurrent::run([record, filePath]()
    {
        XmlParser::exportRecord(record, filePath);
    });
    Q_UNUSED(future);
}

void CDataController::onImportFinished(int successCount, int errorCount, const QStringList& errorFiles)
{
    // Перезагружаем данные после импорта
    loadData();
    emit importFinished(successCount, errorCount, errorFiles);
}

void CDataController::onDatabaseError(const QString& error)
{
    emit errorOccurred("Ошибка БД: " + error);
}
