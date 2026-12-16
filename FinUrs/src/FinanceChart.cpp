
#include "FinanceChart.h"

#include <QPainter>
#include <QPaintEvent>
#include <QFont>
#include <QLocale>
#include <algorithm>

FinanceChart::FinanceChart(
    ChartType type,
    QWidget* parent
)
    : QWidget(parent),
      chartType(type)
{
    setMinimumSize(320, 320);

    setSizePolicy(
        QSizePolicy::Expanding,
        QSizePolicy::Expanding
    );
}

void FinanceChart::setCategories(
    const QMap<QString, qint64>& data
) {
    categories = data;
    update();
}

void FinanceChart::setMonthlyData(
    const QList<MonthlyFinance>& data
) {
    monthlyData = data;
    update();
}

void FinanceChart::setDarkTheme(bool dark) {
    darkTheme = dark;
    update();
}

void FinanceChart::paintEvent(QPaintEvent*) {
    QPainter painter(this);

    painter.setRenderHint(
        QPainter::Antialiasing
    );

    painter.setPen(Qt::NoPen);

    painter.setBrush(
        darkTheme
            ? QColor("#1e293b")
            : QColor("#ffffff")
    );

    painter.drawRoundedRect(
        rect().adjusted(1, 1, -1, -1),
        14,
        14
    );

    if (chartType == Pie) {
        drawPie(painter);
    } else {
        drawBar(painter);
    }
}

void FinanceChart::drawPie(QPainter& painter) {
    QColor textColor = darkTheme
        ? QColor("#e2e8f0")
        : QColor("#1e293b");

    QColor muted = darkTheme
        ? QColor("#94a3b8")
        : QColor("#64748b");

    QColor background = darkTheme
        ? QColor("#1e293b")
        : QColor("#ffffff");

    painter.setPen(textColor);

    painter.setFont(
        QFont("Segoe UI", 13, QFont::Bold)
    );

    painter.drawText(
        QRect(15, 10, width() - 30, 30),
        Qt::AlignCenter,
        QStringLiteral("Расходы по категориям")
    );

    qint64 total = 0;

    for (qint64 value : categories) {
        total += value;
    }

    if (total <= 0) {
        painter.setPen(muted);

        painter.drawText(
            rect(),
            Qt::AlignCenter,
            QStringLiteral("Нет расходов за этот период")
        );

        return;
    }

    // Оставляем не более 7 отдельных категорий.
    // Остальные объединяем в "Другие".

    QList<QPair<QString, qint64>> items;

    for (auto it = categories.begin();
         it != categories.end(); ++it) {
        items.append({it.key(), it.value()});
    }

    std::sort(
        items.begin(),
        items.end(),
        [](const auto& a, const auto& b) {
            return a.second > b.second;
        }
    );

    if (items.size() > 8) {
        qint64 other = 0;

        while (items.size() > 7) {
            other += items.takeLast().second;
        }

        items.append({
            QStringLiteral("Другие"),
            other
        });
    }

    int legendHeight = items.size() * 21;

    int availableHeight =
        height() - 75 - legendHeight;

    int diameter = qMax(
        55,
        qMin(width() - 50, availableHeight)
    );

    QRectF pie(
        (width() - diameter) / 2.0,
        45,
        diameter,
        diameter
    );

    int startAngle = 90 * 16;
    int remaining = 360 * 16;

    for (int i = 0; i < items.size(); ++i) {
        int span = i == items.size() - 1
            ? remaining
            : qRound(
                static_cast<double>(items[i].second)
                / total * 360 * 16
            );

        span = qBound(0, span, remaining);

        painter.setPen(Qt::NoPen);

        painter.setBrush(
            colors[i % colors.size()]
        );

        painter.drawPie(
            pie,
            startAngle,
            -span
        );

        startAngle -= span;
        remaining -= span;
    }

    double hole = diameter * 0.57;

    QRectF center(
        pie.center().x() - hole / 2,
        pie.center().y() - hole / 2,
        hole,
        hole
    );

    painter.setBrush(background);

    painter.drawEllipse(center);

    painter.setPen(textColor);

    painter.setFont(
        QFont("Segoe UI", 10, QFont::Bold)
    );

    QString totalText =
        QLocale().toString(total / 100)
        + "," + QString::number(total % 100).rightJustified(2, '0')
        + QStringLiteral(" ₸");

    painter.drawText(
        center.adjusted(3, 3, -3, -3),
        Qt::AlignCenter,
        totalText
    );

    painter.setFont(
        QFont("Segoe UI", 9)
    );

    int y = static_cast<int>(pie.bottom()) + 12;

    for (int i = 0; i < items.size(); ++i) {
        painter.setPen(Qt::NoPen);

        painter.setBrush(
            colors[i % colors.size()]
        );

        painter.drawRoundedRect(
            QRect(18, y + 4, 12, 12),
            3,
            3
        );

        double percent =
            static_cast<double>(items[i].second)
            / total * 100;

        painter.setPen(textColor);

        QString name = painter.fontMetrics()
            .elidedText(
                items[i].first,
                Qt::ElideRight,
                qMax(40, width() - 120)
            );

        painter.drawText(
            QRect(38, y, width() - 120, 20),
            Qt::AlignVCenter,
            name
        );

        painter.drawText(
            QRect(width() - 80, y, 60, 20),
            Qt::AlignRight | Qt::AlignVCenter,
            QString::number(percent, 'f', 1) + "%"
        );

        y += 21;
    }
}

