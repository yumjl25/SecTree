#include "text_loader.h"

#include <QFile>
#include <QFileInfo>
#include <QStringDecoder>
#include <stdexcept>

TextFile loadTextFile(const QString& path){
    QFileInfo info(path);

    if (info.suffix().compare(
            "txt", Qt::CaseInsensitive) != 0)
    {
        throw std::runtime_error(
            "Допускаются только файлы TXT"
        );
    }

    QFile file(path);

    if (!file.open(QIODevice::ReadOnly)){
        throw std::runtime_error(
            "Не удалось открыть файл"
        );
    }

    constexpr qint64 maxSize = 1024 * 1024;

    if (file.size() > maxSize){
        throw std::runtime_error(
            "Размер файла превышает 1 МБ"
        );
    }

    QByteArray data = file.read(maxSize + 1);

    if (file.error() != QFileDevice::NoError){
        throw std::runtime_error(
            "Ошибка чтения файла"
        );
    }

    file.close();

    if (data.size() > maxSize){
        throw std::runtime_error(
            "Размер файла превышает 1 МБ"
        );
    }

    QStringDecoder decoder(QStringDecoder::Utf8);

    QString content = decoder(data);

    if (decoder.hasError()){
        throw std::runtime_error(
            "Файл должен иметь кодировку UTF-8"
        );
    }

    if (content.contains(QChar::Null)){
        throw std::runtime_error(
            "Файл содержит недопустимые нулевые символы"
        );
    }

    if (info.fileName().toUcs4().size() > 255){
        throw std::runtime_error(
            "Слишком длинное имя файла"
        );
    }

    return TextFile{
        content,
        info.fileName()
    };
}