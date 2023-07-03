#pragma once
#include "../latinex_datafeed/datafeed_websocket_client.h"
#include "../latinex_datafeed/rapidjson/include/rapidjson/document.h"
#include "../latinex_datafeed/rapidjson/include/rapidjson/stringbuffer.h"
#include "../latinex_datafeed/rapidjson/include/rapidjson/writer.h"
#include "html_util.h"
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
#include <Wt/WEnvironment.h>
#include <thread>
#include <vector>

/***
 * This represents a single connection to the web server
 */
class NewClient: public Wt::WApplication, DatafeedWebsocketListener {
private:
    std::string appName;
    Wt::WTable* containerTable = nullptr;
    Wt::WTable* form = nullptr;
    DatafeedWebsocketClient websocketClient{"ws://127.0.0.1:8000"};

public:
    NewClient(const Wt::WEnvironment &env): Wt::WApplication(env), logger(latinex::Logger::getInstance()) {
        
        useStyleSheet(Wt::WLink("w3.css"), std::string("all"));
        websocketClient.addDatafeedWebsocketListener(this);
        appName = "Cuenta Nueva";
        setTitle(appName);
        internalPathChanged().connect(this, &NewClient::onInternalPathChange);

        //root()->setStyleClass("w3-responsive");
        header(root());
        containerTable = root()->addWidget(std::make_unique<Wt::WTable>());
        // set the style of the main cell
        containerTable->elementAt(0,0)->setStyleClass("w3-table-all");
        containerTable->setWidth(Wt::WLength(95, Wt::LengthUnit::ViewportWidth));

        home(content());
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
            home(content());
        }
        else if (internalPath() == "/page1")
        {
            page1(content());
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
    }

    /****
     * This is the main home page
     */
    void home(Wt::WContainerWidget *parent)
    {
        auto form = parent->addWidget(std::make_unique<Wt::WContainerWidget>());
        form->setStyleClass("w3-container w3-card-4");
        auto firstNameInput = add_line_edit(form, "Primer Nombre");
        auto lastNameInput = add_line_edit(form, "Apellido");
        auto cedulaInput = add_line_edit(form, "Cedula");
        auto emailInput = add_line_edit(form, "Correo Electrónico");
        auto passwordInput = add_line_edit(form, "Contraseña", "", true);
        form->addWidget(std::make_unique<Wt::WBreak>());
        form->addWidget(std::make_unique<Wt::WBreak>());
        auto button = form->addWidget(std::make_unique<Wt::WPushButton>("Enviar"));
        button->setStyleClass("w3-btn w3-sectiion w3-teal w3-ripple");
        form->addWidget(std::make_unique<Wt::WBreak>());
        form->addWidget(std::make_unique<Wt::WBreak>());
        form->addWidget(std::make_unique<Wt::WAnchor>(
            Wt::WLink(Wt::LinkType::Url, "/login"), "Ya tengo una cuenta"));
        auto enviarFunc = [this, 
                firstNameInput,
                lastNameInput,
                cedulaInput,
                emailInput,
                passwordInput]
        {
            // need to navigate to server
            auto name = firstNameInput->text().toUTF8();
            auto lastName = lastNameInput->text().toUTF8();
            auto cedula = cedulaInput->text().toUTF8();
            auto email = emailInput->text().toUTF8();
            auto password = passwordInput->text().toUTF8();
            try
            {
                if (websocketClient.isConnected())
                {
                    rapidjson::Document doc;
                    doc.SetObject();
                    add_json_string(doc, "first_name", name);
                    add_json_string(doc, "last_name", lastName);
                    add_json_string(doc, "cedula", cedula);
                    latinex::datafeed::RegisterRequest req;
                    req.set_username(email);
                    req.set_password(password);
                    req.set_json(to_string(doc));
                    registerResponse = RegisterResponse::SENT;
                    bool success = websocketClient.send(websocketClient.serialize(req, MessageType::REGISTER));
                    if (success)
                    {
                        logger->debug("latinex_website", "Websocket register sent");
                        int time = 0;
                        while (registerResponse == RegisterResponse::SENT && time < 3000)
                        {
                            logger->debug("latinex_website", "Websocket register sent, waiting 500ms");
                            std::this_thread::sleep_for(std::chrono::milliseconds(500));
                            time += 500;
                        }
                        if (registerResponse == RegisterResponse::RECEIVED_SUCCESS)
                        {
                            logger->debug("latinex_website", "Websocket register response received with success");
                            setInternalPath("/page1");
                            onInternalPathChange();
                        }
                        else
                        {
                            logger->debug("latinex_website", "Websocket register response received with error");
                            setInternalPath("/ec");
                            onInternalPathChange();
                        }
                    }
                    else
                    {
                        logger->debug("latinex_website", "Websocket register not sent");
                        setInternalPath("/ec");
                        onInternalPathChange();
                    }
                }
            }
            catch (const std::invalid_argument &ie)
            {
                logger->error("latinex_website", "webservice not started");
            }
        };
        button->clicked().connect(enviarFunc);
    }

