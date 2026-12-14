/// -*- c++ -*-
//==============================================================================
/// @file protobuf-message.c++
/// @brief Encode/decode routines for ProtoBuf types provided by Google
/// @author Tor Slettnes
//==============================================================================

#include "protobuf-message.h++"
#include "string/misc.h++"

#include <google/protobuf/text_format.h>
#include <google/protobuf/util/message_differencer.h>

#include <iostream>

using google::protobuf::util::MessageDifferencer;

namespace cc::protobuf
{
    const google::protobuf::Empty empty;

    //==========================================================================
    // Message (de)serialization

    class CustomFieldValuePrinter
        : public google::protobuf::TextFormat::FastFieldValuePrinter
    {
    protected:
        void PrintBytes(
            const std::string &val,
            google::protobuf::TextFormat::BaseTextGenerator *generator) const override
        {
            generator->PrintString(
                ByteVector::from_string(val).to_string());
        }

        // void PrintFieldName(
        //     const google::protobuf::Message &message,
        //     int field_index,
        //     int field_count,
        //     const google::protobuf::Reflection *reflection,
        //     const google::protobuf::FieldDescriptor *field,
        //     google::protobuf::TextFormat::BaseTextGenerator *generator) const override
        // {
        //     if (field->index() > 0)
        //     {
        //         generator->Print(", ", 2);
        //     }
        //     generator->PrintString(field->name());
        // }

        void PrintMessageStart(
            const google::protobuf::Message &message,
            int field_index,
            int field_count,
            bool single_line_mode,
            google::protobuf::TextFormat::BaseTextGenerator *generator) const override
        {
            if (field_index > 0)
            {
                generator->Print(", ", 2);
            }
            generator->Print("{", 1);
        }

        void PrintMessageEnd(
            const google::protobuf::Message &message,
            int field_index,
            int field_count,
            bool single_line_mode,
            google::protobuf::TextFormat::BaseTextGenerator *generator) const override
        {
            generator->Print("}", 1);
            if (field_index + 1 < field_count)
            {
                if (single_line_mode)
                {
                    generator->Print(" ", 1);
                }
                else
                {
                    generator->Print("\r\n", 2);
                }
            }
        }
    };

    /// Convert a ProtoBuf message to a printable string.
    std::string to_string(const google::protobuf::Message &msg,
                          bool single_line)
    {
        static std::shared_ptr<google::protobuf::TextFormat::Printer> printer;
        if (!printer)
        {
            printer = std::make_shared<google::protobuf::TextFormat::Printer>();
            printer->SetSingleLineMode(single_line);
            printer->SetUseShortRepeatedPrimitives(true);
            printer->SetUseUtf8StringEscaping(true);
            printer->SetDefaultFieldValuePrinter(new CustomFieldValuePrinter());
        }

        std::string repr;
        printer->PrintToString(msg, &repr);
        return repr;
    }

    /// Convert a protobuf message to a serialized byte array
    void to_bytes(const google::protobuf::Message &msg,
                  core::types::ByteVector *bytes)
    {
        std::size_t size = msg.ByteSizeLong();
        bytes->resize(size);
        msg.SerializeWithCachedSizesToArray(bytes->data());
    }

    /// Convert a protobuf message to a serialized byte array
    core::types::ByteVector to_bytes(const google::protobuf::Message &msg)
    {
        ByteVector bytes;
        to_bytes(msg, &bytes);
        return bytes;
    }
}  // namespace cc::protobuf

/// Additional convenience operators for ProtoBuf messages
namespace google::protobuf
{
    bool operator==(const Message &left, const Message &right)
    {
        return MessageDifferencer::Equivalent(left, right);
    }

    bool operator!=(const Message &left, const Message &right)
    {
        return !MessageDifferencer::Equivalent(left, right);
    }

    std::ostream &operator<<(std::ostream &stream, const Message &msg)
    {
        // return stream << cc::protobuf::to_string(msg);
        return stream << cc::protobuf::to_value(msg);
    }

}  // namespace google::protobuf
