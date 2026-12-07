#include "auth.hpp"

#include <winhttp.h>
#include <sddl.h>
#include <sstream>
#include <iomanip>
#include <cctype>
#include <cstdlib>

#include "../Discord/src/rapidjson/document.h"

#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "advapi32.lib")

namespace {

    std::string UrlEncode(const std::string& value) {
        std::ostringstream escaped;
        escaped.fill('0');
        escaped << std::hex << std::uppercase;

        for (unsigned char c : value) {
            if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
                escaped << static_cast<char>(c);
            }
            else {
                escaped << '%' << std::setw(2) << static_cast<int>(c);
            }
        }
        return escaped.str();
    }

    std::string GetUserSidHwid() {
        HANDLE hToken = nullptr;
        if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &hToken)) {
            DWORD len = 0;
            GetTokenInformation(hToken, TokenUser, nullptr, 0, &len);
            if (len > 0) {
                std::vector<BYTE> buf(len);
                if (GetTokenInformation(hToken, TokenUser, buf.data(), len, &len)) {
                    TOKEN_USER* pUser = reinterpret_cast<TOKEN_USER*>(buf.data());
                    LPSTR sidStr = nullptr;
                    if (ConvertSidToStringSidA(pUser->User.Sid, &sidStr) && sidStr) {
                        std::string result(sidStr);
                        LocalFree(sidStr);
                        CloseHandle(hToken);
                        return result;
                    }
                }
            }
            CloseHandle(hToken);
        }

        char compName[MAX_COMPUTERNAME_LENGTH + 1] = {};
        DWORD compLen = MAX_COMPUTERNAME_LENGTH + 1;
        GetComputerNameA(compName, &compLen);
        DWORD serial = 0;
        GetVolumeInformationA("C:\\", nullptr, 0, &serial, nullptr, nullptr, nullptr, 0);
        std::ostringstream oss;
        oss << compName << "-" << std::hex << serial;
        return oss.str();
    }

    std::wstring ToWide(const std::string& s) {
        if (s.empty()) return L"";
        int len = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
        std::wstring ws(len, L'\0');
        MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), &ws[0], len);
        return ws;
    }

    std::string JsonToString(const rapidjson::Value& v) {
        if (v.IsString()) return v.GetString();
        if (v.IsInt64()) return std::to_string(v.GetInt64());
        if (v.IsUint64()) return std::to_string(v.GetUint64());
        if (v.IsDouble()) return std::to_string(v.GetDouble());
        if (v.IsBool()) return v.GetBool() ? "true" : "false";
        return "";
    }

    std::string HttpPostForm(const std::string& fullUrl, const std::string& postData) {
        std::wstring wUrl = ToWide(fullUrl);

        URL_COMPONENTS uc{};
        uc.dwStructSize = sizeof(uc);
        wchar_t hostBuf[256] = {};
        wchar_t pathBuf[1024] = {};
        uc.lpszHostName = hostBuf;
        uc.dwHostNameLength = _countof(hostBuf);
        uc.lpszUrlPath = pathBuf;
        uc.dwUrlPathLength = _countof(pathBuf);

        if (!WinHttpCrackUrl(wUrl.c_str(), static_cast<DWORD>(wUrl.size()), 0, &uc)) {
            return "";
        }

        HINTERNET hSession = WinHttpOpen(L"KeyAuth", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
        if (!hSession) return "";

        DWORD timeouts = 15000;
        WinHttpSetTimeouts(hSession, timeouts, timeouts, timeouts, timeouts);

        HINTERNET hConnect = WinHttpConnect(hSession, hostBuf, uc.nPort, 0);
        if (!hConnect) {
            WinHttpCloseHandle(hSession);
            return "";
        }

        DWORD flags = (uc.nScheme == INTERNET_SCHEME_HTTPS) ? WINHTTP_FLAG_SECURE : 0;
        HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"POST", pathBuf, nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, flags);
        if (!hRequest) {
            WinHttpCloseHandle(hConnect);
            WinHttpCloseHandle(hSession);
            return "";
        }

        const wchar_t* headers = L"Content-Type: application/x-www-form-urlencoded\r\n";
        BOOL ok = WinHttpSendRequest(
            hRequest,
            headers,
            static_cast<DWORD>(-1),
            const_cast<char*>(postData.data()),
            static_cast<DWORD>(postData.size()),
            static_cast<DWORD>(postData.size()),
            0
        );

        std::string response;
        if (ok && WinHttpReceiveResponse(hRequest, nullptr)) {
            DWORD avail = 0;
            while (WinHttpQueryDataAvailable(hRequest, &avail) && avail > 0) {
                std::string chunk(avail, '\0');
                DWORD read = 0;
                if (WinHttpReadData(hRequest, &chunk[0], avail, &read) && read > 0) {
                    chunk.resize(read);
                    response += chunk;
                }
                else {
                    break;
                }
            }
        }

        WinHttpCloseHandle(hRequest);
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return response;
    }

    void ParseResponseAndUserInfo(
        const std::string& jsonStr,
        KeyAuth::api::responsedata& response,
        KeyAuth::api::userdata& user_data,
        KeyAuth::api::appdata* app_data = nullptr,
        std::string* outSessionId = nullptr)
    {
        response.success = false;
        response.message.clear();

        if (jsonStr.empty()) {
            response.message = "Connection failed";
            return;
        }

        rapidjson::Document doc;
        doc.Parse(jsonStr.c_str());
        if (doc.HasParseError() || !doc.IsObject()) {
            response.message = "Invalid JSON response";
            return;
        }

        if (doc.HasMember("success") && doc["success"].IsBool()) {
            response.success = doc["success"].GetBool();
        }
        if (doc.HasMember("message")) {
            response.message = JsonToString(doc["message"]);
        }
        if (outSessionId && doc.HasMember("sessionid")) {
            *outSessionId = JsonToString(doc["sessionid"]);
        }

        if (app_data && doc.HasMember("appinfo") && doc["appinfo"].IsObject()) {
            const auto& ai = doc["appinfo"];
            if (ai.HasMember("numUsers")) app_data->numUsers = JsonToString(ai["numUsers"]);
            if (ai.HasMember("numOnlineUsers")) app_data->numOnlineUsers = JsonToString(ai["numOnlineUsers"]);
            if (ai.HasMember("numKeys")) app_data->numKeys = JsonToString(ai["numKeys"]);
            if (ai.HasMember("version")) app_data->version = JsonToString(ai["version"]);
            if (ai.HasMember("customerPanelLink")) app_data->customerPanelLink = JsonToString(ai["customerPanelLink"]);
        }

        const rapidjson::Value* infoObj = nullptr;
        if (doc.HasMember("info") && doc["info"].IsObject()) {
            infoObj = &doc["info"];
        }
        else if (doc.HasMember("username") || doc.HasMember("subscriptions")) {
            infoObj = &doc;
        }

        if (infoObj) {
            if (infoObj->HasMember("username")) user_data.username = JsonToString((*infoObj)["username"]);
            if (infoObj->HasMember("ip")) user_data.ip = JsonToString((*infoObj)["ip"]);
            if (infoObj->HasMember("hwid")) user_data.hwid = JsonToString((*infoObj)["hwid"]);
            if (infoObj->HasMember("createdate")) user_data.createdate = JsonToString((*infoObj)["createdate"]);
            if (infoObj->HasMember("lastlogin")) user_data.lastlogin = JsonToString((*infoObj)["lastlogin"]);

            if (infoObj->HasMember("subscriptions") && (*infoObj)["subscriptions"].IsArray()) {
                user_data.subscriptions.clear();
                for (const auto& item : (*infoObj)["subscriptions"].GetArray()) {
                    if (!item.IsObject()) continue;
                    KeyAuth::api::subscriptions_class sub;
                    if (item.HasMember("subscription")) sub.name = JsonToString(item["subscription"]);
                    else if (item.HasMember("name")) sub.name = JsonToString(item["name"]);
                    if (item.HasMember("expiry")) sub.expiry = JsonToString(item["expiry"]);
                    user_data.subscriptions.push_back(sub);
                }
            }
        }
    }

} // namespace

