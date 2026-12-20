#include "theme.h"

#include <QSet>

Theme::Theme(QObject *parent)
    : QObject(parent) {}

QVariantMap Theme::colors() const {
    return {
        {QStringLiteral("background"), background()},
        {QStringLiteral("lighter_background"), surface()},
        {QStringLiteral("header"), header()},
        {QStringLiteral("selection"), QColor(QStringLiteral("#332b1a"))},
        {QStringLiteral("border"), border()},
        {QStringLiteral("foreground"), foreground()},
        {QStringLiteral("muted"), muted()},
        {QStringLiteral("accent"), accent()},
        {QStringLiteral("cyan"), cyan()},
        {QStringLiteral("green"), green()},
        {QStringLiteral("yellow"), yellow()},
        {QStringLiteral("red"), red()}
    };
}

QColor Theme::tickerBg(const QString &ticker, const QString &category) const {
    const QString t = ticker.toUpper();
    const QString c = category.toLower();

    // Consumables (classic PrUn crimson/burgundy)
    static const QSet<QString> kConsumables = {
        QStringLiteral("RAT"), QStringLiteral("DW"), QStringLiteral("OVE"), QStringLiteral("COF"),
        QStringLiteral("PWO"), QStringLiteral("EXO"), QStringLiteral("PT"), QStringLiteral("REP"),
        QStringLiteral("KOM"), QStringLiteral("MED"), QStringLiteral("HMS"), QStringLiteral("SCN"),
        QStringLiteral("SC"), QStringLiteral("ALE"), QStringLiteral("FIM"), QStringLiteral("MEA"),
        QStringLiteral("GIN"), QStringLiteral("WIN"), QStringLiteral("VG"), QStringLiteral("NST")
    };
    // Agricultural products (classic PrUn forest green)
    static const QSet<QString> kAgri = {
        QStringLiteral("GRN"), QStringLiteral("VEG"), QStringLiteral("BEA"), QStringLiteral("MAI"),
        QStringLiteral("NUT"), QStringLiteral("MUS"), QStringLiteral("GRA"), QStringLiteral("HCP"),
        QStringLiteral("HER"), QStringLiteral("HOP"), QStringLiteral("RCO"), QStringLiteral("CAF"),
        QStringLiteral("ALG"), QStringLiteral("PIB"), QStringLiteral("FOD"), QStringLiteral("DDT")
    };
    // Liquids & Gases (deep teal/cobalt)
    static const QSet<QString> kLiquids = {
        QStringLiteral("H2O"), QStringLiteral("O"), QStringLiteral("H"), QStringLiteral("N"),
        QStringLiteral("HE"), QStringLiteral("HE3"), QStringLiteral("AR"), QStringLiteral("AMM"),
        QStringLiteral("NE"), QStringLiteral("F"), QStringLiteral("CL")
    };
    // Fuels (warm olive-gold)
    static const QSet<QString> kFuel = {QStringLiteral("SF"), QStringLiteral("FF")};
    // Construction & Prefabs (industrial ochre/umber)
    static const QSet<QString> kConst = {
        QStringLiteral("MCG"), QStringLiteral("AEF"), QStringLiteral("SEA"), QStringLiteral("HSE"),
        QStringLiteral("MGC"), QStringLiteral("BL"), QStringLiteral("INS"), QStringLiteral("TSH"),
        QStringLiteral("BBH"), QStringLiteral("BSE"), QStringLiteral("BDE"), QStringLiteral("BTA"),
        QStringLiteral("LBH"), QStringLiteral("LSE"), QStringLiteral("LDE"), QStringLiteral("LTA"),
        QStringLiteral("RBH"), QStringLiteral("RSE"), QStringLiteral("RDE"), QStringLiteral("RTA"),
        QStringLiteral("ABH"), QStringLiteral("ASE"), QStringLiteral("ADE"), QStringLiteral("ATA"),
        QStringLiteral("TRU"), QStringLiteral("PSL")
    };
    // Buildings (dark charcoal-amber)
    static const QSet<QString> kBlds = {
        QStringLiteral("CM"), QStringLiteral("HB1"), QStringLiteral("HB2"), QStringLiteral("HB3"),
        QStringLiteral("HB4"), QStringLiteral("HB5"), QStringLiteral("HBB"), QStringLiteral("HBC"),
        QStringLiteral("HBM"), QStringLiteral("HBL"), QStringLiteral("FRM"), QStringLiteral("FP"),
        QStringLiteral("RIG"), QStringLiteral("EXT"), QStringLiteral("COL"), QStringLiteral("STO"),
        QStringLiteral("HYF"), QStringLiteral("ORC"), QStringLiteral("FER"), QStringLiteral("CHP"),
        QStringLiteral("BMP"), QStringLiteral("SME"), QStringLiteral("PP1"), QStringLiteral("PP2")
    };

    if (kConsumables.contains(t) || c.contains(QStringLiteral("consumable")))
        return QColor(QStringLiteral("#5c2020"));
    if (kAgri.contains(t) || c.contains(QStringLiteral("agricult")))
        return QColor(QStringLiteral("#234a26"));
    if (kLiquids.contains(t) || c.contains(QStringLiteral("liquid")) || c.contains(QStringLiteral("gas")))
        return QColor(QStringLiteral("#1d4563"));
    if (kFuel.contains(t) || c.contains(QStringLiteral("fuel")))
        return QColor(QStringLiteral("#5a4917"));
    if (kConst.contains(t) || c.contains(QStringLiteral("construct")) || c.contains(QStringLiteral("prefab")))
        return QColor(QStringLiteral("#4a3723"));
    if (kBlds.contains(t) || c == QStringLiteral("building"))
        return QColor(QStringLiteral("#362b14"));
    if (c.contains(QStringLiteral("plastic")) || t == QStringLiteral("PG"))
        return QColor(QStringLiteral("#4f233e"));
    if (c.contains(QStringLiteral("metal")) || c.contains(QStringLiteral("mineral")) || c.contains(QStringLiteral("ore")))
        return QColor(QStringLiteral("#3b424c"));
    if (c.contains(QStringLiteral("chem")) || c.contains(QStringLiteral("element")))
        return QColor(QStringLiteral("#462c59"));
    return QColor(QStringLiteral("#333840"));
}

QColor Theme::tickerBorder(const QString &ticker, const QString &category) const {
    return tickerBg(ticker, category).lighter(145);
}
