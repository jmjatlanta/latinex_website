#include "admin_client.h"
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
#include "activity/list_inbox_activity.h"
#include "activity/login_activity.h"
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
#include <Wt/WTemplate.h>
#include <thread>
#include <vector>
#include <memory>
#include <vector>

AdminClient::AdminClient(const Wt::WEnvironment& env) : Wt::WApplication(env), logger(latinex::Logger::getInstance())
{
    useStyleSheet(Wt::WLink("w3.css"), std::string("all"));
    setTitle(appName);

    internalPathChanged().connect(this, &AdminClient::onInternalPathChange);

    header(root());
    containerTable = root()->addWidget(std::make_unique<Wt::WTable>());
    containerTable->elementAt(0,0)->setStyleClass("w3-table-all");
    containerTable->setWidth(Wt::WLength(95, Wt::LengthUnit::ViewportWidth));

    onInternalPathChange();
    sidebar(containerTable->elementAt(0,1));
    footer(root());
}

/***
 * get a database connection
 * lazily created
 */
std::shared_ptr<DbConnection> AdminClient::getDbConnection()
{
    if (conn == nullptr)
        conn = DbConnection::GetDbConnection();
    return conn;
}

/***
 * Change the internal path
 */
void AdminClient::setInternalPath(const std::string& path, bool emitChange) 
{
    Wt::WApplication::setInternalPath(path, emitChange);
}

/***
 * Get the current logged in user
 */
std::shared_ptr<Representante> AdminClient::getRepresentante() { return representante; }

/***
 * set the account we are about to look into
 */
void AdminClient::setAccountId(uint64_t in) { accountId = in; }

void AdminClient::setErrorMessage(const std::string& in) { errorMessage = in; }

/****
 * get the main content container
 */
Wt::WContainerWidget* AdminClient::content()
{
    return containerTable->elementAt(0, 0);
}

void AdminClient::onInternalPathChange()
{
    content()->clear();

    Path path = to_path(internalPath());
    switch (path)
    {
        case Path::ROOT:
            content()->addNew<LoginActivity>(this);
            break;
        case Path::INBOX:
            content()->addNew<ListInboxActivity>(this);
            //activities.emplace_back( std::make_shared<ListInbox>(this) )->show(content());
            break;
        case Path::REVIEW_ACCOUNT:
            content()->addNew<AccountReviewActivity>(this, accountId);
            //activities.emplace_back( std::make_shared<AccountReview>(this, accountId))->show(content());
            break;
        case Path::EC:
            ec(content());
            break;
    }
}

void AdminClient::header(Wt::WContainerWidget *parent)
{
    Wt::WContainerWidget *header = parent->addWidget(std::make_unique<Wt::WContainerWidget>());
    header->setStyleClass("w3-container w3-teal");
    header->addWidget(std::make_unique<Wt::WText>("<h1>" + appName + "</h1>"));
}

void AdminClient::sidebar(Wt::WContainerWidget *parent)
{
    /*
    Wt::WContainerWidget* sidebar
            = parent->addWidget(std::make_unique<Wt::WContainerWidget>());
    sidebar->addWidget(std::make_unique<Wt::WText>("Sidebar Information"));
    */
}

void AdminClient::footer(Wt::WContainerWidget *parent)
{
    Wt::WContainerWidget *footer = parent->addWidget(std::make_unique<Wt::WContainerWidget>());
    footer->addWidget(std::make_unique<Wt::WText>(""));
}
   
void AdminClient::ec(Wt::WContainerWidget* parent)
{
    parent->addWidget(wText(errorMessage));
    parent->addWidget(wBr());
    parent->addWidget(wBr());
    Wt::WLink link(Wt::LinkType::InternalPath, "/");
    parent->addWidget(std::make_unique<Wt::WAnchor>(link, "Intentar de nuevo"));
}

std::string AdminClient::to_string(AdminClient::Path in) {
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

AdminClient::Path AdminClient::to_path(const std::string& in)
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