namespace KeyAuth {

    void api::init() {
        std::string body =
            "type=init"
            "&ver=" + UrlEncode(version) +
            "&name=" + UrlEncode(name) +
            "&ownerid=" + UrlEncode(ownerid);

        std::string raw = HttpPostForm(url, body);
        ParseResponseAndUserInfo(raw, response, user_data, &app_data, &sessionid);
    }

    void api::login(std::string username, std::string password) {
        if (sessionid.empty()) {
            init();
            if (!response.success) return;
        }

        std::string hwid = GetUserSidHwid();
        std::string body =
            "type=login"
            "&username=" + UrlEncode(username) +
            "&pass=" + UrlEncode(password) +
            "&hwid=" + UrlEncode(hwid) +
            "&sessionid=" + UrlEncode(sessionid) +
            "&name=" + UrlEncode(name) +
            "&ownerid=" + UrlEncode(ownerid);

        std::string raw = HttpPostForm(url, body);
        ParseResponseAndUserInfo(raw, response, user_data);
    }

    void api::regstr(std::string username, std::string password, std::string key, std::string email) {
        if (sessionid.empty()) {
            init();
            if (!response.success) return;
        }

        std::string hwid = GetUserSidHwid();
        std::string body =
            "type=register"
            "&username=" + UrlEncode(username) +
            "&pass=" + UrlEncode(password) +
            "&key=" + UrlEncode(key) +
            "&hwid=" + UrlEncode(hwid) +
            "&sessionid=" + UrlEncode(sessionid) +
            "&name=" + UrlEncode(name) +
            "&ownerid=" + UrlEncode(ownerid);
        if (!email.empty()) {
            body += "&email=" + UrlEncode(email);
        }

        std::string raw = HttpPostForm(url, body);
        ParseResponseAndUserInfo(raw, response, user_data);
    }

