#pragma once

std::unique_ptr<magma::UniqueImageView> createDebugCheckerboard(magma::lent_ptr<magma::CommandBuffer> cmdBuffer,
    uint32_t width, uint32_t height, uint32_t numCellsX, uint32_t numCellsY, uint8_t odd, uint8_t even,
    std::shared_ptr<magma::Allocator> allocator = nullptr);
std::unique_ptr<magma::UniqueImageView> createDebugMipmap(magma::lent_ptr<magma::CommandBuffer> cmdBuffer,
    std::shared_ptr<magma::Allocator> allocator = nullptr);
