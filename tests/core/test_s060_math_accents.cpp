// SPDX-License-Identifier: GPL-3.0-or-later
// S060: accents are laid out from glyph ink and the MATH constants, with wide accents using the
// font's horizontal constructions. The fake font makes the expected geometry independent of Qt.
#include "hitokoto/core/math.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <map>
#include <random>
#include <string>
#include <vector>

using namespace hitokoto::core;

namespace {

constexpr double kPx = 20;

class AccentFont final : public MathFont {
public:
    [[nodiscard]] double unitsPerEm() const override { return 1000; }
    [[nodiscard]] std::uint16_t glyph(char32_t c) const override {
        if (c == U'') {
            return 0;
        }
        if (const auto it = ids_.find(c); it != ids_.end()) {
            return it->second;
        }
        const auto id = static_cast<std::uint16_t>(ids_.size() + 1);
        ids_[c] = id;
        return id;
    }
    [[nodiscard]] double advance(std::uint16_t g) const override {
        return metrics_.contains(g) ? metrics_.at(g).first : 500;
    }
    [[nodiscard]] GlyphBounds bounds(std::uint16_t g) const override {
        return metrics_.contains(g) ? metrics_.at(g).second : GlyphBounds{0, -100, 450, 650};
    }

    std::uint16_t add(double advance, GlyphBounds bounds) {
        const auto id = static_cast<std::uint16_t>(30000 + metrics_.size());
        metrics_[id] = {advance, bounds};
        return id;
    }
    void set(std::uint16_t glyph, double advance, GlyphBounds bounds) { metrics_[glyph] = {advance, bounds}; }

private:
    mutable std::map<char32_t, std::uint16_t> ids_;
    std::map<std::uint16_t, std::pair<double, GlyphBounds>> metrics_;
};

MathTable accentTable() {
    MathTable table;
    MathConstants& c = table.constants;
    c.scriptPercentScaleDown = 70;
    c.scriptScriptPercentScaleDown = 50;
    c.accentBaseHeight = 480;
    c.flattenedAccentBaseHeight = 656;
    c.overbarVerticalGap = 175;
    c.overbarRuleThickness = 68;
    c.overbarExtraAscender = 68;
    c.underbarVerticalGap = 175;
    c.underbarRuleThickness = 68;
    c.underbarExtraDescender = 68;
    table.minConnectorOverlap = 100;
    return table;
}

double units(double designUnits) {
    return designUnits * kPx / 1000;
}

MathLayout lay(std::u16string_view source, const AccentFont& font, const MathTable& table, bool display = false) {
    return layoutMath(source, font, table, kPx, display);
}

std::string errorOf(const MathLayout& layout) {
    return layout.error ? layout.error->message : std::string();
}

}  // namespace

TEST(S060_MathAccents, CommonGlyphAccentsLayOut) {
    AccentFont font;
    const MathTable table = accentTable();
    const std::vector<std::pair<std::u16string, char32_t>> commands{
        {u"\\hat{x}", U'\u0302'},   {u"\\tilde{x}", U'\u0303'}, {u"\\bar{x}", U'\u0305'},   {u"\\vec{x}", U'\u20D7'},
        {u"\\dot{x}", U'\u0307'},   {u"\\ddot{x}", U'\u0308'},  {u"\\breve{x}", U'\u0306'}, {u"\\acute{x}", U'\u0301'},
        {u"\\grave{x}", U'\u0300'}, {u"\\check{x}", U'\u030C'},
    };
    for (const auto& [source, accent] : commands) {
        const MathLayout layout = lay(source, font, table);
        ASSERT_FALSE(layout.error.has_value()) << errorOf(layout);
        ASSERT_EQ(layout.glyphs.size(), 2U) << "the base and one accent glyph";
        EXPECT_EQ(layout.glyphs.back().glyph, font.glyph(accent));
    }
}

TEST(S060_MathAccents, AccentIsCentredWithTheBaseItalicCorrection) {
    AccentFont font;
    MathTable table = accentTable();
    const std::uint16_t base = font.glyph(U'\U0001D465');  // mathematical italic x
    const std::uint16_t accent = font.glyph(U'\u0302');
    font.set(accent, 0, {100, 0, 300, 400});
    table.italicCorrections[base] = 100;

    const MathLayout layout = lay(u"\\hat{x}", font, table);
    ASSERT_FALSE(layout.error.has_value()) << errorOf(layout);
    ASSERT_EQ(layout.glyphs.size(), 2U);
    const double baseWidth = units(500);
    const double accentWidth = units(200);
    const double italic = units(100);
    const double expectedX = (baseWidth - accentWidth) / 2 + italic / 2;
    // The glyph origin is normalized so that its ink starts at the accent box's left edge.
    EXPECT_NEAR(layout.glyphs.back().x + units(100), expectedX, 1e-9);
    EXPECT_GE(layout.ascent, units(650) + units(400));
}

TEST(S060_MathAccents, MultiCharacterBaseDoesNotUseTheLastLettersItalicCorrection) {
    AccentFont font;
    MathTable table = accentTable();
    const std::uint16_t accent = font.glyph(U'\u0302');
    font.set(accent, 0, {100, 0, 300, 400});
    for (const char32_t c : {U'\U0001D434', U'\U0001D435'}) {
        table.italicCorrections[font.glyph(c)] = 100;
    }

    const MathLayout layout = lay(u"\\hat{AB}", font, table);
    ASSERT_FALSE(layout.error.has_value()) << errorOf(layout);
    ASSERT_EQ(layout.glyphs.size(), 3U);
    const double expectedX = (units(1000) - units(200)) / 2;
    EXPECT_NEAR(layout.glyphs.back().x + units(100), expectedX, 1e-9);
}

