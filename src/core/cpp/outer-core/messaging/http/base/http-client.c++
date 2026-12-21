/// -*- c++ -*-
//==============================================================================
/// @file http-client.c++
/// @brief HTTP requests using libcurl
/// @author Tor Slettnes
//==============================================================================

#include "http-client.h++"
#include "http-form.h++"
#include "logging/logging.h++"
#include "platform/symbols.h++"
#include "signal/signals.h++"
#include "status/exceptions.h++"

namespace cc::http
{

    HTTPClient::HTTPClient(const std::string &base_url,
                           bool verify_cert)
        : Super(base_url, verify_cert)
    {
    }

    //--------------------------------------------------------------------------
    // get()

    std::stringstream HTTPClient::get(
        const std::string &location,
        const std::optional<std::string> &expected_content_type) const
    {
        return this->get(
            location,
            false,
            expected_content_type);
    }

    std::stringstream HTTPClient::get(
        const std::string &location,
        bool allow_redirect,
        const std::optional<std::string> &expected_content_type) const
    {
        ResponseCode response_code = 0;
        std::string received_content_type;
        std::stringstream stream;

        if (!this->get(
                location,                // location
                &response_code,          // respone_code
                &received_content_type,  // received_content_type
                nullptr,                 // received_header_stream
                &stream))                // received_content_stream
        {
            This::check_response(
                this->url(location),
                response_code,
                stream.str(),
                allow_redirect);
        }

        if (expected_content_type)
        {
            This::check_content_type(
                this->url(location),
                received_content_type,
                *expected_content_type);
        }

        return stream;
    }

    bool HTTPClient::get(
        const std::string &location,
        ResponseCode *response_code,
        std::string *received_content_type,
        std::ostream *received_header_stream,
        std::ostream *received_content_stream) const
    {
        return this->get(
            location,
            response_code,
            received_content_type,
            This::stream_receiver(received_header_stream),
            This::stream_receiver(received_content_stream));
    }

    bool HTTPClient::get(
        const std::string &location,
        ResponseCode *response_code,
        std::string *received_content_type,
        const ReceiveFunction &header_receiver,
        const ReceiveFunction &content_receiver) const
    {
        URL url = this->url(location);
        CURL *handle = this->handle();
        CURLcode code = curl_easy_setopt(
            handle,
            CURLOPT_HTTPGET,
            true);

        if (code == CURLE_OK)
        {
            logf_debug("HTTP client requesting URL: %s", url);
        }

        return This::perform_request(
            url,                      // url
            this->get_verify_cert(),  // verify_cert
            handle,                   // handle
            code,                     // code
            response_code,            // response_code
            received_content_type,    // received_content_type
            {},                       // sender
            {},                       // seeker
            header_receiver,          // receive_header_data
            content_receiver);        // receive_content_data
    }

    //--------------------------------------------------------------------------
    // put()

    std::string HTTPClient::put(
        const std::string &location,
        const std::optional<std::string> &content_type,
        const std::string &data,
        bool allow_redirect,
        const std::optional<std::string> &expected_content_type) const
    {
        std::stringstream upload_stream(data);
        std::stringstream received_content_stream(this->put(
            location,
            content_type,
            upload_stream,
            data.size(),
            allow_redirect,
            expected_content_type));
        return received_content_stream.str();
    }

    std::stringstream HTTPClient::put(
        const std::string &location,
        const std::optional<std::string> &content_type,
        std::istream &upload_stream,
        const std::optional<std::size_t> &upload_size,
        bool allow_redirect,
        const std::optional<std::string> &expected_content_type) const
    {
        ResponseCode response_code = 0;
        std::string received_content_type;
        std::stringstream received_content_stream;

        if (!this->put(
                location,                   // location
                content_type,               // content_type
                upload_stream,              // upload_stream
                upload_size,                // upload_size
                &response_code,             // response_code
                &received_content_type,     // received_content_type
                nullptr,                    // received_header_stream
                &received_content_stream))  // received_content_stream
        {
            This::check_response(
                this->url(location),            // url
                response_code,                  // response_code
                received_content_stream.str(),  // contents
                allow_redirect);                // allow_redirect
        }

        if (expected_content_type)
        {
            This::check_content_type(
                this->url(location),             // url
                received_content_type,           // received_content_type
                expected_content_type.value());  // expected_content_type
        }

        return received_content_stream;
    }

