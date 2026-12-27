#include "file_io.hpp"

#include <bit>
#include <spdlog/spdlog.h>
#include <stb_image.h>

std::optional<PhysFS::ifstream> fileIO::OpenReadStream(const std::string& path)
{
    if (!PhysFS::exists(path))
    {
        return std::nullopt;
    }

    try
    {
        return std::optional<PhysFS::ifstream> { path };
    }
    catch (const std::exception& exception)
    {
        spdlog::error("File error: {}", exception.what());
        return std::nullopt;
    }
}

std::optional<PhysFS::ofstream> fileIO::OpenWriteStream(const std::string& path)
{
    // if (!PhysFS::exists(path))
    //{
    //     return std::nullopt;
    // }

    try
    {
        return std::optional<PhysFS::ofstream> { path };
    }
    catch (const std::exception& exception)
    {
        spdlog::error("File error: {}", exception.what());
        return std::nullopt;
    }
}

bool fileIO::Exists(const std::string& path)
{
    return PhysFS::exists(path);
}

bool fileIO::MakeDirectory(const std::string& path)
{
    return PhysFS::mkdir(path);
}

std::vector<std::string> fileIO::ListFilesInDirectory(const std::string& path)
{
    if(!PHYSFS_isDirectory(path.c_str()))
    {
        return {};
    }

    std::vector<std::string> files;

    PhysFS::enumerate(path, [](void *data, const char *origdir, const char *fname)->PHYSFS_EnumerateCallbackResult
    {
        std::vector<std::string>& files = *reinterpret_cast<std::vector<std::string>*>(data);
        files.push_back(fname);
        return PHYSFS_EnumerateCallbackResult::PHYSFS_ENUM_OK;
    },
    &files);

    return files;
}

std::vector<std::byte> fileIO::DumpStreamIntoBytes(std::istream& stream)
{
    stream.seekg(0, std::ios::end);
    bb::usize size = stream.tellg();
    std::vector<std::byte> out(size, {});
    stream.seekg(0);
    stream.read(std::bit_cast<char*>(out.data()), size);
    return out;
}

std::string fileIO::DumpStreamIntoString(std::istream& stream)
{
    stream.seekg(0, std::ios::end);
    bb::usize size = stream.tellg();
    std::string out(size, {});
    stream.seekg(0);
    stream.read(std::bit_cast<char*>(out.data()), size);
    return out;
}

struct STBIStreamContext
{
    PhysFS::ifstream* stream;
};

// Callback to read data from the stream
bb::i32 stbi_read(void* user, char* data, bb::i32 size)
{
    auto* ctx = static_cast<STBIStreamContext*>(user);
    ctx->stream->read(data, size);
    return static_cast<int>(ctx->stream->gcount());
}

// Callback to skip bytes in the stream
void stbi_skip(void* user, bb::i32 n)
{
    auto* ctx = static_cast<STBIStreamContext*>(user);
    ctx->stream->clear(); // clear fail bits
    ctx->stream->seekg(n, std::ios::cur);
}

// Callback to check if end of stream is reached
int stbi_eof(void* user)
{
    auto* ctx = static_cast<STBIStreamContext*>(user);
    return ctx->stream->eof() ? 1 : 0;
}

// Load float image from ifstream
float* fileIO::LoadFloatImageFromIfstream(PhysFS::ifstream& file, bb::i32* x, bb::i32* y, bb::i32* channels_in_file, bb::i32 desired_channels)
{
    STBIStreamContext ctx { &file };

    stbi_io_callbacks callbacks {
        stbi_read,
        stbi_skip,
        stbi_eof
    };

    return stbi_loadf_from_callbacks(&callbacks, &ctx, x, y, channels_in_file, desired_channels);
}

std::byte* fileIO::LoadImageFromIfstream(PhysFS::ifstream& file, bb::i32* x, bb::i32* y, bb::i32* channels_in_file, bb::i32 desired_channels)
{
    STBIStreamContext ctx { &file };

    stbi_io_callbacks callbacks {
        stbi_read,
        stbi_skip,
        stbi_eof
    };

    return std::bit_cast<std::byte*>(stbi_load_from_callbacks(&callbacks, &ctx, x, y, channels_in_file, desired_channels));
}
void fileIO::Init(bool useStandard, const std::string& gameScriptsDir)
{
    if (!PhysFS::init(""))
    {
        spdlog::error("Failed initializing PhysFS!\n{}", PHYSFS_getErrorByCode(PHYSFS_getLastErrorCode()));
        return;
    }

    PhysFS::setWriteDir("./");

    if (!useStandard)
    {
        if (!PhysFS::mount("data.bin", "", true))
        {
            spdlog::error("Failed mounting PhysFS!\n{}", PHYSFS_getErrorByCode(PHYSFS_getLastErrorCode()));
        }
    }
    else
    {
        if (!PhysFS::mount("./", "/", true))
        {
            spdlog::error("Failed mounting PhysFS!\n{}", PHYSFS_getErrorByCode(PHYSFS_getLastErrorCode()));
        }

        if (!gameScriptsDir.empty())
        {
            if (!PhysFS::mount(gameScriptsDir, "game", true))
            {
                spdlog::error("Failed mounting game scripts at {}!\n{}", gameScriptsDir, PHYSFS_getErrorByCode(PHYSFS_getLastErrorCode()));
            }
        }
    }
}
void fileIO::Deinit()
{
    PHYSFS_deinit();
}
