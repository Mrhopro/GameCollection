#include "SteamOpenId.h"
#include "SteamHttp.h"
#include <cstdlib>

using namespace std;

namespace
{
    bool isSteamId(const string& value)
    {
        return value.size() == 17 &&
            value.find_first_not_of("0123456789") == string::npos;
    }

    string urlDecode(const string& value)
    {
        string result;
        for (size_t i = 0; i < value.size(); ++i)
        {
            if (value[i] == '+')
            {
                result += ' ';
            }
            else if (value[i] == '%' && i + 2 < value.size())
            {
                string hexadecimal = value.substr(i + 1, 2);
                result += static_cast<char>(strtol(hexadecimal.c_str(), nullptr, 16));
                i += 2;
            }
            else
            {
                result += value[i];
            }
        }

        return result;
    }

    string findParameter(const string& query, const string& key)
    {
        string marker = key + "=";
        size_t parameterStart = 0;

        while (parameterStart < query.size())
        {
            size_t parameterEnd = query.find('&', parameterStart);
            string parameter = query.substr(
                parameterStart,
                parameterEnd == string::npos
                    ? string::npos
                    : parameterEnd - parameterStart);

            if (parameter.find(marker) == 0)
            {
                string encodedValue = parameter.substr(marker.size());
                return urlDecode(encodedValue);
            }

            if (parameterEnd == string::npos)
            {
                break;
            }
            parameterStart = parameterEnd + 1;
        }

        return "";
    }
}

namespace SteamOpenId
{
    bool createLoginUrl(
        const string& callbackUrl,
        string& loginUrl,
        string& message)
    {
        string encodedCallback;
        if (!SteamHttp::encodeValue(callbackUrl, encodedCallback, message))
        {
            return false;
        }

        loginUrl =
            "https://steamcommunity.com/openid/login?"
            "openid.ns=http%3A%2F%2Fspecs.openid.net%2Fauth%2F2.0"
            "&openid.mode=checkid_setup&openid.return_to=" + encodedCallback +
            "&openid.realm=" + encodedCallback +
            "&openid.identity=http%3A%2F%2Fspecs.openid.net%2Fauth%2F2.0%2Fidentifier_select"
            "&openid.claimed_id=http%3A%2F%2Fspecs.openid.net%2Fauth%2F2.0%2Fidentifier_select";
        return true;
    }

    bool parseResponse(
        const string& query,
        string& steamId,
        string& postData,
        string& message)
    {
        if (query.empty())
        {
            message = "Steam не повернув відповідь OpenID.";
            return false;
        }

        const string keys[9] =
        {
            "openid.ns",
            "openid.op_endpoint",
            "openid.claimed_id",
            "openid.identity",
            "openid.return_to",
            "openid.response_nonce",
            "openid.assoc_handle",
            "openid.signed",
            "openid.sig"
        };
        string values[9];

        for (int i = 0; i < 9; ++i)
        {
            values[i] = findParameter(query, keys[i]);
            if (values[i].empty())
            {
                message = "У відповіді Steam бракує параметрів OpenID.";
                return false;
            }
        }

        const string steamIdPrefix = "http://steamcommunity.com/openid/id/";
        if (values[2].find(steamIdPrefix) != 0)
        {
            message = "Steam повернув неправильний ідентифікатор профілю.";
            return false;
        }

        steamId = values[2].substr(steamIdPrefix.size());
        if (!isSteamId(steamId))
        {
            message = "Steam повернув некоректний SteamID.";
            return false;
        }

        postData = "openid.mode=check_authentication";
        for (int i = 0; i < 9; ++i)
        {
            string encodedValue;
            if (!SteamHttp::encodeValue(values[i], encodedValue, message))
            {
                return false;
            }

            postData += "&" + keys[i] + "=" + encodedValue;
        }

        return true;
    }

    bool verifyResponse(
        const string& postData,
        string& message)
    {
        string response;
        if (!SteamHttp::post(
            "https://steamcommunity.com/openid/login",
            postData,
            response,
            message))
        {
            return false;
        }

        if (response.find("is_valid:true") == string::npos)
        {
            message = "Steam не підтвердив вхід OpenID.";
            return false;
        }

        return true;
    }
}
