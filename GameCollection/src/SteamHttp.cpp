#include "SteamHttp.h"
#include <curl/curl.h>

using namespace std;

namespace
{
    size_t receiveData(void* data, size_t size, size_t count, void* user)
    {
        string* response = static_cast<string*>(user);
        size_t byteCount = size * count;
        response->append(static_cast<char*>(data), byteCount);
        return byteCount;
    }

    bool sendRequest(
        const string& url,
        const string* postData,
        string& response,
        string& message)
    {
        CURL* curl = curl_easy_init();
        if (curl == nullptr)
        {
            message = "Не вдалося створити HTTP-запит.";
            return false;
        }

        response.clear();
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, receiveData);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, 20L);
        curl_easy_setopt(curl, CURLOPT_USERAGENT, "GameCollectionStudentProject/1.0");

        if (postData != nullptr)
        {
            curl_easy_setopt(curl, CURLOPT_POSTFIELDS, postData->c_str());
        }

        CURLcode result = curl_easy_perform(curl);
        long status = 0;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
        curl_easy_cleanup(curl);

        if (result != CURLE_OK)
        {
            message = "Помилка мережі Steam: ";
            message += curl_easy_strerror(result);
            return false;
        }

        if (status < 200 || status >= 300)
        {
            message = "Сервер повернув HTTP-помилку: ";
            message += to_string(status);
            return false;
        }

        return true;
    }
}

namespace SteamHttp
{
    bool initialize(string& message)
    {
        CURLcode result = curl_global_init(CURL_GLOBAL_DEFAULT);
        if (result != CURLE_OK)
        {
            message = "Не вдалося підготувати мережеву бібліотеку.";
            return false;
        }

        return true;
    }

    void cleanup()
    {
        curl_global_cleanup();
    }

    bool get(
        const string& url,
        string& response,
        string& message)
    {
        return sendRequest(url, nullptr, response, message);
    }

    bool post(
        const string& url,
        const string& postData,
        string& response,
        string& message)
    {
        return sendRequest(url, &postData, response, message);
    }

    bool encodeValue(
        const string& value,
        string& encodedValue,
        string& message)
    {
        CURL* curl = curl_easy_init();
        if (curl == nullptr)
        {
            message = "Не вдалося підготувати кодування HTTP-параметра.";
            return false;
        }

        char* encoded = curl_easy_escape(
            curl,
            value.c_str(),
            static_cast<int>(value.size()));

        if (encoded == nullptr)
        {
            curl_easy_cleanup(curl);
            message = "Не вдалося закодувати HTTP-параметр.";
            return false;
        }

        encodedValue = encoded;
        curl_free(encoded);
        curl_easy_cleanup(curl);
        return true;
    }
}
