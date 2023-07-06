#pragma once
#include "html_util.h"
#include "rapidjson/include/rapidjson/document.h"
#include "rapidjson/include/rapidjson/stringbuffer.h"
#include "rapidjson/include/rapidjson/writer.h"
#include "../latinex_datafeed/datafeed_websocket_client.h"
#include "../latinex_datafeed/build/account.pb.h"
#include "../latinex_datafeed/latinex_exchange/src/latinex_config.h"
#include "db/db_connection.h"
#include "db/inversionista.h"
#include "db/inversionista_identidad.h"
#include "db/representante.h"
#include "activity/account_review.h"
#include "activity/list_inbox.h"
#include <Wt/WAnchor.h>
#include <Wt/WApplication.h>
#include <Wt/WContainerWidget.h>
#include <Wt/WLink.h>
#include <Wt/WText.h>
#include <Wt/WLabel.h>
#include <Wt/WTable.h>
#include <Wt/WPushButton.h>
#include <Wt/WLineEdit.h>
#include <Wt/WServer.h>
#include <Wt/WComboBox.h>
#include <thread>
#include <vector>
#include <memory>
#include <vector>

class AdminClient: public Wt::WApplication
{
    public:
    AdminClient(const Wt::WEnvironment& env) : Wt::WApplication(env), logger(latinex::Logger::getInstance())
    {
        useStyleSheet(Wt::WLink("w3.css"), std::string("all"));
        setTitle(appName);

        internalPathChanged().connect(this, &AdminClient::onInternalPathChange);

        header(root());
        containerTable = root()->addWidget(std::make_unique<Wt::WTable>());
        containerTable->elementAt(0,0)->setStyleClass("w3-table-all");
        containerTable->setWidth(Wt::WLength(95, Wt::LengthUnit::ViewportWidth));

        loginForm(content());
        sidebar(containerTable->elementAt(0,1));
        footer(root());
    }

    /***
     * get a database connection
     * lazily created
     */
    std::shared_ptr<DbConnection> getDbConnection()
    {
        if (conn == nullptr)
            conn = DbConnection::GetDbConnection();
        return conn;
    }

    /***
     * Change the internal path
     */
    void setInternalPath(const std::string& path, bool emitChange = false) {
        Wt::WApplication::setInternalPath(path, emitChange);
    }

    /***
     * Get the current logged in user
     */
    std::shared_ptr<Representante> getRepresentante() { return representante; }

    /***
     * set the account we are about to look into
     */
    void setAccountId(uint64_t in) { accountId = in; }

    void setErrorMessage(const std::string& in) { errorMessage = in; }

    private:

    /****
     * get the main content container
     */
    Wt::WContainerWidget *content()
    {
        return containerTable->elementAt(0, 0);
    }

    void clearActivities()
    {
        auto it = activities.begin();
        while(it != activities.end())
        {
            if ( (*it)->isComplete() )
                it = activities.erase(it);
            else
                ++it;
        }
    }

    void onInternalPathChange()
    {
        content()->clear();
        clearActivities();

        Path path = to_path(internalPath());
        switch (path)
        {
            case Path::ROOT:
                loginForm(content());
                break;
            case Path::INBOX:
                activities.emplace_back( std::make_shared<ListInbox>(this) )->show(content());
                break;
            case Path::REVIEW_ACCOUNT:
                activities.emplace_back( std::make_shared<AccountReview>(this, accountId))->show(content());
                break;
            case Path::EC:
                ec(content());
                break;
        }
    }

    void header(Wt::WContainerWidget *parent)
    {
        Wt::WContainerWidget *header = parent->addWidget(std::make_unique<Wt::WContainerWidget>());
        header->setStyleClass("w3-container w3-teal");
        header->addWidget(std::make_unique<Wt::WText>("<h1>" + appName + "</h1>"));
    }

    void sidebar(Wt::WContainerWidget *parent)
    {
        /*
        Wt::WContainerWidget* sidebar
                = parent->addWidget(std::make_unique<Wt::WContainerWidget>());
        sidebar->addWidget(std::make_unique<Wt::WText>("Sidebar Information"));
        */
    }

    void footer(Wt::WContainerWidget *parent)
    {
        Wt::WContainerWidget *footer = parent->addWidget(std::make_unique<Wt::WContainerWidget>());
        footer->addWidget(std::make_unique<Wt::WText>(""));
    }
   
    void ec(Wt::WContainerWidget* parent)
    {
        parent->addWidget(wText(errorMessage));
        parent->addWidget(wBr());
        parent->addWidget(wBr());
        Wt::WLink link(Wt::LinkType::InternalPath, "/");
        parent->addWidget(std::make_unique<Wt::WAnchor>(link, "Intentar de nuevo"));
    }

    void loginForm(Wt::WContainerWidget* parent)
    {
        auto form = parent->addWidget(std::make_unique<Wt::WContainerWidget>());
        form->setStyleClass("w3-container w3-card-4");
        auto nameInput = add_line_edit(form, "Nombre");
        auto passwordInput = add_line_edit(form, "Contraseña", "", true);
        // button
        form->addWidget(std::make_unique<Wt::WBreak>());
        auto sendButton = form->addWidget(std::make_unique<Wt::WPushButton>("Iniciar Sessión"));
        sendButton->setStyleClass("w3-btn w3-section w3-teal w3-ripple");
        sendButton->clicked().connect([this, nameInput, passwordInput]{
            userName = nameInput->text().toUTF8();
            std::string password = passwordInput->text().toUTF8();
            try
            {
                std::shared_ptr<DbConnection> conn = getDbConnection();
                std::string where = "WHERE nombre = '" + userName + "' AND contrasena = '" + password + "'";
                representante = Representante::select_one(where, conn);
                if (representante == nullptr)
                {
                    setErrorMessage("<strong>Error</strong> No encontró la información del Asociado " 
                            + userName + ".");
                    setInternalPath("/ec", true);
                    return;
                }
                setInternalPath("/page1", true);
            } catch( const sql::SQLException& sqe) {
                logger->error("AdminClient", "loginForm SQL Exception: " + std::to_string(sqe.getErrorCode()));
                setErrorMessage("<strong>Error</strong> Also pasó. Estamos trabajando para mejorar. Disculpe.");
                setInternalPath("/ec", true);
                return;
            }
        });
    }

    private:
    enum class Path {
        ROOT,
        INBOX,
        EC,
        REVIEW_ACCOUNT,
    };

    std::string to_string(Path in) {
        switch (in)
        {
            case Path::ROOT:
                return "/";
            case Path::INBOX:
                return "/page1";
            case Path::EC:
                return "/ec";
            case Path::REVIEW_ACCOUNT:
                return "/reviewAccount";
        }
        return "/ec";
    }

    Path to_path(const std::string& in)
    {
        if (in == "/")
            return Path::ROOT;
        if (in == "/page1")
            return Path::INBOX;
        if (in == "/ec")
            return Path::EC;
        if (in == "/reviewAccount")
            return Path::REVIEW_ACCOUNT;
        return Path::EC;
    }

    private:
    latinex::Logger* logger = nullptr;
    std::shared_ptr<Representante> representante = nullptr; // current logged in user
    std::shared_ptr<DbConnection> conn = nullptr;
    Wt::WTable* containerTable = nullptr;
    std::string appName = "Administración";
    std::string userName = "";
    uint64_t accountId = 0; // the client account we are about to work on 
    std::vector<std::shared_ptr<Activity> > activities;
    std::string errorMessage = "";
};
