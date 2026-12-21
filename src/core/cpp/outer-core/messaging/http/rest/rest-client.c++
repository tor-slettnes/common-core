/// -*- c++ -*-
//==============================================================================
/// @file rest-client.c++
/// @brief Implements REST request/reply pattern - client
/// @author Tor Slettnes
//==============================================================================

#include "rest-client.h++"
#include "logging/logging.h++"
#include "parsers/json/reader.h++"
#include "parsers/json/writer.h++"
#include "status/exceptions.h++"

namespace cc::http
{
    static constexpr auto SETTING_VERIFY_CERT = "verify certificate";

    RESTClient::RESTClient(
        const std::string &base_url,
        const std::string &service_name,
        const std::string &messaging_flavor,
        const std::string &content_type)
        : RESTBase(messaging_flavor, "client", service_name),
          HTTPClient(this->real_url(base_url),
                     this->setting(SETTING_VERIFY_CERT, true).as_bool()),
          content_type(content_type)
    {
    }

    //--------------------------------------------------------------------------
    // get_json()

    core::types::Value RESTClient::get_json(
        const std::string &path,
        const core::types::TaggedValueList &query,
        bool allow_redirect) const
    {
        std::string location{This::join_path_query(path, query)};
        std::stringstream content_stream{this->get(
            location,
            allow_redirect,
            this->content_type)};
        return core::json::fast_reader.read_stream(content_stream);
    }

    core::types::Value RESTClient::get_json(
        const std::string &path,
        const core::types::TaggedValueList &query,
        uint max_attempts,
        const core::dt::Duration &retry_interval,
        bool allow_redirect) const
    {
        for (uint attempt = 1; true; attempt++)
        {
            try
            {
                return this->get_json(path, query, allow_redirect);
            }
            catch (const core::exception::FailedPrecondition &e)
            {
                logf_info(
                    "HTTP request failed %d times, %d attempts remaining: %s: %s",
                    attempt,
                    max_attempts - attempt,
                    this->url(path),
                    e);

                if (attempt == max_attempts)
                {
                    throw;
                }
                else
                {
                    logf_info("Trying again in %s", retry_interval);
                    std::this_thread::sleep_for(retry_interval);
                }
            }
        }
    }

    core::types::Value RESTClient::get_json(
        const std::string &path,
        const core::types::TaggedValueList &query,
        ResponseCode *response_code,
        std::string *received_content_type) const
    {
        return this->get_json(
            This::join_path_query(path, query),
            response_code,
            received_content_type);
    }

    core::types::Value RESTClient::get_json(
        const std::string &location,
        ResponseCode *response_code,
        std::string *received_content_type) const
    {
        std::stringstream content_stream;

        if (this->get(
                location,
                response_code,
                received_content_type,
                nullptr,
                &content_stream))
        {
            return core::json::fast_reader.read_stream(content_stream);
        }
        else
        {
            return {};
        }
    }

    //--------------------------------------------------------------------------
    // put_json()

    core::types::Value RESTClient::put_json(
        const std::string &path,
        const core::types::TaggedValueList &query,
        const core::types::Value &data,
        bool allow_redirect) const
    {
        return this->put_json(
            This::join_path_query(path, query),
            data,
            allow_redirect);
    }

    core::types::Value RESTClient::put_json(
        const std::string &location,
        const core::types::Value &data,
        bool allow_redirect) const
    {
        std::stringstream jsondata;
        core::json::fast_writer.write_stream(jsondata, data);

        std::stringstream response = this->put(
            location,             // location
            this->content_type,   // content_type
            jsondata,             // upload_stream
            jsondata.tellp(),     // upload_size
            allow_redirect,       // allow_redirect
            this->content_type);  // expected_content_type

        return core::json::fast_reader.read_stream(response);
    }

    core::types::Value RESTClient::put_json(
        const std::string &path,
        const core::types::TaggedValueList &query,
        const core::types::Value &data,
        ResponseCode *response_code,
        std::string *received_content_type) const
    {
        return this->put_json(
            This::join_path_query(path, query),
            data,
            response_code,
            received_content_type);
    }

    core::types::Value RESTClient::put_json(
        const std::string &location,
        const core::types::Value &data,
        ResponseCode *response_code,
        std::string *received_content_type) const
    {
        std::stringstream jsondata;
        core::json::fast_writer.write_stream(jsondata, data);
        std::stringstream response;

        if (this->put(
                location,               // location
                this->content_type,     // content_type
                jsondata,               // upload_stream
                jsondata.tellp(),       // upload_size
                response_code,          // response_code
                received_content_type,  // received_content_type
                nullptr,                // received_header_data
                &response))             // received_content_data
        {
            return core::json::fast_reader.read_stream(response);
        }
        else
        {
            return {};
        }
    }

    //--------------------------------------------------------------------------
    // post_json()

    core::types::Value RESTClient::post_json(
        const std::string &path,
        const core::types::TaggedValueList &query,
        const core::types::Value &data,
        bool allow_redirect) const
    {
        return this->post_json(
            This::join_path_query(path, query),
            data,
            allow_redirect);
    }

    core::types::Value RESTClient::post_json(
        const std::string &location,
        const core::types::Value &data,
        bool allow_redirect) const
    {
        std::string jsondata{
            core::json::fast_writer.encoded(data)};

        std::stringstream content_stream{
            this->post(
                location,
                this->content_type,
                jsondata,
                allow_redirect,
                this->content_type)};

        return core::json::fast_reader.read_stream(content_stream);
    }

    core::types::Value RESTClient::post_json(
        const std::string &path,
        const core::types::Value &data,
        ResponseCode *response_code,
        std::string *received_content_type) const
    {
        std::stringstream request;
        core::json::fast_writer.write_stream(request, data);
        std::stringstream response;

        if (this->post(
                path,                   // locatoin
                this->content_type,     // content_type
                request,                // upload_stream
                request.tellp(),        // upload_size
                response_code,          // response_code
                received_content_type,  // received_content_type
                nullptr,                // received_header_sream
                &response))             // received_content_stream
        {
            return core::json::fast_reader.read_stream(response);
        }
        else
        {
            return {};
        }
    }

    //--------------------------------------------------------------------------
    // del_json()

    core::types::Value RESTClient::del_json(
        const std::string &path,
        const core::types::TaggedValueList &query,
        bool allow_redirect) const
    {
        std::stringstream content_stream{
            this->del(
                This::join_path_query(path, query),
                allow_redirect,
                this->content_type)};

        return core::json::fast_reader.read_stream(content_stream);
    }

    core::types::Value RESTClient::del_json(
        const std::string &path,
        const core::types::TaggedValueList &query,
        ResponseCode *response_code,
        std::string *received_content_type) const
    {
        return this->del_json(
            This::join_path_query(path, query),
            response_code,
            received_content_type);
    }

    core::types::Value RESTClient::del_json(
        const std::string &location,
        ResponseCode *response_code,
        std::string *received_content_type) const
    {
        std::stringstream response;

        if (this->del(
                location,               // location
                response_code,          // response_code
                received_content_type,  // received_content_type
                nullptr,                // received_header_stream
                &response))             // received_content_stream
        {
            return core::json::fast_reader.read_stream(response);
        }
        else
        {
            return {};
        }
    }

}  // namespace cc::http
