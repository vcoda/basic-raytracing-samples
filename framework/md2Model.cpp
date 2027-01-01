typedef unsigned char byte;
#include "qfiles.h"
#include "md2Model.h"
#include <fstream>

Md2Model::Md2Model(const char *fileName, const std::unique_ptr<magma::CommandBuffer>& cmdBuffer,
    std::shared_ptr<magma::Allocator> allocator)
{
    using namespace std::string_literals;
    std::ifstream file(fileName, std::ios::binary);
    if (!file)
        throw std::runtime_error("failed to open MD2 file "s + fileName);
    // Read .md2 header
    dmdl_t mdl;
    if (!file.read((char *)&mdl, sizeof(dmdl_t)))
        throw std::runtime_error("failed to read MD2 header");
    if (mdl.ident != IDALIASHEADER)
        throw std::runtime_error("not a MD2 file "s + fileName);
    if (mdl.version != ALIAS_VERSION)
        throw std::runtime_error("MD2 file "s + fileName + " has wrong version number");
    // Check data integrity
    if (mdl.num_xyz <= 0)
        throw std::runtime_error("model "s + fileName + " has no vertices");
    if (mdl.num_xyz > MAX_VERTS)
        throw std::runtime_error("model "s + fileName + " has too many vertices");
    if (mdl.num_st <= 0)
        throw std::runtime_error("model "s + fileName + " has no st vertices");
    if (mdl.num_tris <= 0)
        throw std::runtime_error("model "s + fileName + " has no triangles");
    if (mdl.num_frames <= 0)
        throw std::runtime_error("model "s + fileName + " has no frames");
    numVertices = (uint32_t)mdl.num_xyz;
    // Load model data
    std::vector<dstvert_t> st(mdl.num_st);
    file.seekg(mdl.ofs_st);
    if (!file.read((char *)st.data(), mdl.num_st * sizeof(dstvert_t)))
        throw std::ios_base::failure("failed to read uv coordinates");
    std::vector<dtriangle_t> tris(mdl.num_tris);
    file.seekg(mdl.ofs_tris);
    if (!file.read((char *)tris.data(), mdl.num_tris * sizeof(dtriangle_t)))
        throw std::ios_base::failure("failed to read vertex indices");
    std::vector<char> aliasframes(mdl.num_frames * mdl.framesize);
    file.seekg(mdl.ofs_frames);
    if (!file.read(aliasframes.data(), mdl.num_frames * mdl.framesize))
        throw std::ios_base::failure("failed to read model frames");
    // Collect frames and animations
    const std::vector<Md2Frame> frames = parseFrames(aliasframes.data(), mdl.num_frames, mdl.framesize);
    // Create GPU data
    frameBuffer = std::make_unique<magma::StorageBuffer>(cmdBuffer,
        frames.size() * sizeof(Md2Frame), frames.data(), std::move(allocator));
    createVertexBuffer(frames.data(), mdl.num_frames, mdl.framesize, mdl.num_xyz,
        cmdBuffer, allocator);
    texCoordBuffer = std::make_unique<magma::StorageBuffer>(cmdBuffer,
        st.size() * sizeof(dstvert_t), st.data(), allocator);
    createIndexBuffers(tris.data(), mdl.num_tris, cmdBuffer, allocator);
    allocateAccelerationStructure(cmdBuffer->getDevice(), std::move(allocator));
}

void Md2Model::updateAccelerationStructure(const std::unique_ptr<magma::CommandBuffer>& cmdBuffer)
{
    magma::AccelerationStructureIndexedTriangles tris(
        VK_FORMAT_R32G32B32_SFLOAT, blasVertexBuffer.get(),
        VK_INDEX_TYPE_UINT16, blasIndexBuffer.get(),
        3 * sizeof(float));
    if (firstUpdate)
    {
        cmdBuffer->buildAccelerationStructure(bottomLevel, tris, scratchBuffer);
        firstUpdate = false;
    }
    else
    {
        cmdBuffer->updateAccelerationStructure(bottomLevel, tris, scratchBuffer);
    }
}

