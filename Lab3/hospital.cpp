#include "hospital.h"
#include <QApplication>
#include <QStackedWidget>
#include <QTableView>
#include <QSqlQueryModel>
#include <QSqlQuery>
#include <QSqlError>
#include <QSqlRecord>
#include <QLineEdit>
#include <QLabel>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QToolBar>
#include <QStatusBar>
#include <QDataWidgetMapper>
#include <QStandardItemModel>
QString GenderDelegate::displayText(const QVariant &v,const QLocale &)const{
 return QStringList{QStringLiteral("未说明"),QStringLiteral("男"),QStringLiteral("女")}.value(v.toInt(),QStringLiteral("未说明"));
}
QWidget *GenderDelegate::createEditor(QWidget *p,const QStyleOptionViewItem &,const QModelIndex &)const{
 auto *box=new QComboBox(p);box->addItems({QStringLiteral("未说明"),QStringLiteral("男"),QStringLiteral("女")});return box;
}
void GenderDelegate::setEditorData(QWidget *e,const QModelIndex &i)const{static_cast<QComboBox*>(e)->setCurrentIndex(i.data(Qt::EditRole).toInt());}
void GenderDelegate::setModelData(QWidget *e,QAbstractItemModel *m,const QModelIndex &i)const{m->setData(i,static_cast<QComboBox*>(e)->currentIndex(),Qt::EditRole);}
Hospital::Hospital(const QString &path,QWidget *parent):QMainWindow(parent){
 setWindowTitle(QStringLiteral("医院诊疗系统 用户信息管理"));resize(1120,720);
 setStyleSheet("QWidget{font-family:'Microsoft YaHei';font-size:14px;color:#202020;} QMainWindow{background:#f5f5f5;} QLineEdit,QComboBox,QDateEdit,QDoubleSpinBox{background:white;padding:7px;border:1px solid #aaa;border-radius:3px;} QPushButton{padding:9px 18px;border:1px solid #999;border-radius:3px;background:#fafafa;} QPushButton:hover{background:#e5e5e5;} QHeaderView::section{background:#ececec;padding:8px;border:1px solid #ccc;} QTableView{background:white;alternate-background-color:#f3f3f3;selection-background-color:#ddd;selection-color:black;}");
 auto *bar=addToolBar(QStringLiteral("导航"));bar->setMovable(false);
 auto *home=new QPushButton(QStringLiteral("首页"));bar->addWidget(home);
 auto *patients=new QPushButton(QStringLiteral("患者管理"));patients->setObjectName("navPatients");bar->addWidget(patients);
 auto *logout=new QPushButton(QStringLiteral("退出登录"));bar->addWidget(logout);
 bar->addSeparator();bar->addWidget(new QLabel(QStringLiteral(" 开发者  陈奕锋  2024414300205 ")));
 pages=new QStackedWidget;pages->setObjectName("pages");setCentralWidget(pages);
 auto addPage=[&](){auto *w=new QWidget;pages->addWidget(w);auto *l=new QVBoxLayout(w);l->setContentsMargins(26,20,26,20);l->setSpacing(15);return l;};
 auto button=[&](QVBoxLayout *l,const QString &text,const char *object,const std::function<void()> &fn){
  auto *b=new QPushButton(text);b->setObjectName(object);l->addWidget(b);connect(b,&QPushButton::clicked,this,fn);return b;
 };
 auto *loginLayout=addPage();loginLayout->addStretch();
 auto *title=new QLabel(QStringLiteral("医院诊疗系统"));title->setStyleSheet("font-size:26px;font-weight:600;");loginLayout->addWidget(title);
 auto *form=new QFormLayout;username=new QLineEdit;username->setObjectName("username");password=new QLineEdit;password->setObjectName("password");password->setEchoMode(QLineEdit::Password);
 form->addRow(QStringLiteral("用户名"),username);form->addRow(QStringLiteral("密码"),password);loginLayout->addLayout(form);
 loginMessage=new QLabel;loginMessage->setObjectName("loginMessage");loginMessage->setWordWrap(true);loginLayout->addWidget(loginMessage);
 auto *loginButton=button(loginLayout,QStringLiteral("登录"),"login",[=]{
  if(database.login(username->text(),password->text())){password->clear();loginMessage->clear();pages->setCurrentIndex(1);bar->setEnabled(true);statusBar()->showMessage(QStringLiteral("已登录  ")+database.userName());}
  else loginMessage->setText(database.error());
 });
 connect(password,&QLineEdit::returnPressed,loginButton,&QPushButton::click);
 loginLayout->addWidget(new QLabel(QStringLiteral("课程演示账户 admin   初始密码 123456")));
 loginLayout->addStretch();
 auto *welcome=addPage();welcome->addWidget(new QLabel(QStringLiteral("工作台")));
 welcome->addWidget(new QLabel(QStringLiteral("查询患者资料，登记新患者并维护已有记录。")));button(welcome,QStringLiteral("进入患者管理"),"patients",[=]{refresh();pages->setCurrentIndex(2);});welcome->addStretch();
 auto *list=addPage();auto *toolbar=new QHBoxLayout;
 search=new QLineEdit;search->setObjectName("search");search->setPlaceholderText(QStringLiteral("姓名、身份证号或手机号"));toolbar->addWidget(search,1);
 auto queryButton=[&](const QString &text,const char *object,const std::function<void()> &fn){auto *b=new QPushButton(text);b->setObjectName(object);toolbar->addWidget(b);connect(b,&QPushButton::clicked,this,fn);};
 queryButton(QStringLiteral("查询"),"query",[=]{refresh();});
 queryButton(QStringLiteral("全部"),"all",[=]{search->clear();refresh();});
 queryButton(QStringLiteral("新增"),"add",[=]{editPatient(false);});
 queryButton(QStringLiteral("修改"),"edit",[=]{editPatient(true);});
 queryButton(QStringLiteral("删除"),"delete",[=]{removePatient();});
 list->addLayout(toolbar);
 table=new QTableView;table->setObjectName("patientTable");table->setSelectionBehavior(QAbstractItemView::SelectRows);table->setSelectionMode(QAbstractItemView::SingleSelection);table->setEditTriggers(QAbstractItemView::NoEditTriggers);table->setAlternatingRowColors(true);list->addWidget(table);
 count=new QLabel;count->setObjectName("count");list->addWidget(count);
 connect(search,&QLineEdit::returnPressed,this,[=]{refresh();});
 connect(table,&QTableView::doubleClicked,this,[=]{editPatient(true);});
 auto *editor=addPage();editor->addWidget(new QLabel(QStringLiteral("患者资料")));
 auto *fields=new QFormLayout;
 idDisplay=new QLineEdit;idDisplay->setReadOnly(true);fields->addRow(QStringLiteral("记录 ID"),idDisplay);
 name=new QLineEdit;name->setObjectName("patientName");fields->addRow(QStringLiteral("姓名 *"),name);
 card=new QLineEdit;card->setObjectName("idCard");card->setMaxLength(18);fields->addRow(QStringLiteral("身份证号 *"),card);
 auto *delegate=new GenderDelegate(table);table->setItemDelegateForColumn(3,delegate);
 gender=static_cast<QComboBox*>(delegate->createEditor(pages,{},{}));gender->setObjectName("gender");fields->addRow(QStringLiteral("性别"),gender);
 genderModel=new QStandardItemModel(1,1,this);
 genderMapper=new QDataWidgetMapper(this);genderMapper->setModel(genderModel);
 genderMapper->setItemDelegate(delegate);genderMapper->setSubmitPolicy(QDataWidgetMapper::ManualSubmit);
 genderMapper->addMapping(gender,0);
 birth=new QDateEdit(QDate(1990,1,1));birth->setObjectName("birth");birth->setCalendarPopup(true);birth->setDisplayFormat("yyyy-MM-dd");birth->setDateRange(QDate(1900,1,1),QDate::currentDate());fields->addRow(QStringLiteral("出生日期 *"),birth);
 height=new QDoubleSpinBox;height->setObjectName("height");height->setRange(0,250);height->setSuffix(" cm");fields->addRow(QStringLiteral("身高"),height);
 weight=new QDoubleSpinBox;weight->setObjectName("weight");weight->setRange(0,350);weight->setSuffix(" kg");fields->addRow(QStringLiteral("体重"),weight);
 mobile=new QLineEdit;mobile->setObjectName("mobile");mobile->setMaxLength(11);fields->addRow(QStringLiteral("手机号 *"),mobile);editor->addLayout(fields);
 message=new QLabel;message->setObjectName("formMessage");message->setWordWrap(true);editor->addWidget(message);
 button(editor,QStringLiteral("保存"),"save",[=]{saveForm();});
 button(editor,QStringLiteral("取消"),"cancel",[=]{pages->setCurrentIndex(2);});editor->addStretch();
 connect(home,&QPushButton::clicked,this,[=]{pages->setCurrentIndex(1);});
 connect(patients,&QPushButton::clicked,this,[=]{refresh();pages->setCurrentIndex(2);});
 connect(logout,&QPushButton::clicked,this,[=]{database.login("","");model->setQuery(QSqlQuery(database.connection()));pages->setCurrentIndex(0);bar->setEnabled(false);statusBar()->showMessage(QStringLiteral("已退出登录"));});
 bar->setEnabled(false);
 const bool connected=database.open(path);
 model=new QSqlQueryModel(this);table->setModel(model);
 if(!connected){loginMessage->setText(database.error());loginButton->setEnabled(false);}
 statusBar()->showMessage(QStringLiteral("数据库  ")+path);
}
Hospital::~Hospital(){table->setModel(nullptr);delete model;model=nullptr;}
void Hospital::notify(const QString &text){QMessageBox::warning(this,QStringLiteral("操作提示"),text);}
QString Hospital::selectedId()const{
 const auto index=table->currentIndex();return index.isValid()?model->record(index.row()).value("ID").toString():QString();
}
bool Hospital::refresh(){
 QSqlQuery q(database.connection());
 q.prepare("SELECT ID,NAME,ID_CARD,SEX,DOB,CAST(strftime('%Y','now') AS INTEGER)-CAST(strftime('%Y',DOB) AS INTEGER)-(strftime('%m-%d','now')<strftime('%m-%d',DOB)) AS AGE,HEIGHT,WEIGHT,MOBILEPHONE FROM Patient WHERE instr(NAME,:key)>0 OR instr(ID_CARD,:key)>0 OR instr(MOBILEPHONE,:key)>0 ORDER BY CREATEDTIMESTAMP,ID");
 q.bindValue(":key",search->text().trimmed());
 if(!q.exec()){notify(q.lastError().text());return false;}
 model->setQuery(std::move(q));
 if(model->lastError().isValid()){notify(model->lastError().text());return false;}
 while(model->canFetchMore())model->fetchMore();
 const QStringList headers={QStringLiteral("ID"),QStringLiteral("姓名"),QStringLiteral("身份证号"),QStringLiteral("性别"),QStringLiteral("出生日期"),QStringLiteral("年龄"),QStringLiteral("身高 cm"),QStringLiteral("体重 kg"),QStringLiteral("手机号")};
 for(int i=0;i<headers.size();++i)model->setHeaderData(i,Qt::Horizontal,headers.at(i));
 table->setColumnHidden(0,true);table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);table->horizontalHeader()->setStretchLastSection(true);
 count->setText(model->rowCount()?QStringLiteral("共 %1 条记录").arg(model->rowCount()):QStringLiteral("没有符合条件的患者记录"));
 table->clearSelection();table->setCurrentIndex({});return true;
}
void Hospital::editPatient(bool existing){
 editing=existing?selectedId():QString();
 if(existing&&editing.isEmpty()){notify(QStringLiteral("请先选择一条患者记录"));return;}
 message->clear();
 if(existing){
  const auto r=model->record(table->currentIndex().row());
  idDisplay->setText(editing);name->setText(r.value("NAME").toString());card->setText(r.value("ID_CARD").toString());gender->setCurrentIndex(r.value("SEX").toInt());birth->setDate(QDate::fromString(r.value("DOB").toString(),Qt::ISODate));height->setValue(r.value("HEIGHT").toDouble());weight->setValue(r.value("WEIGHT").toDouble());mobile->setText(r.value("MOBILEPHONE").toString());
 }else{idDisplay->setText(QStringLiteral("保存后自动生成"));name->clear();card->clear();gender->setCurrentIndex(0);birth->setDate(QDate(1990,1,1));height->setValue(170);weight->setValue(65);mobile->clear();}
 // The delegate transfers the numeric model value to the form editor.
 genderModel->setData(genderModel->index(0,0),gender->currentIndex(),Qt::EditRole);
 genderMapper->toFirst();pages->setCurrentIndex(3);
}
void Hospital::saveForm(){
 genderMapper->submit();
 QVariantMap v={{"NAME",name->text()},{"ID_CARD",card->text()},{"SEX",genderModel->index(0,0).data(Qt::EditRole)},{"DOB",birth->date().toString(Qt::ISODate)},{"HEIGHT",height->value()},{"WEIGHT",weight->value()},{"MOBILEPHONE",mobile->text()}};
 if(!database.savePatient(v,editing)){message->setText(database.error());return;}
 // Clear any old filter so the saved row is visible after a successful commit.
 search->clear();if(refresh())pages->setCurrentIndex(2);
}
void Hospital::removePatient(){
 const auto id=selectedId();if(id.isEmpty()){notify(QStringLiteral("请先选择一条患者记录"));return;}
 if(QMessageBox::question(this,QStringLiteral("确认删除"),QStringLiteral("确定删除选中的患者记录吗？"),QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
 if(!database.deletePatient(id)){notify(database.error());return;}refresh();
}
