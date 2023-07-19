#pragma once

#include "activity.h"
#include "../admin_client.h"
#include <Wt/WTemplate.h>
#include <Wt/WLineEdit.h>
#include <Wt/WPushButton.h>
#include "db/db_connection.h"

class LoginActivity : public Activity
{
    public:
    LoginActivity(AdminClient* parent) : Activity("tpl.login")
    {
        auto nameInput = bindWidget("fld.name", std::make_unique<Wt::WLineEdit>());
        auto passwordInput = bindWidget("fld.password", std::make_unique<Wt::WLineEdit>());
        passwordInput->setEchoMode(Wt::EchoMode::Password);
        // button
        auto sendButton = bindNew<Wt::WPushButton>("btn.submit");
        sendButton->setStyleClass("w3-btn w3-section w3-teal w3-ripple");
        sendButton->setText(tr("str.submit_login"));
        auto sendFunc = [parent, nameInput, passwordInput, this]{
            parent->userName = nameInput->text().toUTF8();
            std::string password = passwordInput->text().toUTF8();
            try
            {
                std::shared_ptr<DbConnection> conn = parent->getDbConnection();
                std::string where = "WHERE nombre = '" + parent->userName + "' AND contrasena = '" + password + "'";
                parent->representante = Representante::select_one(where, conn);
                if (parent->representante == nullptr)
                {
                    parent->setErrorMessage("<strong>Error</strong> No encontró la información del Asociado " 
                            + parent->userName + ".");
                    parent->setInternalPath("/ec", true);
                    return;
                }
                parent->setInternalPath("/page1", true);
            } catch( const sql::SQLException& sqe) {
                logger->error("AdminClient", "loginForm SQL Exception: " + std::to_string(sqe.getErrorCode()));
                parent->setErrorMessage("<strong>Error</strong> Also pasó. Estamos trabajando para mejorar. Disculpe.");
                parent->setInternalPath("/ec", true);
                return;
            }
        };
        sendButton->clicked().connect(sendFunc);
        passwordInput->enterPressed().connect(sendFunc);
    }
};

