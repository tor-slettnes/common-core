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

        std::stringstream get(const std::string &location) const;

        std::stringstream get(const std::string &location,
                              const std::string &expected_content_type,
                              bool fail_on_error = true,
                              ResponseCode *response_code = nullptr) const;

        bool get(const std::string &location,
                 std::string *content_type,
                 std::ostream *header_stream,
                 std::ostream *content_stream,
                 bool fail_on_error = false,
                 ResponseCode *response_code = nullptr) const;

        bool get(const std::string &location,
                 std::string *content_type,
                 const ReceiveFunction &header_receiver,
                 const ReceiveFunction &content_receiver,
                 bool fail_on_error = false,
                 ResponseCode *response_code = nullptr) const;

        //======================================================================
        // put()

        std::stringstream put(const std::string &location,
                              const std::string &content_type,
                              std::istream &upload_data,
                              const std::optional<std::size_t> &upload_size,
                              const std::string &expected_content_type,
                              bool fail_on_error = true,
                              ResponseCode *response_code = nullptr) const;

        bool put(const std::string &location,
                 const std::string &content_type,
                 std::istream &upload_stream,
                 const std::optional<std::size_t> &upload_size,
                 std::string *received_content_type,
                 std::ostream *received_header_stream,
                 std::ostream *received_content_stream,
                 bool fail_on_error = false,
                 ResponseCode *response_code = nullptr) const;

        bool put(const std::string &location,
                 const std::string &content_type,
                 const SendFunction &sender,
                 const std::optional<std::size_t> &upload_size,
                 std::string *received_content_type,
                 const ReceiveFunction &header_receiver,
                 const ReceiveFunction &content_receiver,
                 bool fail_on_error = false,
                 ResponseCode *response_code = nullptr) const;

        //======================================================================
        // post()

        std::stringstream post(const std::string &location,
                               const std::string &content_type,
                               const std::string &data,
                               const std::string &expected_content_type,
                               bool fail_on_error = true,
                               ResponseCode *response_code = nullptr) const;

        bool post(const std::string &location,
                  const std::string &content_type,
                  const std::string &data,
                  std::string *received_content_type,
                  std::ostream *received_header_stream,
                  std::ostream *received_content_stream,
                  bool fail_on_error = false,
                  ResponseCode *response_code = nullptr) const;

        bool post(const std::string &location,
                  const std::string &content_type,
                  const std::string &data,
                  std::string *received_content_type,
                  const ReceiveFunction &header_receiver,
                  const ReceiveFunction &content_receiver,
                  bool fail_on_error = false,
                  ResponseCode *response_code = nullptr) const;

        //======================================================================
        // del()

        std::stringstream del(const std::string &location,
                              const std::string &expected_content_type,
                              bool fail_on_error = true,
                              ResponseCode *response_code = nullptr) const;

        bool del(const std::string &location,
                 std::string *received_content_type,
                 std::ostream *received_header_stream,
                 std::ostream *received_content_stream,
                 bool fail_on_error = false,
                 ResponseCode *response_code = nullptr) const;

        bool del(const std::string &location,
                 std::string *received_content_type,
                 const ReceiveFunction &receive_header_data,
                 const ReceiveFunction &receive_content_data,
                 bool fail_on_error = false,
                 ResponseCode *response_code = nullptr) const;


        //======================================================================
        // form submission

        std::shared_ptr<HTTPForm> create_form(
            const std::string &url,
            const std::optional<std::string> &request_method) const;
    };

}  // namespace cc::http
