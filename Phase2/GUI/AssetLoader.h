#pragma once

#include <QByteArray>
#include <QHash>
#include <QImage>
#include <QPixmap>
#include <QString>
#include <QStringList>

class AssetLoader {
public:
    static AssetLoader& instance();

    QByteArray readAssetBytes(const QString& resourcePath) const;
    QImage decodeImage(const QByteArray& bytes, const QString& resourcePath = QString()) const;
    QPixmap loadPixmap(const QString& resourcePath,
                       bool trimAlpha = false,
                       int maxDim = 1024,
                       bool flipHorizontal = false);

    bool verifyAllImages(const QStringList& resourcePaths, QStringList* errors = nullptr);

private:
    AssetLoader() = default;
    AssetLoader(const AssetLoader&) = delete;
    AssetLoader& operator=(const AssetLoader&) = delete;

    static QImage trimTransparentBounds(const QImage& img, int alphaThreshold = 16);

    QHash<QString, QPixmap> m_cache;
};
