#include "mainwindow.h"
#include <QToolBar>
#include <QAction>
#include <QSplitter>
#include <QPlainTextEdit>
#include <QListWidget>
#include <QLineEdit>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QTableWidget>
#include <QHeaderView>
#include <QApplication>
#include <QClipboard>
#include <QPushButton>
#include <QTextOption>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    buildUi();
}

MainWindow::~MainWindow() = default;

void MainWindow::buildUi() {
    // Toolbar
    auto* tb = addToolBar("Main");
    tb->setMovable(false);
    auto* parseAct = tb->addAction("Parse");
    auto* clearAct = tb->addAction("Clear");
    tb->addSeparator();
    tb->addWidget(new QLabel(" Filter ID: "));
    filterEdit_ = new QLineEdit;
    filterEdit_->setPlaceholderText("0x0A, C4, 014D...");
    filterEdit_->setClearButtonEnabled(true);
    tb->addWidget(filterEdit_);
    tb->addSeparator();
    statsLabel_ = new QLabel("Frames: 0/0");
    tb->addWidget(statsLabel_);

    connect(parseAct, &QAction::triggered, this, &MainWindow::onParse);
    connect(clearAct, &QAction::triggered, this, &MainWindow::onClear);
    connect(filterEdit_, &QLineEdit::textChanged, this, &MainWindow::onFilterChanged);

    // Splitter 3 cột
    splitter_ = new QSplitter(Qt::Horizontal, this);
    setCentralWidget(splitter_);

    // Panel trái: input
    {
        auto* left = new QWidget;
        auto* v = new QVBoxLayout(left);
        v->setContentsMargins(8,8,8,8);
        auto* title = new QLabel("Raw Data Input");
        title->setStyleSheet("font-weight:600;");
        v->addWidget(title);
        rawInput_ = new QPlainTextEdit;
        rawInput_->setWordWrapMode(QTextOption::NoWrap);
        QFont mono("Consolas"); mono.setStyleHint(QFont::Monospace);
        rawInput_->setFont(mono);
        v->addWidget(rawInput_,1);
        splitter_->addWidget(left);
    }

    // Panel giữa: list
    {
        auto* mid = new QWidget;
        auto* v = new QVBoxLayout(mid);
        v->setContentsMargins(8,8,8,8);
        auto* title = new QLabel("Extracted Frames");
        title->setStyleSheet("font-weight:600;");
        v->addWidget(title);
        frameList_ = new QListWidget;
        frameList_->setSelectionMode(QAbstractItemView::SingleSelection);
        connect(frameList_, &QListWidget::itemSelectionChanged, this, &MainWindow::onFrameSelected);
        v->addWidget(frameList_,1);
        splitter_->addWidget(mid);
    }

    // Panel phải: detail
    {
        auto* right = new QWidget;
        auto* v = new QVBoxLayout(right);
        v->setContentsMargins(8,8,8,8);

        auto* head = new QHBoxLayout;
        auto* title = new QLabel("Frame Analysis");
        title->setStyleSheet("font-weight:600;");
        copyBtn_ = new QPushButton("Copy Frame");
        copyBtn_->setEnabled(false);
        connect(copyBtn_, &QPushButton::clicked, this, &MainWindow::onCopySelected);
        head->addWidget(title);
        head->addStretch(1);
        head->addWidget(copyBtn_);
        v->addLayout(head);

        auto* hexTitle = new QLabel("Raw Hex");
        hexTitle->setStyleSheet("margin-top:6px;font-weight:600;");
        v->addWidget(hexTitle);

        hexView_ = new QPlainTextEdit;
        hexView_->setReadOnly(true);

        // Font monospace (dùng cùng font với trái để đồng nhất)
        QFont mono("Consolas"); mono.setStyleHint(QFont::Monospace);
        hexView_->setFont(mono);

        // Hiển thị 1 dòng: không wrap, tắt scrollbar dọc, chỉ cuộn ngang khi cần
        hexView_->setWordWrapMode(QTextOption::NoWrap);
        hexView_->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        hexView_->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        hexView_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

        // Cố định chiều cao ~ 1 dòng + padding nhỏ
        const int lineH = hexView_->fontMetrics().lineSpacing();
        hexView_->setFixedHeight(lineH + 10);

        // Không cấp stretch cho hexView_ để không chiếm thêm chỗ
        v->addWidget(hexView_);

        auto* fieldsTitle = new QLabel("Parsed Fields");
        fieldsTitle->setStyleSheet("margin-top:6px;font-weight:600;");
        v->addWidget(fieldsTitle);

        fieldsTable_ = new QTableWidget(0,6);
        fieldsTable_->setHorizontalHeaderLabels({"Field","Offset","Length","Type","Value","Description"});
        fieldsTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        fieldsTable_->verticalHeader()->setVisible(false);
        fieldsTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);

        // Bảng chiếm phần còn lại
        v->addWidget(fieldsTable_,1);

        // Thiết lập stretch tường minh: hexView_ không giãn, bảng giãn
        // Index: 0=head layout, 1=hexTitle, 2=hexView_, 3=fieldsTitle, 4=fieldsTable_
        v->setStretch(2, 0);
        v->setStretch(4, 1);

        splitter_->addWidget(right);
    }

    splitter_->setStretchFactor(0,3);
    splitter_->setStretchFactor(1,3);
    splitter_->setStretchFactor(2,4);

    // Optional: sample
    rawInput_->setPlainText(
        "08:02:10\tclip/message/devices\tdevice_packet\t0x0A\t0x014D\tAAFF200A00170000090001014D00050103010203895DBB\n"
        "08:02:10\tlime/devices\tpacket\t0xC4\t\tAA14F0C40219080608020A0300003C01FFFFB8BB\n"
        );

    updateStats();
}

