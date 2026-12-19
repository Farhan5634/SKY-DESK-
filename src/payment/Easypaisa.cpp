#include "Easypaisa.hpp"

#include <curl/curl.h>

#include <ctime>
#include <iomanip>
#include <sstream>

#include <nlohmann/json.hpp>

namespace {

// ---------------------------------------------------------------- mock (test mode)
class MockGateway : public PaymentGateway {
public:
    PaymentResult pay(const PaymentRequest& r) override {
        PaymentResult res;
        if (r.mobile.size() >= 2 && r.mobile.compare(r.mobile.size() - 2, 2, "00") == 0) {
            res.message = "Simulated failure (test mode: numbers ending in 00 are declined).";
            return res;
        }
        res.success = true;
        res.transactionId = "MOCK-" + r.orderId + "-" + std::to_string(std::time(nullptr));
        res.message = "Approved (test mode)";
        return res;
    }
    std::string name() const override { return "Mock"; }
};

// ---------------------------------------------------------------- Easypaisa (template)
size_t writeCb(char* p, size_t size, size_t n, void* ud) {
    static_cast<std::string*>(ud)->append(p, size * n);
    return size * n;
}

class EasypaisaGateway : public PaymentGateway {
public:
    explicit EasypaisaGateway(EasypaisaConfig cfg) : cfg_(std::move(cfg)) {}

    PaymentResult pay(const PaymentRequest& r) override {
        PaymentResult res;

        if (cfg_.url.empty() || cfg_.url.rfind("REPLACE", 0) == 0 || cfg_.storeId == "YOUR_STORE_ID") {
            res.message = "Easypaisa is not configured (config.json -> payment.easypaisa).";
            return res;
        }

        std::ostringstream amount;
        amount << std::fixed << std::setprecision(2) << r.amount;

        // TODO: field names must match the Easypaisa documentation you receive.
        nlohmann::json body = {{"storeId", cfg_.storeId},
                               {"orderId", r.orderId},
                               {"transactionAmount", amount.str()},
                               {"mobileAccountNo", r.mobile},
                               {"emailAddress", r.email},
                               {"transactionType", "MA"}};
        const std::string hash = buildHash(r, amount.str());
        if (hash.empty()) {
            res.message = "Easypaisa hash is not implemented yet: edit buildHash() in src/payment/Easypaisa.cpp.";
            return res;
        }
        body["hash"] = hash;
        const std::string payload = body.dump();

        CURL* c = curl_easy_init();
        if (!c) {
            res.message = "Could not initialise libcurl.";
            return res;
        }
        std::string response;
        curl_slist* headers = nullptr;
        headers = curl_slist_append(headers, "Content-Type: application/json");
        headers = curl_slist_append(headers, ("Credentials: " + cfg_.credentials).c_str());  // TODO: per docs

        curl_easy_setopt(c, CURLOPT_URL, cfg_.url.c_str());
        curl_easy_setopt(c, CURLOPT_POST, 1L);
        curl_easy_setopt(c, CURLOPT_POSTFIELDS, payload.c_str());
        curl_easy_setopt(c, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, writeCb);
        curl_easy_setopt(c, CURLOPT_WRITEDATA, &response);
        curl_easy_setopt(c, CURLOPT_TIMEOUT, 30L);
        curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
        if (!cfg_.caBundle.empty()) curl_easy_setopt(c, CURLOPT_CAINFO, cfg_.caBundle.c_str());

        const CURLcode rc = curl_easy_perform(c);
        curl_slist_free_all(headers);
        curl_easy_cleanup(c);

        if (rc != CURLE_OK) {
            res.message = std::string("Network error: ") + curl_easy_strerror(rc);
            return res;
        }

        try {
            const nlohmann::json j = nlohmann::json::parse(response);
            // TODO: success code and field names must match the Easypaisa documentation.
            const std::string code = j.value("responseCode", std::string());
            res.message = j.value("responseDesc", std::string("No description"));
            if (code == "0000") {
                res.success = true;
                res.transactionId = j.value("transactionId", r.orderId);
            }
        } catch (const std::exception&) {
            res.message = "Unexpected response from Easypaisa.";
        }
        return res;
    }

    std::string name() const override { return "Easypaisa"; }

private:
    // TODO: build the hash exactly as the Easypaisa documentation describes (it uses cfg_.hashKey).
    // Returning "" makes pay() stop with a clear message instead of sending a wrong request.
    std::string buildHash(const PaymentRequest&, const std::string&) const { return ""; }

    EasypaisaConfig cfg_;
};

}  // namespace

std::unique_ptr<PaymentGateway> makeGateway(const PaymentConfig& cfg) {
    if (cfg.mode == "easypaisa") return std::make_unique<EasypaisaGateway>(cfg.easypaisa);
    return std::make_unique<MockGateway>();
}
