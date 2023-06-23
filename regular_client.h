#pragma once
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

class RegularClient: public Wt::WApplication 
{
    Wt::WTable* containerTable = nullptr;
    std::string appName = "Mi Cuenta";

    public:
    RegularClient(const Wt::WEnvironment& env) : Wt::WApplication(env)
    {
        useStyleSheet(Wt::WLink("w3.css"), std::string("all"));
        setTitle(appName);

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
   
    Wt::WLineEdit* add_line_edit(Wt::WContainerWidget* parent, const std::string& labelText, bool isPassword = false)
    {
        auto input = parent->addWidget(std::make_unique<Wt::WLineEdit>());
        if (isPassword)
            input->setEchoMode(Wt::EchoMode::Password);
        input->setStyleClass("w3-input");
        auto label = parent->addWidget(std::make_unique<Wt::WLabel>(labelText));
        label->setBuddy(input);
        label->setStyleClass("w3-label w3-validate");
        return input;
    }

    void loginForm(Wt::WContainerWidget* parent)
    {
        auto form = parent->addWidget(std::make_unique<Wt::WContainerWidget>());
        form->setStyleClass("w3-container w3-card-4");
        auto nameInput = add_line_edit(form, "Correo Electrónico");
        auto passwordInput = add_line_edit(form, "Contraseña", true);
        // button
        form->addWidget(std::make_unique<Wt::WBreak>());
        auto sendButton = form->addWidget(std::make_unique<Wt::WPushButton>("Iniciar Sessión"));
        sendButton->setStyleClass("w3-btn w3-section w3-teal w3-ripple");
        sendButton->clicked().connect([this]{
                setInternalPath("/page1");
                onInternalPathChange();
        });
    }

    std::unique_ptr<Wt::WText> wText(const std::string& in)
    {
        return std::make_unique<Wt::WText>(in);
    }

    std::unique_ptr<Wt::WBreak> wBr() { return std::make_unique<Wt::WBreak>(); }

    Wt::WText* add_text(Wt::WTable* table, uint16_t x, uint16_t y, const std::string& label)
    {
        return table->elementAt(x, y)->addWidget(std::make_unique<Wt::WText>(label));
    }

    void page1(Wt::WContainerWidget* parent)
    {
        auto form = parent->addWidget(std::make_unique<Wt::WContainerWidget>());
        form->setStyleClass("w3-container w3-card-4");
        form->addWidget(wText("<strong>Cuenta:</strong> 1234"));
        form->addWidget(wBr());
        form->addWidget(wBr());
        form->addWidget(wText("<strong>Estado:</strong> Nuevo - Sin aprobación"));
        form->addWidget(wBr());
        form->addWidget(wBr());
        form->addWidget(wText("Cuando esto sea funcional, los saldos, ordenes, y valores "
                "de la cartera se mostrarán aquí."));
        form->addWidget(wBr());
        form->addWidget(wBr());
        auto table = form->addWidget(std::make_unique<Wt::WTable>());
        add_text(table, 0, 0, "Valor");
        add_text(table, 0, 1, "Cantidad");
        add_text(table, 0, 2, "Precio");
        add_text(table, 0, 3, "Total");
        add_text(table, 0, 4, "Mercado");
        add_text(table, 0, 5, "Ganancia");
        add_text(table, 1, 0, "ASSA");
        add_text(table, 1, 1, "100");
        add_text(table, 1, 2, "83.50");
        add_text(table, 1, 3, "8350.00");
        add_text(table, 1, 4, "84.00");
        add_text(table, 1, 5, "50.00");
        add_text(table, 2, 0, "CANAL");
        add_text(table, 2, 1, "100");
        add_text(table, 2, 2, "2.50");
        add_text(table, 2, 3, "250.00");
        add_text(table, 2, 4, "3.00");
        add_text(table, 2, 5, "50.00");
    }

};
