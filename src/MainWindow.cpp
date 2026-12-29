#include "MainWindow.h"

#include <QApplication>
#include <QClipboard>
#include <QDragEnterEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMimeData>
#include <QPainter>
#include <QPixmap>
#include <QScrollArea>
#include <QTextStream>
#include <QUrl>
#include <QVBoxLayout>

#include <algorithm>
#include <stdexcept>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent) {
    buildUi();
    setAcceptDrops(true);
}

void MainWindow::buildUi() {
    // Main wrapper for the whole window.
    auto* root = new QWidget(this);
    auto* rootLayout = new QVBoxLayout(root);
    rootLayout->setContentsMargins(22, 22, 22, 22);
    rootLayout->setSpacing(18);

    auto* title = new QLabel("CGen", root);
    title->setObjectName("titleLabel");

    auto* subtitle = new QLabel("Find the dominant colors in an image with OpenCV k-means clustering.", root);
    subtitle->setObjectName("subtitleLabel");

    auto* openButton = new QPushButton("Choose image", root);
    openButton->setObjectName("primaryButton");
    connect(openButton, &QPushButton::clicked, this, &MainWindow::chooseImage);

    auto* colorControl = new QWidget(root);
    colorControl->setObjectName("colorControl");

    auto* colorControlLayout = new QHBoxLayout(colorControl);
    colorControlLayout->setContentsMargins(4, 4, 4, 4);
    colorControlLayout->setSpacing(4);

    auto* minusButton = new QPushButton("-", colorControl);
    minusButton->setObjectName("stepButton");
    minusButton->setFixedSize(30, 30);

    colorCountLabel = new QLabel(colorControl);
    colorCountLabel->setObjectName("colorCountLabel");
    colorCountLabel->setAlignment(Qt::AlignCenter);
    colorCountLabel->setMinimumWidth(78);
    updateColorCountLabel();

    auto* plusButton = new QPushButton("+", colorControl);
    plusButton->setObjectName("stepButton");
    plusButton->setFixedSize(30, 30);

    connect(minusButton, &QPushButton::clicked, this, [this]() {
        setColorCount(selectedColorCount - 1);
    });

    connect(plusButton, &QPushButton::clicked, this, [this]() {
        setColorCount(selectedColorCount + 1);
    });

    colorControlLayout->addWidget(minusButton);
    colorControlLayout->addWidget(colorCountLabel);
    colorControlLayout->addWidget(plusButton);

    // Helps when an image has a plain black or white background.
    skipEdgesButton = new QPushButton("Skip near-white/black: on", root);
    skipEdgesButton->setObjectName("toggleButton");
    skipEdgesButton->setCheckable(true);
    skipEdgesButton->setChecked(true);
    skipEdgesButton->setToolTip("Exclude near-white and near-black pixels anywhere in the image.");
    connect(skipEdgesButton, &QPushButton::toggled, this, [this](bool checked) {
        skipEdgesButton->setText(checked ? "Skip near-white/black: on"
                                         : "Skip near-white/black: off");
        refreshPalette();
    });

    auto* exportCssButton = new QPushButton("Export CSS", root);
    exportCssButton->setObjectName("secondaryButton");
    connect(exportCssButton, &QPushButton::clicked, this, &MainWindow::exportCss);

    auto* exportJsonButton = new QPushButton("Export JSON", root);
    exportJsonButton->setObjectName("secondaryButton");
    connect(exportJsonButton, &QPushButton::clicked, this, &MainWindow::exportJson);

    auto* saveSwatchButton = new QPushButton("Save swatch", root);
    saveSwatchButton->setObjectName("secondaryButton");
    connect(saveSwatchButton, &QPushButton::clicked, this, &MainWindow::saveSwatchImage);

    // Top row controls.
    auto* topRow = new QHBoxLayout();
    topRow->addWidget(title);
    topRow->addStretch();
    topRow->addWidget(openButton);
    topRow->addWidget(colorControl);
    topRow->addWidget(skipEdgesButton);
    topRow->addWidget(exportCssButton);
    topRow->addWidget(exportJsonButton);
    topRow->addWidget(saveSwatchButton);

    // Drag and drop target.
    dropLabel = new QLabel("Drag an image here or choose one from your files.", root);
    dropLabel->setObjectName("dropLabel");
    dropLabel->setAlignment(Qt::AlignCenter);
    dropLabel->setMinimumHeight(86);

    // Left side preview card.
    imageLabel = new QLabel(root);
    imageLabel->setObjectName("imagePreview");
    imageLabel->setAlignment(Qt::AlignCenter);
    imageLabel->setMinimumSize(420, 360);
    imageLabel->setText("No image loaded yet.");

    // Right side palette list.
    palettePanel = new QWidget(root);
    palettePanel->setObjectName("palettePanel");
    paletteLayout = new QVBoxLayout(palettePanel);
    paletteLayout->setContentsMargins(16, 16, 16, 16);
    paletteLayout->setSpacing(12);
    paletteLayout->addStretch();

    auto* paletteScroll = new QScrollArea(root);
    paletteScroll->setWidgetResizable(true);
    paletteScroll->setWidget(palettePanel);
    paletteScroll->setMinimumWidth(360);

    auto* contentRow = new QHBoxLayout();
    contentRow->setSpacing(18);
    contentRow->addWidget(imageLabel, 2);
    contentRow->addWidget(paletteScroll, 1);

    statusLabel = new QLabel("Ready.", root);
    statusLabel->setObjectName("statusLabel");

    rootLayout->addLayout(topRow);
    rootLayout->addWidget(subtitle);
    rootLayout->addWidget(dropLabel);
    rootLayout->addLayout(contentRow, 1);
    rootLayout->addWidget(statusLabel);

    setCentralWidget(root);
    resize(1120, 720);
    setWindowTitle("CGen");

    setStyleSheet(R"(
        QMainWindow { background: #0f1115; }
        QWidget { background: #0f1115; }
        QLabel { color: #f2f4f8; font-size: 14px; }
        #titleLabel { color: #f2f4f8; font-size: 34px; font-weight: 800; letter-spacing: 0.5px; }
        #subtitleLabel { color: #a8b0bd; font-size: 15px; }
        #dropLabel {
            background: #171a21;
            border: 2px dashed #3b4354;
            border-radius: 18px;
            color: #cfd6e3;
            font-size: 16px;
        }
        #imagePreview {
            background: #171a21;
            border: 1px solid #2f3542;
            border-radius: 20px;
            padding: 18px;
        }
        #palettePanel {
            background: #171a21;
            border: 1px solid #2f3542;
            border-radius: 20px;
        }
        #paletteRow {
            background: #20242e;
            border: 1px solid #2f3542;
            border-radius: 16px;
        }
        #paletteText {
            color: #f2f4f8;
            background: transparent;
        }
        #statusLabel { color: #a8b0bd; }
        QPushButton {
            background: #20242e;
            color: #f2f4f8;
            border: 1px solid #2f3542;
            border-radius: 12px;
            padding: 8px 12px;
            font-size: 13px;
            font-weight: 600;
        }
        QPushButton:hover {
            background: #2a3040;
            border: 1px solid #46506a;
        }
        #primaryButton {
            background: #8ea4ff;
            color: #0f1115;
            border: none;
            font-weight: 700;
        }
        #primaryButton:hover { background: #a8b7ff; }
        #secondaryButton {
            background: #20242e;
            color: #f2f4f8;
            border: 1px solid #2f3542;
        }
        #secondaryButton:hover {
            background: #2a3040;
            border: 1px solid #46506a;
        }
        #toggleButton {
            background: #20242e;
            color: #cfd6e3;
            border: 1px solid #2f3542;
        }
        #toggleButton:hover {
            background: #2a3040;
            border: 1px solid #46506a;
        }
        #toggleButton:checked {
            background: #1f2a44;
            color: #dbe3ff;
            border: 1px solid #8ea4ff;
        }
        #copyButton {
            min-width: 60px;
            background: #20242e;
            color: #f2f4f8;
            border: 1px solid #3a4250;
        }
        #copyButton:hover {
            background: #2a3040;
            border: 1px solid #8ea4ff;
        }
        #colorControl {
            background: #20242e;
            border: 1px solid #2f3542;
            border-radius: 12px;
        }
        #colorCountLabel {
            background: transparent;
            color: #f2f4f8;
            font-size: 13px;
            font-weight: 700;
        }
        #stepButton {
            background: #2f3542;
            color: #f2f4f8;
            border: none;
            border-radius: 9px;
            padding: 0;
            font-size: 18px;
            font-weight: 900;
        }
        #stepButton:hover { background: #3b4354; }
        QScrollArea { border: none; background: transparent; }
    )");
}

