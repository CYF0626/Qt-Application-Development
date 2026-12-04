#include "database.h"
DatabaseService::DatabaseService(){}
DatabaseService::~DatabaseService(){}
bool DatabaseService::open(const QString &){return false;}
bool DatabaseService::login(const QString &,const QString &){return false;}
bool DatabaseService::savePatient(const QVariantMap &,const QString &){return false;}
bool DatabaseService::deletePatient(const QString &){return false;}
bool DatabaseService::validate(const QVariantMap &){return false;}
bool DatabaseService::audit(const QString &){return false;}
