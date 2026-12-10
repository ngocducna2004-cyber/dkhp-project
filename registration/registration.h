#ifndef REGISTRATION_H
#define REGISTRATION_H

#include <string>
#include "../database/database.h"
#include "../auth/login.h"

class Registration {
private:
    Database& db;

public:
    explicit Registration(Database& database);

    void displayRegistrationMenu(const User& user);

    bool registerCourse(
        const User& user,
        const std::string& maLHP
    );

    void displayCancelRegistrationMenu(const User& user);

    bool cancelRegistration(
        const User& user,
        const std::string& maLHP
    );
};

#endif