void MainWindow::dragEnterEvent(QDragEnterEvent* event) {
    // Only accept drops that look like files.
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    }
}

void MainWindow::dropEvent(QDropEvent* event) {
    // Use the first dropped file for now.
    const QList<QUrl> urls = event->mimeData()->urls();
    if (urls.isEmpty()) {
        return;
    }

    loadImage(urls.first().toLocalFile());
}

void MainWindow::chooseImage() {
    const QString filePath = QFileDialog::getOpenFileName(
        this,
        "Open image",
        QString(),
        "Images (*.png *.jpg *.jpeg *.bmp *.webp *.tif *.tiff)"
    );

    if (!filePath.isEmpty()) {
        loadImage(filePath);
    }
}

void MainWindow::loadImage(const QString& path) {
    QPixmap preview(path);
    if (preview.isNull()) {
        statusLabel->setText("This file could not be previewed.");
        return;
    }

    // Keep the previous path and palette together if the preview fails.
    currentImagePath = path;
    imageLabel->setPixmap(preview.scaled(imageLabel->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
    dropLabel->setText(QFileInfo(path).fileName());
    refreshPalette();
}

void MainWindow::refreshPalette() {
    // Re-run clustering whenever the image or settings change.
    if (currentImagePath.isEmpty()) {
        return;
    }

    try {
        currentPalette = extractor.extract(currentImagePath,
                                           selectedColorCount,
                                           skipEdgesButton->isChecked());
        renderPalette();
        statusLabel->setText(QString("Found %1 colors from %2.")
                                 .arg(static_cast<int>(currentPalette.size()))
                                 .arg(QFileInfo(currentImagePath).fileName()));
    } catch (const std::exception& error) {
        currentPalette.clear();
        renderPalette();
        statusLabel->setText(error.what());
    }
}

void MainWindow::setColorCount(int count) {
    // Keep the control in a normal range.
    selectedColorCount = std::clamp(count, 2, 8);
    updateColorCountLabel();
    refreshPalette();
}

void MainWindow::updateColorCountLabel() {
    if (colorCountLabel == nullptr) {
        return;
    }

    colorCountLabel->setText(QString("Colors: %1").arg(selectedColorCount));
}

void MainWindow::renderPalette() {
    // Clear the old color rows first.
    while (QLayoutItem* item = paletteLayout->takeAt(0)) {
        if (QWidget* widget = item->widget()) {
            widget->deleteLater();
        }
        delete item;
    }

    if (currentPalette.empty()) {
        auto* emptyLabel = new QLabel("No palette yet.", palettePanel);
        emptyLabel->setAlignment(Qt::AlignCenter);
        paletteLayout->addWidget(emptyLabel);
        paletteLayout->addStretch();
        return;
    }

    // Draw one row for each dominant color.
    for (int i = 0; i < static_cast<int>(currentPalette.size()); ++i) {
        const ColorResult& result = currentPalette[static_cast<size_t>(i)];
        const QString hex = hexFor(result.color);

        auto* row = new QWidget(palettePanel);
        row->setObjectName("paletteRow");
        auto* rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(0, 0, 0, 0);
        rowLayout->setSpacing(12);

        auto* swatch = new QLabel(row);
        swatch->setFixedSize(62, 62);
        swatch->setStyleSheet(QString("background:%1; border-radius:14px; border:1px solid #3c4b40;").arg(hex));

        auto* text = new QLabel(row);
        text->setObjectName("paletteText");
        text->setText(QString("<b>%1</b><br>%2% of sampled pixels<br>RGB %3, %4, %5")
                          .arg(hex)
                          .arg(result.percent, 0, 'f', 1)
                          .arg(result.color.red())
                          .arg(result.color.green())
                          .arg(result.color.blue()));
        text->setTextFormat(Qt::RichText);

        auto* copyButton = new QPushButton("Copy", row);
        copyButton->setObjectName("copyButton");
        connect(copyButton, &QPushButton::clicked, this, [this, hex]() {
            copyHex(hex);
        });

        rowLayout->addWidget(swatch);
        rowLayout->addWidget(text, 1);
        rowLayout->addWidget(copyButton);
        paletteLayout->addWidget(row);
    }

    paletteLayout->addStretch();
}

void MainWindow::copyHex(const QString& hexCode) {
    QApplication::clipboard()->setText(hexCode);
    statusLabel->setText(QString("Copied %1.").arg(hexCode));
}

void MainWindow::exportCss() {
    if (currentPalette.empty()) {
        statusLabel->setText("Load an image before exporting.");
        return;
    }

    const QString path = QFileDialog::getSaveFileName(this, "Save CSS palette", "cgen-palette.css", "CSS (*.css)");
    if (path.isEmpty()) {
        return;
    }

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        statusLabel->setText("Could not save the CSS file.");
        return;
    }

    QTextStream stream(&file);
    stream << paletteAsCss();
    statusLabel->setText("Saved CSS palette.");
}

void MainWindow::exportJson() {
    if (currentPalette.empty()) {
        statusLabel->setText("Load an image before exporting.");
        return;
    }

    const QString path = QFileDialog::getSaveFileName(this, "Save JSON palette", "cgen-palette.json", "JSON (*.json)");
    if (path.isEmpty()) {
        return;
    }

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        statusLabel->setText("Could not save the JSON file.");
        return;
    }

    file.write(paletteAsJson().toUtf8());
    statusLabel->setText("Saved JSON palette.");
}

