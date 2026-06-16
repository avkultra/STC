#ifndef PARSER_H
#define PARSER_H

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>
#include <QDebug>
#include "DataBase\database.h"

//! @brief
//! Парсеры файлов JSon и Xml

namespace JsonParser
{
    inline bool jsonToBool(const QJsonValue& value)
    {
        if (value.isBool())
            return value.toBool();
        return stringToBool(value.toString());
    }

    inline QVector<TDataRecord> parseFile(const QString& filePath)
    {
        QVector<TDataRecord> records;

        QFile file(filePath);
        if (!file.open(QIODevice::ReadOnly))
        {
            throw std::runtime_error("Не удалось открыть файл");
        }

        QByteArray data = file.readAll();
        file.close();

        QJsonDocument doc = QJsonDocument::fromJson(data);
        if (doc.isNull())
        {
            throw std::runtime_error("Неверный JSON формат");
        }

        if (doc.isArray())
        {
            QJsonArray array = doc.array();
            for (int i = 0; i < array.size(); ++i)
            {
                const QJsonValue& value = array.at(i);
                if (value.isObject())
                {
                    QJsonObject obj = value.toObject();
                    TDataRecord record;
                    record.str_texteditor = obj.value("texteditor").toString();
                    record.str_fileformats = obj.value("fileformats").toString();
                    record.str_encoding = obj.value("encoding").toString();
                    record.b_hasIntellisense = jsonToBool(obj.value("hasintellisense"));
                    record.b_hasPlugins = jsonToBool(obj.value("hasplugins"));
                    record.b_canCompile = jsonToBool(obj.value("cancompile"));
                    record.str_sourceFile = QFileInfo(filePath).fileName();
                    record.str_sourceType = "json";
                    records.append(record);
                }
            }
        }
        else if (doc.isObject())
        {
            QJsonObject rootObj = doc.object();
            if (rootObj.contains("root") && rootObj.value("root").isObject())
            {
                // Формат с root
                QJsonObject obj = rootObj.value("root").toObject();
                TDataRecord record;
                record.str_texteditor = obj.value("texteditor").toString();
                record.str_fileformats = obj.value("fileformats").toString();
                record.str_encoding = obj.value("encoding").toString();
                record.b_hasIntellisense = jsonToBool(obj.value("hasintellisense"));
                record.b_hasPlugins = jsonToBool(obj.value("hasplugins"));
                record.b_canCompile = jsonToBool(obj.value("cancompile"));
                record.str_sourceFile = QFileInfo(filePath).fileName();
                record.str_sourceType = "json";
                records.append(record);
            }
        }

        return records;
    }


    inline void exportRecord(const TDataRecord& record, const QString& filePath)
    {
        QJsonObject obj;
        obj.insert("id", record.i_id);
        obj.insert("texteditor", record.str_texteditor);
        obj.insert("fileformats", record.str_fileformats);
        obj.insert("encoding", record.str_encoding);
        obj.insert("hasintellisense", record.b_hasIntellisense);
        obj.insert("hasplugins", record.b_hasPlugins);
        obj.insert("cancompile", record.b_canCompile);
        obj.insert("sourcefile", record.str_sourceFile);
        obj.insert("sourcetype", record.str_sourceType);

        QJsonDocument doc(obj);

        QFile file(filePath);
        if (file.open(QIODevice::WriteOnly))
        {
            file.write(doc.toJson());
            file.close();
        }
    }
}

namespace XmlParser
{
    inline QVector<TDataRecord> parseFile(const QString& filePath)
    {
        QVector<TDataRecord> records;
        QFile file(filePath);
        if (!file.open(QIODevice::ReadOnly))
        {
            throw std::runtime_error("Не удалось открыть файл");
        }
        QXmlStreamReader xml(&file);
        TDataRecord currentRecord;
        QString currentElement;
        while (!xml.atEnd() && !xml.hasError())
        {
            QXmlStreamReader::TokenType token = xml.readNext();
            if (token == QXmlStreamReader::StartElement)
            {
                currentElement = xml.name().toString();
                if (currentElement == "root" || currentElement == "person")
                {
                    currentRecord = TDataRecord();
                }
            }
            else if (token == QXmlStreamReader::Characters)
            {
                QString text = xml.text().toString().trimmed();
                if (currentElement == "texteditor")
                {
                    currentRecord.str_texteditor = text;
                }
                else if (currentElement == "fileformats")
                {
                    currentRecord.str_fileformats = text;
                }
                else if (currentElement == "encoding")
                {
                    currentRecord.str_encoding = text;
                }
                else if (currentElement == "hasintellisense")
                {
                    currentRecord.b_hasIntellisense = stringToBool(text);
                }
                else if (currentElement == "hasplugins")
                {
                    currentRecord.b_hasPlugins = stringToBool(text);
                }
                else if (currentElement == "cancompile")
                {
                    currentRecord.b_canCompile = stringToBool(text);
                }
            }
            else if (token == QXmlStreamReader::EndElement)
            {
                QString elementName = xml.name().toString();
                if (elementName == "root" || elementName == "person")
                {
                    currentRecord.str_sourceFile = QFileInfo(filePath).fileName();
                    currentRecord.str_sourceType = "xml";
                    records.append(currentRecord);
                }
                currentElement.clear();
            }
        }
        file.close();
        if (xml.hasError())
        {
            throw std::runtime_error("Ошибка парсинга XML: " + xml.errorString().toStdString());
        }
        return records;
    }
    inline void exportRecord(const TDataRecord& record, const QString& filePath)
    {
        QFile file(filePath);
        if (!file.open(QIODevice::WriteOnly))
        {
            return;
        }

        QXmlStreamWriter xml(&file);
        xml.setAutoFormatting(true);
        xml.writeStartDocument();
        xml.writeStartElement("root");
        xml.writeTextElement("id", QString::number(record.i_id));
        xml.writeTextElement("text_editor", record.str_texteditor);
        xml.writeTextElement("file_formats", record.str_fileformats);
        xml.writeTextElement("encoding", record.str_encoding);
        xml.writeTextElement("has_intellisense", record.b_hasIntellisense ? "true" : "false");
        xml.writeTextElement("has_plugins", record.b_hasPlugins ? "true" : "false");
        xml.writeTextElement("can_compile", record.b_canCompile ? "true" : "false");
        xml.writeTextElement("source_file", record.str_sourceFile);
        xml.writeTextElement("source_type", record.str_sourceType);
        xml.writeEndElement();
        xml.writeEndDocument();
        file.close();
    }
}
#endif // PARSER_H
