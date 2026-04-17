#include "mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QDir>
#include <QFile>
#include <QTextStream>
#include <QApplication>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setupUI();

    tickTimer = new QTimer(this);
    connect(tickTimer, &QTimer::timeout, this, &MainWindow::updateTimer);

    sessionTimer = new QElapsedTimer();

    scanLessons();
    loadSettings();
}

MainWindow::~MainWindow() {
    delete sessionTimer;
}

void MainWindow::setupUI() {
    this->setWindowTitle("Typing Trainer Pro");
    this->resize(900, 650);

    stackedWidget = new QStackedWidget(this);
    setCentralWidget(stackedWidget);

    // --- СТРАНИЦА 1: МЕНЮ ---
    QWidget *startPage = new QWidget();
    QVBoxLayout *startLayout = new QVBoxLayout(startPage);
    lessonCombo = new QComboBox();
    lessonCombo->setFocusPolicy(Qt::NoFocus);

    QPushButton *btnStart = new QPushButton("Start Training");
    btnStart->setFocusPolicy(Qt::NoFocus);

    startLayout->addWidget(new QLabel("Select Lesson:"));
    startLayout->addWidget(lessonCombo);
    startLayout->addStretch();
    startLayout->addWidget(btnStart);

    // --- СТРАНИЦА 2: ТРЕНИРОВКА ---
    QWidget *sessionPage = new QWidget();
    QVBoxLayout *sessionLayout = new QVBoxLayout(sessionPage);

    QHBoxLayout *statLayout = new QHBoxLayout();
    lblTime = new QLabel("Time: 00:00");
    lblSpeed = new QLabel("Speed: 0 CPM");
    lblAccuracy = new QLabel("Accuracy: 100%");
    statLayout->addWidget(lblTime);
    statLayout->addWidget(lblSpeed);
    statLayout->addWidget(lblAccuracy);

    progressBar = new QProgressBar();
    lblTextDisplay = new QLabel();
    lblTextDisplay->setStyleSheet("background: #FFF9C4; border: 1px solid #CCC; padding: 20px; font-family: monospace; font-size: 18pt;");
    lblTextDisplay->setWordWrap(true);
    lblTextDisplay->setAlignment(Qt::AlignTop);

    QWidget *kbWidget = new QWidget();
    QGridLayout *kbLayout = new QGridLayout(kbWidget);
    QStringList rows = {"QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM"};
    for (int r = 0; r < rows.size(); ++r) {
        for (int c = 0; c < rows[r].length(); ++c) {
            QPushButton *b = new QPushButton(QString(rows[r][c]));
            b->setFixedSize(45, 45);
            b->setFocusPolicy(Qt::NoFocus);
            kbLayout->addWidget(b, r, c);
            keyboardMap[(Qt::Key)rows[r][c].unicode()] = b;
        }
    }

    sessionLayout->addLayout(statLayout);
    sessionLayout->addWidget(progressBar);
    sessionLayout->addWidget(lblTextDisplay, 1);
    sessionLayout->addWidget(kbWidget, 0, Qt::AlignCenter);

    // --- СТРАНИЦА 3: РЕЗУЛЬТАТЫ ---
    QWidget *resultPage = new QWidget();
    QVBoxLayout *resLayout = new QVBoxLayout(resultPage);
    lblFinalTime = new QLabel();
    lblFinalSpeed = new QLabel();
    lblFinalAccuracy = new QLabel();

    QPushButton *btnRestartRes = new QPushButton("Restart Training");
    btnRestartRes->setFocusPolicy(Qt::NoFocus);

    QPushButton *btnBackRes = new QPushButton("Return to Main");
    btnBackRes->setFocusPolicy(Qt::NoFocus);

    resLayout->addWidget(new QLabel("<h2>Session Results</h2>"), 0, Qt::AlignCenter);
    resLayout->addWidget(lblFinalTime);
    resLayout->addWidget(lblFinalSpeed);
    resLayout->addWidget(lblFinalAccuracy);
    resLayout->addStretch();
    resLayout->addWidget(btnRestartRes);
    resLayout->addWidget(btnBackRes);

    stackedWidget->addWidget(startPage);
    stackedWidget->addWidget(sessionPage);
    stackedWidget->addWidget(resultPage);

    connect(btnStart, &QPushButton::clicked, this, &MainWindow::startTraining);
    connect(btnRestartRes, &QPushButton::clicked, this, &MainWindow::restartTraining);
    connect(btnBackRes, &QPushButton::clicked, this, &MainWindow::returnToMain);
    connect(lessonCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::loadLesson);
}

