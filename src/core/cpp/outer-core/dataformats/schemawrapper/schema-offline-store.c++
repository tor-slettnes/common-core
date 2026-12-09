/// -*- c++ -*-
//==============================================================================
/// @file schema-offline-store.c++
/// @brief Map of Schema ID to definitions
/// @author Tor Slettnes
//==============================================================================

#include "schema-offline-store.h++"
#include "parsers/json/reader.h++"
#include "status/exceptions.h++"
#include "string/expand.h++"
#include "platform/path.h++"
#include "logging/logging.h++"

namespace cc::sr
{
    SchemaOfflineStore::SchemaOfflineStore(
        const std::string &profile_name,
        const std::string &schemas_file_template)
        : profile_name(profile_name),
          schemas_file_template(schemas_file_template)
    {
    }

    void SchemaOfflineStore::load_defaults()
    {
        std::string schemas_file_name = core::str::expand(
            this->schemas_file_template,
            {
                {"profile_name", this->profile_name},
            });

        for (const fs::path &directory : core::platform::path->settings_paths())
        {
            fs::path schemas_file = directory / schemas_file_name;
            if (std::filesystem::exists(schemas_file))
            {
                try
                {
                    this->load_from_file(schemas_file);
                }
                catch (...)
                {
                    logf_error("Failed to load schemas from %s: %s",
                               schemas_file,
                               std::current_exception());
                }
            }
            else
            {
                logf_trace("Skipping non-existting schemas file %s",
                           schemas_file);
            }
        }
    }

    void SchemaOfflineStore::load_from_file(
        const fs::path &path)
    {
        if (const core::types::Value &contents = cc::core::json::reader.read_file(path))
        {
            for (const auto &schema_data : contents.get_valuelist())
            {
                this->add_schema(this->construct_record(schema_data));
            }
        }
    }

    std::shared_ptr<SchemaRecord> SchemaOfflineStore::fetch_by_id(
        SchemaID id) const
    {
        return this->schema_map.get(id);
    }

    std::shared_ptr<SchemaRecord> SchemaOfflineStore::fetch_by_subject(
        const SchemaSubject &subject) const
    {
        for (const auto &[schema_id, record] : this->schema_map)
        {
            if (record->subject == subject)
            {
                return record;
            }
        }
        return {};
    }

    std::shared_ptr<SchemaRecord> SchemaOfflineStore::construct_record(
        const core::types::Value &data) const
    {
        core::types::Value schema = this->extract_schema(data);

        return SchemaRecord::create_shared(
            data.get("id").numeric_cast<SchemaID>(),  // id
            data.get("subject").as_string(),          // subject
            this->extract_name(schema),               // name
            schema);                                  // definition
    }

    void SchemaOfflineStore::add_schema(
        std::shared_ptr<SchemaRecord> record)
    {
        auto [it, inserted] = this->schema_map.try_emplace(record->id, record);
        if (inserted)
        {
            logf_debug(
                "SchemaOfflineStore(%r): loaded schema: id=%d, name=%r, subject=%r",
                this->profile_name,
                record->id,
                record->name,
                record->subject);
        }
        else
        {
            logf_debug(
                "SchemaOfflineStore(%r): skipping duplicate: id=%d, name=%r, subject=%r",
                this->profile_name,
                record->id,
                record->name,
                record->subject);
        }
    }

}  // namespace cc::sr
