#include "latinex_config.h"
#include "account_review.h"
#include "../admin_client.h"
#include "db/inversionista.h"
#include "db/inversionista_identidad.h"
#include "build/account.pb.h"
#include <Wt/WLineEdit.h>
#include <Wt/WLabel.h>
#include <Wt/WComboBox.h>
#include <Wt/WPushButton.h>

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

Wt::WLineEdit* bind_line_edit(Wt::WTemplate* parent, const std::string& element_name, const std::string& value, 
        const std::string& label_element_name, const Wt::WString& label_value, bool editable = true)
{
    auto input = parent->bindWidget(element_name, std::make_unique<Wt::WLineEdit>());
    input->setStyleClass("w3-input");
    input->setText(value);
    input->setDisabled(!editable);
    auto label = parent->bindWidget(label_element_name, std::make_unique<Wt::WLabel>(label_value));
    label->setBuddy(input);
    return input;
}

class FundsTemplate : public Wt::WTemplate
{
    public:
    FundsTemplate(AccountReviewActivity* parent, int64_t balance, int64_t available_balance) : Wt::WTemplate(tr("tpl.funds_area"))
    {
            funds = bind_line_edit(this, "balance", balance_to_string(balance), "balance_label", tr("str.balance"));
            funds_available = bind_line_edit(this, "available_balance", balance_to_string(available_balance), "available_balance_label", tr("str.available_balance"));
    }
    Wt::WLineEdit* funds = nullptr;
    Wt::WLineEdit* funds_available = nullptr;
};

AccountReviewActivity::AccountReviewActivity(AdminClient* parent, uint64_t accountId) : Activity("tpl.account_review")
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
            parent->setErrorMessage("<strong>Error</strong> Algo pasó. Estamos trabajando para mejorar. Disculpe.");
            parent->setInternalPath("/ec", true);
        }
        else
        {
            // get accounts
            std::string where = "WHERE inversionista_id = " + std::to_string(investor->get_id());
            std::vector<std::shared_ptr<Account> > accounts = Account::select_multiple(where, conn);
            // show the form as static
            auto form = parent->root();
            form->setStyleClass("w3-container w3-card-4");
            bindString("account_id", std::to_string(accountId));
            // first name
            bind_line_edit(this, "first_name", investor->get_nombre(), "first_name_label", tr("str.first_name"), false);
            bind_line_edit(this, "last_name", investor->get_nombre(), "last_name_label", tr("str.last_name"), false);
            bind_line_edit(this, "cedula", investor->get_cedula(), "cedula_label", tr("str.cedula"), false);
            for(auto identity : identities)
            {
                bind_line_edit(this, "username", identity->get_username(), "username_label", tr("str.username"), false);
            }
            // provide choices
            auto selection = bindWidget("account_status_selection", std::make_unique<Wt::WComboBox>());
            selection->addItem("Nuevo");
            selection->addItem("Rechazado");
            selection->addItem("Esperando Fondos");
            selection->addItem("Abierta");
            selection->addItem("Cerrada");
            // make a section that can be made invisible
            int64_t balance = 0;
            int64_t available_balance = 0;
            for (auto acct : accounts)
            {
                balance += acct->get_balance();
                available_balance += acct->get_available_balance();
            }
            auto fundsArea = bindWidget("funds_area", std::make_unique<Wt::WContainerWidget>());
            auto fundsTemplate = fundsArea->addNew<FundsTemplate>(this, balance, available_balance);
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
            // save / back
            auto button = bindWidget("save_button", std::make_unique<Wt::WPushButton>(tr("str.save")));
            button->setStyleClass("w3-btn w3-sectiion w3-teal w3-ripple");
            button->clicked().connect([this, parent, investor, selection, fundsTemplate, accounts, conn](){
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
                    int64_t balance = get_balance(fundsTemplate->funds);
                    int64_t available_balance = get_balance(fundsTemplate->funds_available); 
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
                // wait for some kind of response
                uint16_t timeWaited = 0;
                while (current_account != nullptr && timeWaited < 10000)
                {
                    std::this_thread::sleep_for(std::chrono::milliseconds(200));
                    timeWaited += 200;
                }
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
void AccountReviewActivity::onLoginResponse(const latinex::datafeed::LoginResponse& resp)
{
    if (resp.response() == "success" && websocketClient != nullptr && current_account != nullptr)
    {
        latinex::datafeed::AccountRequest msg;
        msg.set_id(current_account->get_id());
        websocketClient->send(websocketClient->serialize(msg, MessageType::SINGLE_ACCOUNT_UPDATE));
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }
    current_account = nullptr;
}
