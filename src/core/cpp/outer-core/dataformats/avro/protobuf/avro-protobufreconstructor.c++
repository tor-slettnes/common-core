/// -*- c++ -*-
//==============================================================================
/// @file avro-protobufreconstructor.c++
/// @brief Populate ProtoBuf message from Avro value
/// @author Tor Slettnes
//==============================================================================

#include "avro-protobufreconstructor.h++"
#include "avro-protobufschema.h++"
#include "schema-wrapper.h++"
#include "protobuf-message-encoder.h++"
#include "logging/logging.h++"

namespace cc::avro
{
    void ProtoBufReconstructor::to_stream(std::ostream &stream) const
    {
        stream << "ProtoBufReconstructor("
               << std::quoted(this->profile_name)
               << ")";
    }


    bool ProtoBufReconstructor::reconstruct(
        const core::types::ByteVector &payload,
        google::protobuf::Message *msg,
        google::protobuf::Message *metadata)
    {
        cc::sr::SchemaID schema_id;
        core::types::ByteVector unwrapped_payload;
        if (sr::unwrap(payload, &schema_id, &unwrapped_payload))
        {
            return this->reconstruct_tagged(
                schema_id,
                unwrapped_payload,
                msg,
                metadata);
        }
        else
        {
            logf_debug(
                "%s: building %s using generated schema, as no schema id is provided",
                *this,
                msg->GetDescriptor()->full_name(),
                schema_id);

            return this->reconstruct_untagged(
                payload,
                msg,
                metadata);
        }
    }

    bool ProtoBufReconstructor::reconstruct_tagged(
        cc::sr::SchemaID schema_id,
        const core::types::ByteVector &serialized,
        google::protobuf::Message *msg,
        google::protobuf::Message *metadata)
    {
        if (auto schema = this->get_schema_by_id(schema_id))
        {
            logf_debug(
                "%s: building %s using known schema id %d",
                *this,
                msg->GetDescriptor()->full_name(),
                schema_id);

            return this->reconstruct_with_schema(
                *schema,
                serialized,
                msg,
                metadata);
        }
        else
        {
            logf_debug(
                "%s: building %s using generated schema, as provided schema id %d is unknown",
                *this,
                msg->GetDescriptor()->full_name(),
                schema_id);

            return this->reconstruct_untagged(
                serialized,
                msg,
                metadata);
        }
    }

    bool ProtoBufReconstructor::reconstruct_untagged(
        const core::types::ByteVector &payload,
        google::protobuf::Message *msg,
        google::protobuf::Message *metadata)
    {
        const SchemaWrapper &schema = ProtoBufSchema::from_proto(
            msg->GetDescriptor(),
            metadata ? metadata->GetDescriptor() : nullptr);

        return this->reconstruct_with_schema(
            schema,
            payload,
            msg,
            metadata);
    }

    bool ProtoBufReconstructor::reconstruct_with_schema(
        const SchemaWrapper &schema,
        const core::types::ByteVector &payload,
        google::protobuf::Message *msg,
        google::protobuf::Message *metadata)
    {
        CompoundValue wrapper(schema.as_avro_schema(), false);
        wrapper.set_from_serialized(payload);

        bool success = true;
        if (metadata)
        {
            success &= this->reconstruct_from_avro_value(
                wrapper.get_field_by_index(0, METADATA_FIELD),
                metadata);
        }

        if (success && msg)
        {
            success &= this->reconstruct_from_avro_value(
                wrapper,
                msg);
        }

        return success;
    }

    bool ProtoBufReconstructor::reconstruct_from_avro_value(
        const CompoundValue &avro_value,
        google::protobuf::Message *msg)
    {
        return cc::protobuf::encode_to_message(
            avro_value.as_value(),
            msg);
    }
}  // namespace cc::avro
