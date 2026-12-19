#include <curl/curl.h>

#include <exception>
#include <iostream>
#include <string>

#include "Config.hpp"
#include "ui/App.hpp"
#include "ui/WindowUtil.hpp"

int main(int argc, char** argv) {
    const std::string configPath = argc > 1 ? argv[1] : "config.json";

    curl_global_init(CURL_GLOBAL_DEFAULT);  // once, before any thread uses libcurl
    int rc = 0;
    try {
        const Config cfg = loadConfig(configPath);
        App app(cfg);
        app.run();
    } catch (const std::exception& e) {
        winutil::showError("SkyDesk could not start", e.what());
        rc = 1;
    }
    curl_global_cleanup();
    return rc;
}