    void api::license(std::string key) {
        if (sessionid.empty()) {
            init();
            if (!response.success) return;
        }

        std::string hwid = GetUserSidHwid();
        std::string body =
            "type=license"
            "&key=" + UrlEncode(key) +
            "&hwid=" + UrlEncode(hwid) +
            "&sessionid=" + UrlEncode(sessionid) +
            "&name=" + UrlEncode(name) +
            "&ownerid=" + UrlEncode(ownerid);

        std::string raw = HttpPostForm(url, body);
        ParseResponseAndUserInfo(raw, response, user_data);
    }

    void api::check() {
        if (sessionid.empty()) {
            response.success = false;
            return;
        }

        std::string body =
            "type=check"
            "&sessionid=" + UrlEncode(sessionid) +
            "&name=" + UrlEncode(name) +
            "&ownerid=" + UrlEncode(ownerid);

        std::string raw = HttpPostForm(url, body);
        ParseResponseAndUserInfo(raw, response, user_data);
    }

    void api::upgrade(std::string username, std::string key) {
        if (sessionid.empty()) init();
        std::string body =
            "type=upgrade"
            "&username=" + UrlEncode(username) +
            "&key=" + UrlEncode(key) +
            "&sessionid=" + UrlEncode(sessionid) +
            "&name=" + UrlEncode(name) +
            "&ownerid=" + UrlEncode(ownerid);

        std::string raw = HttpPostForm(url, body);
        ParseResponseAndUserInfo(raw, response, user_data);
    }

    void api::ban(std::string reason) {
        if (sessionid.empty()) return;
        std::string body =
            "type=ban"
            "&reason=" + UrlEncode(reason) +
            "&sessionid=" + UrlEncode(sessionid) +
            "&name=" + UrlEncode(name) +
            "&ownerid=" + UrlEncode(ownerid);
        HttpPostForm(url, body);
    }

    void api::log(std::string msg) {
        if (sessionid.empty()) return;
        std::string body =
            "type=log"
            "&message=" + UrlEncode(msg) +
            "&pcuser=" + UrlEncode(GetUserSidHwid()) +
            "&sessionid=" + UrlEncode(sessionid) +
            "&name=" + UrlEncode(name) +
            "&ownerid=" + UrlEncode(ownerid);
        HttpPostForm(url, body);
    }

    std::string api::var(std::string varid) {
        if (sessionid.empty()) return "";
        std::string body =
            "type=var"
            "&varid=" + UrlEncode(varid) +
            "&sessionid=" + UrlEncode(sessionid) +
            "&name=" + UrlEncode(name) +
            "&ownerid=" + UrlEncode(ownerid);
        std::string raw = HttpPostForm(url, body);
        ParseResponseAndUserInfo(raw, response, user_data);
        return response.message;
    }

    std::string api::webhook(std::string id, std::string params, std::string bodyData, std::string contenttype) {
        if (sessionid.empty()) return "";
        std::string body =
            "type=webhook"
            "&webid=" + UrlEncode(id) +
            "&params=" + UrlEncode(params) +
            "&body=" + UrlEncode(bodyData) +
            "&conttype=" + UrlEncode(contenttype) +
            "&sessionid=" + UrlEncode(sessionid) +
            "&name=" + UrlEncode(name) +
            "&ownerid=" + UrlEncode(ownerid);
        std::string raw = HttpPostForm(url, body);
        ParseResponseAndUserInfo(raw, response, user_data);
        return response.message;
    }

