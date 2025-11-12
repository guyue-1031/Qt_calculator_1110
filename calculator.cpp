#include "calculator.h"
#include <QFont>
#include <QtMath>

Calculator::Calculator(QWidget *parent) : QWidget(parent)
{
    createUi();
    // 鍵盤 Enter 直接等於
    new QShortcut(QKeySequence(Qt::Key_Return), this, SLOT(equalsClicked()));
    new QShortcut(QKeySequence(Qt::Key_Enter),  this, SLOT(equalsClicked()));
}

QPushButton* Calculator::makeBtn(const QString& text, const char* slot, QSizePolicy::Policy hPol)
{
    auto* b = new QPushButton(text, this);
    b->setMinimumHeight(64);
    b->setSizePolicy(hPol, QSizePolicy::Preferred);
    b->setFocusPolicy(Qt::NoFocus);
    connect(b, SIGNAL(clicked()), this, slot);
    return b;
}

void Calculator::createUi()
{
    grid = new QGridLayout(this);
    grid->setSpacing(10);
    grid->setContentsMargins(14, 14, 14, 14);

    // 主顯示框（白框）：即時顯示整個算式，按下 = 後顯示結果
    display = new QLineEdit(this);
    display->setAlignment(Qt::AlignRight);
    display->setReadOnly(true);
    display->setText("0");
    QFont f2 = display->font(); f2.setPointSize(22); display->setFont(f2);
    display->setMinimumHeight(68);
    grid->addWidget(display, 0, 0, 1, 4);

    // 第一排：←  /  *  -
    auto* bk  = makeBtn("←", SLOT(backspaceClicked()));
    auto* div = makeBtn("÷", SLOT(operatorClicked()));
    auto* mul = makeBtn("×", SLOT(operatorClicked()));
    auto* sub = makeBtn("−", SLOT(operatorClicked()));
    grid->addWidget(bk , 1, 0);
    grid->addWidget(div, 1, 1);
    grid->addWidget(mul, 1, 2);
    grid->addWidget(sub, 1, 3);

    // 數字鍵（任意排）
    QString digitsA[] = {"7","8","9","4","5","6","1","2","3"};
    int r = 2, c = 0;
    for (int i=0;i<9;i++){
        auto* b = makeBtn(digitsA[i], SLOT(digitClicked()));
        grid->addWidget(b, r, c);
        if (++c==3){ c=0; ++r; }
    }

    // 右側「+」→ 只跨兩格高（你要的樣式）
    auto* add = makeBtn("+", SLOT(operatorClicked()));
    add->setMinimumWidth(72);
    grid->addWidget(add, 2, 3, 2, 1);   // row=2, col=3, rowSpan=2

    // + 底下兩格：C、=
    auto* clrRight = makeBtn("C", SLOT(clearClicked()));
    grid->addWidget(clrRight, 4, 3);

    auto* eqRight  = makeBtn("=", SLOT(equalsClicked()));
    grid->addWidget(eqRight, 5, 3);

    // 倒數第二排：0（兩格寬）、.（右）
    auto* zero = makeBtn("0", SLOT(digitClicked()), QSizePolicy::Expanding);
    grid->addWidget(zero, 5, 0, 1, 2);
    auto* dot  = makeBtn(".", SLOT(pointClicked()));
    grid->addWidget(dot, 5, 2);
}

// —— 即時輸入：數字 & 小數點 —— //
void Calculator::digitClicked()
{
    auto* b = qobject_cast<QPushButton*>(sender());
    if (!b) return;

    if (showingResult) { // 剛剛顯示過結果，開始新的算式
        clearClicked();
        showingResult = false;
    }

    // 開始新數字（在剛按完運算子或剛清除）
    if (waitingForOperand) {
        currentToken.clear();
        waitingForOperand = false;
    }

    // 避免前導 0
    if (currentToken == "0") currentToken.clear();

    currentToken += b->text();
    // 同步到算式字串
    if (expr.isEmpty() || expr.endsWith(' ')==false) {
        // 正在輸入數字
        // 把最後的 token 替換成 currentToken
        // 若 expr 末端不是空格，代表也是數字，先刪去同長度再接上
        int toChop = 0;
        // 找到最後一段非空白連續數字長度
        for (int i=expr.size()-1; i>=0 && !expr.isEmpty(); --i) {
            QChar ch = expr.at(i);
            if (ch.isDigit() || ch=='.') toChop++;
            else break;
        }
        if (toChop>0) expr.chop(toChop);
        expr += currentToken;
    } else {
        // 剛按過運算子（表達式以空白結尾），直接接數字
        expr += currentToken;
    }

    display->setText(expr);
}

