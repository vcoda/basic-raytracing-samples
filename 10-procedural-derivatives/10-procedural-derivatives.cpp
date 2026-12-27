#include "../framework/vulkanRtApp.h"
#include "../framework/rayTracingPipeline.h"
#include "../framework/utilities.h"
#include "debugImages.h"

class ProceduralDerivativesApp : public VulkanRayTracingApp
{
    enum Primitive : uint32_t
    {
        Box, CappedCone, CappedCylinder,
        Capsule, Ellipsoid, Hexagon,
        Octahedron, RoundedBox, RoundedCone,
        Sphere, Sphere4, Torus, Count
    };

    struct DescriptorSetTable
    {
        magma::descriptor::AccelerationStructure topLevel = 0;
        magma::descriptor::UniformBuffer view = 1;
        magma::descriptor::UniformBuffer primitives = 2;
        magma::descriptor::UniformBuffer lightSources = 3;
        magma::descriptor::UniformBuffer parameters = 4;
        magma::descriptor::CombinedImageSampler smallCheckerboard = 5;
        magma::descriptor::CombinedImageSampler largeCheckerboard = 6;
        magma::descriptor::CombinedImageSampler debugMipmap = 7;
        magma::descriptor::StorageBuffer vertices = 8;
        magma::descriptor::StorageBuffer indices = 9;
    } setTable;

    struct alignas(16) Primitives
    {
        float capsuleHalfHeight;
        float capsuleHeight;
        float capsuleRadius;
        float coneCapRadius;
        float roundedBoxCoreSize;
        float roundedBoxSquareRadius;
        float roundedConeBottomRadius;
        float roundedConeTopRadius;
        float torusMajorRadius;
        float torusMinorRadius;
    };

    struct alignas(16) LightSource
    {
        rapid::vector3 position;
        rapid::vector3 ambientColor;
        rapid::vector3 diffuseColor;
        rapid::vector3 specularColor;
    };

    struct alignas(16) LightSources
    {
        LightSource light0;
        LightSource light1;
    };

    struct alignas(16) Parameters
    {
        VkBool32 useFiltering;
    };

    magma::AccelerationStructureIndexedTriangles tris;
    magma::AccelerationStructureAabbs aabb;
    magma::AccelerationStructureInstances instance;

    std::unique_ptr<magma::AccelerationStructureInputBuffer> vertexBuffer;
    std::unique_ptr<magma::AccelerationStructureInputBuffer> indexBuffer;
    std::unique_ptr<magma::AccelerationStructureInputBuffer> aabbBuffer;
    std::unique_ptr<magma::BottomLevelAccelerationStructure> bottomLevelAabb;
    std::unique_ptr<magma::BottomLevelAccelerationStructure> bottomLevelTris;
    std::unique_ptr<magma::AccelerationStructureInstanceBuffer<magma::AccelerationStructureInstance>> instanceBuffer;
    std::unique_ptr<magma::TopLevelAccelerationStructure> topLevel;
    std::unique_ptr<magma::Buffer> scratchBuffer;
    std::unique_ptr<magma::ImageView> smallCheckerboard;
    std::unique_ptr<magma::ImageView> largeCheckerboard;
    std::unique_ptr<magma::ImageView> debugMipmap;
    std::unique_ptr<magma::Sampler> sampler;
    std::unique_ptr<magma::UniformBuffer<Primitives>> primitives;
    std::unique_ptr<magma::UniformBuffer<LightSources>> lightSources;
    std::unique_ptr<magma::UniformBuffer<Parameters>> parameters;
    std::unique_ptr<magma::DescriptorSet> descriptorSet;
    std::unique_ptr<magma::RayTracingPipeline> pipeline;

    magma::ShaderBindingTable shaderBindingTable;

    const rapid::float3 camPos = rapid::float3(-4.7f, 6.5f, 6.5f);
    rapid::matrix projInv;
    bool rotate = true;

public:
    ProceduralDerivativesApp(const AppEntry& entry):
        VulkanRayTracingApp(entry, TEXT("Procedural derivatives"), 1280, 720)
    {
        setupProjection();
        createGeometry();
        createAabb();
        createAccelerationStructures();
        buildAccelerationStructures();
        createTextures();
        createSampler();
        createUniformBuffers();
        setupDescriptorSet();
        setupPipeline();
        for (size_t i = 0; i < commandBuffers.size(); ++i)
            recordCommandBuffer(i);
        timer->run();
    }

