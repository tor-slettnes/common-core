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
        bool verify_cert)
        : Super(base_url, verify_cert),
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

    bool HTTPForm::submit(
        const std::string &location,
        std::string *received_content_type,
        const ReceiveFunction &header_receiver,
        const ReceiveFunction &content_receiver,
        bool fail_on_error,
        ResponseCode *response_code) const
    {
        std::string url = this->url(location);
        CURL *handle = this->handle();
        CURLcode code = CURLE_OK;

        if (code == CURLE_OK)
        {
            code = curl_easy_setopt(handle, CURLOPT_MIMEPOST, this->form_);
        }

        return This::perform_request(
            url,
            handle,
            code,
            received_content_type,
            header_receiver,
            content_receiver,
            fail_on_error,
            this->get_verify_cert(),
            response_code);
    }

    bool HTTPForm::submit(
        const std::string &location,
        std::string *received_content_type,
        std::ostream *header_stream,
        std::ostream *content_stream,
        bool fail_on_error,
        ResponseCode *response_code) const
    {
        return this->submit(
            location,
            received_content_type,
            This::stream_receiver(header_stream),
            This::stream_receiver(content_stream),
            fail_on_error,
            response_code);
    }

    std::stringstream HTTPForm::submit(
        const std::string &location,
        const std::optional<std::string> &expected_content_type,
        bool fail_on_error,
        ResponseCode *response_code) const
    {
        std::string received_content_type;
        std::stringstream content_stream;

        this->submit(
            location,
            &received_content_type,
            nullptr,
            &content_stream,
            fail_on_error,
            response_code);

        if (expected_content_type)
        {
            this->check_content_type(location,
                                     received_content_type,
                                     expected_content_type.value());
        }
        return content_stream;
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
