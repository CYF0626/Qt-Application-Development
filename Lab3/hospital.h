#pragma once
#include <QMainWindow>
#include <QStyledItemDelegate>
#include "database.h"
class QStackedWidget;class QTableView;class QSqlQueryModel;class QLineEdit;class QLabel;class QDateEdit;class QDoubleSpinBox;class QComboBox;
class QDataWidgetMapper;class QStandardItemModel;
class GenderDelegate:public QStyledItemDelegate {
public:
 using QStyledItemDelegate::QStyledItemDelegate;
 QString displayText(const QVariant &value,const QLocale &)const override;
 QWidget *createEditor(QWidget *parent,const QStyleOptionViewItem &,const QModelIndex &)const override;
 void setEditorData(QWidget *editor,const QModelIndex &index)const override;
 void setModelData(QWidget *editor,QAbstractItemModel *model,const QModelIndex &index)const override;
};
class Hospital:public QMainWindow {
public:
 Hospital(const QString &path,QWidget *parent=nullptr);
 ~Hospital() override;
 bool refresh();
 DatabaseService *service(){return &database;}
private:
 void notify(const QString &message);
 void editPatient(bool existing);
 void saveForm();
 void removePatient();
 QString selectedId() const;
 DatabaseService database;
 QStackedWidget *pages;
 QSqlQueryModel *model=nullptr;
 QTableView *table;
 QLineEdit *username,*password,*search,*name,*card,*mobile,*idDisplay;
 QDateEdit *birth;
 QDoubleSpinBox *height,*weight;
 QComboBox *gender;
 QDataWidgetMapper *genderMapper;
 QStandardItemModel *genderModel;
 QLabel *message,*count,*loginMessage;
 QString editing;
};