void MainWindow::saveSwatchImage() {
    if (currentPalette.empty()) {
        statusLabel->setText("Load an image before saving a swatch.");
        return;
    }

    const QString path = QFileDialog::getSaveFileName(this, "Save swatch image", "cgen-swatch.png", "PNG (*.png)");
    if (path.isEmpty()) {
        return;
    }

    const int width = 900;
    const int height = 180;
    QImage image(width, height, QImage::Format_ARGB32);
    image.fill(Qt::white);

    QPainter painter(&image);
    const int count = static_cast<int>(currentPalette.size());

    for (int i = 0; i < count; ++i) {
        const QColor color = currentPalette[static_cast<size_t>(i)].color;
        const int left = i * width / count;
        const int right = (i + 1) * width / count;
        painter.fillRect(left, 0, right - left, height, color);
    }

    painter.end();

    if (!image.save(path)) {
        statusLabel->setText("Could not save the swatch image.");
        return;
    }

    statusLabel->setText("Saved swatch image.");
}

QString MainWindow::paletteAsCss() const {
    // CSS variables
    QString css = ":root {\n";

    for (int i = 0; i < static_cast<int>(currentPalette.size()); ++i) {
        css += QString("  --cgen-color-%1: %2;\n")
                   .arg(i + 1)
                   .arg(hexFor(currentPalette[static_cast<size_t>(i)].color));
    }

    css += "}\n";
    return css;
}

QString MainWindow::paletteAsJson() const {
    // JSON
    QJsonArray colors;

    for (const ColorResult& result : currentPalette) {
        QJsonObject item;
        item["hex"] = hexFor(result.color);
        item["red"] = result.color.red();
        item["green"] = result.color.green();
        item["blue"] = result.color.blue();
        item["percent"] = result.percent;
        colors.append(item);
    }

    QJsonObject root;
    root["image"] = QFileInfo(currentImagePath).fileName();
    root["colors"] = colors;

    return QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Indented));
}

QString MainWindow::hexFor(const QColor& color) {
    return color.name(QColor::HexRgb).toUpper();
}