void MainWindow::onParse() {
    allFrames_ = parser_.parseLogs(rawInput_->toPlainText());
    onFilterChanged(filterEdit_->text());
    updateStats();
}

void MainWindow::onClear() {
    rawInput_->clear();
    frameList_->clear();
    hexView_->clear();
    fieldsTable_->setRowCount(0);
    allFrames_.clear();
    visibleFrames_.clear();
    copyBtn_->setEnabled(false);
    updateStats();
}

void MainWindow::onFilterChanged(const QString& text) {
    visibleFrames_.clear();
    const QString f = text.trimmed().toLower();
    if (f.isEmpty()) {
        visibleFrames_ = allFrames_;
    } else {
        for (const auto& fr : allFrames_) {
            const auto keys = parser_.keysForFilter(fr);
            bool ok = false;
            for (const auto& k : keys) if (k.contains(f)) { ok = true; break; }
            if (ok) visibleFrames_.push_back(fr);
        }
    }
    populateList(visibleFrames_);
    updateStats();
}

void MainWindow::populateList(const QVector<Frame>& frames) {
    frameList_->clear();
    for (int i=0;i<frames.size();++i) {
        const auto& fr = frames[i];
        QString line = QString("[%1] %2 | %3 %4\n%5")
                           .arg(fr.timestamp.isEmpty()? "-" : fr.timestamp)
                           .arg(fr.type.isEmpty()? "-" : fr.type)
                           .arg(fr.source.isEmpty()? "-" : fr.source)
                           .arg(fr.deviceId.isEmpty()? "" : fr.deviceId)
                           .arg(fr.hexData.left(72));
        auto* item = new QListWidgetItem(line);
        item->setData(Qt::UserRole, i); // index trong visibleFrames_
        frameList_->addItem(item);
    }
    copyBtn_->setEnabled(false);
    hexView_->clear();
    fieldsTable_->setRowCount(0);
}

void MainWindow::onFrameSelected() {
    auto* item = frameList_->currentItem();
    if (!item) return;
    const int idx = item->data(Qt::UserRole).toInt();
    if (idx < 0 || idx >= visibleFrames_.size()) return;
    showDetails(visibleFrames_[idx]);
}

void MainWindow::showDetails(const Frame& fr) {
    hexView_->setPlainText(parser_.formatHex(fr.bytes));
    const auto fields = parser_.parseFields(fr);
    fieldsTable_->setRowCount(fields.size());
    for (int r=0;r<fields.size();++r) {
        const auto& f = fields[r];
        fieldsTable_->setItem(r,0,new QTableWidgetItem(f.name));
        fieldsTable_->setItem(r,1,new QTableWidgetItem(QString::number(f.offset)));
        fieldsTable_->setItem(r,2,new QTableWidgetItem(QString::number(f.length)));
        fieldsTable_->setItem(r,3,new QTableWidgetItem(f.type));
        fieldsTable_->setItem(r,4,new QTableWidgetItem(f.value));
        fieldsTable_->setItem(r,5,new QTableWidgetItem(f.description));
    }
    copyBtn_->setEnabled(true);
}

void MainWindow::onCopySelected() {
    auto* item = frameList_->currentItem();
    if (!item) return;
    const int idx = item->data(Qt::UserRole).toInt();
    if (idx < 0 || idx >= visibleFrames_.size()) return;
    QApplication::clipboard()->setText(visibleFrames_[idx].hexData);
}

void MainWindow::updateStats() {
    statsLabel_->setText(QString("Frames: %1/%2").arg(visibleFrames_.size()).arg(allFrames_.size()));
}
