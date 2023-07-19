#pragma once
#include "db/db_connection.h"
#include "db/representante.h"
#include <Wt/WApplication.h>
#include <Wt/WContainerWidget.h>
#include "logger.h"
#include <memory>

class AdminClient: public Wt::WApplication
{
    public:
    AdminClient(const Wt::WEnvironment& env);

    /***
     * get a database connection
     * lazily created
     */
    std::shared_ptr<DbConnection> getDbConnection();

    /***
     * Change the internal path
     */
    void setInternalPath(const std::string& path, bool emitChange = false);

    /***
     * Get the current logged in user
     */
    std::shared_ptr<Representante> getRepresentante();

    /***
     * set the account we are about to look into
     */
    void setAccountId(uint64_t in);

    void setErrorMessage(const std::string& in);

    private:

    /****
     * get the main content container
     */
    Wt::WContainerWidget *content();

    void onInternalPathChange();

    void header(Wt::WContainerWidget *parent);

    void sidebar(Wt::WContainerWidget *parent);

    void footer(Wt::WContainerWidget *parent);
   
    void ec(Wt::WContainerWidget* parent);

    private:
    enum class Path {
        ROOT,
        INBOX,
        EC,
        REVIEW_ACCOUNT,
    };

    std::string to_string(Path in);

    Path to_path(const std::string& in);

    public:
    std::shared_ptr<Representante> representante = nullptr; // current logged in user
    std::string userName = "";

    private:
    latinex::Logger* logger = nullptr;
    std::shared_ptr<DbConnection> conn = nullptr;
    Wt::WTable* containerTable = nullptr;
    std::string appName = "Administración";
    uint64_t accountId = 0; // the client account we are about to work on 
    std::string errorMessage = "";
};

