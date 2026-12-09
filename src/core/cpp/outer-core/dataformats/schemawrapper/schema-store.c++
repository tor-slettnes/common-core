/// -*- c++ -*-
//==============================================================================
/// @file schema-store.c++
/// @brief Schema lookup
/// @author Tor Slettnes
//==============================================================================

#include "schema-store.h++"
#include "parsers/json/reader.h++"

namespace cc::sr
{
    //--------------------------------------------------------------------------
    // SchemaRecord

    SchemaRecord::SchemaRecord(
        SchemaID id,
        SchemaSubject subject,
        SchemaName name,
        const core::types::Value &definition)
        : id(id),
          subject(subject),
          name(name),
          definition(definition)
    {
    }

    //--------------------------------------------------------------------------
    // SchemaStore

    std::string SchemaStore::extract_name(
        const core::types::Value &schema) const
    {
        std::vector<std::string> parts = {
            schema.get("namespace").to_string(),
            schema.get("name").to_string(),
        };
        return core::str::join(parts, ".");
    }

    core::types::Value SchemaStore::extract_schema(
        const core::types::Value &response) const
    {
        core::types::Value schema = response.get("schema");
        if (schema.is_string())
        {
            return core::json::reader.decoded(schema.as_string());
        }
        else
        {
            return schema;
        }
    }

}  // namespace cc::sr
