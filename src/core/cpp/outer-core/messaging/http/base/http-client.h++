/// -*- c++ -*-
//==============================================================================
/// @file http-client.h++
/// @brief HTTP requests using `libcurl`
/// @author Tor Slettnes
//==============================================================================

#pragma once
#include "http-base.h++"
#include "http-form.h++"

namespace cc::http
{
    class HTTPClient : public HTTPBase
    {
        using This = HTTPClient;
        using Super = HTTPBase;

    public:
        HTTPClient(const URL &base_url = {},
                   bool verify_cert = true);

    public:
        //======================================================================
        // get()

        std::stringstream get(
            const std::string &location,
            const std::optional<std::string> &expected_content_type = {}) const;

        std::stringstream get(
            const std::string &location,
            bool allow_redirect,
            const std::optional<std::string> &expected_content_type = {}) const;

        bool get(
            const std::string &location,
            ResponseCode *response_code,
            std::string *received_content_type,
            std::ostream *received_header_stream,
            std::ostream *received_content_stream) const;

        bool get(
            const std::string &location,
            ResponseCode *response_code,
            std::string *received_content_type,
            const ReceiveFunction &header_receiver,
            const ReceiveFunction &content_receiver) const;


        //======================================================================
        // put()

        std::string put(
            const std::string &location,
            const std::optional<std::string> &content_type,
            const std::string &data,
            bool allow_redirect = false,
            const std::optional<std::string> &expected_content_type = {}) const;

        std::stringstream put(
            const std::string &location,
            const std::optional<std::string> &content_type,
            std::istream &upload_stream,
            const std::optional<std::size_t> &upload_size = {},
            bool allow_redirect = false,
            const std::optional<std::string> &expected_content_type = {}) const;

        bool put(
            const std::string &location,
            const std::optional<std::string> &content_type,
            std::istream &upload_stream,
            const std::optional<std::size_t> &upload_size,
            ResponseCode *response_code,
            std::string *received_content_type = nullptr,
            std::ostream *received_header_stream = nullptr,
            std::ostream *received_content_stream = nullptr) const;

        bool put(
            const std::string &location,
            const std::optional<std::string> &content_type,
            const SendFunction &sender,
            const SeekFunction &seeker,
            const std::optional<std::size_t> &upload_size,
            ResponseCode *response_code,
            std::string *received_content_type = nullptr,
            const ReceiveFunction &header_receiver = {},
            const ReceiveFunction &content_receiver = {}) const;

        //======================================================================
        // post()

        std::string post(
            const std::string &location,
            const std::optional<std::string> &content_type,
            const std::string &data,
            bool allow_redirect = false,
            const std::optional<std::string> &expected_content_type = {}) const;

        std::stringstream post(
            const std::string &location,
            const std::optional<std::string> &content_type,
            std::istream &upload_stream,
            const std::optional<std::size_t> &upload_size = {},
            bool allow_redirect = false,
            const std::optional<std::string> &expected_content_type = {}) const;

        bool post(
            const std::string &location,
            const std::optional<std::string> &content_type,
            const std::string &data,
            ResponseCode *response_code,
            std::string *received_content_type = nullptr,
            std::ostream *received_header_stream = nullptr,
            std::ostream *received_content_stream = nullptr) const;

        bool post(
            const std::string &location,
            const std::optional<std::string> &content_type,
            std::istream &upload_stream,
            const std::optional<std::size_t> &upload_size,
            ResponseCode *response_code,
            std::string *received_content_type = nullptr,
            std::ostream *received_header_stream = nullptr,
            std::ostream *received_content_stream = nullptr) const;

        bool post(
            const std::string &location,
            const std::optional<std::string> &content_type,
            const SendFunction &sender,
            const SeekFunction &seeker,
            const std::optional<std::size_t> &upload_size,
            ResponseCode *response_code,
            std::string *received_content_type = nullptr,
            const ReceiveFunction &header_receiver = {},
            const ReceiveFunction &content_receiver = {}) const;


        //======================================================================
        // del()

        std::stringstream del(
            const std::string &location,
            bool allow_redirect = false,
            const std::optional<std::string> &expected_content_type = {}) const;

        bool del(
            const std::string &location,
            ResponseCode *response_code,
            std::string *received_content_type,
            std::ostream *received_header_stream,
            std::ostream *received_content_stream) const;

        bool del(
            const std::string &location,
            ResponseCode *response_code,
            std::string *received_content_type = nullptr,
            const ReceiveFunction &header_receiver = {},
            const ReceiveFunction &content_receiver = {}) const;

        //======================================================================
        // form submission

        std::shared_ptr<HTTPForm> create_form(
            const std::string &url,
            const std::optional<std::string> &request_method) const;
    };

}  // namespace cc::http
