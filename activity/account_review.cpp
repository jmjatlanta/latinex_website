#include "account_review.h"
#include "../admin_client.h"

AccountReview::AccountReview(AdminClient* parent, uint64_t accountId) 
        : Activity(), parent(parent), accountId(accountId)
{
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

void AccountReview::show(Wt::WContainerWidget* container)
{
    // get account records
    try {
        std::shared_ptr<DbConnection> conn = parent->getDbConnection();
        std::shared_ptr<Inversionista> investor = Inversionista::select_one(accountId, conn);
        std::string where = "WHERE inversionista_id = " + std::to_string(accountId);
        std::vector<std::shared_ptr<Inversionista_identidad> > identities = Inversionista_identidad::select_multiple(where, conn);
        if (investor == nullptr)
        {
            logger->error("AccountReview", "reviewAccount: No account found: " + std::to_string(accountId));
            parent->setErrorMessage("<strong>Error</strong> Also pasó. Estamos trabajando para mejorar. Disculpe.");
            parent->setInternalPath("/ec", true);
        }
        else
        {
            // get accounts
            std::string where = "WHERE inversionista_id = " + std::to_string(investor->get_id());
            std::vector<std::shared_ptr<Account> > accounts = Account::select_multiple(where, conn);
            // show the form as static
            auto form = container->addWidget(std::make_unique<Wt::WContainerWidget>());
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
                    if (current_account == nullptr)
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
                loginMsg.set_username(parent->getRepresentante()->get_nombre());
                loginMsg.set_password(parent->getRepresentante()->get_contrasena());
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
                websocketClient->send(websocketClient->serialize(loginMsg, MessageType::LOGIN));
                // trigger account update
                parent->setInternalPath("/page1", true);
            });
        }
    } catch (const sql::SQLException& sqe) {
        logger->error("AccountReview", "reviewAccount: SQL Exception. Error code: " 
                + std::to_string(sqe.getErrorCode()) + ": " + sqe.what());
        parent->setErrorMessage("<strong>Error</strong> Also pasó. Estamos trabajando para mejorar. Disculpe.");
        parent->setInternalPath("/ec", true);
    }
}

// DatafeedListener implementation
void AccountReview::onLoginResponse(const latinex::datafeed::LoginResponse& resp)
{
    if (resp.response() == "success" && websocketClient != nullptr && current_account != nullptr)
    {
        latinex::datafeed::AccountRequest msg;
        msg.set_id(current_account->get_id());
        websocketClient->send(websocketClient->serialize(msg, MessageType::SINGLE_ACCOUNT_UPDATE));
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        current_account = nullptr;
        completed = true;
    }
}