    void render(uint32_t bufferIndex) override
    {
        updateView();
        submitCommandBuffer(bufferIndex);
    }

    void onKeyDown(char key, int repeat, uint32_t flags) override
    {
        switch (key)
        {
        case AppKey::Space:
            magma::map(parameters, [](auto *p) {
                p->useFiltering = !p->useFiltering;
            });
            break;
        case AppKey::Enter:
            rotate = !rotate;
            break;
        }
        VulkanRayTracingApp::onKeyDown(key, repeat, flags);
    }

    void setupProjection()
    {
        constexpr float fov = rapid::radians(60.f);
        constexpr float zn = 0.1f, zf = 1.f;
        const float aspect = width/(float)height;
        const rapid::matrix proj = rapid::perspectiveFovRH(fov, aspect, zn, zf);
        projInv = rapid::inverse(rapid::negateY(proj));
    }

    void updateView()
    {
        constexpr float speed = 0.01f;
        const float step = timer->millisecondsElapsed() * speed;
        static float angle = 0.f;
        if (rotate)
            angle += step;
        const rapid::matrix rotation = rapid::rotationY(rapid::radians(angle));
        const rapid::vector3 eye = rotation * rapid::vector3(camPos);
        const rapid::vector3 center(0.f, 0.f, 0.f);
        const rapid::vector3 up(0.f, 1.f, 0.f);
        const rapid::matrix view = rapid::lookAtRH(eye, center, up);
        magma::map(viewUniforms,
            [this, &view](View *data)
            {
                data->viewInv = rapid::inverse(view);
                data->projInv = projInv;
                data->viewProjInv = projInv * rapid::matrix3(data->viewInv);
            });
    }

    void createGeometry()
    {
        constexpr float w = 64.f, d = 64.f;
        constexpr float u = 8.f, v = 8.f;
        // pos.xyz, u, normal.xyz, v
        const float vertices[] = {
            -w, 0,  d, 0, 0, 1, 0, 0,
            -w, 0, -d, 0, 0, 1, 0, v,
             w, 0,  d, u, 0, 1, 0, 0,
             w, 0, -d, u, 0, 1, 0, v
        };
        constexpr uint32_t indices[] = {0, 2, 1, 2, 3, 1};
        vertexBuffer = utilities::makeInputBuffer(vertices, cmdBufferCopy, allocator);
        indexBuffer = utilities::makeInputBuffer(indices, cmdBufferCopy, allocator);
        constexpr VkFormat vertexFormat = VK_FORMAT_R32G32B32_SFLOAT;
        constexpr VkIndexType indexType = VK_INDEX_TYPE_UINT32;
        const magma::DeviceFeatures::FormatFeatures features = physicalDevice->features()->supportsFormatFeatures(
            vertexFormat, VK_FORMAT_FEATURE_ACCELERATION_STRUCTURE_VERTEX_BUFFER_BIT_KHR);
        MAGMA_ASSERT(features.buffer);
        if (features.buffer)
        {
            constexpr std::size_t vertexStride = sizeof(rapid::float4) * 2;
            tris = magma::AccelerationStructureIndexedTriangles(vertexFormat, vertexBuffer.get(),
                indexType, indexBuffer.get(), vertexStride);
        }
    }

    void createAabb()
    {
        alignas(16) VkAabbPositionsKHR positions = {
            -1, -1, -1,
            1, 1, 1
        };
        aabbBuffer = std::make_unique<magma::AccelerationStructureInputBuffer>(cmdBufferCopy,
            sizeof(VkAabbPositionsKHR), &positions, allocator);
        aabb = magma::AccelerationStructureAabbs(aabbBuffer.get());
    }

