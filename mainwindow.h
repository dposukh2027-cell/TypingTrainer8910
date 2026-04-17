#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStackedWidget>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include <QProgressBar>
#include <QKeyEvent>
#include <QTimer>
#include <QElapsedTimer>
#include <QSettings>
#include <QMap>

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;

private slots:
    void updateTimer();
    void startTraining();
    void finishSession();
    void returnToMain();
    void restartTraining();
    void scanLessons();
    void loadLesson();
    void saveSettings();
    void loadSettings();

private:
    void setupUI();
    void updateDisplay();
    void highlightKey(Qt::Key key, bool pressed);

    QStackedWidget *stackedWidget;
    QComboBox *lessonCombo;
    QLabel *lblTime, *lblSpeed, *lblAccuracy;
    QLabel *lblFinalTime, *lblFinalSpeed, *lblFinalAccuracy;
    QLabel *lblTextDisplay;
    QProgressBar *progressBar;

    QTimer *tickTimer;
    QElapsedTimer *sessionTimer;
    QMap<Qt::Key, QPushButton*> keyboardMap;

    QString currentFullText;
    int currentIndex = 0;
    int totalTyped = 0;
    int correctTyped = 0;
    bool isTraining = false;
};

#endif
