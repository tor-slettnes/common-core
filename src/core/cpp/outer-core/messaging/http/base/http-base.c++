/// -*- c++ -*-
//==============================================================================
/// @file http-utils.c++
/// @brief Misc. HTTP utility functions
/// @author Tor Slettnes
//==============================================================================

#include "http-base.h++"
#include "string/misc.h++"
#include "status/exceptions.h++"
#include "platform/init.h++"

#include <regex>

namespace cc::http
{
    HTTPBase::HTTPBase(const std::string &base_url,
                       bool verify_cert)
        : base_url_(base_url),
          verify_cert_(verify_cert)
    {
    }

    HTTPBase::~HTTPBase()
    {
        for (const auto &[thread_id, handle] : this->handles_)
        {
            curl_easy_cleanup(handle);
        }
    }

    std::string HTTPBase::base_url() const
    {
        return this->base_url_;
    }

    std::string HTTPBase::url(const std::string &rel) const
    {
        return This::join_urls(this->base_url(), rel);
    }

    bool HTTPBase::get_verify_cert() const
    {
        return this->verify_cert_;
    }

    std::string HTTPBase::join_path_query(
        const std::string &path,
        const Query &query)
    {
        std::stringstream ss;
        ss << path;
        std::string delimiter = (path.find('?') != std::string::npos) ? "&" : "?";

        for (const auto &[tag, value] : query)
        {
            ss << delimiter;
            if (tag)
            {
                ss << This::url_encode(*tag) << "=";
            }
            ss << This::url_encode(value.to_string());
            delimiter = "&";
        }

        return ss.str();
    }

    void HTTPBase::split_url(
        const std::string &url,
        std::string *scheme,
        std::string *username,
        std::string *password,
        std::string *host,
        uint *port,
        std::string *path,
        Query *query,
        std::string *fragment)
    {
        uint flags = CURLU_URLDECODE;
        CURLU *handle = curl_url();
        CURLUcode rc = curl_url_set(handle, CURLUPART_URL, url.data(), flags);

        This::curl_url_get(&rc, handle, CURLUPART_SCHEME, scheme, flags);
        This::curl_url_get(&rc, handle, CURLUPART_USER, username, flags);
        This::curl_url_get(&rc, handle, CURLUPART_PASSWORD, password, flags);
        This::curl_url_get(&rc, handle, CURLUPART_HOST, host, flags);

        if (port != nullptr)
        {
            std::string portstring;
            This::curl_url_get(&rc, handle, CURLUPART_PORT, &portstring, flags);
            *port = core::str::convert_to<uint>(portstring, 0);
        }

        This::curl_url_get(&rc, handle, CURLUPART_PATH, path, flags);

        if (query != nullptr)
        {
            std::string stringquery;
            query->clear();
            This::curl_url_get(&rc, handle, CURLUPART_QUERY, &stringquery, 0);
            for (const std::string &part : core::str::split(stringquery, "&"))
            {
                std::vector<std::string> kv = core::str::split(part, "=", 1);
                if (kv.size() == 2)
                {
                    query->emplace_back(This::url_decode(kv.front()),
                                        This::url_decode(kv.back()));
                }
            }
        }

        This::curl_url_get(&rc, handle, CURLUPART_FRAGMENT, fragment, flags);
        curl_url_cleanup(handle);

        This::curl_check_code(rc, url);
    }

    std::string HTTPBase::join_url(
        const std::optional<std::string> &scheme,
        const std::optional<std::string> &username,
        const std::optional<std::string> &password,
        const std::optional<std::string> &host,
        const std::optional<uint> port,
        const std::optional<std::string> &path,
        const std::optional<Query> &query,
        const std::optional<std::string> &fragment)

