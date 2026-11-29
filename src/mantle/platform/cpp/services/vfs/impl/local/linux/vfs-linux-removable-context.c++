// -*- c++ -*-
//==============================================================================
/// @file vfs-linux-removable-context.c++
/// @brief VFS service - Removable context
/// @author Tor Slettnes
//==============================================================================

#include "vfs-linux-removable-context.h++"
#include "platform/process.h++"

namespace cc::platform::vfs::local
{
    RemovableContext::RemovableContext(
        const std::string &name,
        const fs::path &root,
        bool writable,
        const std::string &preexec,
        const std::string &postexec,
        const std::string &title,
        const std::string &devnode,
        const std::string &fstype)
        : Super(name, root, writable, preexec, postexec, title, true),
          devnode(devnode),
          fstype(fstype)
    {
        logf_debug("Added removable context %s", *this);
    }

    bool RemovableContext::operator==(const RemovableContext &other) const
    {
        return LocalContext::operator==(other) &&
               (this->devnode == other.devnode) &&
               (this->fstype == other.fstype);
    }

    void RemovableContext::on_open()
    {
        core::platform::ArgVector mountpoint = {
            "/bin/mountpoint",
            "-q",
            this->root,
        };

        if (!core::platform::process->invoke_capture(mountpoint).status->success())
        {
            core::platform::ArgVector mount = {
                "/bin/mount",
                "-t",
                this->fstype,
                this->devnode,
                this->root,
            };

            logf_debug("Spawning: %s", mount);
            core::platform::process->invoke_check(mount);
        }
        Super::on_open();
    }

    void RemovableContext::on_close()
    {
        Super::on_close();
        core::platform::ArgVector argv = {
            "/bin/umount",
            this->devnode,
        };

        logf_debug("Spawning: %s", argv);
        core::platform::process->invoke_check(argv);
    }
}  // namespace cc::platform::vfs::local