std::vector<Md2Frame> Md2Model::parseFrames(const void *aliasframes, int count, int frameSize)
{
    std::vector<Md2Frame> frames(count);
    for (int i = 0; i < count; ++i)
    {
        const int offset = i * frameSize;
        const daliasframe_t *frame = (const daliasframe_t *)((const byte *)aliasframes + offset);
        memcpy(&frames[i], frame, sizeof(Md2Frame));
        std::string_view name(frame->name, sizeof(frame->name));
        auto pos = name.find_first_of("0123456789\0", 0, 11);
        if ((std::string_view::npos == pos) || ('\0' == name[pos]))
            continue;
        name = name.substr(0, pos);
        if (animations.empty() || name != animations.back().name)
        {
            Md2Animation& anim = animations.emplace_back();
            memcpy(anim.name, name.data(), name.size());
            anim.firstFrame = i;
        }
        animations.back().lastFrame = i;
    }
    return frames;
}

void Md2Model::createVertexBuffer(const void *aliasframes, int count, int frameSize, int numVerts,
    const std::unique_ptr<magma::CommandBuffer>& cmdBuffer, std::shared_ptr<magma::Allocator> allocator)
{
    std::vector<dtrivertx_t> verts;
    verts.reserve(count * numVerts);
    for (int i = 0; i < count; ++i)
    {
        const int offset = i * frameSize;
        const daliasframe_t *frame = (const daliasframe_t *)((const byte *)aliasframes + offset);
        for (int j = 0; j < numVerts; ++j)
            verts.push_back(frame->verts[j]);
    }
    vertexBuffer = std::make_unique<magma::StorageBuffer>(cmdBuffer,
        verts.size() * sizeof(dtrivertx_t), verts.data(), std::move(allocator));
}

void Md2Model::createIndexBuffers(const void *tris, int numTriangles,
    const std::unique_ptr<magma::CommandBuffer>& cmdBuffer,
    std::shared_ptr<magma::Allocator> allocator)
{   // Used in compute shader
    indexBuffer = std::make_unique<magma::StorageBuffer>(cmdBuffer,
        numTriangles * sizeof(dtriangle_t), tris, allocator);
    const dtriangle_t *triangles = (const dtriangle_t *)tris;
    std::vector<uint16_t> indices(numTriangles * 3);
    for (uint32_t i = 0, j = 0; i < numTriangles; ++i)
    {
        indices[j++] = triangles[i].index_xyz[0];
        indices[j++] = triangles[i].index_xyz[1];
        indices[j++] = triangles[i].index_xyz[2];
    }
    // Used by acceleration structure
    blasIndexBuffer = std::make_unique<magma::AccelerationStructureInputBuffer>(
        cmdBuffer, indices.size() * sizeof(uint16_t), indices.data(), std::move(allocator));
}

void Md2Model::allocateAccelerationStructure(std::shared_ptr<magma::Device> device,
    std::shared_ptr<magma::Allocator> allocator)
{
    blasVertexBuffer = std::make_unique<magma::AccelerationStructureInputBuffer>(
        device, numVertices * 3 * sizeof(float), allocator);
    magma::AccelerationStructureIndexedTriangles tris(
        VK_FORMAT_R32G32B32_SFLOAT, blasVertexBuffer.get(),
        VK_INDEX_TYPE_UINT16, blasIndexBuffer.get(),
        3 * sizeof(float));
    bottomLevel = std::make_unique<magma::BottomLevelAccelerationStructure>(
        device, tris,
        VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR,
        VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_BUILD_BIT_KHR |
        VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR,
        allocator);
    VkDeviceSize maxScratchSize = std::max(
        bottomLevel->getBuildScratchSize(),
        bottomLevel->getUpdateScratchSize());
    scratchBuffer = std::make_unique<magma::AccelerationStructureStorageBuffer>(
        std::move(device), maxScratchSize,
        VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR,
        std::move(allocator));
}