    {
        uint flags = CURLU_URLENCODE;
        CURLU *handle = curl_url();
        CURLUcode rc = CURLUE_OK;

        if (rc == CURLUE_OK)
        {
            rc = curl_url_set(handle, CURLUPART_SCHEME, scheme.value_or("http").data(), flags);
        }

        if ((rc == CURLUE_OK) && username)
        {
            rc = curl_url_set(handle, CURLUPART_USER, username->data(), flags);
        }

        if ((rc == CURLUE_OK) && password)
        {
            rc = curl_url_set(handle, CURLUPART_PASSWORD, password->data(), flags);
        }

        if (rc == CURLUE_OK)
        {
            rc = curl_url_set(handle, CURLUPART_HOST, host.value_or("localhost").data(), flags);
        }

        if ((rc == CURLUE_OK) && port)
        {
            rc = curl_url_set(handle, CURLUPART_PORT, core::str::to_string(*port).data(), flags);
        }

        if ((rc == CURLUE_OK) && path)
        {
            rc = curl_url_set(handle, CURLUPART_PATH, path->data(), flags);
        }

        if ((rc == CURLUE_OK) && query)
        {
            std::stringstream ss;
            std::string delimiter;

            for (const auto &[tag, value] : *query)
            {
                ss << delimiter;
                if (tag)
                {
                    ss << This::url_encode(*tag) << "=";
                }
                ss << This::url_encode(value.to_string());
                delimiter = "&";
            }

            std::string querystring = ss.str();
            rc = curl_url_set(handle, CURLUPART_QUERY, querystring.data(), flags);
        }

        if ((rc == CURLUE_OK) && fragment)
        {
            rc = curl_url_set(handle, CURLUPART_FRAGMENT, fragment->data(), flags);
        }

        std::string url;
        This::curl_url_get(&rc, handle, CURLUPART_URL, &url, 0);
        curl_url_cleanup(handle);
        This::curl_check_code(rc, url);
        return url;
    }

    // std::string HTTPBase::join_urls(const std::string &base,
    //                       const std::string &rel)
    // {
    //     static const std::regex rx("\\w+://.*");
    //     if (std::regex_match(rel, rx))
    //     {
    //         // `rel` is already a full URL starting with schema.
    //         return rel;
    //     }
    //     else
    //     {
    //         std::stringstream ss;

    //         // Eliminate double `/` when joining `base/` and `/rel`.
    //         bool base_slash = core::str::endswith(base, "/");
    //         bool rel_slash = core::str::startswith(rel, "/");

    //         ss.write(base.data(), base.size() - ((base_slash && rel_slash) ? 1 : 0));
    //         ss.write(rel.data(), rel.size());
    //         return ss.str();
    //     }
    // }

    std::string HTTPBase::join_urls(
        const std::string &base,
        const std::string &rel)
    {
        if (base.empty())
        {
            return rel;
        }
        else if (rel.empty())
        {
            return base;
        }
        else
        {
            CURLU *handle = curl_url();
            CURLUcode rc = curl_url_set(handle, CURLUPART_URL, base.c_str(), 0);

            std::string base_path;
            This::curl_url_get(&rc, handle, CURLUPART_PATH, &base_path, 0);

            if (rc == CURLUE_OK)
            {
                fs::path combined_path(base_path);
                combined_path /= rel;

                rc = curl_url_set(handle,
                                  CURLUPART_PATH,
                                  fs::weakly_canonical(combined_path).c_str(),
                                  0);
            }

            std::string combined_url;
            This::curl_url_get(&rc, handle, CURLUPART_URL, &combined_url, 0);
            curl_url_cleanup(handle);
            This::curl_check_code(rc, combined_url);
            return combined_url;
        }
    }

    std::string HTTPBase::url_encode(
        const std::string &decoded)
    {
        const auto encoded_value = curl_easy_escape(
            nullptr,
            decoded.c_str(),
            static_cast<int>(decoded.length()));
        std::string result(encoded_value);
        curl_free(encoded_value);
        return result;
    }

