/// -*- c++ -*-
//==============================================================================
/// @file schema-registry-client.c++
/// @brief Client for Confluent Schema Registry
/// @author Tor Slettnes
//==============================================================================

#include "schema-registry-client.h++"
#include "string/expand.h++"
#include "string/misc.h++"
#include "parsers/json/reader.h++"
#include "parsers/json/writer.h++"

namespace cc::sr
{
    SchemaRegistryClient::SchemaRegistryClient(
        const std::string &registry_url,
        const std::string &registry_name,
        const std::string &messaging_flavor)
        : Super(registry_url,
                registry_name,
                "SchemaRegistry",
                "application/vnd.schemaregistry.v1+json")
    {
    }

    std::string SchemaRegistryClient::registry_url() const
    {
        return this->real_url({});
    }

    void SchemaRegistryClient::set_registry_url(const std::string &url)
    {
        (*this->settings())[this->channel_name()]["url"] = url;
        this->settings()->save();
    }

    std::shared_ptr<SchemaRecord> SchemaRegistryClient::fetch_by_id(
        SchemaID id) const
    {
        std::string rel_path = core::str::expand(
            this->setting("fetch_by_id").as_string(),
            {
                {"id", core::str::convert_from(id)},
            });

        core::types::Value response = this->get_json(rel_path);
        core::types::Value schema = this->extract_schema(response);

        return SchemaRecord::create_shared(
            id,                          // id
            "",                          // subject
            this->extract_name(schema),  // name
            schema);                     // definition
    }

    std::shared_ptr<SchemaRecord> SchemaRegistryClient::fetch_by_subject(
        const SchemaSubject &subject) const
    {
        std::string rel_path = core::str::expand(
            this->setting("fetch_by_subject").as_string(),
            {
                {"subject", subject},
            });

        core::types::Value response = this->get_json(rel_path);
        core::types::Value schema = this->extract_schema(response);

        return SchemaRecord::create_shared(
            response.get("id").as_uint32(),       // id
            response.get("subject").to_string(),  // subject
            this->extract_name(schema),           // name
            schema);                              // definition
    }

    std::shared_ptr<SchemaRecord> SchemaRegistryClient::register_schema(
        const SchemaSubject &subject,
        const core::types::Value &schema)
    {
        return this->register_schema(subject, core::json::writer.encoded(schema));
    }

    std::shared_ptr<SchemaRecord> SchemaRegistryClient::register_schema(
        const SchemaSubject &subject,
        const SchemaText &schema_text)
    {
        std::string rel_path = core::str::expand(
            this->setting("register").as_string(),
            {
                {"subject", subject},
            });

        core::types::KeyValueMap request = {
            {"schema", schema_text},
        };

        core::types::Value response = this->post_json(rel_path, request);
        core::types::Value schema = this->extract_schema(response);

        return SchemaRecord::create_shared(
            response.get("id").as_uint32(),  // id
            subject,                         // subject
            this->extract_name(schema),      // name
            schema);                         // definition
    }

}  // namespace cc::sr
