#include "../framework/vulkanRtApp.h"
#include "../framework/rayTracingPipeline.h"
#include "../framework/image.h"
#include "../framework/utilities.h"

class TracingRayDifferentialsApp : public VulkanRayTracingApp
{
    enum Primitive : uint32_t
    {
        Box, Sphere, Count
    };

    struct DescriptorSetTable
    {
        magma::descriptor::AccelerationStructure topLevel = 0;
        magma::descriptor::UniformBuffer view = 1;
        magma::descriptor::UniformBuffer lightSources = 2;
        magma::descriptor::UniformBuffer parameters = 3;
        magma::descriptor::CombinedImageSampler groundImage = 4;
        magma::descriptor::StorageBuffer vertices = 5;
        magma::descriptor::StorageBuffer indices = 6;
    } setTable;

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
    std::unique_ptr<magma::ImageView> groundImage;
    std::unique_ptr<magma::Sampler> sampler;
    std::unique_ptr<magma::UniformBuffer<LightSources>> lightSources;
    std::unique_ptr<magma::UniformBuffer<Parameters>> parameters;
    std::unique_ptr<magma::DescriptorSet> descriptorSet;
    std::unique_ptr<magma::RayTracingPipeline> pipeline;

    magma::ShaderBindingTable shaderBindingTable;

    const rapid::float3 camPos = rapid::float3(0.f, 2.f, 5.2f);
    rapid::matrix projInv;
    bool rotate = true;

public:
    TracingRayDifferentialsApp(const AppEntry& entry):
        VulkanRayTracingApp(entry, TEXT("Tracing ray differentials"), 512, 512)
    {
        setupProjection();
        createGroundImage();
        createGeometry();
        createAabb();
        createAccelerationStructures();
        buildAccelerationStructures();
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
        const rapid::vector3 center(0.f, 1.f, 0.f);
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

    void createGroundImage()
    {
        groundImage = loadImage("../assets/textures/circles.png", cmdImageCopy, allocator);
    }

    void createGeometry()
    {
        const float w = float(groundImage->getExtent2D().width >> 8);
        const float d = float(groundImage->getExtent2D().height >> 8);
        // pos.xyz, u, normal.xyz, v
        const float vertices[] = {
            -w, 0,  d, 0, 0, 1, 0, 0,
            -w, 0, -d, 0, 0, 1, 0, 1,
             w, 0,  d, 1, 0, 1, 0, 0,
             w, 0, -d, 1, 0, 1, 0, 1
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

    void initInstance(Primitive primitive, const std::unique_ptr<magma::BottomLevelAccelerationStructure>& blas,
        const rapid::float3& scale, const rapid::float3& pos)
    {
        instanceBuffer->getInstance(primitive).init(blas, {scale.x, scale.y, scale.z, pos.x, pos.y, pos.z}, primitive, primitive);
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
            device, Primitive::Count + 1 /* plus ground */, allocator);
        initInstance(Primitive::Sphere, bottomLevelAabb, {1.5f, 1.5f, 1.5f}, {-2.f, 1.5f, 0.f});
        initInstance(Primitive::Box, bottomLevelAabb, {1.f, 1.5f, 0.01f}, {2.f, 1.5f, 0.f});
        initInstance(Primitive::Count, bottomLevelTris, {1.f, 1.f, 1.f}, {0.f, 0.f, 0.f});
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

    void createSampler()
    {
        const VkPhysicalDeviceProperties properties = physicalDevice->getProperties();
        const VkPhysicalDeviceLimits& limits = properties.limits;
        const magma::AnisotropicSamplerState anisotropicSampler(VK_SAMPLER_ADDRESS_MODE_REPEAT, limits.maxSamplerAnisotropy);
        sampler = std::make_unique<magma::Sampler>(device, anisotropicSampler);
        //sampler = std::make_unique<magma::Sampler>(device, magma::sampler::magMinLinearMipNearestRepeat); // bi-linear
        //sampler = std::make_unique<magma::Sampler>(device, magma::sampler::magMinMipLinearRepeat); // tri-linear
    }

    void createUniformBuffers()
    {
        lightSources = std::make_unique<magma::UniformBuffer<LightSources>>(device, allocator);
        magma::map(lightSources, [this](auto *lights) {
            lights->light0.position = rapid::vector3(-7.f, 8.f, 8.f);
            lights->light0.diffuseColor = rapid::vector3(1.f, 0.87f, 0.72f);
            lights->light0.ambientColor = lights->light0.diffuseColor * 0.05f;
            lights->light0.specularColor = lights->light0.diffuseColor;
            lights->light1.position = rapid::vector3(8.f, 6.f, -7.f);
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
        setTable.lightSources = lightSources;
        setTable.parameters = parameters;
        setTable.groundImage = {groundImage, sampler};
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
        addPrimitives({"box", "sphere"});
        shaderStages.emplace_back(VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, triangleHitShader, "main");
        shaderGroups.push_back(magma::TrianglesHitRayTracingShaderGroup((uint32_t)shaderStages.size() - 1));
        auto layout = std::shared_ptr<magma::PipelineLayout>(new magma::PipelineLayout(
            {
                descriptorSet->getLayout(),
                swapchainDescriptorSets.front()->getLayout(),
            }, hostAllocator));
        constexpr uint32_t maxRecursionDepth = 3; // Allow recursion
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
    return std::unique_ptr<TracingRayDifferentialsApp>(new TracingRayDifferentialsApp(entry));
}
