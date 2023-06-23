#pragma once
#include "html_util.h"
#include "../latinex_datafeed/datafeed_websocket_client.h"
#include "../latinex_datafeed/rapidjson/include/rapidjson/document.h"
#include "../latinex_datafeed/rapidjson/include/rapidjson/stringbuffer.h"
#include "../latinex_datafeed/rapidjson/include/rapidjson/writer.h"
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
#include <thread>
#include <vector>

class AdminClient: public Wt::WApplication 
{
    Wt::WTable* containerTable = nullptr;
    std::string appName = "Administración";
    std::string userName = "";

    public:
    AdminClient(const Wt::WEnvironment& env) : Wt::WApplication(env)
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
        else if (internalPath() == "/ec")
        {
            //ec(content());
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
   
    void loginForm(Wt::WContainerWidget* parent)
    {
        auto form = parent->addWidget(std::make_unique<Wt::WContainerWidget>());
        form->setStyleClass("w3-container w3-card-4");
        auto nameInput = add_line_edit(form, "Nombre", false);
        auto passwordInput = add_line_edit(form, "Contraseña", true);
        // button
        form->addWidget(std::make_unique<Wt::WBreak>());
        auto sendButton = form->addWidget(std::make_unique<Wt::WPushButton>("Iniciar Sessión"));
        sendButton->setStyleClass("w3-btn w3-section w3-teal w3-ripple");
        sendButton->clicked().connect([this, nameInput]{
            userName = nameInput->text().toUTF8();
            setInternalPath("/page1", true);
        });
    }

    void page1(Wt::WContainerWidget* parent)
    {
        auto form = parent->addWidget(std::make_unique<Wt::WContainerWidget>());
        form->setStyleClass("w3-container w3-card-4");
        form->addWidget(wText("<strong>Tareas de:</strong> " + userName));
        form->addWidget(wBr());
        form->addWidget(wBr());
        auto table = form->addWidget(std::make_unique<Wt::WTable>());
        add_text(table, 0, 0, "Id");
        add_text(table, 0, 1, "Processo");
        add_text(table, 0, 2, "Creado");
        add_text(table, 0, 3, "Cuenta");
        add_text(table, 0, 4, "Estado");
        add_link(table, 1, 0, "1031", Wt::LinkType::InternalPath, "/page1");
        add_text(table, 1, 1, "Cuenta Nueva");
        add_text(table, 1, 2, "2023-06-30 15:47");
        add_text(table, 1, 3, "5381");
        add_text(table, 1, 4, "Información Solicitada");
        add_link(table, 2, 0, "1035", Wt::LinkType::InternalPath, "/page1");
        add_text(table, 2, 1, "Atención al Cliente");
        add_text(table, 2, 2, "2023-07-01 13:07");
        add_text(table, 2, 3, "1344");
        add_text(table, 2, 4, "Revisando");
        add_link(table, 3, 0, "1037", Wt::LinkType::InternalPath, "/page1");
        add_text(table, 3, 1, "Cuenta Nueva");
        add_text(table, 3, 2, "2023-07-01 14:34");
        add_text(table, 3, 3, "1234");
        add_text(table, 3, 4, "Nuevo");
    }
};
