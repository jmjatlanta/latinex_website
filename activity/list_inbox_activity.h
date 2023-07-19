#pragma once
#include "activity.h"
#include <Wt/WContainerWidget.h>
#include "db/inversionista.h"
#include <Wt/WLink.h>
#include <Wt/WAnchor.h>

class AdminClient;

class ListInboxRow : public Wt::WTemplate
{
    public:
    ListInboxRow(AdminClient* parent, std::shared_ptr<Inversionista> acct) : Wt::WTemplate(tr("tpl.list_inbox_row"))
    {
        int accountId = acct->get_id();
        auto anchor = bindWidget("link", std::make_unique<Wt::WAnchor>
                (Wt::WLink(Wt::LinkType::InternalPath, std::string("/reviewAccount")), std::to_string(accountId)));
        anchor->clicked().connect([parent, accountId]() {
            parent->setAccountId(accountId);
        });
        bindString("created_date", "2023-06-30 15:47");
        bindString("account_name", std::to_string(acct->get_id()) + " - " + acct->get_nombre());
        bindString("account_status", get_status(acct->get_inversionista_status_id()));
        bindString("action_status", get_action(acct->get_inversionista_status_id()));
    }
    std::string get_action(uint64_t status_id)
    {
        switch(status_id)
        {
            case 1:
                return "Esperando Aprobación";
            case 3:
                return "Esperando Fondos";
            case 4:
                return "Abierta";
        }
        return "Desconocido";
    }
    std::string get_status(uint64_t status_id)
    {
        switch(status_id)
        {
            case 1:
            case 3:
                return "Cuenta Nueva";
            case 4:
                return "Revisión pendiente";
        }
        return "Desconocido";
    }
};

class ListInboxActivity : public Activity
{
    public:
    ListInboxActivity(AdminClient* parent) : Activity("tpl.list_inbox")
    {
        auto form = parent->root();
        bindString("user_name", parent->getRepresentante()->get_nombre());
        // select all open tasks
        // for now, just get all inversionistas with inversionista_status_id in (1, 3, 4)
        try {
            std::shared_ptr<DbConnection> conn = DbConnection::GetDbConnection();
            std::string where = "WHERE inversionista_status_id in (1, 3, 4)";
            std::vector<std::shared_ptr<Inversionista> > accounts = Inversionista::select_multiple(where, conn);
            auto table = bindWidget("inbox_rows", std::make_unique<Wt::WContainerWidget>());
            for( auto acct : accounts )
            {
                table->addNew<ListInboxRow>(parent, acct);
            }
        } catch (const sql::SQLException& sqe) {
            logger->error("ListInbox", "SQLException: " 
                    + std::to_string(sqe.getErrorCode()) + ": " + sqe.what());
            parent->setErrorMessage("<strong>Error</strong> Also pasó. Estamos trabajando para mejorar. Disculpe.");
            parent->setInternalPath("/ec", true);
        }
    }
    virtual ~ListInboxActivity() {}

};