void FinanceChart::drawBar(QPainter& painter) {
    QColor textColor = darkTheme
        ? QColor("#e2e8f0")
        : QColor("#1e293b");

    QColor gridColor = darkTheme
        ? QColor("#334155")
        : QColor("#e2e8f0");

    painter.setPen(textColor);

    painter.setFont(
        QFont("Segoe UI", 13, QFont::Bold)
    );

    painter.drawText(
        QRect(10, 10, width() - 20, 30),
        Qt::AlignCenter,
        QStringLiteral("Доходы и расходы")
    );

    if (monthlyData.isEmpty()) {
        return;
    }

    qint64 maxValue = 1;

    for (const auto& month : monthlyData) {
        maxValue = qMax(maxValue, month.income);
        maxValue = qMax(maxValue, month.expense);
    }

    QRectF plot(
        65,
        55,
        qMax(50, width() - 85),
        qMax(60, height() - 120)
    );

    painter.setFont(
        QFont("Segoe UI", 8)
    );

    for (int i = 0; i <= 4; ++i) {
        double y =
            plot.bottom() - plot.height() * i / 4.0;

        painter.setPen(gridColor);

        painter.drawLine(
            QPointF(plot.left(), y),
            QPointF(plot.right(), y)
        );

        painter.setPen(textColor);

        qint64 value =
            static_cast<qint64>(
                maxValue / 100.0 * i / 4.0
            );

        painter.drawText(
            QRectF(2, y - 10, 58, 20),
            Qt::AlignRight | Qt::AlignVCenter,
            QString::number(value)
        );
    }

    double groupWidth =
        plot.width() / monthlyData.size();

    double barWidth =
        qMin(26.0, groupWidth * 0.30);

    for (int i = 0; i < monthlyData.size(); ++i) {
        const auto& month = monthlyData[i];

        double x =
            plot.left()
            + groupWidth * i
            + groupWidth / 2;

        double incomeHeight =
            static_cast<double>(month.income)
            / maxValue * plot.height();

        double expenseHeight =
            static_cast<double>(month.expense)
            / maxValue * plot.height();

        painter.setPen(Qt::NoPen);

        painter.setBrush(QColor("#22c55e"));

        painter.drawRoundedRect(
            QRectF(
                x - barWidth - 2,
                plot.bottom() - incomeHeight,
                barWidth,
                incomeHeight
            ),
            3,
            3
        );

        painter.setBrush(QColor("#ef4444"));

        painter.drawRoundedRect(
            QRectF(
                x + 2,
                plot.bottom() - expenseHeight,
                barWidth,
                expenseHeight
            ),
            3,
            3
        );

        painter.setPen(textColor);

        painter.drawText(
            QRectF(
                x - groupWidth / 2,
                plot.bottom() + 5,
                groupWidth,
                22
            ),
            Qt::AlignCenter,
            month.month
        );
    }

    int legendY = height() - 24;

    painter.setPen(Qt::NoPen);

    painter.setBrush(QColor("#22c55e"));

    painter.drawRect(
        width() / 2 - 100,
        legendY,
        12,
        12
    );

    painter.setPen(textColor);

    painter.drawText(
        width() / 2 - 82,
        legendY + 11,
        QStringLiteral("Доходы")
    );

    painter.setPen(Qt::NoPen);

    painter.setBrush(QColor("#ef4444"));

    painter.drawRect(
        width() / 2 + 10,
        legendY,
        12,
        12
    );

    painter.setPen(textColor);

    painter.drawText(
        width() / 2 + 28,
        legendY + 11,
        QStringLiteral("Расходы")
    );
}
