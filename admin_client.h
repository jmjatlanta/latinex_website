#pragma once
#include "html_util.h"
#include "datafeed_websocket_client.h"
#include "rapidjson/include/rapidjson/document.h"
#include "rapidjson/include/rapidjson/stringbuffer.h"
#include "rapidjson/include/rapidjson/writer.h"
#include "../latinex_datafeed/datafeed_websocket_client.h"
#include "../latinex_datafeed/build/account.pb.h"
#include "../latinex_datafeed/latinex_exchange/src/latinex_config.h"
#include "db/db_connection.h"
#include "db/account.h"
#include "db/inversionista.h"
#include "db/inversionista_identidad.h"
#include "db/representante.h"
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

class AdminClient: public Wt::WApplication, DatafeedWebsocketListener
{
    Wt::WTable* containerTable = nullptr;
    std::string appName = "Administración";
    std::string userName = "";
    uint64_t accountId = 0;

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

     /****
     * get the main content container
     */
    Wt::WContainerWidget *content()
    {
        return containerTable->elementAt(0, 0);
    }

    void onInternalPathChange()
    {
        content()->clear();
        if (internalPath() == "/")
        {
            loginForm(content());
        }
        else if (internalPath() == "/page1")
        {
            page1(content());
        }
        else if (internalPath() == "/reviewAccount")
        {
            reviewAccount(content());
        }
        else if (internalPath() == "/ec")
        {
            ec(content());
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
        parent->addWidget(wText("<strong>Error</strong> No encontró la información del Asociado " + userName + "."));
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
                std::shared_ptr<DbConnection> conn = DbConnection::GetDbConnection();
                std::string where = "WHERE nombre = '" + userName + "' AND contrasena = '" + password + "'";
                representante = Representante::select_one(where, conn);
                if (representante == nullptr)
                {
                    setInternalPath("/ec", true);
                    return;
                }
                setInternalPath("/page1", true);
            } catch( const sql::SQLException& sqe) {
                logger->error("AdminClient", "loginForm SQL Exception: " + std::to_string(sqe.getErrorCode()));
                setInternalPath("/ec", true);
                return;
            }
        });
    }

    int64_t get_balance(Wt::WLineEdit* control)
    {
        if (control != nullptr)
        {
            std::string text = control->text().toUTF8();
            double d = strtod(text.c_str(), nullptr);
            return d * 100;
        }
        return 0;
    }

    void reviewAccount(Wt::WContainerWidget* parent)
    {
        // get account records
        try {
            std::shared_ptr<DbConnection> conn = DbConnection::GetDbConnection();
            std::shared_ptr<Inversionista> investor = Inversionista::select_one(accountId, conn);
            std::string where = "WHERE inversionista_id = " + std::to_string(accountId);
            std::vector<std::shared_ptr<Inversionista_identidad> > identities = Inversionista_identidad::select_multiple(where, conn);
            if (investor == nullptr)
            {
                logger->error("admin_client", "reviewAccount: No account found: " + std::to_string(accountId));
            }
            else
            {
                // get accounts
                std::string where = "WHERE inversionista_id = " + std::to_string(investor->get_id());
                std::vector<std::shared_ptr<Account> > accounts = Account::select_multiple(where, conn);
                // show the form as static
                auto form = parent->addWidget(std::make_unique<Wt::WContainerWidget>());
                form->setStyleClass("w3-container w3-card-4");
                form->addWidget(wText("<strong>Numero de cuenta:</strong> " + std::to_string(accountId)));
                form->addWidget(wBr());
                form->addWidget(wBr());
                add_line_edit(form, "Primer Nombre", investor->get_nombre(), false, false);
                add_line_edit(form, "Apellido", investor->get_nombre(), false, false);
                add_line_edit(form, "Cedula", investor->get_cedula(), false, false);
                for(auto identity : identities)
                {
                    add_line_edit(form, "Identidad", identity->get_username(), false, false);
                }
                form->addWidget(std::make_unique<Wt::WBreak>());
                form->addWidget(std::make_unique<Wt::WBreak>());
                // provide choices
                auto selection = form->addWidget(std::make_unique<Wt::WComboBox>());
                selection->addItem("Nuevo");
                selection->addItem("Rechazado");
                selection->addItem("Esperando Fondos");
                selection->addItem("Abierta");
                selection->addItem("Cerrada");
                // make a section that can be made invisible
                auto fundsArea = form->addWidget(std::make_unique<Wt::WContainerWidget>());
                int64_t balance = 0;
                int64_t available_balance = 0;
                for (auto acct : accounts)
                {
                    balance += acct->get_balance();
                    available_balance += acct->get_available_balance();
                }
                Wt::WLineEdit* funds = add_line_edit(fundsArea, "Fondos", 
                        balance_to_string(balance), false, true);
                Wt::WLineEdit* funds_available = add_line_edit(fundsArea, "Fondos Disponible", 
                        balance_to_string(available_balance), false, true);
                // have the selection control the visibility of the seciton
                selection->activated().connect( [this, selection, fundsArea] () {
                    int idx = selection->currentIndex() + 1;
                    if ( idx == 3 || idx == 4)
                        fundsArea->show();
                    else
                        fundsArea->hide();
                });
                // set the initial value and visibility
                int idx = investor->get_inversionista_status_id() - 1;
                selection->setCurrentIndex(idx);
                if (idx == 3 || idx == 4)
                    fundsArea->show();
                else
                    fundsArea->hide();
                form->addWidget(wBr());
                form->addWidget(wBr());
                // save / back
                auto button = form->addWidget(std::make_unique<Wt::WPushButton>("Guardar"));
                button->setStyleClass("w3-btn w3-sectiion w3-teal w3-ripple");
                button->clicked().connect([this, investor, selection, funds, funds_available, accounts, conn](){
                    // did the status change?
                    int newStatus = selection->currentIndex() + 1;
                    int oldStatus = investor->get_inversionista_status_id();
                    bool statusChanged = (newStatus != oldStatus);
                    if (statusChanged)
                    {
                        investor->set_inversionista_status_id(selection->currentIndex()+1);
                        investor->save(conn);
                    }
                    // TODO: Handle multiple accounts
                    // add a new account
                    current_account = nullptr;
                    if (accounts.size() > 0)
                        current_account = accounts[0];
                    if ( (newStatus == 3 || newStatus == 4) )
                    {
                        int64_t balance = get_balance(funds);
                        int64_t available_balance = get_balance(funds_available); 
                        if (acct == nullptr)
                        {
                            current_account = std::make_shared<Account>();
                            current_account->set_desc("Cuenta Principal");
                            current_account->set_inversionista_id(investor->get_id());
                        }
                        current_account->set_balance(balance);
                        current_account->set_available_balance(available_balance);
                        current_account->save(conn);
                    }
                    // connect to latinex_datafeed
                    websocketClient = std::make_shared<DatafeedWebsocketClient>("ws://127.0.0.1:8100");
                    websocketClient->addDatafeedWebsocketListener(this);
                    latinex::datafeed::LoginRequest loginMsg;
                    loginMsg.set_username(representante->get_nombre());
                    loginMsg.set_password(representante->get_contrasena());
                    std::this_thread::sleep_for(std::chrono::milliseconds(500));
                    websocketClient->send(websocketClient->serialize(loginMsg, MessageType::LOGIN));
                    // trigger account update
                    setInternalPath("/page1", true);
                });
            }
        } catch (const sql::SQLException& sqe) {
            logger->error("AdminClient", "reviewAccount: SQL Exception. Error code: " + std::to_string(sqe.getErrorCode()));
        }
    }

    void page1(Wt::WContainerWidget* parent)
    {
        auto form = parent->addWidget(std::make_unique<Wt::WContainerWidget>());
        form->setStyleClass("w3-container w3-card-4");
        form->addWidget(wText("<strong>Tareas de:</strong> " + userName));
        form->addWidget(wBr());
        form->addWidget(wBr());
        auto table = form->addWidget(std::make_unique<Wt::WTable>());
        // header
        add_text(table, 0, 0, "Id");
        add_text(table, 0, 1, "Processo");
        add_text(table, 0, 2, "Creado");
        add_text(table, 0, 3, "Cuenta");
        add_text(table, 0, 4, "Estado");
        // select all open tasks
        // for now, just get all inversionistas with inversionista_status_id in (1, 3, 4)
        try {
            std::shared_ptr<DbConnection> conn = DbConnection::GetDbConnection();
            std::string where = "WHERE inversionista_status_id in (1, 3, 4)";
            std::vector<std::shared_ptr<Inversionista> > users = Inversionista::select_multiple(where, conn);
            int row_id = 1;
            for( auto user : users )
            {
                auto anchor = add_link(table, row_id, 0, std::to_string(row_id), Wt::LinkType::InternalPath, "/reviewAccount");
                int userid = user->get_id();
                anchor->clicked().connect([this, userid]() {
                    accountId = userid;
                });
                add_text(table, row_id, 2, "2023-06-30 15:47");
                add_text(table, row_id, 3, std::to_string(user->get_id()) + " - " + user->get_nombre());
                switch(user->get_inversionista_status_id())
                {
                    case 1:
                        add_text(table, row_id, 1, "Cuenta Nueva");
                        add_text(table, row_id, 4, "Esperando Aprobación");
                        break;
                    case 3:
                        add_text(table, row_id, 1, "Cuenta Nueva");
                        add_text(table, row_id, 4, "Esperando Fondos");
                        break;
                    case 4:
                        add_text(table, row_id, 1, "Revisión pendiente");
                        add_text(table, row_id, 4, "Abierta");
                        break;
                }                    
                ++row_id;
            }
        } catch (const sql::SQLException& sqe) {
        }
    }

    // DatafeedListener implementation
    virtual void onLoginResponse(const latinex::datafeed::LoginResponse& resp)
    {
        if (resp.response() == "success" && websocketClient != nullptr && current_account != nullptr)
        {
            latinex::datafeed::AccountRequest msg;
            msg.set_id(current_account->get_id());
            websocketClient->send(websocketClient->serialize(msg, MessageType::SINGLE_ACCOUNT_UPDATE));
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
            current_account = nullptr;
        }
    }
    virtual void onStockListResponse(const latinex::datafeed::StockListResponse& resp) {}
    virtual void onListResponse(const latinex::datafeed::ListResponse& resp) {}
    virtual void onRegisterResponse(const latinex::datafeed::RegisterResponse& resp) {}

    private:
    latinex::Logger* logger = nullptr;
    std::shared_ptr<Representante> representante = nullptr;
    std::shared_ptr<Account> current_account = nullptr;
    std::shared_ptr<DatafeedWebsocketClient> websocketClient = nullptr;
};
