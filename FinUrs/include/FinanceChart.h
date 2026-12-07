
#ifndef FINANCECHART_H
#define FINANCECHART_H

#include <QWidget>
#include <QMap>
#include <QList>
#include <QString>
#include <QColor>

struct MonthlyFinance {
    QString month;
    qint64 income = 0;
    qint64 expense = 0;
};

class FinanceChart : public QWidget {
public:
    enum ChartType {
        Pie,
        Bar
    };

    explicit FinanceChart(
        ChartType type,
        QWidget* parent = nullptr
    );

    void setCategories(
        const QMap<QString, qint64>& data
    );

    void setMonthlyData(
        const QList<MonthlyFinance>& data
    );

    void setDarkTheme(bool dark);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    ChartType chartType;

    bool darkTheme = true;

    QMap<QString, qint64> categories;

    QList<MonthlyFinance> monthlyData;

    QList<QColor> colors = {
        QColor("#818cf8"),
        QColor("#2dd4bf"),
        QColor("#f59e0b"),
        QColor("#f472b6"),
        QColor("#60a5fa"),
        QColor("#a78bfa"),
        QColor("#fb7185"),
        QColor("#34d399")
    };

    void drawPie(QPainter& painter);
    void drawBar(QPainter& painter);
};

#endif
