/// -*- c++ -*-
//==============================================================================
/// @file http-form.c++
/// @brief HTTP form wrapper
/// @author Tor Slettnes
//==============================================================================

#include "http-form.h++"

namespace cc::http
{
    HTTPForm::HTTPForm(
        const URL &base_url,
        const std::optional<std::string> &request_method,
        bool verify_cert)
        : Super(base_url, verify_cert),
          request_method_(request_method),
          form_(curl_mime_init(this->handle()))
    {
    }

    HTTPForm::~HTTPForm()
    {
        curl_mime_free(this->form_);
    }

    void HTTPForm::set_custom_command(
        const std::string &command)
    {
        curl_easy_setopt(
            this->handle(),
            CURLOPT_CUSTOMREQUEST,
            command.c_str());
    }

    void HTTPForm::add_part(
        const std::string &name,
        const std::string &value,
        const std::optional<std::string> &content_type)
    {
        curl_mimepart *part = curl_mime_addpart(this->form_);
        curl_mime_name(
            part,
            name.c_str());

        curl_mime_data(
            part,
            value.data(),
            value.size());

        if (content_type)
        {
            curl_mime_type(part, content_type->c_str());
        }
    }

    void HTTPForm::add_from_file(
        const std::string &name,
        const fs::path &path,
        const std::optional<std::string> &content_type)
    {
        curl_mimepart *part = this->new_part(name, content_type);
        curl_mime_filedata(
            part,
            path.c_str());
    }

    void HTTPForm::add_file_data(
        const std::string &name,
        const fs::path &filename,
        const core::types::ByteVector &data,
        const std::optional<std::string> &content_type)
    {
        curl_mimepart *part = this->new_part(name, content_type);

        curl_mime_data(
            part,
            reinterpret_cast<const char *>(data.data()),
            data.size());

        curl_mime_filename(
            part,
            filename.filename().c_str());
    }

    std::stringstream HTTPForm::submit(
        const std::optional<std::string> &expected_content_type,
        bool allow_redirect) const
    {
        ResponseCode response_code = 0;
        std::string received_content_type;
        std::stringstream received_content_stream;

        if (!this->submit(
                &response_code,
                &received_content_type,
                nullptr,
                &received_content_stream))
        {
            This::check_response(
                this->base_url(),
                response_code,
                received_content_stream.str(),
                allow_redirect);
        }

        if (expected_content_type)
        {
            This::check_content_type(
                this->base_url(),
                received_content_type,
                *expected_content_type);
        }

        return received_content_stream;
    }

    bool HTTPForm::submit(
        ResponseCode *response_code,
        std::string *received_content_type,
        std::ostream *received_header_stream,
        std::ostream *received_content_stream) const
    {
        CURL *handle = this->handle();
        CURLcode code = CURLE_OK;

        if (code == CURLE_OK)
        {
            code = curl_easy_setopt(handle, CURLOPT_MIMEPOST, this->form_);
        }

        if (code == CURLE_OK)
        {
            if (const auto &method = this->request_method_)
            {
                code = curl_easy_setopt(
                    handle,
                    CURLOPT_CUSTOMREQUEST,
                    method->c_str());
            }
        }

        return this->perform_request(
            this->base_url(),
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

    curl_mimepart *HTTPForm::new_part(
        const std::string &name,
        const std::optional<std::string> &content_type)
    {
        curl_mimepart *part = curl_mime_addpart(this->form_);
        curl_mime_name(
            part,
            name.c_str());

        if (content_type)
        {
            curl_mime_type(part, content_type->c_str());
        }
        return part;
    }
}  // namespace cc::http