    std::string HTTPBase::url_decode(
        const std::string &encoded)
    {
        int output_length;

        const auto decoded_value = curl_easy_unescape(
            nullptr,
            encoded.c_str(),
            static_cast<int>(encoded.length()),
            &output_length);

        std::string result(decoded_value, output_length);
        curl_free(decoded_value);
        return result;
    }

    bool HTTPBase::decompose_header(
        const std::string &text,
        Header *header)
    {
        static std::regex rx(
            "(\\w[^\\s:]*):\\s*"                      // (1) field name
            "([^\\r\\n]+"                             // (2) initial content line
            "(?:(?:\\r\\n|\\r|\\n)\\s+[^\\r\\n]+)*)"  // +(2) additional content lines
            "(?:\\r\\n|\\r|\\n)"                      // trailing newline
        );

        auto matchit = std::sregex_iterator(text.begin(), text.end(), rx);
        uint endpos = 0;
        for (std::sregex_iterator endit; matchit != endit; matchit++)
        {
            header->emplace(matchit->str(1), matchit->str(2));
            endpos = matchit->position(0) + matchit->length(0);
        }
        return core::str::strip(text.substr(endpos)).empty();
    }

    void HTTPBase::curl_url_get(
        CURLUcode *code,
        CURLU *handle,
        CURLUPart part,
        std::string *value,
        uint flags)
    {
        if ((*code == CURLUE_OK) && (value != nullptr))
        {
            char *cvalue = nullptr;
            *code = ::curl_url_get(handle, part, &cvalue, flags);
            if (cvalue)
            {
                value->assign(cvalue);
                curl_free(cvalue);
            }
        }
    }

    bool HTTPBase::perform_request(const std::string &url,
                                   CURL *handle,
                                   CURLcode code,
                                   std::string *received_content_type,
                                   const ReceiveFunction &receive_header_data,
                                   const ReceiveFunction &receive_content_data,
                                   bool fail_on_error,
                                   bool verify_cert,
                                   ResponseCode *response_code)
    {
        ResponseCode response = 0;

        if (code == CURLE_OK)
        {
            code = curl_easy_setopt(handle, CURLOPT_URL, url.c_str());
        }

        if (code == CURLE_OK)
        {
            code = curl_easy_setopt(handle, CURLOPT_WRITEFUNCTION, HTTPBase::receive);
        }

        if (code == CURLE_OK)
        {
            code = curl_easy_setopt(handle, CURLOPT_HEADERDATA, &receive_header_data);
        }

        if (code == CURLE_OK)
        {
            code = curl_easy_setopt(handle, CURLOPT_WRITEDATA, &receive_content_data);
        }

        if (code == CURLE_OK)
        {
            code = curl_easy_setopt(handle, CURLOPT_SSL_VERIFYPEER, verify_cert);
        }

        if (code == CURLE_OK)
        {
            code = curl_easy_perform(handle);
        }

        if (code != CURLE_OK)
        {
            throw core::exception::FailedPrecondition(
                curl_easy_strerror(code),
                {{"url", url},
                 {"curl_code", code}});
        }

        code = curl_easy_getinfo(handle, CURLINFO_RESPONSE_CODE, &response);
        logf_debug("Received response code: %s", response);
        if (response_code)
        {
            *response_code = response;
        }

        if (received_content_type)
        {
            char *ctype = nullptr;
            code = curl_easy_getinfo(handle, CURLINFO_CONTENT_TYPE, &ctype);
            received_content_type->assign(ctype ? ctype : "");
        }

        if (fail_on_error && !successful_response(response))
        {
            throwf_args(
                core::exception::FailedPostcondition,
                ("Server returned response code %s", response),
                {
                    {"url", url},
                    {"curl_code", code},
                    {"response_code", response},
                });
        }

        return successful_response(response);
    }

