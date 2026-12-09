/// -*- c++ -*-
//==============================================================================
/// @file avro-schemastore.c++
/// @brief Map of schema IDs to avro Schmeas
/// @author Tor Slettnes
//==============================================================================

#include "avro-schemastore.h++"

namespace cc::avro
{
    void AvroSchemaStore::add_schema(
        std::shared_ptr<cc::sr::SchemaRecord> record)
    {
        Super::add_schema(record);
        this->schema_wrapper_map.insert_or_assign(
            record->id,
            std::make_shared<SchemaWrapper>(record->definition));
    }

    std::shared_ptr<SchemaWrapper> AvroSchemaStore::get_schema_by_id(
        cc::sr::SchemaID schema_id) const
    {
        return this->schema_wrapper_map.get(schema_id);
    }

}  // namespace cc::avro
