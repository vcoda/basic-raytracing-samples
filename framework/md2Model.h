#pragma once
#include "../third-party/magma/magma.h"

struct Md2Frame
{
    float scale[3];
	float translate[3];
};

struct Md2Animation
{
    char name[16];
    int firstFrame;
    int lastFrame;
};

class Md2Model
{
public:
    explicit Md2Model(const char *fileName,
        const std::unique_ptr<magma::CommandBuffer>& cmdBuffer,
        std::shared_ptr<magma::Allocator> allocator);
    uint32_t getNumVertices() const { return numVertices; }
    const std::list<Md2Animation>& getAnimations() const { return animations; }
    const std::unique_ptr<magma::StorageBuffer>& getFrameBuffer() const { return frameBuffer; };
    const std::unique_ptr<magma::StorageBuffer>& getVertexBuffer() const { return vertexBuffer; };
    const std::unique_ptr<magma::StorageBuffer>& getTexCoordBuffer() const { return texCoordBuffer; };
    const std::unique_ptr<magma::StorageBuffer>& getIndexBuffer() const { return indexBuffer; };
    const std::unique_ptr<magma::Buffer>& getBlasVertexBuffer() const noexcept { return blasVertexBuffer; }
    const std::unique_ptr<magma::BottomLevelAccelerationStructure>& getAccelerationStructure() const noexcept { return bottomLevel; }
    void updateAccelerationStructure(const std::unique_ptr<magma::CommandBuffer>& cmdBuffer);

private:
    std::vector<Md2Frame> parseFrames(const void *frames, int count, int frameSize);
    void createVertexBuffer(const void *frames, int count, int frameSize, int xyzNum,
        const std::unique_ptr<magma::CommandBuffer>& cmdBuffer,
        std::shared_ptr<magma::Allocator> allocator);
    void createIndexBuffers(const void *tris, int numTriangles,
        const std::unique_ptr<magma::CommandBuffer>& cmdBuffer,
        std::shared_ptr<magma::Allocator> allocator);
    void allocateAccelerationStructure(std::shared_ptr<magma::Device> device,
        std::shared_ptr<magma::Allocator> allocator);

    uint32_t numVertices = 0;
    std::list<Md2Animation> animations;
    std::unique_ptr<magma::StorageBuffer> frameBuffer;
    std::unique_ptr<magma::StorageBuffer> vertexBuffer;
    std::unique_ptr<magma::StorageBuffer> texCoordBuffer;
    std::unique_ptr<magma::StorageBuffer> indexBuffer;
    std::unique_ptr<magma::Buffer> blasIndexBuffer;
    std::unique_ptr<magma::Buffer> blasVertexBuffer;
    std::unique_ptr<magma::BottomLevelAccelerationStructure> bottomLevel;
    std::unique_ptr<magma::Buffer> scratchBuffer;
    bool firstUpdate = true;
};
