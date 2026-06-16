#ifndef TABLEDATAMODEL_H
#define TABLEDATAMODEL_H

#include <QAbstractTableModel>
#include <QVector>
#include "DataBase\database.h"

/**
 * @class DataTableModel
 * @brief Кастомная табличная модель для отображения данных из БД
 *
 * @details Наследует QAbstractTableModel и предоставляет двумерное
 *          представление записей DataRecord в виде таблицы.
 *          Модель поддерживает редактирование, добавление и удаление записей.
 *
 * @note Модель не выполняет напрямую операции с БД - она только хранит данные
 *       и уведомляет представления об изменениях. За синхронизацию с БД
 *       отвечает контроллер (DataController).
 *
 * Пример использования с QTableView:
 * @code
 * CTableDataModel* model = new CTableDataModel(this);
 * QTableView *view = new QTableView(this);
 * view->setModel(model);
 *
 * // Загрузка данных
 * QVector<TDataRecord> records = db->getAllRecords();
 * model->loadData(records);
 *
 * // Редактирование
 * QModelIndex index = model->index(0, 1); // первая строка, колонка "Имя"
 * model->setData(index, "Новое имя");
 * @endcode
 *
 * @see TDataRecord
 * @see CDatabase
 */
class CTableDataModel  : public QAbstractTableModel
{
    Q_OBJECT

public:
    /**
     * @brief Конструктор модели
     * @param parent Указатель на родительский объект (по умолчанию nullptr)
     *
     * Инициализирует пустую модель без данных.
     */
    explicit CTableDataModel(QObject* parent = nullptr);
    ~CTableDataModel();
    //! @brief Колличество строк
    //! @param parent модельный индекс
    //! @return int колличество строк
     int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    //! @brief Колличество колонок
    //! @param parent модельный индекс
    //! @return int колличество колонок
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    //! @brief Данные по индексу
    //! @param parent модельный индекс
    //! @param role роль
    //! @return Данные по индексу
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    //! @brief Заголовок
    //! @param section столбец
    //! @param orientation ориентация
    //! @param role роль
    //! @return QVariant данные
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    //! @brief Установка данных
    //! @param index модельный индекс
    //! @param value данные в формате QVariant
    //! @param role роль
    //! @return bool
    bool setData(const QModelIndex& index, const QVariant& value, int role = Qt::EditRole) override;
    //! @brief Флаги ячейки
    //! @param index модельный индекс
    //! @return Qt::ItemFlags флаги
    Qt::ItemFlags flags(const QModelIndex& index) const override;

    //! @brief Загрузузка записей
    //! @param records  веткор записей
    void loadData(const QVector<TDataRecord>& records);
    //! @brief Очистка данных
    void clearData();
    //! @brief Вставить запись
    //! @param record запись
    bool insertRecord(const TDataRecord& record);
    //! @brief Обновить запись в строке
    //! @param row строка
    //! @param record запись
    bool updateRecord(int row, const TDataRecord& record);
    //! @brief Удалить запись строки
    //! @param row номер строки
    bool deleteRecord(int row);
    //! @brief Получить запись строки
    //! @param row номер строки
    TDataRecord getRecord(int row) const;
    //! @brief Получить все записи
    //! @return QVector записей
    QVector<TDataRecord> getAllRecords() const;
    //! @brief Обновить
    void refresh();

signals:
    //! @brief
    //! Сигнал изменения ячеек
    void dataChanged(const QModelIndex& topLeft, const QModelIndex& bottomRight, const QList<int>& roles = QList<int>());
    void dataChanged();
    //! @brief
    //! Сигнал об ошибки
    //! @param error строка ошибки
    void errorOccurred(const QString& error);

private:
    //! @brief
    //! Вектор записей (данные модели)
    QVector<TDataRecord> m_records;


    //! @brief
    //! Колонки
enum Columns
    {
        ColId,
        ColTexteditor,
        ColFileformats,
        ColEncoding,
        ColHasintellisense,
        ColHasplugins,
        ColCancompile,
        ColSourceFile,
        ColSourceType,
        ColumnCount
    };
};


#endif // TABLEDATAMODEL_H
