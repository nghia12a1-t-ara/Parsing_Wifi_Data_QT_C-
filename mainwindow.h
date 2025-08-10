#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QVector>
#include "packetparser.h"
#include <QPushButton>

class QSplitter;
class QPlainTextEdit;
class QListWidget;
class QLineEdit;
class QLabel;
class QPushButton;
class QTableWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onParse();
    void onClear();
    void onFilterChanged(const QString& text);
    void onFrameSelected();
    void onCopySelected();

private:
    void buildUi();
    void populateList(const QVector<Frame>& frames);
    void showDetails(const Frame& frame);
    void updateStats();

private:
    // UI
    QSplitter* splitter_ = nullptr;
    QPlainTextEdit* rawInput_ = nullptr;
    QLineEdit* filterEdit_ = nullptr;
    QListWidget* frameList_ = nullptr;
    QLabel* statsLabel_ = nullptr;
    QPlainTextEdit* hexView_ = nullptr;
    QTableWidget* fieldsTable_ = nullptr;
    QPushButton* copyBtn_ = nullptr;

    // Data
    PacketParser parser_;
    QVector<Frame> allFrames_;
    QVector<Frame> visibleFrames_;
};

#endif // MAINWINDOW_H
