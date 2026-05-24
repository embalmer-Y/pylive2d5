#include "runtime.hpp"

#include "cubism_allocator.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include <stdexcept>

namespace live2d::python
{

namespace
{

std::vector<std::filesystem::path> BuildShaderSearchRoots()
{
    std::vector<std::filesystem::path> roots;
    std::filesystem::path current = std::filesystem::current_path();

    for (int depth = 0; depth < 6 && !current.empty(); ++depth)
    {
        roots.push_back(current / "vendor" / "Framework" / "src" / "Rendering" / "OpenGL" / "Shaders" / "Standard");
        roots.push_back(current / "vendor" / "Framework" / "src" / "Rendering" / "OpenGL" / "Shaders" / "StandardES");
        roots.push_back(current / "Framework" / "src" / "Rendering" / "OpenGL" / "Shaders" / "Standard");
        roots.push_back(current / "Framework" / "src" / "Rendering" / "OpenGL" / "Shaders" / "StandardES");
        current = current.parent_path();
    }

    return roots;
}

std::filesystem::path NormalizeShaderRelativePath(const char* raw_path)
{
    std::filesystem::path requested = std::filesystem::u8path(raw_path == nullptr ? "" : raw_path);
    std::string generic = requested.generic_string();

    const std::string prefix = "FrameworkShaders/";
    if (generic.rfind(prefix, 0) == 0)
    {
        generic = generic.substr(prefix.size());
        requested = std::filesystem::u8path(generic);
    }

    return requested;
}

bool ReadFileToBytes(const std::filesystem::path& path, std::vector<char>& output)
{
    std::ifstream stream(path, std::ios::binary | std::ios::ate);
    if (!stream)
    {
        return false;
    }

    const std::streamsize size = stream.tellg();
    if (size < 0)
    {
        return false;
    }

    output.resize(static_cast<std::size_t>(size));
    stream.seekg(0, std::ios::beg);

    return size == 0 || stream.read(output.data(), size).good();
}

} // namespace

std::mutex CubismRuntime::s_mutex;
std::unique_ptr<CubismAllocator> CubismRuntime::s_allocator;
Csm::CubismFramework::Option CubismRuntime::s_option{};
int CubismRuntime::s_reference_count = 0;

CubismRuntime::CubismRuntime(LogLevel log_level)
    : _active(false)
{
    std::lock_guard<std::mutex> lock(s_mutex);

    if (s_reference_count == 0)
    {
        s_allocator = std::make_unique<CubismAllocator>();

        s_option = {};
        s_option.LogFunction = &CubismRuntime::LogMessage;
        s_option.LoggingLevel = ToCubismLogLevel(log_level);
        s_option.LoadFileFunction = &CubismRuntime::LoadFileBytes;
        s_option.ReleaseBytesFunction = &CubismRuntime::ReleaseFileBytes;

        if (!Csm::CubismFramework::StartUp(s_allocator.get(), &s_option))
        {
            s_allocator.reset();
            throw std::runtime_error("CubismFramework::StartUp failed.");
        }

        Csm::CubismFramework::Initialize();
    }

    ++s_reference_count;
    _active = true;
}

CubismRuntime::~CubismRuntime()
{
    shutdown();
}

bool CubismRuntime::is_started() const
{
    return Csm::CubismFramework::IsStarted();
}

bool CubismRuntime::is_initialized() const
{
    return Csm::CubismFramework::IsInitialized();
}

bool CubismRuntime::is_active() const
{
    return _active;
}

bool CubismRuntime::has_file_loader() const
{
    return Csm::CubismFramework::GetLoadFileFunction() != nullptr &&
           Csm::CubismFramework::GetReleaseBytesFunction() != nullptr;
}

std::string CubismRuntime::backend() const
{
    return "OpenGL";
}

void CubismRuntime::shutdown()
{
    std::lock_guard<std::mutex> lock(s_mutex);

    if (!_active)
    {
        return;
    }

    --s_reference_count;
    _active = false;

    if (s_reference_count == 0)
    {
        if (Csm::CubismFramework::IsInitialized())
        {
            Csm::CubismFramework::Dispose();
        }

        if (Csm::CubismFramework::IsStarted())
        {
            Csm::CubismFramework::CleanUp();
        }

        s_allocator.reset();
    }
}

Csm::CubismFramework::Option::LogLevel CubismRuntime::ToCubismLogLevel(LogLevel log_level)
{
    switch (log_level)
    {
    case LogLevel::Verbose:
        return Csm::CubismFramework::Option::LogLevel_Verbose;
    case LogLevel::Debug:
        return Csm::CubismFramework::Option::LogLevel_Debug;
    case LogLevel::Info:
        return Csm::CubismFramework::Option::LogLevel_Info;
    case LogLevel::Warning:
        return Csm::CubismFramework::Option::LogLevel_Warning;
    case LogLevel::Error:
        return Csm::CubismFramework::Option::LogLevel_Error;
    case LogLevel::Off:
        return Csm::CubismFramework::Option::LogLevel_Off;
    }

    return Csm::CubismFramework::Option::LogLevel_Warning;
}

void CubismRuntime::LogMessage(const char* message)
{
    if (message == nullptr)
    {
        return;
    }

    std::fputs(message, stderr);
    std::fputc('\n', stderr);
}

Csm::csmByte* CubismRuntime::LoadFileBytes(const std::string file_path, Csm::csmSizeInt* out_size)
{
    if (file_path.empty() || out_size == nullptr)
    {
        return nullptr;
    }

    *out_size = 0;

    const std::filesystem::path requested = NormalizeShaderRelativePath(file_path.c_str());

    std::vector<std::filesystem::path> candidates;
    if (!requested.empty())
    {
        if (requested.is_absolute())
        {
            candidates.push_back(requested);
        }
        else
        {
            candidates.push_back(std::filesystem::current_path() / requested);

            const auto shader_roots = BuildShaderSearchRoots();
            for (const auto& root : shader_roots)
            {
                candidates.push_back(root / requested);
                candidates.push_back(root / requested.filename());
            }
        }
    }

    std::vector<char> bytes;
    for (const auto& path : candidates)
    {
        if (ReadFileToBytes(path, bytes))
        {
            if (bytes.empty())
            {
                *out_size = 0;
                return nullptr;
            }

            void* allocated = std::malloc(bytes.size());
            if (allocated == nullptr)
            {
                return nullptr;
            }

            std::memcpy(allocated, bytes.data(), bytes.size());
            *out_size = static_cast<Csm::csmSizeInt>(bytes.size());
            return static_cast<Csm::csmByte*>(allocated);
        }
    }

    return nullptr;
}

void CubismRuntime::ReleaseFileBytes(Csm::csmByte* bytes)
{
    std::free(bytes);
}

} // namespace live2d::python
