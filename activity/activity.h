#pragma once
#include "logger.h"
#include <Wt/WContainerWidget.h>

class Activity
{
    public:
    Activity() : logger(latinex::Logger::getInstance()) {}
    virtual ~Activity() {}
    virtual void show(Wt::WContainerWidget* container) = 0;
    bool isComplete() { return completed; }

    protected:
    latinex::Logger* logger = nullptr;
    bool completed = false;
};
