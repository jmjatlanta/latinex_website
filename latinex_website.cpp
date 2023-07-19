#include "logger.h"
#include "../latinex_datafeed/datafeed_websocket_client.h"
#include "../latinex_datafeed/rapidjson/include/rapidjson/document.h"
#include "../latinex_datafeed/rapidjson/include/rapidjson/stringbuffer.h"
#include "../latinex_datafeed/rapidjson/include/rapidjson/writer.h"
#include "new_client.h"
#include "regular_client.h"
#include "admin_client.h"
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

std::unique_ptr<Wt::WApplication> createNewClientApplication(const Wt::WEnvironment& env) {
    auto app = std::make_unique<NewClient>(env);
    app->messageResourceBundle().use(app->appRoot()+"strings");
    return app;
}

std::unique_ptr<Wt::WApplication> createClientApplication(const Wt::WEnvironment& env) {
    auto app = std::make_unique<RegularClient>(env);
    app->messageResourceBundle().use(app->appRoot()+"strings");
    return app;
}

std::unique_ptr<Wt::WApplication> createAdminApplication(const Wt::WEnvironment& env) {
    auto app = std::make_unique<AdminClient>(env);
    app->setLocale(Wt::WLocale("es"));
    app->messageResourceBundle().use(app->appRoot()+"strings");
    app->messageResourceBundle().use(app->appRoot()+"admin_templates");
    return app;
}

/***
 * The main function
 */
int main(int argc, char** argv) 
{
    latinex::Logger* logger = latinex::Logger::getInstance();
    try {
        Wt::WServer server(argc, argv, WTHTTP_CONFIGURATION);
        server.addEntryPoint(Wt::EntryPointType::Application, 
                std::bind(&createNewClientApplication, std::placeholders::_1), "/");
        server.addEntryPoint(Wt::EntryPointType::Application, 
                std::bind(&createClientApplication, std::placeholders::_1), "/login");
        server.addEntryPoint(Wt::EntryPointType::Application, 
                std::bind(&createAdminApplication, std::placeholders::_1), "/admin");
        server.run();
    }
    catch (const Wt::WServer::Exception& e) {
        logger->error("main", std::string("WServer exception of ") + e.what());
    } catch (const std::exception& e) {
        logger->error("main", std::string("Exception of ") + e.what());
    } catch (... ) {
        logger->error("main", "general exception");
    }
}