#include "image.h"
#include "pcx.h"
#include <fstream>

struct
{
    void *ptr;
    std::size_t size;
} static g_mapped;

void *stbi_malloc(std::size_t size)
{
    if (!g_mapped.ptr || ((size != g_mapped.size) && (size != g_mapped.size + 1)))
        return std::malloc(size);
    // Load image data into mapped source transfer buffer
    return g_mapped.ptr;
}

void *stbi_realloc(void *ptr, std::size_t oldSize, std::size_t size)
{
    MAGMA_ASSERT(ptr != g_mapped.ptr);
    return realloc(ptr, size);
}

void stbi_free(void *ptr)
{
    if (ptr != g_mapped.ptr)
        std::free(ptr);
}

#define STBI_MALLOC stbi_malloc
#define STBI_REALLOC_SIZED stbi_realloc
#define STBI_FREE stbi_free
#define STB_IMAGE_IMPLEMENTATION
#include "../third-party/stb/stb_image.h"

std::unique_ptr<magma::ImageView> loadImage(const std::string& fileName, magma::lent_ptr<magma::CommandBuffer> cmdBuffer,
    std::shared_ptr<magma::Allocator> allocator)
{   // Get image info
    int width = 0, height = 0, channels = 0;
    stbi_info(fileName.c_str(), &width, &height, &channels);
    // Allocate source transfer buffer
    const std::size_t imageSize = std::size_t(width) * height * sizeof(uint32_t);
    auto texels = std::make_unique<magma::SrcTransferBuffer>(cmdBuffer->getDevice(), imageSize + 1, allocator);
    magma::map<uint8_t>(texels, [&](uint8_t *buffer)
    {   // Read image data into mapped memory
        g_mapped = {buffer, imageSize};
        unsigned char *data = stbi_load(fileName.c_str(), &width, &height, &channels, STBI_rgb_alpha);
        MAGMA_ASSERT(data == buffer); // Check that not extra memory was allocated
        if (data != buffer)
            memcpy(buffer, data, imageSize);
        stbi_image_free(data);
        g_mapped = {};
    });
    // Allocate image with RGBA8 format
    magma::Image::Initializer enableGenerateMipmap;
    enableGenerateMipmap.srcTransfer = VK_TRUE;
    const uint32_t mipLevels = (uint32_t)floor(log2(std::max(width, height))) + 1;
    auto image = std::make_unique<magma::Image2D>(cmdBuffer->getDevice(), VK_FORMAT_R8G8B8A8_UNORM,
        VkExtent3D{(uint32_t)width, (uint32_t)height, 1}, mipLevels, allocator, enableGenerateMipmap);
    cmdBuffer->reset();
    cmdBuffer->begin(VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);
    {   // Copy first mip
        image->copyMipWithTransition(cmdBuffer.get(), 0, 0, texels, {}, {},
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
            VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR);
        // Generate mipmap chain
        magma::aux::generateMipmap(image, 0, VK_FILTER_LINEAR, cmdBuffer.get());
    }
    cmdBuffer->end();
    magma::finish(std::move(cmdBuffer));
    return std::make_unique<magma::UniqueImageView>(std::move(image), allocator->getHostAllocator());
}

std::unique_ptr<magma::ImageView> loadBlankImage(magma::lent_ptr<magma::CommandBuffer> cmdBuffer,
    std::shared_ptr<magma::Allocator> allocator)
{
    const uint8_t blank[4] = {0, 0, 0, 0};
    magma::Image::Mip mip;
    mip.extent.width = 1;
    mip.extent.height = 1;
    mip.extent.depth = 1;
    mip.texels = blank;
    mip.size = sizeof(uint32_t);
    auto image = std::make_unique<magma::Image2D>(std::move(cmdBuffer), VK_FORMAT_R8G8B8A8_UNORM,
        std::vector<magma::Image::Mip>{mip}, allocator);
    return std::make_unique<magma::UniqueImageView>(std::move(image), allocator->getHostAllocator());
}