void Calculator::pointClicked()
{
    if (showingResult) { clearClicked(); showingResult = false; }

    if (waitingForOperand) {
        currentToken = "0";
        waitingForOperand = false;
        if (!expr.isEmpty() && !expr.endsWith(' ')) expr += ' ';
        expr += currentToken;
    }
    if (!currentToken.contains('.')) {
        currentToken += '.';
        expr += (expr.isEmpty() || expr.endsWith(' ')) ? "0." : ".";
        display->setText(expr);
    }
}

// —— 編輯鍵 —— //
void Calculator::backspaceClicked()
{
    if (showingResult) return; // 顯示結果後不允許退格（可自行改）

    if (expr.isEmpty()) return;

    // 若最後是空白 -> 代表剛輸入完運算子 " ␣op␣"
    if (expr.endsWith(' ')) {
        // 刪掉「空白、運算子、空白」
        if (expr.size() >= 3) expr.chop(3);
        pendingOp = QChar();
        waitingForOperand = false; // 回到數字輸入狀態
    } else {
        // 刪掉數字
        expr.chop(1);
        if (!currentToken.isEmpty()) currentToken.chop(1);
        if (currentToken.isEmpty()) waitingForOperand = true;
    }
    display->setText(expr.isEmpty() ? "0" : expr);
}

void Calculator::clearClicked()
{
    storedValue = 0.0;
    pendingOp = QChar();
    waitingForOperand = true;
    expr.clear();
    currentToken.clear();
    showingResult = false;
    display->setText("0");
}

// —— 運算子 —— //
void Calculator::operatorClicked()
{
    auto* b = qobject_cast<QPushButton*>(sender());
    if (!b) return;

    if (showingResult) { // 直接拿結果當左運算元，繼續運算
        showingResult = false;
        expr = display->text();
        currentToken.clear();
    }

    QChar op = b->text().at(0);

    // 如果剛剛也按過運算子：覆蓋最後的運算子
    if (expr.endsWith(' ')) {
        expr.chop(3);                 // 去掉 " op "
        pendingOp = QChar();          // 重新設
    }

    // 把目前 token 轉成數值，更新左值
    if (!currentToken.isEmpty()) {
        double num = currentToken.toDouble();
        if (!pendingOp.isNull()) {
            if (!calculate(num, pendingOp)) { clearClicked(); return; }
        } else {
            storedValue = num;
        }
        currentToken.clear();
    } else if (pendingOp.isNull() && !expr.isEmpty()) {
        // 沒有 token，但也沒有 pendingOp，表示使用者連按運算子（例如以結果繼續）
        // 嘗試把 expr 的最後一段數字當作左值
        bool ok = false;
        QString last = expr;
        // 取最後一串數字
        int toCount = 0;
        for (int i=last.size()-1; i>=0; --i) {
            QChar ch = last.at(i);
            if (ch.isDigit() || ch=='.') toCount++;
            else break;
        }
        if (toCount>0) {
            QString numStr = last.right(toCount);
            storedValue = numStr.toDouble(&ok);
        }
        if (!ok && display->text() != "0")
            storedValue = display->text().toDouble();
    }

    // 顯示到白框：在算式後面加上「 空白 運算子 空白 」
    expr += " " + QString(op) + " ";
    display->setText(expr);
    pendingOp = op;
    waitingForOperand = true;
}

// —— 等號 —— //
void Calculator::equalsClicked()
{
    if (pendingOp.isNull()) return;

    double right = currentToken.isEmpty() ? 0.0 : currentToken.toDouble();
    if (!calculate(right, pendingOp)) { clearClicked(); return; }

    // 顯示結果到白框，並重置為新算式的起點
    display->setText(fmt(storedValue));
    expr.clear();
    currentToken.clear();
    pendingOp = QChar();
    waitingForOperand = true;
    showingResult = true;
}

// —— 計算核心（不動 UI） —— //
bool Calculator::calculate(double rightOperand, QChar op)
{
    if (op == '+') storedValue += rightOperand;
    else if (op == QChar(u'−') || op=='-') storedValue -= rightOperand;
    else if (op == QChar(u'×') || op=='*') storedValue *= rightOperand;
    else if (op == QChar(u'÷') || op=='/') {
        if (qFuzzyIsNull(rightOperand)) { abortOperation("除以 0"); return false; }
        storedValue /= rightOperand;
    } else return false;
    return true;
}

void Calculator::abortOperation(const QString& msg)
{
    display->setText("錯誤: " + msg);
    expr.clear();
    currentToken.clear();
    pendingOp = QChar();
    waitingForOperand = true;
    showingResult = false;
}
