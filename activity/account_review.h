#pragma once
#include "activity.h"
#include "db/account.h"
#include "../../datafeed_websocket_client.h"

class AdminClient;

class AccountReview : public Activity, DatafeedWebsocketListener
{
    public:
    AccountReview(AdminClient* parent, uint64_t accountId);
    virtual ~AccountReview() {}
    void show(Wt::WContainerWidget* context) override;

    protected:
    AdminClient* parent = nullptr;
    uint64_t accountId = 0;
    std::shared_ptr<DatafeedWebsocketClient> websocketClient = nullptr;
    std::shared_ptr<Account> current_account = nullptr;

    // DatafeedListener implementation
    virtual void onLoginResponse(const latinex::datafeed::LoginResponse& resp) override;
    virtual void onStockListResponse(const latinex::datafeed::StockListResponse& resp) override {}
    virtual void onListResponse(const latinex::datafeed::ListResponse& resp) override {}
    virtual void onRegisterResponse(const latinex::datafeed::RegisterResponse& resp) override {}

};