    void setupInstance(Primitive primitive, const rapid::float3& position, const rapid::float3& scale)
    {
        auto& instance = instanceBuffer->getInstance(primitive);
        instance.transform = magma::TransformMatrix(scale.x, scale.y, scale.z, position.x, position.y, position.z);
        instance.instanceCustomIndex = primitive;
        instance.mask = 0xFF;
        instance.instanceShaderBindingTableRecordOffset = primitive;
        instance.flags = 0;
        instance.accelerationStructureReference = bottomLevelAabb->getReference();
    }

    void createAccelerationStructures()
    {
        bottomLevelAabb = std::make_unique<magma::BottomLevelAccelerationStructure>(device,
            std::list<magma::AccelerationStructureGeometry>{aabb},
            VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR,
            VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR,
            allocator);
        bottomLevelTris = std::make_unique<magma::BottomLevelAccelerationStructure>(device,
            std::list<magma::AccelerationStructureGeometry>{tris},
            VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR,
            VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR,
            allocator);
        instanceBuffer = std::make_unique<magma::AccelerationStructureInstanceBuffer<magma::AccelerationStructureInstance>>(
            device, Primitive::Count + 1 /* plus podium */, allocator);
        // Setup procedural primitives
        setupInstance(Primitive::Sphere, {0.f, 1.f, 0.f}, {1.f, 1.f, 1.f});
        setupInstance(Primitive::Box, {4.f, 1.f, 0.f}, {1.f, 1.f, 1.f});
        setupInstance(Primitive::Torus, {3.4f, 1.05f * .28f, 2.2f}, {1.05f, 1.05f, 1.05f});
        setupInstance(Primitive::CappedCylinder, {1.7f, .8f, 3.6f}, {.4f, .8f, .4f});
        setupInstance(Primitive::RoundedBox, {-.6f, .68f, 4.f}, {.68f, .68f, .68f});
        setupInstance(Primitive::CappedCone, {-2.6f, .65f, 3.f}, {.6f, .65f, .6f});
        setupInstance(Primitive::RoundedCone, {-3.8f, .8f, 1.1f}, {.8f, .8f, .8f});
        setupInstance(Primitive::Capsule, {-3.8f, 1.2f * (.45f + .5f), -1.1f}, {1.2f, 1.2f, 1.2f});
        setupInstance(Primitive::Ellipsoid, {-2.6f, 1.f, -3.f}, {.8f, 1.f, .2f});
        setupInstance(Primitive::Hexagon, {-.6f, 1.f, -4.f}, {.75f, 1.f, .75f});
        setupInstance(Primitive::Octahedron, {1.7f, 1.f, -3.6f}, {1.f, 1.f, 1.f});
        setupInstance(Primitive::Sphere4, {3.4f, .9f, -2.2f}, {.9f, .9f, .9f});
        // Setup podium
        auto& podium = instanceBuffer->getInstance(Primitive::Count);
        podium.transform = magma::TransformMatrix();
        podium.instanceCustomIndex = Primitive::Count;
        podium.mask = 0xFF;
        podium.instanceShaderBindingTableRecordOffset = Primitive::Count;
        podium.flags = 0;
        podium.accelerationStructureReference = bottomLevelTris->getReference();
        instance = magma::AccelerationStructureInstances(instanceBuffer.get());
        topLevel = std::make_unique<magma::TopLevelAccelerationStructure>(device, instance,
            VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR,
            VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR,
            allocator);
    }

    void buildAccelerationStructures()
    {
        const VkDeviceSize maxSize = std::max({
            bottomLevelAabb->getBuildScratchSize(),
            bottomLevelTris->getBuildScratchSize(),
            topLevel->getBuildScratchSize(),
            topLevel->getUpdateScratchSize()
        });
        scratchBuffer = allocateScratchBuffer(maxSize);
        cmdCompute->begin(VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);
        {
            instanceBuffer->updateModified(cmdCompute);
            cmdCompute->pipelineBarrier(
                VK_PIPELINE_STAGE_TRANSFER_BIT,
                VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                magma::barrier::memory::transferWriteShaderRead);
            cmdCompute->buildAccelerationStructure(bottomLevelAabb, {aabb}, scratchBuffer);
            cmdCompute->pipelineBarrier(
                VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                magma::barrier::memory::accelerationStructureWriteReadWrite);
            cmdCompute->buildAccelerationStructure(bottomLevelTris, {tris}, scratchBuffer);
            cmdCompute->pipelineBarrier(
                VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                magma::barrier::memory::accelerationStructureWriteReadWrite);
            cmdCompute->buildAccelerationStructure(topLevel, instance, scratchBuffer);
        }
        cmdCompute->end();
        magma::finish(cmdCompute, computeQueue);
    }

