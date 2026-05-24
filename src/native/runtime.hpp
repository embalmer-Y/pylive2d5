#pragma once

#include <CubismFramework.hpp>

#include <memory>
#include <mutex>
#include <string>

namespace live2d::python
{

enum class LogLevel
{
    Verbose = 0,
    Debug = 1,
    Info = 2,
    Warning = 3,
    Error = 4,
    Off = 5,
};

class CubismRuntime
{
public:
    explicit CubismRuntime(LogLevel log_level = LogLevel::Warning);
    ~CubismRuntime();

    CubismRuntime(const CubismRuntime&) = delete;
    CubismRuntime& operator=(const CubismRuntime&) = delete;
    CubismRuntime(CubismRuntime&&) = delete;
    CubismRuntime& operator=(CubismRuntime&&) = delete;

    bool is_started() const;
    bool is_initialized() const;
    bool is_active() const;
    bool has_file_loader() const;
    std::string backend() const;
    void shutdown();

private:
    static Csm::CubismFramework::Option::LogLevel ToCubismLogLevel(LogLevel log_level);
    static void LogMessage(const char* message);
    static Csm::csmByte* LoadFileBytes(const std::string file_path, Csm::csmSizeInt* out_size);
    static void ReleaseFileBytes(Csm::csmByte* bytes);

    static std::mutex s_mutex;
    static std::unique_ptr<class CubismAllocator> s_allocator;
    static Csm::CubismFramework::Option s_option;
    static int s_reference_count;

    bool _active;
};

} // namespace live2d::python