    bool HTTPClient::put(
        const std::string &location,
        const std::optional<std::string> &content_type,
        std::istream &upload_stream,
        const std::optional<std::size_t> &upload_size,
        ResponseCode *response_code,
        std::string *received_content_type,
        std::ostream *received_header_stream,
        std::ostream *received_content_stream) const
    {
        return this->put(
            location,
            content_type,
            This::stream_sender(upload_stream),
            This::stream_seeker(upload_stream),
            upload_size,
            response_code,
            received_content_type,
            This::stream_receiver(received_header_stream),
            This::stream_receiver(received_content_stream));
    }

    bool HTTPClient::put(
        const std::string &location,
        const std::optional<std::string> &content_type,
        const SendFunction &sender,
        const SeekFunction &seeker,
        const std::optional<std::size_t> &upload_size,
        ResponseCode *response_code,
        std::string *received_content_type,
        const ReceiveFunction &header_receiver,
        const ReceiveFunction &content_receiver) const
    {
        URL url = this->url(location);
        CURL *handle = this->handle();
        CURLcode code = CURLE_OK;
        HeaderList headers;

        if (content_type)
        {
            headers.append_content_type(content_type.value());
        }

        if (code == CURLE_OK)
        {
            code = curl_easy_setopt(handle, CURLOPT_UPLOAD, 1L);
        }

        if (code == CURLE_OK)
        {
            code = curl_easy_setopt(
                handle,
                CURLOPT_INFILESIZE_LARGE,
                upload_size ? static_cast<curl_off_t>(*upload_size) : -1);
        }

        if (code == CURLE_OK)
        {
            code = curl_easy_setopt(handle, CURLOPT_HTTPHEADER, headers.slist());
        }

        if (code == CURLE_OK)
        {
            logf_debug(
                "HTTP client uploading %s bytes to URL %s",
                core::str::convert_from(upload_size, "an undetermined number of"),
                url);
        }

        return This::perform_request(
            url,
            this->get_verify_cert(),
            handle,
            code,
            response_code,
            received_content_type,
            sender,
            seeker,
            header_receiver,
            content_receiver);
    }

    //--------------------------------------------------------------------------
    // post()

    std::string HTTPClient::post(
        const std::string &location,
        const std::optional<std::string> &content_type,
        const std::string &data,
        bool allow_redirect,
        const std::optional<std::string> &expected_content_type) const
    {
        ResponseCode response_code = 0;
        std::string received_content_type;
        std::stringstream received_content_stream;

        this->post(
            location,                   // location
            content_type,               // content_type
            data,                       // data
            &response_code,             // response_code
            &received_content_type,     // received_content_type
            nullptr,                    // received_header_stream
            &received_content_stream);  // received_content_stream

        std::string received_data = received_content_stream.str();

        This::check_response(
            this->url(location),
            response_code,
            received_data,
            allow_redirect);

        if (expected_content_type)
        {
            This::check_content_type(
                this->url(location),
                received_content_type,
                expected_content_type.value());
        }

        return received_data;
    }

    std::stringstream HTTPClient::post(
        const std::string &location,
        const std::optional<std::string> &content_type,
        std::istream &upload_stream,
        const std::optional<std::size_t> &upload_size,
        bool allow_redirect,
        const std::optional<std::string> &expected_content_type) const
    {
        ResponseCode response_code = 0;
        std::string received_content_type;
        std::stringstream received_content_stream;

        if (!this->post(
                location,                   // location
                content_type,               // content_type
                upload_stream,              // upload_stream
                upload_size,                // upload_size
                &response_code,             // response_code
                &received_content_type,     // received_content_type
                nullptr,                    // received_header_stream
                &received_content_stream))  // received_content_stream
        {
            This::check_response(
                this->url(location),
                response_code,
                received_content_stream.str(),
                allow_redirect);
        }

        if (expected_content_type)
        {
            This::check_content_type(
                this->url(location),
                received_content_type,
                expected_content_type.value());
        }

        return received_content_stream;
    }

    bool HTTPClient::post(
        const std::string &location,
        const std::optional<std::string> &content_type,
        const std::string &data,
        ResponseCode *response_code,
        std::string *received_content_type,
        std::ostream *received_header_stream,
        std::ostream *received_content_stream) const
    {
        std::string url = this->url(location);
        CURL *handle = this->handle();
        CURLcode code = CURLE_OK;
        HeaderList headers;

        if (content_type)
        {
            headers.append_content_type(content_type.value());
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
            code = curl_easy_setopt(handle, CURLOPT_HTTPHEADER, headers.slist());
        }

        if (code == CURLE_OK)
        {
            logf_debug("HTTP client posting to URL %s: %s", url, data);
        }

        return This::perform_request(
            url,
            this->get_verify_cert(),
            handle,
            code,
            response_code,
            received_content_type,
            {},
            {},
            This::stream_receiver(received_header_stream),
            This::stream_receiver(received_content_stream));
    }