void MainWindow::startTraining() {
    if (currentFullText.isEmpty()) return;

    // Сброс всех показателей
    currentIndex = 0;
    totalTyped = 0;
    correctTyped = 0;
    isTraining = true;

    lblTime->setText("Time: 00:00");
    lblSpeed->setText("Speed: 0 CPM");
    lblAccuracy->setText("Accuracy: 100%");
    progressBar->setValue(0);

    stackedWidget->setCurrentIndex(1);
    updateDisplay();

    sessionTimer->start();
    tickTimer->start(1000);
    this->setFocus();
    saveSettings();
}

void MainWindow::updateTimer() {
    if (!isTraining) return;

    qint64 ms = sessionTimer->elapsed();
    int totalSeconds = ms / 1000;
    int mins = totalSeconds / 60;
    int secs = totalSeconds % 60;

    lblTime->setText(QString("Time: %1:%2")
                         .arg(mins, 2, 10, QChar('0'))
                         .arg(secs, 2, 10, QChar('0')));

    if (totalSeconds > 0) {
        int cpm = (currentIndex * 60) / totalSeconds;
        lblSpeed->setText(QString("Speed: %1 CPM").arg(cpm));
    }
}

void MainWindow::keyPressEvent(QKeyEvent *event) {
    if (!isTraining || currentIndex >= currentFullText.length()) return;

    QString typed = event->text();

    // Обработка пробела
    if (event->key() == Qt::Key_Space) typed = " ";
    if (typed.isEmpty()) return;

    totalTyped++;
    highlightKey(static_cast<Qt::Key>(event->key()), true);

    if (typed[0] == currentFullText[currentIndex]) {
        correctTyped++;
        currentIndex++;
    }

    double acc = (totalTyped > 0) ? (double(correctTyped) / totalTyped) * 100 : 100;
    lblAccuracy->setText(QString("Accuracy: %1%").arg(acc, 0, 'f', 1));

    updateDisplay();

    if (currentIndex >= currentFullText.length()) {
        finishSession();
    }
}

void MainWindow::keyReleaseEvent(QKeyEvent *event) {
    highlightKey(static_cast<Qt::Key>(event->key()), false);
}

void MainWindow::finishSession() {
    isTraining = false;
    tickTimer->stop();

    lblFinalTime->setText(lblTime->text());
    lblFinalSpeed->setText(lblSpeed->text());
    lblFinalAccuracy->setText(lblAccuracy->text());

    stackedWidget->setCurrentIndex(2);
}

void MainWindow::updateDisplay() {
    if (currentFullText.isEmpty()) return;

    QString html = "<span style='color: green;'>" + currentFullText.left(currentIndex).toHtmlEscaped() + "</span>";
    if (currentIndex < currentFullText.length()) {
        html += "<span style='background-color: yellow;'>" + QString(currentFullText[currentIndex]).toHtmlEscaped() + "</span>";
        html += currentFullText.mid(currentIndex + 1).toHtmlEscaped();
    }
    lblTextDisplay->setText(html);

    progressBar->setValue((currentIndex * 100) / currentFullText.length());
}

void MainWindow::highlightKey(Qt::Key key, bool pressed) {
    if (keyboardMap.contains(key)) {
        keyboardMap[key]->setStyleSheet(pressed ? "background-color: #81D4FA;" : "");
    }
}

void MainWindow::scanLessons() {
    lessonCombo->clear();
    QDir dir(qApp->applicationDirPath() + "/lessons");
    if (!dir.exists()) dir.mkpath(".");

    QStringList files = dir.entryList({"*.txt"}, QDir::Files);
    for (const QString &f : files) {
        lessonCombo->addItem(f.section('.', 0, 0), dir.absoluteFilePath(f));
    }
}

void MainWindow::loadLesson() {
    QFile file(lessonCombo->currentData().toString());
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QString raw = QTextStream(&file).readAll();
        // Очистка текста от переносов строк для непрерывной печати
        currentFullText = raw.simplified();
        currentIndex = 0;
        updateDisplay();
        file.close();
    }
}

void MainWindow::restartTraining() {
    startTraining();
}

void MainWindow::returnToMain() {
    isTraining = false;
    tickTimer->stop();
    stackedWidget->setCurrentIndex(0);
}

void MainWindow::saveSettings() {
    QSettings settings("University", "TypingTrainer");
    settings.setValue("lastLesson", lessonCombo->currentText());
}

void MainWindow::loadSettings() {
    QSettings settings("University", "TypingTrainer");
    QString last = settings.value("lastLesson", "").toString();
    if (!last.isEmpty()) {
        int idx = lessonCombo->findText(last);
        if (idx != -1) lessonCombo->setCurrentIndex(idx);
    }
    loadLesson();
}
