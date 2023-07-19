#pragma once
#include "activity.h"
#include "db/account.h"
#include "../../datafeed_websocket_client.h"

class AdminClient;

/***
 * This activity is special as it creates a websocket connection
 */

class AccountReviewActivity : public Activity, DatafeedWebsocketListener
{
    public:
    AccountReviewActivity(AdminClient* parent, uint64_t accountId);
    virtual ~AccountReviewActivity() {}

    protected:
    std::shared_ptr<DatafeedWebsocketClient> websocketClient = nullptr;
    std::shared_ptr<Account> current_account = nullptr;

    // DatafeedListener implementation
    virtual void onLoginResponse(const latinex::datafeed::LoginResponse& resp) override; // we only are interested in this one
    virtual void onStockListResponse(const latinex::datafeed::StockListResponse& resp) override {}
    virtual void onListResponse(const latinex::datafeed::ListResponse& resp) override {}
    virtual void onRegisterResponse(const latinex::datafeed::RegisterResponse& resp) override {}

};