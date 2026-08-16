#pragma once

#include <QWidget>

class QTableWidget;
class QLineEdit;
class ImageData;

// Dockable panel showing FITS header cards / XISF metadata as a searchable
// key / value / comment table.
class HeaderPanel : public QWidget {
    Q_OBJECT

public:
    explicit HeaderPanel(QWidget *parent = nullptr);

    void setImage(const ImageData &image);
    void clear();

private slots:
    void applyFilter(const QString &text);

private:
    QTableWidget *m_table;
    QLineEdit *m_filterEdit;
};
