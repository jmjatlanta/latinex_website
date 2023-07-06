#pragma once
#include "activity.h"
#include <Wt/WContainerWidget.h>

class AdminClient;

class ListInbox : public Activity
{
    public:
    ListInbox(AdminClient* parent);
    virtual ~ListInbox() {}
    void show(Wt::WContainerWidget* context) override;

    protected:
    AdminClient* parent = nullptr;
};