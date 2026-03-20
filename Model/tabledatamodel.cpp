#include "tabledatamodel.h"


CTableDataModel::CTableDataModel(QObject* parent)
                   : QAbstractTableModel(parent)
{
}

CTableDataModel::~CTableDataModel()
{
}

int CTableDataModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid())
    {
        return 0;
    }

    return m_records.size();
}

int CTableDataModel::columnCount(const QModelIndex& parent) const
{
    if (parent.isValid())
    {
        return 0;
    }

    return ColumnCount;
}

QVariant CTableDataModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= m_records.size())
    {
        return QVariant();
    }

    const TDataRecord& record = m_records[index.row()];
    if (role == Qt::DisplayRole || role == Qt::EditRole)
    {
        switch (index.column())
        {
        case ColId:
            return record.i_id;
        case ColTexteditor:
            return record.str_texteditor;
        case ColFileformats:
            return record.str_fileformats;
        case ColEncoding:
            return record.str_encoding;
        case ColHasintellisense:
            return record.str_hasintellisense;
        case ColHasplugins:
            return record.str_hasplugins;
        case ColCancompile:
            return record.str_cancompile;
        case ColSourceFile:
            return record.str_sourceFile;
        case ColSourceType:
            return record.str_sourceType;
        default:
            return QVariant();
        }
    }

    return QVariant();
}

QVariant CTableDataModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (role != Qt::DisplayRole)
    {
        return QVariant();
    }

    if (orientation == Qt::Horizontal)
    {
        switch (section)
        {
        case ColId:
            return tr("ID");
        case ColTexteditor:
            return tr("Texteditor");
        case ColFileformats:
            return tr("Fileformats");
        case ColEncoding:
            return tr("Encoding");
        case ColHasintellisense:
            return tr("Hasintellisense");
        case ColHasplugins:
            return tr("Hasplugin");
        case ColCancompile:
            return tr("Cancompile");
        case ColSourceFile:
            return tr("SourceFile");
        case ColSourceType:
            return tr("SourceType");
        default:
            return QVariant();
        }
    }

    return QVariant();
}

bool CTableDataModel::setData(const QModelIndex& index, const QVariant& value, int role)
{
    if (!index.isValid() || role != Qt::EditRole)
    {
        return false;
    }

    if (index.row() >= m_records.size())
    {
        return false;
    }

    TDataRecord& record = m_records[index.row()];

    switch (index.column())
    {
        case ColTexteditor:
            record.str_texteditor = value.toString();
            break;
        case ColFileformats:
            record.str_fileformats = value.toString();
            break;
        case ColEncoding:
            record.str_encoding = value.toString();
            break;
        case ColHasintellisense:
            record.str_hasintellisense = value.toString();
            break;
        case ColHasplugins:
            record.str_hasplugins = value.toString();
            break;
        case ColCancompile:
            record.str_cancompile = value.toString();
            break;
        case ColSourceFile:
            record.str_sourceFile = value.toString();
            break;
        case ColSourceType:
            record.str_sourceType = value.toString();
            break;
        default:
            return false;
    }

    emit dataChanged(index, index, {role});
    return true;
}

Qt::ItemFlags CTableDataModel::flags(const QModelIndex& index) const
{
    Qt::ItemFlags flags = QAbstractTableModel::flags(index);

    if (index.isValid())
    {
        // Разрешаем редактирование всех колонок кроме ID, SourceFile и SourceType
        if (index.column() != ColId && index.column() != ColSourceFile && index.column() != ColSourceType)
        {
            flags |= Qt::ItemIsEditable;
        }
    }

    return flags;
}

void CTableDataModel::loadData(const QVector<TDataRecord>& records)
{
    beginResetModel();
    m_records = records;
    endResetModel();
}

void CTableDataModel::clearData()
{
    beginResetModel();
    m_records.clear();
    endResetModel();
}

bool CTableDataModel::insertRecord(const TDataRecord& record)
{
    beginInsertRows(QModelIndex(), m_records.size(), m_records.size());
    m_records.append(record);
    endInsertRows();

    return true;
}

bool CTableDataModel::updateRecord(int row, const TDataRecord& record)
{
    if (row < 0 || row >= m_records.size())
    {
        return false;
    }

    m_records[row] = record;
    emit dataChanged(index(row, 0), index(row, columnCount() - 1));

    return true;
}

bool CTableDataModel::deleteRecord(int row)
{
    if (row < 0 || row >= m_records.size())
    {
        return false;
    }

    beginRemoveRows(QModelIndex(), row, row);
    m_records.remove(row);
    endRemoveRows();

    return true;
}

TDataRecord CTableDataModel::getRecord(int row) const
{
    if (row >= 0 && row < m_records.size())
    {
        return m_records[row];
    }

    return TDataRecord();
}

QVector<TDataRecord> CTableDataModel::getAllRecords() const
{
    return m_records;
}

void CTableDataModel::refresh()
{
    emit dataChanged(index(0, 0), index(rowCount() - 1, columnCount() - 1));
}
