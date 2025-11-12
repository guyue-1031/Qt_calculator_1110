#pragma once
#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QGridLayout>
#include <QShortcut>
#include <QLabel>

class Calculator : public QWidget
{
    Q_OBJECT
public:
    explicit Calculator(QWidget *parent = nullptr);

private slots:
    void digitClicked();          // 0~9
    void pointClicked();          // .
    void backspaceClicked();      // ←
    void clearClicked();          // C
    void operatorClicked();       // + - * /
    void equalsClicked();         // =

private:
    void createUi();
    QPushButton* makeBtn(const QString& text, const char* slot,
                         QSizePolicy::Policy hPol = QSizePolicy::Preferred);
    void abortOperation(const QString& msg);
    bool calculate(double rightOperand, QChar op);
    QString fmt(double v) const { return QString::number(v, 'g', 15); }

    // 顯示 & 版面
    QLineEdit*   display   = nullptr;
    QGridLayout* grid      = nullptr;

    // 計算狀態
    double storedValue = 0.0;
    QChar  pendingOp   = QChar();        // 空代表尚未有運算子
    bool   waitingForOperand = true;     // 正在等待「新的數字」開始

    // 文字顯示狀態（即時把按鍵反映到白框）
    QString expr;                         // 例如 "12 + 3.4"
    QString currentToken;                 // 使用者正在輸入的數字（字串）
    bool    showingResult = false;        // 剛剛是否顯示了結果（= 之後）
};
