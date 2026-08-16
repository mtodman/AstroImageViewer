#include "AdjustPanel.h"
#include "HistogramWidget.h"

#include <QComboBox>
#include <QSlider>
#include <QLabel>
#include <QCheckBox>
#include <QPushButton>
#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <cmath>
#include <algorithm>

namespace {
constexpr int kSliderRes = 1000;
}

AdjustPanel::AdjustPanel(QWidget *parent)
    : QWidget(parent)
{
    buildUi();
    syncSlidersFromParams();
}

void AdjustPanel::buildUi()
{
    m_histogram = new HistogramWidget(this);

    m_modeCombo = new QComboBox(this);
    m_modeCombo->addItem(tr("Auto (recommended)"), static_cast<int>(StretchMode::Auto));
    m_modeCombo->addItem(tr("Linear"), static_cast<int>(StretchMode::Linear));
    m_modeCombo->addItem(tr("Logarithmic"), static_cast<int>(StretchMode::Logarithmic));
    m_modeCombo->addItem(tr("Square Root"), static_cast<int>(StretchMode::SquareRoot));
    m_modeCombo->addItem(tr("Asinh"), static_cast<int>(StretchMode::AsinH));

    auto makeSlider = [this](int min, int max, int value) {
        auto *s = new QSlider(Qt::Horizontal, this);
        s->setRange(min, max);
        s->setValue(value);
        return s;
    };

    m_blackSlider = makeSlider(0, kSliderRes, 0);
    m_whiteSlider = makeSlider(0, kSliderRes, kSliderRes);
    m_gammaSlider = makeSlider(10, 500, 100);       // 0.10 .. 5.00
    m_brightnessSlider = makeSlider(-500, 500, 0);  // -0.5 .. 0.5
    m_contrastSlider = makeSlider(-100, 100, 0);    // -1.0 .. 1.0

    m_blackLabel = new QLabel(this);
    m_whiteLabel = new QLabel(this);
    m_gammaLabel = new QLabel(this);
    m_brightnessLabel = new QLabel(this);
    m_contrastLabel = new QLabel(this);

    m_invertCheck = new QCheckBox(tr("Invert"), this);
    m_autoButton = new QPushButton(tr("Auto Stretch"), this);
    m_resetButton = new QPushButton(tr("Reset"), this);

    auto rowWidget = [](QSlider *slider, QLabel *label) {
        auto *w = new QWidget;
        auto *h = new QHBoxLayout(w);
        h->setContentsMargins(0, 0, 0, 0);
        h->addWidget(slider, 1);
        h->addWidget(label);
        label->setMinimumWidth(48);
        label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        return w;
    };

    auto *form = new QFormLayout;
    form->addRow(tr("Stretch mode:"), m_modeCombo);
    form->addRow(tr("Black point:"), rowWidget(m_blackSlider, m_blackLabel));
    form->addRow(tr("White point:"), rowWidget(m_whiteSlider, m_whiteLabel));
    form->addRow(tr("Gamma:"), rowWidget(m_gammaSlider, m_gammaLabel));
    form->addRow(tr("Brightness:"), rowWidget(m_brightnessSlider, m_brightnessLabel));
    form->addRow(tr("Contrast:"), rowWidget(m_contrastSlider, m_contrastLabel));

    auto *buttonRow = new QHBoxLayout;
    buttonRow->addWidget(m_invertCheck);
    buttonRow->addStretch(1);
    buttonRow->addWidget(m_autoButton);
    buttonRow->addWidget(m_resetButton);

    auto *histGroup = new QGroupBox(tr("Histogram"), this);
    auto *histLayout = new QVBoxLayout(histGroup);
    histLayout->addWidget(m_histogram);

    auto *adjustGroup = new QGroupBox(tr("Adjustments"), this);
    auto *adjustLayout = new QVBoxLayout(adjustGroup);
    adjustLayout->addLayout(form);
    adjustLayout->addLayout(buttonRow);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->addWidget(histGroup);
    mainLayout->addWidget(adjustGroup);
    mainLayout->addStretch(1);

    connect(m_modeCombo, &QComboBox::currentIndexChanged, this, [this](int) {
        if (m_updating) return;
        m_params.mode = static_cast<StretchMode>(m_modeCombo->currentData().toInt());
        emitChanged();
    });
    connect(m_blackSlider, &QSlider::valueChanged, this, [this](int v) {
        if (m_updating) return;
        m_params.blackPoint = static_cast<double>(v) / kSliderRes;
        if (m_params.blackPoint >= m_params.whitePoint) {
            m_params.blackPoint = std::max(0.0, m_params.whitePoint - 0.001);
        }
        m_blackLabel->setText(QString::number(m_params.blackPoint, 'f', 3));
        emitChanged();
    });
    connect(m_whiteSlider, &QSlider::valueChanged, this, [this](int v) {
        if (m_updating) return;
        m_params.whitePoint = static_cast<double>(v) / kSliderRes;
        if (m_params.whitePoint <= m_params.blackPoint) {
            m_params.whitePoint = std::min(1.0, m_params.blackPoint + 0.001);
        }
        m_whiteLabel->setText(QString::number(m_params.whitePoint, 'f', 3));
        emitChanged();
    });
    connect(m_gammaSlider, &QSlider::valueChanged, this, [this](int v) {
        if (m_updating) return;
        m_params.gamma = v / 100.0;
        m_gammaLabel->setText(QString::number(m_params.gamma, 'f', 2));
        emitChanged();
    });
    connect(m_brightnessSlider, &QSlider::valueChanged, this, [this](int v) {
        if (m_updating) return;
        m_params.brightness = v / 1000.0;
        m_brightnessLabel->setText(QString::number(m_params.brightness, 'f', 3));
        emitChanged();
    });
    connect(m_contrastSlider, &QSlider::valueChanged, this, [this](int v) {
        if (m_updating) return;
        m_params.contrast = v / 100.0;
        m_contrastLabel->setText(QString::number(m_params.contrast, 'f', 2));
        emitChanged();
    });
    connect(m_invertCheck, &QCheckBox::toggled, this, [this](bool checked) {
        if (m_updating) return;
        m_params.invert = checked;
        emitChanged();
    });
    connect(m_autoButton, &QPushButton::clicked, this, &AdjustPanel::autoStretchRequested);
    connect(m_resetButton, &QPushButton::clicked, this, [this]() {
        StretchParams p;
        p.mode = StretchMode::Linear;
        p.blackPoint = 0.0;
        p.whitePoint = 1.0;
        p.gamma = 1.0;
        p.brightness = 0.0;
        p.contrast = 0.0;
        p.invert = false;
        p.midtone = 0.5;
        m_params = p;
        syncSlidersFromParams();
        emitChanged();
    });
}

