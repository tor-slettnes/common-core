// -*- c++ -*-
//==============================================================================
/// @file vfs-context.h++
/// @brief VFS service - abstract file context
/// @author Tor Slettnes
//==============================================================================

#pragma once
#include "vfs-types.h++"
#include "types/valuemap.h++"
#include "types/value.h++"

#include <unordered_map>

namespace cc::platform::vfs
{
    //==========================================================================
    /// @class Context
    /// @brief VFS location context.

    class Context : public core::types::Listable
    {
    public:
        using ptr = std::shared_ptr<Context>;

    public:
        Context(const ContextName &name = {},
                const fs::path &root = {},
                bool writable = false,
                bool removable = false,
                const std::string title = {});

        virtual bool operator==(const Context &other) const;
        virtual bool operator!=(const Context &other) const;

        virtual void add_ref() = 0;
        virtual void del_ref() = 0;

        virtual fs::path localPath(const fs::path &relpath = {}) const;
        virtual Path virtualPath(const fs::path &relpath = {}) const;

    protected:
        virtual void to_tvlist(core::types::TaggedValueList *tvlist) const override;

    private:
        void check_jail(const fs::path &relpath) const;

    public:
        ContextName name;
        fs::path root;
        bool writable;
        bool removable;
        std::string title;
    };

    using ContextMap = core::types::ValueMap<ContextName, std::shared_ptr<Context>>;

    using ContextList = std::vector<Context::ptr>;

}  // namespace cc::platform::vfs