    void api::setvar(std::string var, std::string vardata) {
        if (sessionid.empty()) return;
        std::string body =
            "type=setvar"
            "&var=" + UrlEncode(var) +
            "&data=" + UrlEncode(vardata) +
            "&sessionid=" + UrlEncode(sessionid) +
            "&name=" + UrlEncode(name) +
            "&ownerid=" + UrlEncode(ownerid);
        std::string raw = HttpPostForm(url, body);
        ParseResponseAndUserInfo(raw, response, user_data);
    }

    std::string api::getvar(std::string var) {
        if (sessionid.empty()) return "";
        std::string body =
            "type=getvar"
            "&var=" + UrlEncode(var) +
            "&sessionid=" + UrlEncode(sessionid) +
            "&name=" + UrlEncode(name) +
            "&ownerid=" + UrlEncode(ownerid);
        std::string raw = HttpPostForm(url, body);
        rapidjson::Document doc;
        doc.Parse(raw.c_str());
        if (!doc.HasParseError() && doc.IsObject()) {
            if (doc.HasMember("success") && doc["success"].IsBool()) response.success = doc["success"].GetBool();
            if (doc.HasMember("response")) return JsonToString(doc["response"]);
        }
        return "";
    }

    bool api::checkblack() {
        if (sessionid.empty()) return false;
        std::string body =
            "type=checkblacklist"
            "&hwid=" + UrlEncode(GetUserSidHwid()) +
            "&sessionid=" + UrlEncode(sessionid) +
            "&name=" + UrlEncode(name) +
            "&ownerid=" + UrlEncode(ownerid);
        std::string raw = HttpPostForm(url, body);
        ParseResponseAndUserInfo(raw, response, user_data);
        return response.success;
    }

    void api::web_login() {}
    void api::button(std::string value) { (void)value; }

    std::vector<unsigned char> api::download(std::string fileid) {
        (void)fileid;
        return {};
    }

    void api::chatget(std::string channel) {
        if (sessionid.empty()) return;
        std::string body =
            "type=chatget"
            "&channel=" + UrlEncode(channel) +
            "&sessionid=" + UrlEncode(sessionid) +
            "&name=" + UrlEncode(name) +
            "&ownerid=" + UrlEncode(ownerid);
        std::string raw = HttpPostForm(url, body);
        ParseResponseAndUserInfo(raw, response, user_data);
    }

    bool api::chatsend(std::string message, std::string channel) {
        if (sessionid.empty()) return false;
        std::string body =
            "type=chatsend"
            "&message=" + UrlEncode(message) +
            "&channel=" + UrlEncode(channel) +
            "&sessionid=" + UrlEncode(sessionid) +
            "&name=" + UrlEncode(name) +
            "&ownerid=" + UrlEncode(ownerid);
        std::string raw = HttpPostForm(url, body);
        ParseResponseAndUserInfo(raw, response, user_data);
        return response.success;
    }

    void api::changeUsername(std::string newusername) {
        if (sessionid.empty()) return;
        std::string body =
            "type=changeUsername"
            "&newUsername=" + UrlEncode(newusername) +
            "&sessionid=" + UrlEncode(sessionid) +
            "&name=" + UrlEncode(name) +
            "&ownerid=" + UrlEncode(ownerid);
        std::string raw = HttpPostForm(url, body);
        ParseResponseAndUserInfo(raw, response, user_data);
    }

    std::string api::fetchonline() {
        if (sessionid.empty()) return "";
        std::string body =
            "type=fetchOnline"
            "&sessionid=" + UrlEncode(sessionid) +
            "&name=" + UrlEncode(name) +
            "&ownerid=" + UrlEncode(ownerid);
        std::string raw = HttpPostForm(url, body);
        ParseResponseAndUserInfo(raw, response, user_data);
        return raw;
    }

    void api::fetchstats() {
        if (sessionid.empty()) return;
        std::string body =
            "type=fetchStats"
            "&sessionid=" + UrlEncode(sessionid) +
            "&name=" + UrlEncode(name) +
            "&ownerid=" + UrlEncode(ownerid);
        std::string raw = HttpPostForm(url, body);
        ParseResponseAndUserInfo(raw, response, user_data, &app_data);
    }

    void api::forgot(std::string username, std::string email) {
        if (sessionid.empty()) init();
        std::string body =
            "type=forgot"
            "&username=" + UrlEncode(username) +
            "&email=" + UrlEncode(email) +
            "&sessionid=" + UrlEncode(sessionid) +
            "&name=" + UrlEncode(name) +
            "&ownerid=" + UrlEncode(ownerid);
        std::string raw = HttpPostForm(url, body);
        ParseResponseAndUserInfo(raw, response, user_data);
    }

} // namespace KeyAuth
