#include "image.h"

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
