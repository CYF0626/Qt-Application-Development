#include <QApplication>
#include <QStandardPaths>
#include <QDir>
#include "hospital.h"
int main(int argc,char **argv){
 QApplication app(argc,argv);app.setApplicationName("QtHospitalLab3");app.setStyle("Fusion");
 QString folder=QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
 QDir().mkpath(folder);
 QString path=folder+"/hospital.sqlite";
 const auto args=app.arguments();const int pos=args.indexOf("--db");
 if(pos>=0&&pos+1<args.size())path=args.at(pos+1);
 Hospital window(path);window.show();return app.exec();
}