    void createTextures()
    {
        constexpr uint8_t odd = 16, even = 192;
        smallCheckerboard = createDebugCheckerboard(cmdImageCopy, 512, 512, 32, 32, odd, even, allocator);
        largeCheckerboard = createDebugCheckerboard(cmdImageCopy, 1024, 512, 64, 32, odd, even, allocator);
        debugMipmap = createDebugMipmap(cmdImageCopy, allocator);
    }

    void createSampler()
    {
        const VkPhysicalDeviceProperties properties = physicalDevice->getProperties();
        const VkPhysicalDeviceLimits& limits = properties.limits;
        switch ((int)floorf(limits.maxSamplerAnisotropy))
        {
        case 16: sampler = std::make_unique<magma::Sampler>(device, magma::sampler::magMinLinearMipAnisotropicRepeat16x); break;
        case 8: sampler = std::make_unique<magma::Sampler>(device, magma::sampler::magMinLinearMipAnisotropicRepeat8x); break;
        case 4: sampler = std::make_unique<magma::Sampler>(device, magma::sampler::magMinLinearMipAnisotropicRepeat4x); break;
        case 2: sampler = std::make_unique<magma::Sampler>(device, magma::sampler::magMinLinearMipAnisotropicRepeat2x); break;
        default: sampler = std::make_unique<magma::Sampler>(device, magma::sampler::magMinLinearMipAnisotropicRepeat1x); break;
        }
        //sampler = std::make_unique<magma::Sampler>(device, magma::sampler::magMinLinearMipNearestRepeat); // bi-linear
        //sampler = std::make_unique<magma::Sampler>(device, magma::sampler::magMinMipLinearRepeat); // tri-linear
    }

    void createUniformBuffers()
    {
        primitives = std::make_unique<magma::UniformBuffer<Primitives>>(device, allocator);
        magma::map(primitives, [](auto *p) {
            p->capsuleHeight = 1.f;
            p->capsuleHalfHeight = p->capsuleHeight * .5f;
            p->capsuleRadius = .45f;
            p->coneCapRadius = .3f;
            constexpr float roundRadius = .3f;
            p->roundedBoxCoreSize = 1.f - roundRadius;
            p->roundedBoxSquareRadius = roundRadius * roundRadius;
            p->roundedConeBottomRadius = .6f;
            p->roundedConeTopRadius = .2f;
            p->torusMajorRadius = .67f;
            p->torusMinorRadius = .28f;
        });
        lightSources = std::make_unique<magma::UniformBuffer<LightSources>>(device, allocator);
        magma::map(lightSources, [this](auto *lights) {
            lights->light0.position = rapid::vector3(-15.f, 20.f, 15.f);
            lights->light0.diffuseColor = rapid::vector3(1.f, 0.87f, 0.72f);
            lights->light0.ambientColor = lights->light0.diffuseColor * 0.05f;
            lights->light0.specularColor = lights->light0.diffuseColor;
            lights->light1.position = rapid::vector3(20.f, 20.f, -15.f);
            lights->light1.diffuseColor = rapid::vector3(0.72f, 0.85f, 1.f);
            lights->light1.ambientColor = lights->light1.diffuseColor * 0.05f;
            lights->light1.specularColor = lights->light1.diffuseColor;
        });
        parameters = std::make_unique<magma::UniformBuffer<Parameters>>(device, allocator);
        magma::map(parameters, [](auto *parameters) {
            parameters->useFiltering = false;
        });
    }