    void add_json_string(rapidjson::Document &doc, rapidjson::GenericStringRef<char> key, const std::string &value)
    {
        rapidjson::Value val;
        val.SetString(value.c_str(), value.size(), doc.GetAllocator());
        doc.AddMember(key, val, doc.GetAllocator());
    }

    std::string to_string(rapidjson::Document &doc)
    {
        rapidjson::StringBuffer buffer;
        rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
        doc.Accept(writer);
        return buffer.GetString();
    }


    /***
     * account successfully created
     */
    void page1(Wt::WContainerWidget *parent)
    {
        auto canvas = parent->addWidget(std::make_unique<Wt::WContainerWidget>());
        canvas->setStyleClass("w3-container w3-card-4");
        canvas->addWidget(wText("<strong>¡Exito!</strong> Estamos evaluando la informacion."));
        canvas->addWidget(std::make_unique<Wt::WBreak>());
        canvas->addWidget(wText("Mientras, por favor descargar nuestra app en Google Play Store y entrar con su correo electronico y contraseña. "));
        canvas->addWidget(std::make_unique<Wt::WBreak>());
        canvas->addWidget(std::make_unique<Wt::WBreak>());
        canvas->addWidget(std::make_unique<Wt::WAnchor>(
            Wt::WLink(Wt::LinkType::Url, "/login"), "Entrar"));
    }

    void ec(Wt::WContainerWidget *parent)
    {
        auto canvas = parent->addWidget(std::make_unique<Wt::WContainerWidget>());
        canvas->setStyleClass("w3-container w3-card-4");
        if (registerResponse == RegisterResponse::RECEIVED_ERROR)
        {
            switch (latestResponse.response_code())
            {
            case 1:
            {
                canvas->addWidget(wText("<strong>Error</strong> Existe una cuenta con ese correo electrónico. "));
                break;
            }
            case 2:
            {
                canvas->addWidget(wText("<strong>Error</strong> La solicitud estaba en un formato incorrecto. "
                                        "Estamos trabajando para solucionar el problema. "));
                break;
            }
            case 3:
            {
                canvas->addWidget(wText("<strong>Error</strong> Problema con el base de data. "
                                        "Estamos trabajando para solucionar el problema. "));
                break;
            }
            }
        }
        else
        {
            canvas->addWidget(wText(
                "<strong>Error</strong> Estamos trabajando para solucionar el problema. "));
        }
        canvas->addWidget(std::make_unique<Wt::WAnchor>(
            Wt::WLink(Wt::LinkType::InternalPath, "/"), "inicio"));
    }

    void onStockListResponse(const latinex::datafeed::StockListResponse &resp) override {}
    void onListResponse(const latinex::datafeed::ListResponse &resp) override {}
    void onLoginResponse(const latinex::datafeed::LoginResponse& resp) override {}
    void onRegisterResponse(const latinex::datafeed::RegisterResponse &resp) override
    {
        // TODO: Check if success
        // navigate to page1
        // this is no separate thread, so we need to do this correctly
        // this->instance()->setInternalPath("/page1");
        // this->instance()->internalPathChanged();
        latestResponse = resp;
        if (resp.response_code() == 0)
            registerResponse = RegisterResponse::RECEIVED_SUCCESS;
        else
            registerResponse = RegisterResponse::RECEIVED_ERROR;
    }

private:
    latinex::Logger *logger = nullptr;
    enum class RegisterResponse
    {
        UNSET,
        SENT,
        RECEIVED_SUCCESS,
        RECEIVED_ERROR,
    };
    RegisterResponse registerResponse = RegisterResponse::UNSET;
    latinex::datafeed::RegisterResponse latestResponse;
};
