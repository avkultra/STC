#ifndef DATACONTROLLER_H
#define DATACONTROLLER_H

#include <QObject>
#include <QThread>
#include <QFuture>
#include <QtConcurrent>
#include "DataBase\database.h"
#include "Model\tabledatamodel.h"
#include "Util\parser.h"

/**
 * @class CImportWorker
 * @brief Класс-воркер для выполнения импорта файлов в отдельном потоке
 *
 * @details Предназначен для выполнения длительных операций импорта
 *          без блокировки пользовательского интерфейса. Работает
 *          в отдельном потоке и сообщает о прогрессе через сигналы.
 *
 * @note Создается в основном потоке, но перемещается в рабочий поток
 *       через moveToThread(). Все слоты выполняются в рабочем потоке.
 *
 * @see CDataController
 */
class CImportWorker : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief Конструктор воркера
     * @param db Указатель на объект базы данных (должен быть потокобезопасным)
     *
     * @warning db должен быть потокобезопасным, так как будет использоваться
     *          из рабочего потока
     */
    explicit CImportWorker(CDatabase* db) : m_db(db) {}

public slots:
    /**
     * @brief Выполняет импорт списка файлов
     * @param filePaths Список путей к файлам для импорта
     *
     * @details Для каждого файла:
     *          1. Определяет расширение (json/xml)
     *          2. Вызывает соответствующий парсер
     *          3. Сохраняет записи в базу данных
     *          4. Отправляет сигналы о прогрессе
     *
     * Поддерживаемые форматы:
     * - JSON файлы (расширение .json)
     * - XML файлы (расширение .xml)
     *
     * @throws std::runtime_error при ошибках:
     *         - Неподдерживаемый формат файла
     *         - Ошибки открытия файла
     *         - Ошибки парсинга
     *
     * @note Этот слот выполняется в рабочем потоке
     * @see progress(), fileProcessed(), finished()
     */
    void importFiles(const QStringList& filePaths)
    {
        int successFiles = 0;
        int errorFileCount = 0;
        int totalSuccessRecords = 0;
        int totalErrorRecords = 0;
        QStringList errorFiles;

        for (const QString& filePath : filePaths)
        {
            QFileInfo fileInfo(filePath);
            QString extension = fileInfo.suffix().toLower();

            try {
                QVector<TDataRecord> records;

                if (extension == "json")
                {
                    records = JsonParser::parseFile(filePath);
                }
                else if (extension == "xml")
                {
                    records = XmlParser::parseFile(filePath);
                }
                else
                {
                    throw std::runtime_error("Неподдерживаемый формат файла");
                }

                int recSuccess = 0, recError = 0;
                for (int i = 0; i < records.size(); ++i)
                {
                    const TDataRecord& record = records.at(i);
                    if (m_db->insertRecord(record))
                    {
                        recSuccess++;
                    }
                    else
                    {
                        recError++;
                    }
                }

                totalSuccessRecords += recSuccess;
                totalErrorRecords += recError;

                if (recError > 0)
                {
                    errorFileCount++;
                    errorFiles.append(fileInfo.fileName());
                }
                else
                {
                    successFiles++;
                }

                emit fileProcessed(fileInfo.fileName(), recError == 0, "");
            }
            catch (const std::exception& ex)
            {
                errorFileCount++;
                totalErrorRecords++;
                errorFiles.append(fileInfo.fileName());
                emit fileProcessed(fileInfo.fileName(), false, ex.what());
            }

            emit progress(successFiles, errorFileCount, errorFiles);
        }

        emit finished(totalSuccessRecords, totalErrorRecords, errorFiles);
    }

