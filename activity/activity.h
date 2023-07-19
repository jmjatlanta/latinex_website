#pragma once
#include "logger.h"
#include <Wt/WContainerWidget.h>
#include <Wt/WTemplate.h>

class Activity : public Wt::WTemplate
{
    public:
    Activity(const std::string& templateName) : Wt::WTemplate(tr(templateName)), logger(latinex::Logger::getInstance()) 
    {
        addFunction("tr", &WTemplate::Functions::tr);
    }
    virtual ~Activity() {}

    protected:
    latinex::Logger* logger = nullptr;
};
