/// -*- c++ -*-
//==============================================================================
/// @file http-client.c++
/// @brief HTTP requests using libcurl
/// @author Tor Slettnes
//==============================================================================

#include "http-client.h++"
#include "http-form.h++"
#include "platform/symbols.h++"
#include "platform/init.h++"
#include "status/exceptions.h++"
#include "logging/logging.h++"
#include "signal/signals.h++"

#include <curl/curl.h>

#include <regex>

namespace cc::http
{
    HTTPClient::HTTPClient(const std::string &base_url,
                           bool verify_cert)
        : Super(base_url, verify_cert)
    {
    }

    //======================================================================
    // get()

    std::stringstream HTTPClient::get(const std::string &location) const
    {
        std::stringstream content;
        this->get(location,  // location
                  nullptr,   // content_type
                  nullptr,   // header_stream
                  &content,  // content_stream
                  true,      // fail_on_error
                  nullptr);  // response_code
        return content;
    }

    std::stringstream HTTPClient::get(
        const std::string &location,
        const std::string &expected_content_type,
        bool fail_on_error,
        ResponseCode *response_code) const
    {
        std::string content_type;
        std::stringstream stream;
        this->get(location, &content_type, nullptr, &stream, fail_on_error, response_code);
        this->check_content_type(location, content_type, expected_content_type);
        return stream;
    }

    bool HTTPClient::get(
        const std::string &location,
        std::string *content_type,
        std::ostream *header_stream,
        std::ostream *content_stream,
        bool fail_on_error,
        ResponseCode *response_code) const
    {
        return this->get(location,
                         content_type,
                         This::stream_receiver(header_stream),
                         This::stream_receiver(content_stream),
                         fail_on_error,
                         response_code);
    }

    bool HTTPClient::get(
        const std::string &location,
        std::string *content_type,
        const ReceiveFunction &header_receiver,
        const ReceiveFunction &content_receiver,
        bool fail_on_error,
        ResponseCode *response_code) const
    {
        std::string url = this->url(location);
        CURL *handle = this->handle();
        CURLcode code = curl_easy_setopt(handle, CURLOPT_HTTPGET, true);

        if (code == CURLE_OK)
        {
            logf_debug("HTTP client requesting URL: %s", url);
        }
        return This::perform_request(url,
                                     handle,
                                     code,
                                     content_type,
                                     header_receiver,
                                     content_receiver,
                                     fail_on_error,
                                     this->get_verify_cert(),
                                     response_code);
    }

    //======================================================================
    // put()

    std::stringstream HTTPClient::put(
        const std::string &location,
        const std::string &content_type,
        std::istream &upload_data,
        const std::optional<std::size_t> &upload_size,
        const std::string &expected_content_type,
        bool fail_on_error,
        ResponseCode *response_code) const
    {
        std::string received_content_type;
        std::stringstream received_content_stream;
        this->put(location,                  // location
                  content_type,              // content_type
                  upload_data,               // upload_stream
                  upload_size,               // upload_size
                  &received_content_type,    // received_content_type
                  nullptr,                   // received_header_stream
                  &received_content_stream,  // received_content_stream
                  fail_on_error,             // fail_on_error
                  response_code);            // response_code

        this->check_content_type(location, received_content_type, expected_content_type);
        return received_content_stream;
    }

    bool HTTPClient::put(
        const std::string &location,
        const std::string &content_type,
        std::istream &upload_stream,
        const std::optional<std::size_t> &upload_size,
        std::string *received_content_type,
        std::ostream *received_header_stream,
        std::ostream *received_content_stream,
        bool fail_on_error,
        ResponseCode *response_code) const
    {
        return this->put(location,
                         content_type,
                         This::stream_sender(upload_stream),
                         upload_size,
                         received_content_type,
                         This::stream_receiver(received_header_stream),
                         This::stream_receiver(received_content_stream),
                         fail_on_error,
                         response_code);
    }

    bool HTTPClient::put(
        const std::string &location,
        const std::string &content_type,
        const SendFunction &sender,
        const std::optional<std::size_t> &upload_size,
        std::string *received_content_type,
        const ReceiveFunction &header_receiver,
        const ReceiveFunction &content_receiver,
        bool fail_on_error,
        ResponseCode *response_code) const
    {
        ResponseCode response = 0;
        std::string url = this->url(location);
        struct curl_slist *slist = NULL;
        CURL *handle = this->handle();
        CURLcode code = CURLE_OK;
        std::exception_ptr eptr = nullptr;
        bool ok = false;

        if (code == CURLE_OK)
        {
            std::string header = "Content-Type: " + content_type;
            slist = curl_slist_append(slist, header.data());
            code = curl_easy_setopt(handle, CURLOPT_HTTPHEADER, slist);
        }

        if (code == CURLE_OK)
        {
            code = curl_easy_setopt(handle, CURLOPT_UPLOAD, 1L);
        }

        if (code == CURLE_OK)
        {
            code = curl_easy_setopt(handle, CURLOPT_READFUNCTION, HTTPClient::send);
        }

        if (code == CURLE_OK)
        {
            code = curl_easy_setopt(handle, CURLOPT_READDATA, &sender);
        }

        if (code == CURLE_OK)
        {
            code = curl_easy_setopt(handle, CURLOPT_INFILESIZE_LARGE, upload_size.value_or(-1));
        }

        if (code == CURLE_OK)
        {
            logf_debug("HTTP client uploading %d bytes to URL %s", upload_size.value_or(-1), url);
        }

        try
        {
            ok = This::perform_request(url,
                                       handle,
                                       code,
                                       received_content_type,
                                       header_receiver,
                                       content_receiver,
                                       fail_on_error,
                                       this->get_verify_cert(),
                                       response_code);
        }
        catch (...)
        {
            eptr = std::current_exception();
        }

        if (slist)
        {
            curl_slist_free_all(slist);
        }

        if (eptr)
        {
            std::rethrow_exception(eptr);
        }

        return ok;
    }

