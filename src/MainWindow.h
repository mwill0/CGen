#pragma once

#include "ColorResult.h"
#include "PaletteExtractor.h"

#include <QLabel>
#include <QMainWindow>
#include <QPushButton>
#include <QVBoxLayout>

#include <vector>

class QDragEnterEvent;
class QDropEvent;

// Main Qt window for the palette tool.
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

protected:
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;

private:
    void buildUi();
    void chooseImage();
    void loadImage(const QString& path);
    void refreshPalette();
    void setColorCount(int count);
    void updateColorCountLabel();
    void renderPalette();
    void copyHex(const QString& hexCode);
    void exportCss();
    void exportJson();
    void saveSwatchImage();
    QString paletteAsCss() const;
    QString paletteAsJson() const;
    static QString hexFor(const QColor& color);

    PaletteExtractor extractor;

    QString currentImagePath;
    std::vector<ColorResult> currentPalette;

    // UI elements that change after setup.
    QLabel* dropLabel = nullptr;
    QLabel* imageLabel = nullptr;
    QLabel* statusLabel = nullptr;
    int selectedColorCount = 4;
    QLabel* colorCountLabel = nullptr;
    QPushButton* skipEdgesButton = nullptr;
    QWidget* palettePanel = nullptr;
    QVBoxLayout* paletteLayout = nullptr;
};