signals:
    /**
     * @brief Сигнал о прогрессе импорта
     * @param successCount Количество успешно обработанных файлов
     * @param errorCount Количество файлов с ошибками
     * @param errorFiles Список файлов, при обработке которых произошли ошибки
     *
     * @details Отправляется после обработки каждого файла
     */
    void progress(int successCount, int errorCount, const QStringList& errorFiles);

    /**
     * @brief Сигнал о результате обработки отдельного файла
     * @param fileName Имя обработанного файла
     * @param success true если файл обработан успешно
     * @param error Текст ошибки (если success == false)
     */
    void fileProcessed(const QString& fileName, bool success, const QString& error);

    /**
     * @brief Сигнал о завершении импорта всех файлов
     * @param successCount Общее количество успешно импортированных записей
     * @param errorCount Общее количество записей с ошибками
     * @param errorFiles Список всех файлов с ошибками
     */
    void finished(int successCount, int errorCount, const QStringList& errorFiles);

private:
    CDatabase* m_db; ///< Указатель на объект базы данных (потокобезопасный)
};

/**
 * @class CDataController
 * @brief Контроллер для управления операциями с данными
 *
 * @details Реализует паттерн MVC, связывая модель данных (CTableDataModel)
 *          и источник данных (CDatabase). Обеспечивает многопоточное выполнение
 *          операций импорта и экспорта.
 *
 * Основные функции:
 * - Загрузка данных из БД в модель
 * - Импорт данных из JSON/XML файлов (в отдельном потоке)
 * - Удаление записей
 * - Экспорт записей в JSON/XML
 *
 * Пример использования:
 * @code
 * CDatabase* db = new CDatabase();
 * CTableDataModel* model = new CTableDataModel();
 * CDataController* controller = new CDataController(db, model);
 *
 * connect(controller, &CDataController::importFinished,
 *         this, &MainWindow::onImportFinished);
 *
 * controller->importFromFolder("/path/to/files");
 * @endcode
 *
 * @see CImportWorker
 * @see CTableDataModel
 * @see CDatabase
 */
class CDataController : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief Конструктор контроллера
     * @param db Указатель на объект базы данных
     * @param model Указатель на табличную модель
     * @param parent Родительский QObject (по умолчанию nullptr)
     *
     * @details Инициализирует внутренние структуры и создает рабочий поток
     *          для импорта данных. Перемещает CImportWorker в отдельный поток.
     *
     * @pre db должен быть инициализирован (db->initialize() должен вернуть true)
     * @pre model должен быть создан
     *
     * @see ~CDataController()
     */
    explicit CDataController(CDatabase* db, CTableDataModel* model, QObject* parent = nullptr);

    /**
     * @brief Деструктор контроллера
     *
     * @details Останавливает рабочий поток и ожидает его завершения.
     *          Освобождает все занятые ресурсы.
     */
    ~CDataController();

    /**
     * @brief Загружает данные из базы данных в модель
     *
     * @details Асинхронно выполняет загрузку всех записей из БД
     *          и обновляет модель. После завершения испускает сигнал dataLoaded().
     *
     * Выполняется в отдельном потоке через QtConcurrent::run().
     *
     * @see dataLoaded
     */
    void loadData();

    /**
     * @brief Импортирует все JSON/XML файлы из указанной папки
     * @param folderPath Путь к папке с файлами
     *
     * @details Рекурсивно ищет файлы с расширениями .json и .xml в папке.
     *          Запускает импорт в отдельном потоке через CImportWorker.
     *
     * Последовательность действий:
     * 1. Проверяет существование папки
     * 2. Находит все подходящие файлы
     * 3. Испускает сигнал importStarted()
     * 4. Запускает импорт в рабочем потоке
     *
     * @note Если папка не существует или не содержит подходящих файлов,
     *       испускается сигнал errorOccurred()
     *
     * @see importStarted
     * @see importProgress
     * @see importFinished
     */
    void importFromFolder(const QString& folderPath);

    /**
     * @brief Удаляет запись по идентификатору
     * @param id Идентификатор записи для удаления
     *
     * @details Асинхронно выполняет удаление записи из БД
     *          и обновляет модель. После удаления автоматически
     *          перезагружает данные.
     *
     * Выполняется в отдельном потоке через QtConcurrent::run().
     *
     * @see deleteAllRecords()
     */
    void deleteRecord(int id);

    /**
     * @brief Удаляет все записи из БД
     *
     * @details Асинхронно выполняет удаление всех записей.
     *          После удаления очищает модель.
     *
     * @warning Операция необратима!
     *
     * @see deleteRecord()
     */
    void deleteAllRecords();

    /**
     * @brief Экспортирует запись в JSON файл
     * @param row Индекс строки в модели
     * @param filePath Путь для сохранения файла
     *
     * @details Асинхронно экспортирует выбранную запись в JSON формат.
     *
     * @pre row должен быть в допустимом диапазоне
     *
     * @see exportToXml()
     */
    void exportToJson(int row, const QString& filePath);

    /**
     * @brief Экспортирует запись в XML файл
     * @param row Индекс строки в модели
     * @param filePath Путь для сохранения файла
     *
     * @details Асинхронно экспортирует выбранную запись в XML формат.
     *
     * @pre row должен быть в допустимом диапазоне
     *
     * @see exportToJson()
     */
    void exportToXml(int row, const QString& filePath);

