#ifndef Database_H
#define Database_H

#include <QObject>
#include <QtSql/QtSql>
#include <QSqlQuery>
#include <QSqlError>
#include <QVector>
#include <QVariant>
#include <QDebug>
#include <QDir>
#include <QStandardPaths>
#include <QMutex>
/**
 * @struct TDataRecord
 * @brief Структура для хранения записи данных о файлах
 *
 * @note Все строковые поля должны быть в кодировке UTF-8
 *
 * @see Database
 */
inline bool stringToBool(const QString& str)
{
    QString lower = str.trimmed().toLower();
    return lower == "true" || lower == "1" || lower == "yes";
}

struct TDataRecord
{
    int i_id = 0;
    QString str_texteditor;
    QString str_fileformats;
    QString str_encoding;
    bool b_hasIntellisense = false;
    bool b_hasPlugins = false;
    bool b_canCompile = false;
    QString str_sourceFile;
    QString str_sourceType; // "json" или "xml"

    QVariantMap toVariantMap() const
    {
        return
        {
            {"id", i_id},
            {"text_editor", str_texteditor},
            {"file_formats", str_fileformats},
            {"encoding", str_encoding},
            {"has_intellisense", b_hasIntellisense},
            {"has_plugins", b_hasPlugins},
            {"can_compile", b_canCompile},
            {"source_file", str_sourceFile},
            {"source_type", str_sourceType}
        };
    }

    static TDataRecord fromVariantMap(const QVariantMap& map)
    {
        TDataRecord record;
        record.i_id = map.value("id").toInt();
        record.str_texteditor = map.value("text_editor").toString();
        record.str_fileformats = map.value("file_formats").toString();
        record.str_encoding = map.value("encoding").toString();
        record.b_hasIntellisense = stringToBool(map.value("has_intellisense").toString());
        record.b_hasPlugins = stringToBool(map.value("has_plugins").toString());
        record.b_canCompile = stringToBool(map.value("cancompile").toString());
        record.str_sourceFile = map.value("source_file").toString();
        record.str_sourceType = map.value("source_type").toString();
        return record;
    }
};

/**
 * @class СDatabase
 * @brief Класс для управления подключением к SQLite базе данных
 *
 * @details Предоставляет потокобезопасный интерфейс для работы с БД.
 *          Автоматически создает файл базы данных при первом запуске.
 *          Все операции с БД защищены мьютексом для безопасного доступа
 *          из нескольких потоков.
 *
 * @note Файл базы данных создается в той же директории, что и исполняемый файл
 * @warning Не копируйте объекты Database - используйте указатели или ссылки
 *
 * Пример использования:
 * @code
 * Database db;
 * if (db.initialize()) {
 *     DataRecord record;
 *     record.firstName = "Иван";
 *     record.lastName = "Петров";
 *     db.insertRecord(record);
 *
 *     auto records = db.getAllRecords();
 *     qDebug() << "Всего записей:" << records.size();
 * }
 * @endcode
 */

class CDatabase : public QObject
{
    Q_OBJECT

public:
    explicit CDatabase(QObject* parent = nullptr);
    ~CDatabase();

    bool initialize();
    bool isInitialized() const { return m_bInitialized; }

    // Потокобезопасные операции
    QVector<TDataRecord> getAllRecords();
    bool insertRecord(const TDataRecord& record);
    bool updateRecord(const TDataRecord& record);
    bool deleteRecord(int id);
    bool deleteAllRecords();

    int getRecordCount();

signals:
    void databaseError(const QString& error);

private:
    bool createTables();
    QSqlDatabase m_database;
    bool m_bInitialized;
    QMutex m_mutex;
    QString m_dbPath;
};

#endif // Database_H
