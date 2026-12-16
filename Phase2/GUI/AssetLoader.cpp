#include "AssetLoader.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <algorithm>

#ifdef Q_OS_WIN
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <objbase.h>
#include <shlwapi.h>
#include <wincodec.h>
#endif

AssetLoader& AssetLoader::instance() {
    static AssetLoader s_instance;
    return s_instance;
}

QByteArray AssetLoader::readAssetBytes(const QString& resourcePath) const {
    QFile resFile(resourcePath);
    if (resFile.open(QIODevice::ReadOnly)) {
        return resFile.readAll();
    }

    // Fallback to filesystem relative to executable or current working directory
    QString rel = resourcePath;
    if (rel.startsWith(QStringLiteral(":/"))) {
        rel = rel.mid(2);
    }

    const QString appDir = QCoreApplication::applicationDirPath();
    const QStringList candidates = {
        QDir::cleanPath(appDir + QStringLiteral("/../") + rel),
        QDir::cleanPath(appDir + QStringLiteral("/") + rel),
        QDir::cleanPath(QDir::currentPath() + QStringLiteral("/") + rel),
        QDir::cleanPath(QDir::currentPath() + QStringLiteral("/../") + rel)
    };

    for (const QString& path : candidates) {
        QFile f(path);
        if (f.open(QIODevice::ReadOnly)) {
            return f.readAll();
        }
    }

    return {};
}

QImage AssetLoader::decodeImage(const QByteArray& bytes, const QString& resourcePath) const {
    if (bytes.isEmpty()) {
        return {};
    }

    QImage img;
    if (img.loadFromData(bytes)) {
        return img;
    }

#ifdef Q_OS_WIN
    Q_UNUSED(resourcePath);

    static bool s_comAttempted = false;
    if (!s_comAttempted) {
        s_comAttempted = true;
        CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    }

    IStream* stream = SHCreateMemStream(
        reinterpret_cast<const BYTE*>(bytes.constData()),
        static_cast<UINT>(bytes.size()));
    if (!stream) {
        return {};
    }

    IWICImagingFactory* factory = nullptr;
    HRESULT hr = CoCreateInstance(
        CLSID_WICImagingFactory,
        nullptr,
        CLSCTX_INPROC_SERVER,
        IID_PPV_ARGS(&factory));

    QImage result;
    if (SUCCEEDED(hr) && factory) {
        IWICBitmapDecoder* decoder = nullptr;
        hr = factory->CreateDecoderFromStream(
            stream,
            nullptr,
            WICDecodeMetadataCacheOnDemand,
            &decoder);

        if (SUCCEEDED(hr) && decoder) {
            IWICBitmapFrameDecode* frame = nullptr;
            hr = decoder->GetFrame(0, &frame);
            if (SUCCEEDED(hr) && frame) {
                UINT width = 0;
                UINT height = 0;
                frame->GetSize(&width, &height);

                IWICFormatConverter* converter = nullptr;
                hr = factory->CreateFormatConverter(&converter);
                if (SUCCEEDED(hr) && converter && width > 0 && height > 0) {
                    hr = converter->Initialize(
                        frame,
                        GUID_WICPixelFormat32bppPBGRA,
                        WICBitmapDitherTypeNone,
                        nullptr,
                        0.0,
                        WICBitmapPaletteTypeCustom);

                    if (SUCCEEDED(hr)) {
                        QImage out(static_cast<int>(width),
                                   static_cast<int>(height),
                                   QImage::Format_ARGB32_Premultiplied);
                        if (!out.isNull()) {
                            const UINT stride = static_cast<UINT>(out.bytesPerLine());
                            const UINT bufSize = stride * height;
                            hr = converter->CopyPixels(
                                nullptr,
                                stride,
                                bufSize,
                                reinterpret_cast<BYTE*>(out.bits()));
                            if (SUCCEEDED(hr)) {
                                result = std::move(out);
                            }
                        }
                    }
                }
                if (converter) {
                    converter->Release();
                }
                frame->Release();
            }
            decoder->Release();
        }
        factory->Release();
    }
    stream->Release();
    return result;
#else
    Q_UNUSED(resourcePath);
    return {};
#endif
}

QImage AssetLoader::trimTransparentBounds(const QImage& img, int alphaThreshold) {
    if (img.isNull() || !img.hasAlphaChannel()) {
        return img;
    }

    QImage rgba = img;
    if (rgba.format() != QImage::Format_ARGB32_Premultiplied &&
        rgba.format() != QImage::Format_ARGB32) {
        rgba = img.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    }

    const int w = rgba.width();
    const int h = rgba.height();
    int minX = w;
    int minY = h;
    int maxX = -1;
    int maxY = -1;

    for (int y = 0; y < h; ++y) {
        const QRgb* row = reinterpret_cast<const QRgb*>(rgba.constScanLine(y));
        for (int x = 0; x < w; ++x) {
            if (qAlpha(row[x]) > alphaThreshold) {
                minX = std::min(minX, x);
                minY = std::min(minY, y);
                maxX = std::max(maxX, x);
                maxY = std::max(maxY, y);
            }
        }
    }

    if (maxX < minX || maxY < minY) {
        return img;
    }

    return img.copy(minX, minY, maxX - minX + 1, maxY - minY + 1);
}

QPixmap AssetLoader::loadPixmap(const QString& resourcePath,
                                bool trimAlpha,
                                int maxDim,
                                bool flipHorizontal) {
    const QString key = QStringLiteral("%1|%2|%3|%4")
                            .arg(resourcePath)
                            .arg(trimAlpha ? 1 : 0)
                            .arg(maxDim)
                            .arg(flipHorizontal ? 1 : 0);

    auto it = m_cache.constFind(key);
    if (it != m_cache.constEnd()) {
        return it.value();
    }

    const QByteArray bytes = readAssetBytes(resourcePath);
    QImage img = decodeImage(bytes, resourcePath);
    if (img.isNull()) {
        return {};
    }

    if (trimAlpha) {
        img = trimTransparentBounds(img);
    }

    if (flipHorizontal) {
        img = img.mirrored(true, false);
    }

    if (maxDim > 0 && (img.width() > maxDim || img.height() > maxDim)) {
        img = img.scaled(maxDim, maxDim, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }

    QPixmap pm = QPixmap::fromImage(img);
    m_cache.insert(key, pm);
    return pm;
}

bool AssetLoader::verifyAllImages(const QStringList& resourcePaths, QStringList* errors) {
    bool ok = true;
    for (const QString& path : resourcePaths) {
        const QByteArray bytes = readAssetBytes(path);
        if (bytes.isEmpty()) {
            ok = false;
            if (errors) {
                errors->append(QStringLiteral("Missing resource bytes: %1").arg(path));
            }
            continue;
        }
        const QImage img = decodeImage(bytes, path);
        if (img.isNull() || img.width() <= 0 || img.height() <= 0) {
            ok = false;
            if (errors) {
                errors->append(QStringLiteral("Failed to decode image: %1").arg(path));
            }
        }
    }
    return ok;
}
