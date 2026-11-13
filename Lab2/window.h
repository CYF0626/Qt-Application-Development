#pragma once
#include <QMainWindow>
#include "textops.h"
namespace Ui { class EditorWindow; }
class EditorWindow : public QMainWindow {
public:
 explicit EditorWindow(QWidget *parent = nullptr);
 ~EditorWindow() override;
 bool loadFile(const QString &path);
 bool saveFile(const QString &path);
protected:
 void closeEvent(QCloseEvent *event) override;
private:
 void updateActions();
 void updateStatus();
 void updateTitle();
 void searchDialog(bool replace);
 bool save(bool as);
 bool confirmClose();
 Ui::EditorWindow *ui;
 QString path;
 TextOps::Format format;
};
