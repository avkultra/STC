#include "database.h"

CDatabase::CDatabase(QObject* parent)
    : QObject(parent)
    , m_bInitialized(false)
{
    m_dbPath = QDir::currentPath() + "/DB.db";
}

CDatabase::~CDatabase()
{
    if (m_database.isOpen())
    {
        m_database.close();
    }
}

bool CDatabase::initialize()
{
    QMutexLocker locker(&m_mutex);

    // Открываем или создаем БД
    m_database = QSqlDatabase::addDatabase("QSQLITE", "data_importer_connection");
    m_database.setDatabaseName(m_dbPath);

    if (!m_database.open())
    {
        emit databaseError("Не удалось открыть базу данных: " + m_database.lastError().text());
        return false;
    }

    // Создаем таблицы если они не существуют
    if (!createTables())
    {
        emit databaseError("Не удалось создать таблицы");
        return false;
    }

    m_bInitialized = true;
    return true;
}

bool CDatabase::createTables()
{
    QSqlQuery query(m_database);

    QString createTable =
        "CREATE TABLE IF NOT EXISTS records ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "text_editor TEXT,"
        "file_formats TEXT,"
        "encoding TEXT,"
        "has_intellisense INTEGER DEFAULT 0,"
        "has_plugins INTEGER DEFAULT 0,"
        "can_compile INTEGER DEFAULT 0,"
        "source_file TEXT,"
        "source_type TEXT,"
        "created_at DATETIME DEFAULT CURRENT_TIMESTAMP"
        ")";

    if (!query.exec(createTable))
    {
        qDebug() << "Ошибка создания таблицы:" << query.lastError().text();
        return false;
    }

    // Создаем индекс для поиска
    QString createIndex =
        "CREATE INDEX IF NOT EXISTS idx_name ON records (text_editor, file_formats)";

    if (!query.exec(createIndex))
    {
        qDebug() << "Ошибка создания индекса:" << query.lastError().text();
    }

    return true;
}

QVector<TDataRecord> CDatabase::getAllRecords()
{
    QMutexLocker locker(&m_mutex);
    QVector<TDataRecord> records;

    if (!m_database.isOpen())
    {
        return records;
    }


    QSqlQuery query(m_database);
    QString sql = "SELECT * FROM records ORDER BY text_editor, file_formats";

    if (query.exec(sql))
    {
        while (query.next())
        {
            TDataRecord record;
            record.i_id = query.value("id").toInt();
            record.str_texteditor = query.value("text_editor").toString();
            record.str_fileformats = query.value("file_formats").toString();
            record.str_encoding = query.value("encoding").toString();
            record.b_hasIntellisense = query.value("has_intellisense").toBool();
            record.b_hasPlugins = query.value("has_plugins").toBool();
            record.b_canCompile = query.value("can_compile").toBool();
            record.str_sourceFile = query.value("source_file").toString();
            record.str_sourceType = query.value("source_type").toString();

            records.append(record);
        }
    } else
    {
        emit databaseError("Ошибка получения записей: " + query.lastError().text());
    }

    return records;
}

bool CDatabase::insertRecord(const TDataRecord &record)
{
    QMutexLocker locker(&m_mutex);

    if (!m_database.isOpen()) {
        return false;
    }

    QSqlQuery query(m_database);
    query.prepare(
        "INSERT INTO records (text_editor, file_formats, encoding, has_intellisense, has_plugins, can_compile, source_file, source_type) "
        "VALUES (:text_editor, :file_formats, :encoding, :has_intellisense, :has_plugins, :can_compile, :source_file, :source_type)"
        );

    query.bindValue(":text_editor", record.str_texteditor);
    query.bindValue(":file_formats", record.str_fileformats);
    query.bindValue(":encoding", record.str_encoding);
    query.bindValue(":has_intellisense", record.b_hasIntellisense ? 1 : 0);
    query.bindValue(":has_plugins", record.b_hasPlugins ? 1 : 0);
    query.bindValue(":can_compile", record.b_canCompile ? 1 : 0);
    query.bindValue(":source_file", record.str_sourceFile);
    query.bindValue(":source_type", record.str_sourceType);

    bool success = query.exec();
    if (!success)
    {
        emit databaseError("Ошибка вставки записи: " + query.lastError().text());
    }

    return success;
}

bool CDatabase::updateRecord(const TDataRecord &record)
{
    QMutexLocker locker(&m_mutex);

    if (!m_database.isOpen())
    {
        return false;
    }

    QSqlQuery query(m_database);
    query.prepare(
        "UPDATE records SET "
        "text_editor = :text_editor, "
        "file_formats = :file_formats, "
        "encoding = :encoding, "
        "has_intellisense = :has_intellisense, "
        "has_plugins = :has_plugins, "
        "can_compile = :can_compile, "
        "source_file = :source_file, "
        "source_type = :source_type "
        "WHERE id = :id"
        );

    query.bindValue(":id", record.i_id);
    query.bindValue(":text_editor", record.str_texteditor);
    query.bindValue(":file_formats", record.str_fileformats);
    query.bindValue(":encoding", record.str_encoding);
    query.bindValue(":has_intellisense", record.b_hasIntellisense ? 1 : 0);
    query.bindValue(":has_plugins", record.b_hasPlugins ? 1 : 0);
    query.bindValue(":can_compile", record.b_canCompile ? 1 : 0);
    query.bindValue(":source_file", record.str_sourceFile);
    query.bindValue(":source_type", record.str_sourceType);

    bool success = query.exec();
    if (!success)
    {
        emit databaseError("Ошибка обновления записи: " + query.lastError().text());
    }

    return success;
}

bool CDatabase::deleteRecord(int id)
{
    QMutexLocker locker(&m_mutex);

    if (!m_database.isOpen())
    {
        return false;
    }

    QSqlQuery query(m_database);
    query.prepare("DELETE FROM records WHERE id = :id");
    query.bindValue(":id", id);

    bool success = query.exec();
    if (!success)
    {
        emit databaseError("Ошибка удаления записи: " + query.lastError().text());
    }

    return success;
}

bool CDatabase::deleteAllRecords()
{
    QMutexLocker locker(&m_mutex);

    if (!m_database.isOpen())
    {
        return false;
    }

    QSqlQuery query(m_database);
    bool success = query.exec("DELETE FROM records");

    if (success)
    {
        query.exec("VACUUM");
    } else
    {
        emit databaseError("Ошибка удаления всех записей: " + query.lastError().text());
    }

    return success;
}

int CDatabase::getRecordCount()
{
    QMutexLocker locker(&m_mutex);

    if (!m_database.isOpen())
    {
        return 0;
    }

    QSqlQuery query(m_database);
    if (query.exec("SELECT COUNT(*) FROM records") && query.next())
    {
        return query.value(0).toInt();
    }

    return 0;
}
