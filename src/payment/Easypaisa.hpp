#pragma once

// Payment layer: a MOCK gateway (test mode, no money) and an Easypaisa gateway (template).

#include <memory>
#include <string>

struct EasypaisaConfig {
    std::string url;
    std::string storeId;
    std::string credentials;
    std::string hashKey;
    std::string caBundle;
};

struct PaymentConfig {
    std::string mode = "mock";  // "mock" or "easypaisa"
    EasypaisaConfig easypaisa;
};

struct PaymentRequest {
    std::string orderId;  // e.g. AIR17
    double amount = 0;
    std::string mobile;   // Easypaisa account, 03XXXXXXXXX
    std::string email;
};

struct PaymentResult {
    bool success = false;
    std::string transactionId;
    std::string message;
};

class PaymentGateway {
public:
    virtual ~PaymentGateway() = default;
    virtual PaymentResult pay(const PaymentRequest& req) = 0;
    virtual std::string name() const = 0;  // saved in payments.method (max 20 chars)
};

// Chooses the gateway from config.payment.mode.
std::unique_ptr<PaymentGateway> makeGateway(const PaymentConfig& cfg);