TEST(S060_MathAccents, WideAccentsUseHorizontalVariants) {
    AccentFont font;
    MathTable table = accentTable();
    const std::uint16_t hat = font.glyph(U'\u0302');
    const std::uint16_t wide = font.add(1200, {0, 0, 1100, 500});
    table.horizontal[hat] = GlyphConstruction{{{wide, 1200}}, {}};

    const MathLayout layout = lay(u"\\widehat{AB}", font, table);
    ASSERT_FALSE(layout.error.has_value()) << errorOf(layout);
    ASSERT_FALSE(layout.glyphs.empty());
    EXPECT_EQ(layout.glyphs.back().glyph, wide);
}

TEST(S060_MathAccents, WideAccentsUseHorizontalAssemblies) {
    AccentFont font;
    MathTable table = accentTable();
    const std::uint16_t hat = font.glyph(U'\u0302');
    const std::uint16_t left = font.add(600, {0, 0, 500, 400});
    const std::uint16_t right = font.add(600, {0, 0, 500, 400});
    table.horizontal[hat] = GlyphConstruction{{}, {{left, 0, 100, 600, false}, {right, 100, 0, 600, false}}};

    const MathLayout layout = lay(u"\\widehat{AB}", font, table);
    ASSERT_FALSE(layout.error.has_value()) << errorOf(layout);
    const auto hasGlyph = [&](std::uint16_t glyph) {
        return std::any_of(layout.glyphs.begin(), layout.glyphs.end(),
                           [&](const MathGlyph& g) { return g.glyph == glyph; });
    };
    EXPECT_TRUE(hasGlyph(left));
    EXPECT_TRUE(hasGlyph(right));
}

TEST(S060_MathAccents, OverAndUnderRulesSpanTheBase) {
    AccentFont font;
    const MathTable table = accentTable();
    const MathLayout over = lay(u"\\overline{AB}", font, table);
    const MathLayout under = lay(u"\\underline{AB}", font, table);
    ASSERT_FALSE(over.error.has_value()) << errorOf(over);
    ASSERT_FALSE(under.error.has_value()) << errorOf(under);
    ASSERT_EQ(over.rules.size(), 1U);
    ASSERT_EQ(under.rules.size(), 1U);
    EXPECT_DOUBLE_EQ(over.rules[0].width, units(1000));
    EXPECT_DOUBLE_EQ(under.rules[0].width, units(1000));
    EXPECT_DOUBLE_EQ(over.rules[0].height, units(68));
    EXPECT_DOUBLE_EQ(under.rules[0].height, units(68));
    EXPECT_GT(over.ascent, units(650));
    EXPECT_GT(under.descent, units(100));
}

TEST(S060_MathAccents, AccentsComposeWithFractionsScriptsAndDisplayMath) {
    AccentFont font;
    const MathTable table = accentTable();
    for (const std::u16string_view source : {u"\\hat{\\frac{a}{b}}", u"\\vec{f}_x", u"\\widehat{x^2}"}) {
        const MathLayout layout = lay(source, font, table, true);
        EXPECT_FALSE(layout.error.has_value()) << errorOf(layout);
        EXPECT_FALSE(layout.glyphs.empty());
    }
}

TEST(S060_MathAccents, MissingArgumentsAndBracesRemainErrors) {
    AccentFont font;
    const MathTable table = accentTable();
    EXPECT_EQ(errorOf(lay(u"\\hat", font, table)), "missing argument");
    EXPECT_EQ(errorOf(lay(u"\\vec", font, table)), "missing argument");
    EXPECT_EQ(errorOf(lay(u"\\overline{abc", font, table)), "missing }");
    EXPECT_TRUE(lay(u"\\hat{", font, table).error.has_value());
}

TEST(S060_MathAccents, ArbitraryAccentInputNeverCrashes) {
    AccentFont font;
    const MathTable table = accentTable();
    const std::vector<std::u16string> words{
        u"\\hat",  u"\\widehat", u"\\vec",   u"\\overline",      u"\\underline",
        u"\\frac", u"\\sqrt",    u"\\text{", u"\\begin{matrix}", u"\\end{matrix}",
    };
    const std::u16string alphabet = u"ab1{}^_&\\[]()|.' ~=+-";
    // NOLINTNEXTLINE(bugprone-random-generator-seed): a fixed seed keeps this robustness test reproducible.
    std::mt19937 random(59);
    for (int round = 0; round < 1000; ++round) {
        std::u16string source;
        const int length = static_cast<int>(random() % 40);
        for (int i = 0; i < length; ++i) {
            if (random() % 4 == 0) {
                source += words[random() % words.size()];
            } else {
                source += alphabet[random() % alphabet.size()];
            }
        }
        const MathLayout layout = lay(source, font, table);
        if (!layout.error) {
            EXPECT_TRUE(std::isfinite(layout.width));
            EXPECT_TRUE(std::isfinite(layout.ascent));
            EXPECT_TRUE(std::isfinite(layout.descent));
        }
    }
}