    bool HTTPClient::post(
        const std::string &location,
        const std::optional<std::string> &content_type,
        std::istream &upload_stream,
        const std::optional<std::size_t> &upload_size,
        ResponseCode *response_code,
        std::string *received_content_type,
        std::ostream *received_header_stream,
        std::ostream *received_content_stream) const
    {
        return this->post(
            location,
            content_type,
            This::stream_sender(upload_stream),
            This::stream_seeker(upload_stream),
            upload_size,
            response_code,
            received_content_type,
            This::stream_receiver(received_header_stream),
            This::stream_receiver(received_content_stream));
    }

    bool HTTPClient::post(
        const std::string &location,
        const std::optional<std::string> &content_type,
        const SendFunction &sender,
        const SeekFunction &seeker,
        const std::optional<std::size_t> &upload_size,
        ResponseCode *response_code,
        std::string *received_content_type,
        const ReceiveFunction &header_receiver,
        const ReceiveFunction &content_receiver) const
    {
        std::string url = this->url(location);
        CURL *handle = this->handle();
        CURLcode code = CURLE_OK;
        HeaderList headers;

        if (content_type)
        {
            headers.append_content_type(content_type.value());
        }

        if (code == CURLE_OK)
        {
            code = curl_easy_setopt(handle, CURLOPT_POST, 1);
        }

        if (code == CURLE_OK)
        {
            code = curl_easy_setopt(handle, CURLOPT_POSTFIELDS, nullptr);
        }

        if (code == CURLE_OK)
        {
            if (upload_size)
            {
                code = curl_easy_setopt(handle, CURLOPT_POSTFIELDSIZE, upload_size);
            }
            else
            {
                headers.append("Transfer-Encoding", "chunked");
            }
        }

        if (code == CURLE_OK)
        {
            code = curl_easy_setopt(handle, CURLOPT_HTTPHEADER, headers.slist());
        }

        if (code == CURLE_OK)
        {
            logf_debug(
                "HTTP client posting %s bytes to URL %s: %s",
                core::str::convert_from(upload_size, "an undetermined number of"),
                url);
        }

        return This::perform_request(
            url,
            this->get_verify_cert(),
            handle,
            code,
            response_code,
            received_content_type,
            sender,
            seeker,
            header_receiver,
            content_receiver);
    }

    //--------------------------------------------------------------------------
    // del()

    std::stringstream HTTPClient::del(
        const std::string &location,
        bool allow_redirect,
        const std::optional<std::string> &expected_content_type) const
    {
        ResponseCode response_code = 0;
        std::string received_content_type;
        std::stringstream stream;
        if (!this->del(
                location,  // location
                &response_code,
                &received_content_type,
                nullptr,
                &stream))
        {
            This::check_response(
                this->url(location),
                response_code,
                stream.str(),
                allow_redirect);
        }

        if (expected_content_type)
        {
            This::check_content_type(
                this->url(location),
                received_content_type,
                expected_content_type.value());
        }
        return stream;
    }

    bool HTTPClient::del(
        const std::string &location,
        ResponseCode *response_code,
        std::string *received_content_type,
        std::ostream *received_header_stream,
        std::ostream *received_content_stream) const
    {
        return this->del(
            location,
            response_code,
            received_content_type,
            This::stream_receiver(received_header_stream),
            This::stream_receiver(received_content_stream));
    }

    bool HTTPClient::del(
        const std::string &location,
        ResponseCode *response_code,
        std::string *received_content_type,
        const ReceiveFunction &header_receiver,
        const ReceiveFunction &content_receiver) const
    {
        std::string url = this->url(location);
        CURL *handle = this->handle();
        CURLcode code = curl_easy_setopt(handle, CURLOPT_CUSTOMREQUEST, "DELETE");

        if (code == CURLE_OK)
        {
            logf_debug("HTTP client deleting resource: %s", url);
        }

        return This::perform_request(
            url,
            this->get_verify_cert(),
            handle,
            code,
            response_code,
            received_content_type,
            {},
            {},
            header_receiver,
            content_receiver);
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
