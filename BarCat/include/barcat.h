#pragma once
#include <QtCore/qglobal.h>
#include <QByteArray>
#include <QImage>
#include <optional>
#if defined(BARCAT_STATIC)
#define BARCAT_API
#elif defined(BARCAT_BUILD)
#define BARCAT_API Q_DECL_EXPORT
#else
#define BARCAT_API Q_DECL_IMPORT
#endif
// Оценка качества, не статистическая вероятность.
struct BarCatDecodeResult {
    quint32 id = 0;
    int formatVersion = 0;
    int confidence = 0;
    int correctedSymbols = 0;
    int erasedSymbols = 0;
    int geometryMatches = 0;
    int geometryChecked = 0;
};
class BARCAT_API BarCat final {
public:
    static QByteArray version();
    static int formatVersion() noexcept;
    static QImage encode(quint32 id, int dpi = 300);
    static QByteArray encodeSvg(quint32 id);
    static std::optional<quint32> decode(const QImage &image);
    static std::optional<BarCatDecodeResult> decodeDetailed(const QImage &image, int minimumConfidence = 0);
    static bool validate(const QImage &image);
};