signals:
    /**
     * @brief Сигнал о начале импорта
     * @param totalFiles Общее количество файлов для импорта
     *
     * Испускается перед запуском операции импорта.
     * Рекомендуется использовать для отображения прогресс-диалога.
     */
    void importStarted(int totalFiles);

    /**
     * @brief Внутренний сигнал для запуска импорта в рабочем потоке
     * @param filePaths Список файлов для импорта
     *
     * @note Не предназначен для внешнего использования.
     *       Соединен с слотом importFiles() в CImportWorker.
     */
    void startImport(const QStringList& filePaths);

    /**
     * @brief Сигнал о прогрессе импорта
     * @param successCount Количество успешно обработанных файлов
     * @param errorCount Количество файлов с ошибками
     * @param errorFiles Список файлов с ошибками
     *
     * Испускается после обработки каждого файла.
     */
    void importProgress(int successCount, int errorCount, const QStringList& errorFiles);

    /**
     * @brief Сигнал о завершении импорта
     * @param totalSuccess Общее количество успешно импортированных записей
     * @param totalErrors Общее количество записей с ошибками
     * @param errorFiles Список всех файлов с ошибками
     *
     * Испускается после завершения импорта всех файлов.
     */
    void importFinished(int totalSuccess, int totalErrors, const QStringList& errorFiles);

    /**
     * @brief Сигнал о завершении загрузки данных в модель
     *
     * Испускается после успешной загрузки данных из БД в модель.
     */
    void dataLoaded();

    /**
     * @brief Сигнал об ошибке
     * @param error Текст ошибки
     *
     * Испускается при любых ошибках в работе контроллера:
     * - Ошибки доступа к БД
     * - Ошибки файловой системы
     * - Некорректные параметры
     */
    void errorOccurred(const QString& error);

private slots:
    /**
     * @brief Обработчик завершения импорта
     * @param successCount Количество успешных записей
     * @param errorCount Количество ошибочных записей
     * @param errorFiles Список файлов с ошибками
     *
     * @details Вызывается после завершения работы CImportWorker.
     *          Перезагружает данные в модель и испускает сигнал importFinished().
     */
    void onImportFinished(int successCount, int errorCount, const QStringList& errorFiles);

    /**
     * @brief Обработчик ошибок базы данных
     * @param error Текст ошибки от CDatabase
     *
     * @details Перенаправляет ошибки от БД в сигнал errorOccurred().
     */
    void onDatabaseError(const QString& error);

private:
    CDatabase* m_db;                 ///< Указатель на объект базы данных
    CTableDataModel* m_model;         ///< Указатель на табличную модель
    QThread* m_workerThread;          ///< Рабочий поток для импорта
    CImportWorker* m_worker;          ///< Воркер для выполнения импорта
};

#endif // DATACONTROLLER_H
