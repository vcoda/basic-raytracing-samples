#include "magma/magma.h"

std::unique_ptr<magma::UniqueImageView> createDebugCheckerboard(magma::lent_ptr<magma::CommandBuffer> cmdBuffer,
    uint32_t width, uint32_t height, uint32_t numCellsX, uint32_t numCellsY,
    std::shared_ptr<magma::Allocator> allocator /* nullptr */)
{
    MAGMA_ASSERT((width % numCellsX == 0) && (height % numCellsY == 0));
    const uint32_t cellWidth = width / numCellsX;
    const uint32_t cellHeight = height / numCellsY;
    auto texels = std::make_unique<magma::SrcTransferBuffer>(
        cmdBuffer->getDevice(), width * height, allocator);
    magma::map<uint8_t>(texels, [width, height, cellWidth, cellHeight](uint8_t *data)
    {   // Fill with checkerboard pattern
        for (uint32_t y = 0; y < height; ++y)
        {
            const uint32_t cy = y / cellHeight;
            for (uint32_t x = 0; x < width; ++x)
            {
                const uint32_t cx = x / cellWidth;
                data[y * width + x] = (cx + cy) & 1 ? 0 : 0xFF;
            }
        }
    });
    magma::Image::Initializer initializer;
    initializer.srcTransfer = VK_TRUE;
    const uint32_t mipLevels = (uint32_t)floor(log2(std::max(width, height))) + 1;
    auto image = std::make_unique<magma::Image2D>(cmdBuffer->getDevice(),
        VK_FORMAT_R8_UNORM, VkExtent3D{width, height, 1}, mipLevels, std::move(allocator), initializer);
    MAGMA_ASSERT(cmdBuffer->allowsReset());
    MAGMA_ASSERT(cmdBuffer->getState() != magma::CommandBuffer::State::Recording);
    cmdBuffer->reset();
    if (cmdBuffer->begin(VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT))
    {
        image->copyMipWithTransition(cmdBuffer.get(), 0, 0, texels, {}, {},
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
            VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR);
        bool result = magma::aux::generateMipmap(image, 0, VK_FILTER_LINEAR, cmdBuffer.get());
        MAGMA_ASSERT(result);
        cmdBuffer->end();
        magma::finish(std::move(cmdBuffer));
    }
    return std::make_unique<magma::UniqueImageView>(std::move(image));
}

std::unique_ptr<magma::UniqueImageView> createDebugMipmap(magma::lent_ptr<magma::CommandBuffer> cmdBuffer,
    std::shared_ptr<magma::Allocator> allocator /* nullptr */)
{
    constexpr uint32_t size = 512;
    const uint32_t mipLevels = (uint32_t)floor(log2(size)) + 1;
    auto image = std::make_unique<magma::Image2D>(cmdBuffer->getDevice(),
        VK_FORMAT_R8G8B8A8_UNORM, VkExtent3D{size, size, 1}, mipLevels, allocator);
    auto texels = std::make_unique<magma::SrcTransferBuffer>(
        cmdBuffer->getDevice(), image->getSize(), std::move(allocator));
    magma::map<uint8_t>(texels, [&image](uint8_t *data)
    {
        constexpr uint32_t mipColors[] = {
            0xFF0000FF, // red
            0xFF00FFFF, // yellow
            0xFF00FF00, // green
            0xFFFFFF00, // cyan
            0xFFFF0000, // blue
            0xFFFF00FF, // magenta
            0xFF000000  // black
        };
        VkDeviceSize bufferOffset = 0;
        for (uint32_t level = 0; level < image->getMipLevels(); ++level)
        {   // Fill each mip level with distinct color
            const uint32_t texelCount = image->getLevelTexelCount(level);
            const uint32_t color = level < std::size(mipColors) ? mipColors[level] : 0xFF000000;
            uint32_t *begin = (uint32_t *)(data + bufferOffset);
            std::fill(begin, begin + texelCount, color);
            bufferOffset += texelCount * sizeof(uint32_t);
        }
    });
    MAGMA_ASSERT(cmdBuffer->allowsReset());
    MAGMA_ASSERT(cmdBuffer->getState() != magma::CommandBuffer::State::Recording);
    cmdBuffer->reset();
    if (cmdBuffer->begin(VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT))
    {
        VkDeviceSize bufferOffset = 0;
        for (uint32_t level = 0; level < image->getMipLevels(); ++level)
        {
            const magma::Image::CopyLayout bufferLayout{bufferOffset, 0, 0};
            image->copyMipWithTransition(cmdBuffer.get(), level, 0, texels, bufferLayout, {},
                VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR);
            bufferOffset += image->getLevelTexelCount(level) * sizeof(uint32_t);
        }
        cmdBuffer->end();
        magma::finish(std::move(cmdBuffer));
    }
    return std::make_unique<magma::UniqueImageView>(std::move(image));
}