    //==========================================================================
    // post()

    std::stringstream HTTPClient::post(
        const std::string &location,
        const std::string &content_type,
        const std::string &data,
        const std::string &expected_content_type,
        bool fail_on_error,
        ResponseCode *response_code) const
    {
        std::string received_content_type;
        std::stringstream received_content_stream;
        this->post(location,                  // location
                   content_type,              // content_type
                   data,                      // data
                   &received_content_type,    // received_content_type
                   nullptr,                   // received_header_stream
                   &received_content_stream,  // received_content_stream
                   fail_on_error,             // fail_on_error
                   response_code);            // response_code

        this->check_content_type(
            location,
            received_content_type,
            expected_content_type);

        return received_content_stream;
    }

    bool HTTPClient::post(
        const std::string &location,
        const std::string &content_type,
        const std::string &data,
        std::string *received_content_type,
        std::ostream *received_header_stream,
        std::ostream *received_content_stream,
        bool fail_on_error,
        ResponseCode *response_code) const
    {
        return this->post(location,
                          content_type,
                          data,
                          received_content_type,
                          This::stream_receiver(received_header_stream),
                          This::stream_receiver(received_content_stream),
                          fail_on_error,
                          response_code);
    }

    bool HTTPClient::post(
        const std::string &location,
        const std::string &content_type,
        const std::string &data,
        std::string *received_content_type,
        const ReceiveFunction &header_receiver,
        const ReceiveFunction &content_receiver,
        bool fail_on_error,
        ResponseCode *response_code) const
    {
        ResponseCode response = 0;
        std::string url = this->url(location);
        struct curl_slist *slist = NULL;
        CURL *handle = this->handle();
        CURLcode code = CURLE_OK;
        std::exception_ptr eptr = nullptr;
        bool ok = false;

        if (code == CURLE_OK)
        {
            std::string header = "Content-Type: " + content_type;
            slist = curl_slist_append(slist, header.data());
            code = curl_easy_setopt(handle, CURLOPT_HTTPHEADER, slist);
        }

        if (code == CURLE_OK)
        {
            code = curl_easy_setopt(handle, CURLOPT_POSTFIELDS, data.data());
        }

        if (code == CURLE_OK)
        {
            code = curl_easy_setopt(handle, CURLOPT_POSTFIELDSIZE, data.size());
        }

        if (code == CURLE_OK)
        {
            logf_debug("HTTP client posting to URL %s: %s", url, data);
        }

        try
        {
            ok = This::perform_request(url,
                                       handle,
                                       code,
                                       received_content_type,
                                       header_receiver,
                                       content_receiver,
                                       fail_on_error,
                                       this->get_verify_cert(),
                                       response_code);
        }
        catch (...)
        {
            eptr = std::current_exception();
        }

        if (slist)
        {
            curl_slist_free_all(slist);
        }

        if (eptr)
        {
            std::rethrow_exception(eptr);
        }

        return ok;
    }

    std::stringstream HTTPClient::del(
        const std::string &location,
        const std::string &expected_content_type,
        bool fail_on_error,
        ResponseCode *response_code) const
    {
        std::string content_type;
        std::stringstream stream;
        this->del(location, &content_type, nullptr, &stream, fail_on_error, response_code);
        this->check_content_type(location, content_type, expected_content_type);
        return stream;
    }

    bool HTTPClient::del(
        const std::string &location,
        std::string *content_type,
        std::ostream *header_stream,
        std::ostream *content_stream,
        bool fail_on_error,
        ResponseCode *response_code) const
    {
        return this->del(location,
                         content_type,
                         This::stream_receiver(header_stream),
                         This::stream_receiver(content_stream),
                         fail_on_error,
                         response_code);
    }

    bool HTTPClient::del(
        const std::string &location,
        std::string *content_type,
        const ReceiveFunction &receive_header_data,
        const ReceiveFunction &receive_content_data,
        bool fail_on_error,
        ResponseCode *response_code) const
    {
        std::string url = this->url(location);
        CURL *handle = this->handle();
        CURLcode code = curl_easy_setopt(handle, CURLOPT_CUSTOMREQUEST, "DELETE");

        if (code == CURLE_OK)
        {
            logf_debug("HTTP client deleting resource: %s", url);
        }

        return This::perform_request(url,                      // url
                                     handle,                   // handle
                                     code,                     // code
                                     content_type,             // received_content_type
                                     receive_header_data,      // receive_header_data
                                     receive_content_data,     // receive_content_data
                                     fail_on_error,            // fail_on_error
                                     this->get_verify_cert(),  // verify_cert
                                     response_code);           // response_code
    }

    std::shared_ptr<HTTPForm> HTTPClient::create_form(
        const std::string &location,
        const std::optional<std::string> &request_method) const
    {
        return std::make_shared<HTTPForm>(
            this->url(location),
            request_method,
            this->get_verify_cert());
    }

}  // namespace cc::http
