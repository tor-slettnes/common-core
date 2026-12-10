/// -*- c++ -*-
//==============================================================================
/// @file bytevector.h++
/// @brief Packed binary data
/// @author Tor Slettnes
//==============================================================================

#pragma once
#include "streamable.h++"
#include "create-shared.h++"

#include <cstdint>
#include <ostream>
#include <optional>
#include <vector>
#include <unordered_set>
#include <iomanip>

using uint = unsigned int;

namespace cc::core::types
{
    using Byte = std::uint8_t;

    //==========================================================================
    /// @class ByteVector
    /// @brief Container for packed binary data

    using Bytes = std::vector<Byte>;
    class ByteVector : public Bytes,
                       public Streamable,
                       public enable_create_shared<ByteVector>
    {
        using This = ByteVector;

    public:
        // Inherit available constructors from base
        using Bytes::Bytes;

        ByteVector(const Bytes &b);
        ByteVector(const std::string &s);
        ByteVector(const std::string_view &s);

        void to_stream(std::ostream &stream) const override;

        /// @return
        ///     Print summary of this instance
        void print_summary(std::ostream &stream) const;

        /// @return
        ///     Printable summary of this instance
        std::string summary() const noexcept;

        /// @return
        ///     string_view of data in this array
        std::string_view stringview() const noexcept;

        /// @brief
        ///     Return a string representation of the data in this array
        /// @return
        ///     A byte string
        std::string as_string() const noexcept;

        /// @brief
        ///     Create a new ByteVector instance from a pointer/length pair
        /// @param[in] ptr
        ///     Pointer to buffer
        /// @param[in] size
        ///     size of buffer
        /// @return
        ///     New ByteVector instance
        static ByteVector from_pointer(
            const void *ptr,
            std::size_t size) noexcept;

        /// @brief
        ///     Create a new ByteVector instance from a string
        /// @param[in] s
        ///     String containing bytes to load
        /// @return
        ///     New ByteVector instance
        static ByteVector from_string(
            const std::string &s) noexcept;

        static std::shared_ptr<ByteVector> shared_from_string(
            const std::string &s) noexcept;

        /// @brief
        ///     Unpack a specific data type stored at the byte array
        /// @return
        ///     Unpacked value
        /// @exception std::out_of_range
        ///     The number of bytes in the array is smaller than the size of the
        ///     requested value type
        template <class T>
        inline T unpack() const
        {
            if (this->size() < sizeof(T))
            {
                throw std::out_of_range("Not enough bytes to unpack");
            }
            return *(T *)this->data();
        }

        template <class T>
        static inline ByteVector pack(const T &value)
        {
            auto *ptr = reinterpret_cast<const std::uint8_t *>(&value);
            return ByteVector(ptr, ptr + sizeof(T));
        }

        /// @brief
        ///     Encode the data in this ByteVector instance using Base64
        /// @return
        ///     Base64-encoded string representation of the data in this array
        std::string to_base64() const;

        /// @brief
        ///     Create a new ByteVector instance from a Base64-encoded string.
        /// @param[in] string
        ///     A Base64-encoded string
        /// @return
        ///     A new ByteVector instance
        /// @exception exception::InvalidArgument
        ///     Invalid Base64 data encountered
        static ByteVector from_base64(
            const std::string_view &string,
            bool ignore_whitespace = true);

        /// @brief
        ///     Try to create a new ByteVector instance from a Base64-encoded string.
        /// @param[in] string
        ///     A Base64-encoded string
        /// @return
        ///     A new ByteVector instance if successful, emtpy otherwise.

        static std::optional<ByteVector> try_from_base64(const std::string_view &string);

        /// @brief
        ///     Encode data in this ByteVector instance as a hexacecimal string.
        /// @param[in] uppercase
        ///     use uppercase digits 'A'..'F'.
        /// @param[in] groupsize
        ///     Group digits using a locale-specific separator
        /// @param[in] maxsize
        ///     Optional limit to number of bytes encoded.
        /// @return
        ///     Byte array represented as a hexadecimal string
        std::string to_hex(bool uppercase = false,
                           std::size_t groupsize = 0,
                           std::size_t maxsize = 0) const;

        /// @brief
        ///     Create a new ByteVector instance from a hexadecimal string.
        /// @param[in] string
        ///     A string comprised of pairs of hexadecimal digits
        /// @param[in] allowed_fillers
        ///     A set of characters that will be ignored/skipped rather than raising an error
        /// @return
        ///     A new ByteVector instance
        /// @exception exception::InvalidArgument
        ///     Invalid hexadecimal digits encountered
        static ByteVector from_hex(
            const std::string &string,
            const std::unordered_set<char> &allowed_fillers = {});

    private:
        static void init_hex_values();
        static void init_b64_values();

    private:
        static std::vector<std::uint8_t> hex_values;
        static const std::vector<std::string> hex_digits;

        static std::vector<int> b64_values;
        static const std::string b64_symbols;
    };
}  // namespace cc::core::types

// Make ByteVector hashable (for unordered_map, unordered_set, etc)
namespace std
{
    template <>
    struct hash<cc::core::types::ByteVector>
    {
        inline std::size_t operator()(const cc::core::types::ByteVector &b) const
        {
            return std::hash<std::string_view>()(b.stringview());
        }
    };
}  // namespace std

// Aliases for backwards compatiblity
using Byte = cc::core::types::Byte;
using ByteVector = cc::core::types::ByteVector;