    void setupDescriptorSet()
    {
        setTable.topLevel = topLevel;
        setTable.view = viewUniforms;
        setTable.primitives = primitives;
        setTable.lightSources = lightSources;
        setTable.parameters = parameters;
        setTable.smallCheckerboard = {smallCheckerboard, sampler};
        setTable.largeCheckerboard = {largeCheckerboard, sampler};
        setTable.debugMipmap = {debugMipmap, sampler};
        setTable.vertices = vertexBuffer;
        setTable.indices = indexBuffer;
        descriptorSet = std::make_unique<magma::DescriptorSet>(descriptorPool, setTable,
            VK_SHADER_STAGE_RAYGEN_BIT_KHR | VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR | VK_SHADER_STAGE_INTERSECTION_BIT_KHR,
            hostAllocator);
    }

    void setupPipeline()
    {
        std::shared_ptr<magma::ShaderModule> raygenShader = loadShaderModule(device, "trace");
        std::shared_ptr<magma::ShaderModule> missShader = loadShaderModule(device, "miss");
        std::shared_ptr<magma::ShaderModule> intersectionShader = loadShaderModule(device, "intersection");
        std::shared_ptr<magma::ShaderModule> closestHitShader = loadShaderModule(device, "hit");
        std::shared_ptr<magma::ShaderModule> triangleHitShader = loadShaderModule(device, "tri");
        std::vector<magma::PipelineShaderStage> shaderStages = {
            magma::PipelineShaderStage(VK_SHADER_STAGE_RAYGEN_BIT_KHR, raygenShader, "main"),
            magma::PipelineShaderStage(VK_SHADER_STAGE_MISS_BIT_KHR, missShader, "main")
        };
        std::vector<magma::RayTracingShaderGroup> shaderGroups = {
            magma::GeneralRayTracingShaderGroup(0), // raygen
            magma::GeneralRayTracingShaderGroup(1)  // miss
        };
        auto addPrimitives = [&](const std::initializer_list<const char *>& entryPoints) {
            uint32_t primitiveIndex = 0;
            for (const char *entryPoint: entryPoints)
            {   // Each procedural primitive is defined by intersection and closest-hit shaders
                shaderStages.emplace_back(VK_SHADER_STAGE_INTERSECTION_BIT_KHR, intersectionShader, entryPoint);
                shaderStages.emplace_back(VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, closestHitShader, entryPoint);
                shaderGroups.push_back(magma::ProceduralHitRayTracingShaderGroup(primitiveIndex * 2 + 2, primitiveIndex * 2 + 3));
                ++primitiveIndex;
            }
        };
        addPrimitives({"box", "cappedCone", "cappedCylinder", "capsule", "sphere" /* ellipsoid */,
            "hexagon", "octahedron",  "roundedBox",  "roundedCone", "sphere", "sphere4", "torus"});
        shaderStages.emplace_back(VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, triangleHitShader, "main");
        shaderGroups.push_back(magma::TrianglesHitRayTracingShaderGroup((uint32_t)shaderStages.size() - 1));
        auto layout = std::shared_ptr<magma::PipelineLayout>(new magma::PipelineLayout(
            {
                descriptorSet->getLayout(),
                swapchainDescriptorSets.front()->getLayout(),
            }, hostAllocator));
        constexpr uint32_t maxRecursionDepth = 1;
        pipeline = std::make_unique<magma::RayTracingPipeline>(device,
            shaderStages, shaderGroups, maxRecursionDepth, std::move(layout),
            hostAllocator);
        shaderBindingTable.build(pipeline, cmdBufferCopy, allocator);
    }

    void recordCommandBuffer(size_t index)
    {
        std::shared_ptr<magma::CommandBuffer>& cmdBuffer = commandBuffers[index];
        magma::Image *backBuffer = swapchainImageViews[index]->getImage();
        cmdBuffer->begin();
        {
            backBuffer->layoutTransition(VK_IMAGE_LAYOUT_GENERAL, cmdBuffer);
            cmdBuffer->bindPipeline(pipeline);
            cmdBuffer->bindDescriptorSets(pipeline, 0,
                {
                    descriptorSet,
                    swapchainDescriptorSets[index]
                });
            cmdBuffer->traceRays(shaderBindingTable, width, height, 1);
            backBuffer->layoutTransition(VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, cmdBuffer);
        }
        cmdBuffer->end();
    }
};

std::unique_ptr<IApplication> appFactory(const AppEntry& entry)
{
    return std::unique_ptr<ProceduralDerivativesApp>(new ProceduralDerivativesApp(entry));
}
