#include "list_inbox.h"
#include "../html_util.h"
#include <Wt/WPushButton.h>
#include "../admin_client.h"

ListInbox::ListInbox(AdminClient* parent) : Activity(), parent(parent)
{
}

void ListInbox::show(Wt::WContainerWidget* container)
{
    auto form = container->addWidget(std::make_unique<Wt::WContainerWidget>());
    form->setStyleClass("w3-container w3-card-4");
    form->addWidget(wText("<strong>Tareas de:</strong> " + parent->getRepresentante()->get_nombre()));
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
        std::vector<std::shared_ptr<Inversionista> > accounts = Inversionista::select_multiple(where, conn);
        int row_id = 1;
        for( auto acct : accounts )
        {
            auto anchor = add_link(table, row_id, 0, std::to_string(row_id), Wt::LinkType::InternalPath, "/reviewAccount");
            int accountId = acct->get_id();
            anchor->clicked().connect([this, accountId]() {
                parent->setAccountId(accountId);
            });
            add_text(table, row_id, 2, "2023-06-30 15:47");
            add_text(table, row_id, 3, std::to_string(acct->get_id()) + " - " + acct->get_nombre());
            switch(acct->get_inversionista_status_id())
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
        logger->error("ListInbox", "SQLException: " 
                + std::to_string(sqe.getErrorCode()) + ": " + sqe.what());
        parent->setErrorMessage("<strong>Error</strong> Also pasó. Estamos trabajando para mejorar. Disculpe.");
        parent->setInternalPath("/ec", true);
    }

    completed = true;
}