static void decompressRle(uint8_t *output, const uint8_t *raw,
    std::size_t size, uint32_t width, uint32_t height,
    uint32_t bytesPerLine)
{
    constexpr std::size_t PaletteSize = 256 * 3;
    // The palette (number of colors x 3 bytes in length) is appended to
    // the end of the .PCX file, and is preceded by a 12 decimal.
    if (size < PaletteSize + 1 || bytesPerLine < width)
        throw std::runtime_error("invalid PCX data");
    const uint8_t *palette = raw + size - PaletteSize;
    const uint8_t *end = palette - 1;
    if (*end != 0x0C)
        throw std::runtime_error("PCX palette not found");
    // Decode RLE scanlines, skipping padding
    for (uint32_t y = 0; y < height; ++y)
    {
        uint8_t *tex = output + y * width;
        for (uint32_t x = 0; x < bytesPerLine; )
        {
            if (raw == end)
                throw std::runtime_error("truncated PCX data");
            uint8_t value = *raw++;
            uint32_t runLength = 1;
            if ((value & 0xC0) == 0xC0)
            {
                runLength = value & 0x3F;
                if (raw == end)
                    throw std::runtime_error("truncated PCX run");
                value = *raw++;
            }
            if (!runLength || runLength > bytesPerLine - x)
                throw std::runtime_error("invalid PCX run");
            while (runLength-- > 0)
                tex[x++] = value;
        }
    }
    // In-place conversion of 8-bit indices to RGBA8
    for (uint32_t i = width * height; i-- > 0; )
    {
        const uint32_t idx = output[i] * 3;
        uint8_t *dst = output + i * 4;
        dst[0] = palette[idx];
        dst[1] = palette[idx + 1];
        dst[2] = palette[idx + 2];
        dst[3] = 255;
    }
}

std::unique_ptr<magma::ImageView> loadPcx(const char *fileName, magma::lent_ptr<magma::CommandBuffer> cmdBuffer,
    std::shared_ptr<magma::Allocator> allocator)
{
    using namespace std::string_literals;
    std::ifstream file(fileName, std::ios::binary);
    if (!file)
        throw std::runtime_error("failed to open file "s + fileName);
    // Read .pcx header
    PcxHeader pcx;
    if (!file.read((char *)&pcx, sizeof(PcxHeader)))
        throw std::runtime_error("failed to read PCX header");
    if (pcx.manufacturer != PcxManufacturer::ZSoft)
        throw std::runtime_error("not a PCX file");
    if ((pcx.version != PcPaintbrush::Version3_0) || (pcx.bitsPerPixel != 8) || (pcx.nPlanes != 1))
        throw std::runtime_error("unsupported PCX format");
    if (pcx.encoding != PcxEncoding::Rle)
        throw std::runtime_error("only RLE encoding supported");
    // Read remaining data
    const size_t pos = file.tellg();
    file.seekg(0, std::ios::end);
    const size_t bytesToRead = (size_t)file.tellg() - pos;
    file.seekg(pos, std::ios::beg);
    std::vector<char> data(bytesToRead);
    if (!file.read(data.data(), bytesToRead))
        throw std::runtime_error("failed to read file "s + fileName);
    // Allocate source transfer buffer
    const uint32_t width = pcx.xMax - pcx.xMin + 1;
    const uint32_t height = pcx.yMax - pcx.yMin + 1;
    auto texels = std::make_unique<magma::SrcTransferBuffer>(cmdBuffer->getDevice(),
        width * height * sizeof(uint32_t), allocator);
    magma::map<uint8_t>(texels, [&](uint8_t *buffer) {
        // Decode run-length encoded scanlines
        decompressRle(buffer, (const uint8_t *)data.data(), data.size(), width, height, pcx.bytesPerLine);
    });
    // Allocate image with RGBA8 format
    magma::Image::Initializer enableGenerateMipmap;
    enableGenerateMipmap.srcTransfer = VK_TRUE;
    const uint32_t mipLevels = (uint32_t)floor(log2(std::max(width, height))) + 1;
    auto image = std::make_unique<magma::Image2D>(cmdBuffer->getDevice(), VK_FORMAT_R8G8B8A8_UNORM,
        VkExtent3D{(uint32_t)width, (uint32_t)height, 1}, mipLevels, allocator, enableGenerateMipmap);
    cmdBuffer->reset();
    cmdBuffer->begin(VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);
    {   // Copy first mip
        image->copyMipWithTransition(cmdBuffer.get(), 0, 0, texels, {}, {},
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
            VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR);
        // Generate mipmap chain
        magma::aux::generateMipmap(image, 0, VK_FILTER_LINEAR, cmdBuffer.get());
    }
    cmdBuffer->end();
    magma::finish(std::move(cmdBuffer));
    return std::make_unique<magma::UniqueImageView>(std::move(image), allocator->getHostAllocator());
}
