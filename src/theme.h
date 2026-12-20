#pragma once

#include <QColor>
#include <QObject>
#include <QString>
#include <QVariantMap>

// Cross-platform Prosperous Universe (APEX) design system sampled directly from
// the live APEX interface: #26343e slate-blue buffer headers, #222222 matte
// charcoal interiors, #42361c amber-tinted inputs, #f7a600 primary actions,
// and #3fa2de cyan links.
class Theme : public QObject {
    Q_OBJECT
    Q_PROPERTY(QColor accent READ accent CONSTANT)
    Q_PROPERTY(QColor accentForeground READ accentForeground CONSTANT)
    Q_PROPERTY(QColor background READ background CONSTANT)
    Q_PROPERTY(QColor topBar READ topBar CONSTANT)
    Q_PROPERTY(QColor bottomBar READ bottomBar CONSTANT)
    Q_PROPERTY(QColor surface READ surface CONSTANT)
    Q_PROPERTY(QColor header READ header CONSTANT)
    Q_PROPERTY(QColor subHeader READ subHeader CONSTANT)
    Q_PROPERTY(QColor inputBg READ inputBg CONSTANT)
    Q_PROPERTY(QColor rowAlt READ rowAlt CONSTANT)
    Q_PROPERTY(QColor border READ border CONSTANT)
    Q_PROPERTY(QColor divider READ divider CONSTANT)
    Q_PROPERTY(QColor foreground READ foreground CONSTANT)
    Q_PROPERTY(QColor muted READ muted CONSTANT)
    Q_PROPERTY(QColor cyan READ cyan CONSTANT)
    Q_PROPERTY(QColor green READ green CONSTANT)
    Q_PROPERTY(QColor yellow READ yellow CONSTANT)
    Q_PROPERTY(QColor red READ red CONSTANT)
    Q_PROPERTY(QVariantMap colors READ colors CONSTANT)
    Q_PROPERTY(bool light READ light CONSTANT)
    Q_PROPERTY(int radius READ radius CONSTANT)

public:
    explicit Theme(QObject *parent = nullptr);

    QColor accent() const { return QColor(QStringLiteral("#f7a600")); }
    QColor accentForeground() const { return QColor(QStringLiteral("#1a1a1a")); }
    QColor background() const { return QColor(QStringLiteral("#1c1f24")); }
    QColor topBar() const { return QColor(QStringLiteral("#252629")); }
    QColor bottomBar() const { return QColor(QStringLiteral("#1f1e1e")); }
    QColor surface() const { return QColor(QStringLiteral("#222222")); }
    QColor header() const { return QColor(QStringLiteral("#26343e")); }
    QColor subHeader() const { return QColor(QStringLiteral("#1e2022")); }
    QColor inputBg() const { return QColor(QStringLiteral("#42361c")); }
    QColor rowAlt() const { return QColor(QStringLiteral("#262626")); }
    QColor border() const { return QColor(QStringLiteral("#323a42")); }
    QColor divider() const { return QColor(QStringLiteral("#2c2d30")); }
    QColor foreground() const { return QColor(QStringLiteral("#cccccc")); }
    QColor muted() const { return QColor(QStringLiteral("#858d94")); }
    QColor cyan() const { return QColor(QStringLiteral("#3fa2de")); }
    QColor green() const { return QColor(QStringLiteral("#5cb85c")); }
    QColor yellow() const { return QColor(QStringLiteral("#f0ad4e")); }
    QColor red() const { return QColor(QStringLiteral("#d9534f")); }
    QVariantMap colors() const;
    bool light() const { return false; }
    int radius() const { return 0; }

    Q_INVOKABLE QColor tickerBg(const QString &ticker, const QString &category = {}) const;
    Q_INVOKABLE QColor tickerBorder(const QString &ticker, const QString &category = {}) const;
};