    void HTTPBase::curl_check_code(
        CURLUcode code,
        const std::string &url)
    {
        if (code != CURLUE_OK)
        {
#if LIBCURL_VERSION_NUM >= 0x075000
            std::string message = curl_url_strerror(code);
#else
            std::string message = core::str::format("CURL URL code %d", code);
#endif
            core::types::KeyValueMap attributes = {
                {"curl_code", code},
            };

            if (!url.empty())
            {
                attributes.insert_or_assign("url", url);
            }

            throw core::exception::FailedPrecondition(message, attributes);
        }
    }

    bool HTTPBase::successful_response(
        ResponseCode code)
    {
        switch (code / 100)
        {
        case 1:  // 1xx - informational responses
        case 2:  // 2xx - successul responses
            return true;

        case 3:  // 3xx - redirection responses
        case 4:  // 4xx - client error responses
        case 5:  // 5xx - server side responses
            return false;

        default:
            return false;
        }
    }

    void HTTPBase::check_content_type(
        const std::string &location,
        const std::string &received_content_type,
        const std::string &expected_content_type) const
    {
        std::string content_type = core::str::tolower(received_content_type);
        if (!core::str::startswith(content_type + ";",
                                   core::str::tolower(expected_content_type) + ";"))
        {
            throw core::exception::FailedPostcondition(
                "Content type mismatch",
                {
                    {"url", this->url(location)},
                    {"received-content-type", received_content_type},
                    {"expected-content-type", expected_content_type},
                });
        }
    }

    HTTPBase::ReceiveFunction HTTPBase::stream_receiver(std::ostream *stream)
    {
        return [=](const char *data, std::size_t size) -> void {
            if (stream)
            {
                stream->write(data, size);
            }
        };
    }

    HTTPBase::SendFunction HTTPBase::stream_sender(std::istream &stream)
    {
        return [&](char *data, std::size_t size) -> std::size_t {
            stream.clear();
            stream.read(data, size);
            return stream.gcount();
        };
    }

    std::size_t HTTPBase::receive(char *ptr, size_t item_size, size_t num_items, void *userdata)
    {
        auto *callback = reinterpret_cast<const ReceiveFunction *>(userdata);
        std::size_t size = item_size * num_items;
        try
        {
            if (callback && *callback)
            {
                (*callback)(ptr, size);
            }
            return size;
        }
        catch (...)
        {
            logf_notice("Failed to receive %d bytes using HTTP receive function: %s",
                        size,
                        std::current_exception());
            return 0;
        }
    }

    std::size_t HTTPBase::send(char *ptr, size_t item_size, size_t num_items, void *userdata)
    {
        auto *callback = reinterpret_cast<const SendFunction *>(userdata);
        std::size_t size = item_size * num_items;
        try
        {
            if (callback && *callback)
            {
                return (*callback)(ptr, size);
            }
            else
            {
                return 0;
            }
        }
        catch (...)
        {
            logf_notice("Failed to send %d bytes using HTTP send function: %s",
                        size,
                        std::current_exception());
            return CURL_READFUNC_ABORT;
        }
    }

    CURL *HTTPBase::handle() const
    {
        auto mtx = const_cast<std::mutex *>(&this->mtx_);

        std::scoped_lock lck(*mtx);
        std::thread::id thread_id = std::this_thread::get_id();
        try
        {
            // Renew an existing CURL handle
            CURL *handle = this->handles_.at(thread_id);
            curl_easy_reset(handle);
            return handle;
        }
        catch (const std::out_of_range &)
        {
            // This thread has not performed any prior requests; create a new handle.
            auto handles = const_cast<HandleMap *>(&this->handles_);
            auto [it, inserted] = handles->insert_or_assign(thread_id, curl_easy_init());
            return it->second;
        }
    }

    static core::platform::InitTask global_init(
        "curl_global_init",
        std::bind(::curl_global_init, CURL_GLOBAL_ALL));

    static core::platform::ExitTask global_cleanup(
        "curl_global_cleanup",
        ::curl_global_cleanup);

}  // namespace cc::http
