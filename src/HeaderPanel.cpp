#include "HeaderPanel.h"
#include "ImageData.h"

#include <QTableWidget>
#include <QHeaderView>
#include <QLineEdit>
#include <QVBoxLayout>

HeaderPanel::HeaderPanel(QWidget *parent)
    : QWidget(parent)
{
    m_filterEdit = new QLineEdit(this);
    m_filterEdit->setPlaceholderText(tr("Filter keywords..."));
    connect(m_filterEdit, &QLineEdit::textChanged, this, &HeaderPanel::applyFilter);

    m_table = new QTableWidget(0, 3, this);
    m_table->setHorizontalHeaderLabels({tr("Keyword"), tr("Value"), tr("Comment")});
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Interactive);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_table->verticalHeader()->setVisible(false);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setAlternatingRowColors(true);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->addWidget(m_filterEdit);
    layout->addWidget(m_table);
}

void HeaderPanel::setImage(const ImageData &image)
{
    m_table->setRowCount(0);
    m_table->setRowCount(image.headerEntries.size());
    for (int i = 0; i < image.headerEntries.size(); ++i) {
        const HeaderEntry &e = image.headerEntries[i];
        m_table->setItem(i, 0, new QTableWidgetItem(e.key));
        m_table->setItem(i, 1, new QTableWidgetItem(e.value));
        m_table->setItem(i, 2, new QTableWidgetItem(e.comment));
    }
    m_table->resizeColumnToContents(1);
    applyFilter(m_filterEdit->text());
}

void HeaderPanel::clear()
{
    m_table->setRowCount(0);
}

void HeaderPanel::applyFilter(const QString &text)
{
    for (int row = 0; row < m_table->rowCount(); ++row) {
        bool match = text.isEmpty();
        if (!match) {
            for (int col = 0; col < m_table->columnCount() && !match; ++col) {
                QTableWidgetItem *item = m_table->item(row, col);
                if (item && item->text().contains(text, Qt::CaseInsensitive))
                    match = true;
            }
        }
        m_table->setRowHidden(row, !match);
    }
}
