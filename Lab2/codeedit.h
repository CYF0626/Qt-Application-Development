#pragma once
#include <QPlainTextEdit>
class CodeEdit : public QPlainTextEdit {
public:
 explicit CodeEdit(QWidget *parent = nullptr);
 void setNumbers(bool show);
 void paintNumbers(QPaintEvent *event);
protected:
 void resizeEvent(QResizeEvent *event) override;
 void changeEvent(QEvent *event) override;
private:
 int gutterWidth() const;
 void updateGutter();
 QWidget *gutter;
 bool numbers = true;
};