void AdjustPanel::applyAutoStretch(const StretchParams &autoParams)
{
    m_params = autoParams;
    syncSlidersFromParams();
    emitChanged();
}

void AdjustPanel::syncSlidersFromParams()
{
    m_updating = true;
    m_modeCombo->setCurrentIndex(m_modeCombo->findData(static_cast<int>(m_params.mode)));
    m_blackSlider->setValue(static_cast<int>(std::lround(m_params.blackPoint * kSliderRes)));
    m_whiteSlider->setValue(static_cast<int>(std::lround(m_params.whitePoint * kSliderRes)));
    m_gammaSlider->setValue(static_cast<int>(std::lround(m_params.gamma * 100)));
    m_brightnessSlider->setValue(static_cast<int>(std::lround(m_params.brightness * 1000)));
    m_contrastSlider->setValue(static_cast<int>(std::lround(m_params.contrast * 100)));
    m_invertCheck->setChecked(m_params.invert);

    m_blackLabel->setText(QString::number(m_params.blackPoint, 'f', 3));
    m_whiteLabel->setText(QString::number(m_params.whitePoint, 'f', 3));
    m_gammaLabel->setText(QString::number(m_params.gamma, 'f', 2));
    m_brightnessLabel->setText(QString::number(m_params.brightness, 'f', 3));
    m_contrastLabel->setText(QString::number(m_params.contrast, 'f', 2));
    m_updating = false;
}

void AdjustPanel::emitChanged()
{
    emit paramsChanged(m_params);
}

void AdjustPanel::clear()
{
    m_histogram->setHistogram({});
}

void AdjustPanel::updateHistogram(const QVector<int> &bins)
{
    m_histogram->setHistogram(bins);
    m_histogram->setStretchMarkers(m_params.blackPoint, m_params.whitePoint);
}
