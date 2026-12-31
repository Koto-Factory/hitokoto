// SPDX-License-Identifier: GPL-3.0-or-later
// S060: the manual accent document is checked with the real bundled font, not only with the fake
// metrics of the core tests. The editor check uses the same file the user can open.
#include "math_font.hpp"
#include "ui_test_support.hpp"

#include <QFile>
#include <QTest>

#include <utility>
#include <vector>

using namespace hitokoto;

namespace {

/// The formulas of the manual sample, with display blocks joined as S045 does for its sample.
std::vector<std::pair<std::u16string, bool>> sampleFormulas() {
    QFile file(QStringLiteral(HITOKOTO_SOURCE_DIR "/tests/data/math-accents.md"));
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    std::vector<std::u16string> lines;
    QString text = QString::fromUtf8(file.readAll());
    // Git checks text out with native line endings on Windows; QTextDocument exposes lines without
    // the carriage return, so do the same before handing the lines to the core.
    text.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    text.replace(QLatin1Char('\r'), QLatin1Char('\n'));
    for (const QString& line : text.split(QLatin1Char('\n'))) {
        lines.push_back(line.toStdU16String());
    }
    const auto shown = test::registry().renderDocument(lines, {});
    std::vector<std::pair<std::u16string, bool>> out;
    std::u16string block;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        for (const core::MathSpan& m : shown[i].math) {
            const std::u16string source = lines[i].substr(m.source.start, m.source.length);
            if (shown[i].mathBlock) {
                block += source + u"\n";
            } else {
                out.emplace_back(source, m.display);
            }
        }
        if (shown[i].mathBlock && shown[i].mathDelimiter && !shown[i].blockState.active()) {
            out.emplace_back(block, true);
            block.clear();
        }
    }
    return out;
}

}  // namespace

class tst_s060_math_accents : public QObject {
    Q_OBJECT
private slots:
    void theManualSampleLaysOutWithTheBundledFont() {
        const auto formulas = sampleFormulas();
        QCOMPARE(formulas.size(), std::size_t{18});
        for (const auto& [source, display] : formulas) {
            const core::MathLayout layout =
                core::layoutMath(source, ui::bundledMathMetrics(), ui::bundledMathTable(), 28, display);
            QVERIFY2(!layout.error, qPrintable(QString::fromStdU16String(source) + QStringLiteral(": ") +
                                               QString::fromStdString(layout.error ? layout.error->message : "")));
            QVERIFY(layout.width > 0);
            QVERIFY(!layout.glyphs.empty());
            for (const core::MathGlyph& glyph : layout.glyphs) {
                QVERIFY(glyph.glyph != 0);
            }
        }
    }

    void theManualSampleOpensInTheEditor() {
        test::Fixture f;
        QVERIFY(f.open(QStringLiteral(HITOKOTO_SOURCE_DIR "/tests/data/math-accents.md")));
        f.placeCaret(f.editor()->document()->blockCount() - 1);
        f.settle();
        QVERIFY(f.editor()->document()->blockCount() > 10);
        if (const QByteArray out = qgetenv("HITOKOTO_MATH_PREVIEW"); !out.isEmpty()) {
            QVERIFY(f.editor()->viewport()->grab().save(QString::fromLocal8Bit(out)));
        }
    }
};

QTEST_MAIN(tst_s060_math_accents)
#include "tst_s060_math_accents.moc"
