#include "atelier/draw.hpp"
#include "renderer.hpp"
#include "frame.hpp"
#include "city_shadows.hpp"
#ifdef __ANDROID__
#define VK_USE_PLATFORM_ANDROID_KHR
#include <android/native_window.h>
#endif
#define VMA_VULKAN_VERSION 1001000
#define VMA_IMPLEMENTATION
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-parameter"
#pragma clang diagnostic ignored "-Wunused-variable"
#pragma clang diagnostic ignored "-Wunused-private-field"
#endif
#include "third_party/vk_mem_alloc.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <sstream>
#include <zlib.h>
#include <stdexcept>

namespace {
void check(VkResult result, const char* op) {
    if (result != VK_SUCCESS)
        throw std::runtime_error(std::string(op) + " Vulkan error " + std::to_string(result));
}
#define VK_TRY(expr) check((expr), #expr)
struct Buffer {
    VkBuffer handle{};
    VmaAllocation allocation{};
    void* mapped{};
    VkDeviceSize size{};
};
struct Target {
    VkImage image{};
    VmaAllocation allocation{};
    VkImageView view{};
    VkFramebuffer fb{};
    VkSemaphore finished{};
};
struct Flight {
    VkCommandBuffer commands{};
    VkSemaphore acquired{};
    VkFence fence{};
    Buffer uniform, previous, indirect, water, model;
    VkDescriptorSet set{};
};

VkImageSubresourceRange layers(uint32_t first = 0, uint32_t count = 1) {
    return {VK_IMAGE_ASPECT_COLOR_BIT, first, count, 0, 1};
}

void dependency(VkCommandBuffer cmd, VkPipelineStageFlags from, VkAccessFlags writes,
                VkPipelineStageFlags to, VkAccessFlags reads) {
    VkMemoryBarrier barrier{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
    barrier.srcAccessMask = writes;
    barrier.dstAccessMask = reads;
    vkCmdPipelineBarrier(cmd, from, to, 0, 1,&barrier, 0,nullptr, 0,nullptr);
}
}

struct Renderer::Impl {
    VkInstance instance{};
    VkSurfaceKHR surface{};
    VkPhysicalDevice gpu{};
    VkDevice device{};
    VmaAllocator allocator{};
    VkQueue queue{};
    uint32_t family{};
    std::string name;
    bool commandUploads = false;
    VkSwapchainKHR swap{};
    VkExtent2D size{}, internal{};
    VkFormat format = VK_FORMAT_R8G8B8A8_UNORM;
    VkFormat hdrFormat = VK_FORMAT_R16G16B16A16_SFLOAT;
    VkCommandPool commandPool{};
    VkDescriptorPool pool{};
    VkDescriptorSetLayout descriptors{};
    VkPipelineLayout layout{};
    VkRenderPass hdrPass{}, outputPass{};
    VkPipeline scene{}, skies{}, landscape{}, nebulae{}, grid{}, particles{}, post{}, density{}, update{};
    VkSampler sampler{}, globeSampler{};
    std::array<VkImageView,2> hdrChain{};
    std::array<Target,2> radiance{};
    bool temporal = false, historyValid = false;
    UniformFrame previousFrame{};
    Target depth, photo, sunlight, faceAtlas, ellenAtlas;
    std::vector<uint8_t> ellenPixels;
    Buffer geometry, elements;
    Reader readSprites;
    VkPipeline buildings{}, paper{}, backdrop{}, figure{}, edges{};
    std::weak_ptr<int> loadedCity;
    void setCity(const city::Mesh* m);
    void bindCityImages();
    void sendPixels(Target&,VkExtent2D,VkFormat,uint32_t,const std::vector<uint8_t>&);
    Target globe, relief, environment, daily, meteorology, sites;
    uint32_t mipCount{};
    std::vector<Target> targets;
    std::array<Flight,2> flights{};
    uint64_t serial{};
    Buffer state, pressure, staging, stars, gridIndices;
    uint32_t loadedStars{};

    ~Impl();
    void init(ANativeWindow* window, Reader& reader, uint32_t w, uint32_t h);
    void selectDevice(ANativeWindow* window);
    void surfaceImages(ANativeWindow* window);
    void allocate(Buffer& buffer, VkDeviceSize bytes, VkBufferUsageFlags usage,
                  VmaAllocationCreateFlags access = 0);
    void allocateImage(Target& t, VkExtent2D extent, VkFormat fmt, VkImageUsageFlags flags, uint32_t levels);
    VkImageView view(VkImage image, VkFormat fmt, uint32_t levels = 1);
    void makePass(VkRenderPass& result, VkFormat fmt, VkImageLayout finalLayout);
    void framebuffer(Target& t, VkExtent2D extent, VkRenderPass pass, VkFormat fmt);
    void release(Target& t);
    void resize(float scale, bool taa);
    void setupDescriptors();
    void pipelines(Reader& reader);
    void upload(Reader& reader);
    void writeStatic(Buffer& buffer, const void* data, size_t bytes,
                     VkPipelineStageFlags stage, VkAccessFlags reads);
    void record(Flight& flight, uint32_t image, const Frame& frame);
    bool draw(const Frame& frame, float scale);
};

void Renderer::Impl::selectDevice(ANativeWindow* window) {
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.pApplicationName = "SPACETIME";
    app.apiVersion = VK_API_VERSION_1_1;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ici.pApplicationInfo = &app;
#ifdef __ANDROID__
    const char* extensions[]{VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_ANDROID_SURFACE_EXTENSION_NAME};
    ici.enabledExtensionCount = 2;
    ici.ppEnabledExtensionNames = extensions;
#endif
    VK_TRY(vkCreateInstance(&ici,nullptr,&instance));
#ifdef __ANDROID__
    VkAndroidSurfaceCreateInfoKHR sci{VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR};
    sci.window = window;
    VK_TRY(vkCreateAndroidSurfaceKHR(instance,&sci,nullptr,&surface));
#endif
    uint32_t count{};
    VK_TRY(vkEnumeratePhysicalDevices(instance,&count,nullptr));
    std::vector<VkPhysicalDevice> devices(count);
    VK_TRY(vkEnumeratePhysicalDevices(instance,&count,devices.data()));
    for (auto d : devices) {
        VkPhysicalDeviceProperties properties;
        vkGetPhysicalDeviceProperties(d,&properties);
        if (properties.apiVersion < VK_API_VERSION_1_1 ||
            properties.limits.maxUniformBufferRange < sizeof(UniformFrame)) continue;
        vkGetPhysicalDeviceQueueFamilyProperties(d,&count,nullptr);
        std::vector<VkQueueFamilyProperties> props(count);
        vkGetPhysicalDeviceQueueFamilyProperties(d,&count,props.data());
        const auto flags = VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT;
        for (uint32_t i=0; i<count; ++i) {
            if ((props[i].queueFlags & flags) != flags) continue;
            VkBool32 present = true;
            if (surface) VK_TRY(vkGetPhysicalDeviceSurfaceSupportKHR(d,i,surface,&present));
            if (!present) continue;
            constexpr auto required = VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT |
                                      VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BLEND_BIT |
                                      VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT |
                                      VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT |
                                      VK_FORMAT_FEATURE_BLIT_SRC_BIT | VK_FORMAT_FEATURE_BLIT_DST_BIT;
            for (auto candidate : {VK_FORMAT_R16G16B16A16_SFLOAT, VK_FORMAT_B10G11R11_UFLOAT_PACK32}) {
                VkFormatProperties features;
                vkGetPhysicalDeviceFormatProperties(d,candidate,&features);
                if ((features.optimalTilingFeatures & required) != required) continue;
                hdrFormat = candidate;
                name = properties.deviceName;
#ifdef __ANDROID__
                // Avoid mapped host memory on Android Emulator's Goldfish transport.
                commandUploads = name.find("SwiftShader") != std::string::npos;
#endif
                family = i;
                gpu = d;
                break;
            }
            if (gpu) break;
        }
        if (gpu) break;
    }
    if (!gpu) throw std::runtime_error("No compatible Vulkan 1.1 graphics/compute device with HDR");
    VkDeviceQueueCreateInfo qci{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    qci.queueFamilyIndex = family;
    qci.queueCount = 1;
    float priority = 1.f;
    qci.pQueuePriorities = &priority;
    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    dci.queueCreateInfoCount = 1;
    dci.pQueueCreateInfos = &qci;
    const char* swapExtension = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
    if (surface) {
        dci.enabledExtensionCount = 1;
        dci.ppEnabledExtensionNames = &swapExtension;
    }
    VK_TRY(vkCreateDevice(gpu,&dci,nullptr,&device));
    vkGetDeviceQueue(device,family,0,&queue);
    VmaAllocatorCreateInfo aci{};
    aci.vulkanApiVersion = app.apiVersion;
    aci.instance = instance;
    aci.physicalDevice = gpu;
    aci.device = device;
    VK_TRY(vmaCreateAllocator(&aci,&allocator));
}

void Renderer::Impl::surfaceImages(ANativeWindow* window) {
#ifdef __ANDROID__
    VkSurfaceCapabilitiesKHR caps;
    VK_TRY(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(gpu,surface,&caps));
    uint32_t count = 0;
    VK_TRY(vkGetPhysicalDeviceSurfaceFormatsKHR(gpu,surface,&count,nullptr));
    std::vector<VkSurfaceFormatKHR> formats(count);
    VK_TRY(vkGetPhysicalDeviceSurfaceFormatsKHR(gpu,surface,&count,formats.data()));
    auto it = std::find_if(formats.begin(), formats.end(), [](auto f) {
        return f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR &&
               (f.format == VK_FORMAT_R8G8B8A8_UNORM || f.format == VK_FORMAT_B8G8R8A8_UNORM);
    });
    if (it==formats.end()) throw std::runtime_error("No sRGB UNORM swapchain");
    format = it->format;
    size = caps.currentExtent;
    auto transform = caps.currentTransform;
    if (caps.supportedTransforms & VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR) {
        transform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;
    }
    if (size.width == UINT32_MAX || transform != caps.currentTransform) {
        size.width = std::clamp(uint32_t(ANativeWindow_getWidth(window)),
                                caps.minImageExtent.width,caps.maxImageExtent.width);
        size.height = std::clamp(uint32_t(ANativeWindow_getHeight(window)),
                                 caps.minImageExtent.height,caps.maxImageExtent.height);
    }
    if (!size.width || !size.height) throw std::runtime_error("Surface has zero size");
    VkSwapchainCreateInfoKHR sci{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
    sci.surface = surface;
    sci.minImageCount = std::max(3u,caps.minImageCount);
    if (caps.maxImageCount) sci.minImageCount = std::min(sci.minImageCount,caps.maxImageCount);
    sci.imageFormat = format;
    sci.imageColorSpace = it->colorSpace;
    sci.imageExtent = size;
    sci.imageArrayLayers = 1;
    sci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    sci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    sci.preTransform = transform;
    sci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    if (!(caps.supportedCompositeAlpha & sci.compositeAlpha))
        sci.compositeAlpha = static_cast<VkCompositeAlphaFlagBitsKHR>(
            caps.supportedCompositeAlpha & -caps.supportedCompositeAlpha);
    sci.presentMode = VK_PRESENT_MODE_FIFO_KHR;
    sci.clipped = VK_TRUE;
    VK_TRY(vkCreateSwapchainKHR(device,&sci,nullptr,&swap));
    VK_TRY(vkGetSwapchainImagesKHR(device,swap,&count,nullptr));
    std::vector<VkImage> images(count);
    VK_TRY(vkGetSwapchainImagesKHR(device,swap,&count,images.data()));
    targets.resize(count);
    for (uint32_t i=0; i<count; ++i) {
        targets[i].image = images[i];
        VkSemaphoreCreateInfo sem{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        VK_TRY(vkCreateSemaphore(device,&sem,nullptr,&targets[i].finished));
    }
#else
    if (!size.width || !size.height) throw std::invalid_argument("Empty offscreen target");
    targets.resize(1);
    allocateImage(targets[0],size,format,
                  VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,1);
    allocate(staging, VkDeviceSize(size.width)*size.height*4,VK_BUFFER_USAGE_TRANSFER_DST_BIT,
             VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT);
#endif
}

void Renderer::Impl::allocate(Buffer& b, VkDeviceSize bytes, VkBufferUsageFlags usage,
                              VmaAllocationCreateFlags access) {
    VkBufferCreateInfo info{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    if (commandUploads && access) {
        access = 0;
        usage |= VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    }
    info.size = b.size = bytes;
    info.usage = usage;
    VmaAllocationCreateInfo alloc{};
    alloc.usage = access ? VMA_MEMORY_USAGE_AUTO : VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
    if (access) alloc.flags = access | VMA_ALLOCATION_CREATE_MAPPED_BIT;
    VmaAllocationInfo result;
    VK_TRY(vmaCreateBuffer(allocator,&info,&alloc,&b.handle,&b.allocation,&result));
    b.mapped = result.pMappedData;
}

void Renderer::Impl::allocateImage(Target& t, VkExtent2D extent, VkFormat fmt,
                                   VkImageUsageFlags flags, uint32_t levels) {
    VkImageCreateInfo info{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    info.imageType = VK_IMAGE_TYPE_2D;
    info.format = fmt;
    info.extent = {extent.width,extent.height,1};
    info.mipLevels = levels;
    info.arrayLayers = 1;
    info.samples = VK_SAMPLE_COUNT_1_BIT;
    info.usage = flags;
    VmaAllocationCreateInfo alloc{};
    alloc.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
    VK_TRY(vmaCreateImage(allocator,&info,&alloc,&t.image,&t.allocation,nullptr));
}

VkImageView Renderer::Impl::view(VkImage image, VkFormat fmt, uint32_t levels) {
    VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    vi.image = image;
    vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
    vi.format = fmt;
    vi.subresourceRange = layers(0,levels);
    if(fmt==VK_FORMAT_D32_SFLOAT)vi.subresourceRange.aspectMask=VK_IMAGE_ASPECT_DEPTH_BIT;
    VkImageView v{};
    VK_TRY(vkCreateImageView(device,&vi,nullptr,&v));
    return v;
}

void Renderer::Impl::makePass(VkRenderPass& result, VkFormat fmt, VkImageLayout finalLayout) {
    VkAttachmentDescription attachment{};
    attachment.format = fmt;
    attachment.samples = VK_SAMPLE_COUNT_1_BIT;
    attachment.loadOp = attachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    attachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    attachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    attachment.finalLayout = finalLayout;
    VkAttachmentReference ref{0,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    VkSubpassDescription sub{};
    sub.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    sub.colorAttachmentCount = 1;
    sub.pColorAttachments = &ref;
    // Wait for previous sampling and transfer reads, including the offline screenshot.
    std::array<VkSubpassDependency,2> deps{};
    deps[0].srcSubpass = VK_SUBPASS_EXTERNAL;
    deps[0].dstSubpass = 0;
    deps[0].srcStageMask = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT |
                            VK_PIPELINE_STAGE_TRANSFER_BIT | VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    deps[0].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    deps[0].dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    deps[0].dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    deps[1].srcSubpass = 0;
    deps[1].dstSubpass = VK_SUBPASS_EXTERNAL;
    deps[1].srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    deps[1].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    deps[1].dstStageMask = VK_PIPELINE_STAGE_TRANSFER_BIT;
    deps[1].dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
    VkRenderPassCreateInfo ci{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
    VkAttachmentDescription attachments[]{attachment,attachment};
    VkAttachmentReference depthRef{1,VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
    ci.attachmentCount = 1;
    if(&result==&hdrPass){
        attachments[1].format=VK_FORMAT_D32_SFLOAT;
        attachments[1].loadOp=VK_ATTACHMENT_LOAD_OP_CLEAR;
        attachments[1].storeOp=VK_ATTACHMENT_STORE_OP_DONT_CARE;
        attachments[1].finalLayout=depthRef.layout;
        ci.attachmentCount=2;
        sub.pDepthStencilAttachment=&depthRef;
        constexpr auto tests=VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT|VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
        deps[0].srcStageMask|=tests;
        deps[0].dstStageMask|=tests;
        deps[0].srcAccessMask|=VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
        deps[0].dstAccessMask|=VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT|VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
    }
    ci.pAttachments = attachments;
    ci.subpassCount = 1;
    ci.pSubpasses = &sub;
    ci.dependencyCount = finalLayout==VK_IMAGE_LAYOUT_PRESENT_SRC_KHR ? 1 : 2;
    ci.pDependencies = deps.data();
    VK_TRY(vkCreateRenderPass(device,&ci,nullptr,&result));
}

void Renderer::Impl::framebuffer(Target& t, VkExtent2D extent, VkRenderPass pass, VkFormat fmt) {
    t.view = view(t.image,fmt);
    VkFramebufferCreateInfo ci{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
    ci.renderPass = pass;
    VkImageView views[]={t.view,depth.view};
    ci.attachmentCount = pass==hdrPass?2:1;
    ci.pAttachments = views;
    ci.width = extent.width;
    ci.height = extent.height;
    ci.layers = 1;
    VK_TRY(vkCreateFramebuffer(device,&ci,nullptr,&t.fb));
}

void Renderer::Impl::release(Target& t) {
    vkDestroyFramebuffer(device,t.fb,nullptr);
    vkDestroySemaphore(device,t.finished,nullptr);
    vkDestroyImageView(device,t.view,nullptr);
    if (t.allocation) vmaDestroyImage(allocator,t.image,t.allocation);
    t = {};
}

namespace {
constexpr auto sampledUsage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT |
                              VK_IMAGE_USAGE_SAMPLED_BIT;
constexpr uint32_t maxStars = 200000;
constexpr uint32_t maxParticles = 1048576;
constexpr uint32_t pressureBytes = 32*32*32*16;
constexpr auto sourceLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
constexpr auto destLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
constexpr auto sampledLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

void imageBarrier(VkCommandBuffer cmd, VkImage image, uint32_t first, uint32_t count,
                  VkImageLayout oldLayout, VkImageLayout newLayout) {
    VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.image = image;
    b.oldLayout = oldLayout;
    b.newLayout = newLayout;
    b.subresourceRange = layers(first,count);
    b.srcAccessMask = oldLayout==VK_IMAGE_LAYOUT_UNDEFINED ? 0 :
        (oldLayout==sourceLayout ? VK_ACCESS_TRANSFER_READ_BIT : VK_ACCESS_TRANSFER_WRITE_BIT);
    b.dstAccessMask = newLayout==destLayout ? VK_ACCESS_TRANSFER_WRITE_BIT :
        (newLayout==sourceLayout ? VK_ACCESS_TRANSFER_READ_BIT : VK_ACCESS_SHADER_READ_BIT);
    vkCmdPipelineBarrier(cmd,
        oldLayout==VK_IMAGE_LAYOUT_UNDEFINED ? VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT : VK_PIPELINE_STAGE_TRANSFER_BIT,
        newLayout==sampledLayout ? VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT : VK_PIPELINE_STAGE_TRANSFER_BIT,
        0,0,nullptr,0,nullptr,1,&b);
}

// The first level is already in TRANSFER_SRC. Each pass downsamples the previous
// level only. Texture LODs then supply several independent radii for the bloom.
void mipmaps(VkCommandBuffer cmd, VkImage image, VkExtent2D size, uint32_t count) {
    if (count > 1) imageBarrier(cmd,image,1,count-1,VK_IMAGE_LAYOUT_UNDEFINED,destLayout);
    VkOffset3D extent{int32_t(size.width),int32_t(size.height),1};
    for (uint32_t i=1; i<count; ++i) {
        VkImageBlit region{};
        region.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT,i-1,0,1};
        region.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT,i,0,1};
        region.srcOffsets[1] = extent;
        extent = {std::max(1,extent.x/2),std::max(1,extent.y/2),1};
        region.dstOffsets[1] = extent;
        vkCmdBlitImage(cmd,image,sourceLayout,image,destLayout,1,&region,VK_FILTER_LINEAR);
        imageBarrier(cmd,image,i,1,destLayout,sourceLayout);
    }
    imageBarrier(cmd,image,0,count,sourceLayout,sampledLayout);
}
}

void Renderer::Impl::writeStatic(Buffer& buffer, const void* data, size_t bytes,
                                 VkPipelineStageFlags stage, VkAccessFlags reads) {
    if (!commandUploads) {
        std::memcpy(buffer.mapped,data,bytes);
        VK_TRY(vmaFlushAllocation(allocator,buffer.allocation,0,VK_WHOLE_SIZE));
        return;
    }
    // vkCmdUpdateBuffer requires aligned offsets and sizes, up to 64 KiB.
    // Batch a few writes per submission to bound emulator transport packets.
    if (bytes%4 || bytes>buffer.size) throw std::runtime_error("Invalid GPU upload size");
    auto cmd = flights[0].commands;
    const auto* src = static_cast<const uint8_t*>(data);
    for (size_t offset=0; offset<bytes;) {
        VK_TRY(vkResetCommandBuffer(cmd,0));
        VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        VK_TRY(vkBeginCommandBuffer(cmd,&bi));
        for (int n=0; n<8 && offset<bytes; ++n) {
            const auto chunk = std::min<size_t>(65536,bytes-offset);
            vkCmdUpdateBuffer(cmd,buffer.handle,offset,chunk,src+offset);
            offset += chunk;
        }
        dependency(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_ACCESS_TRANSFER_WRITE_BIT,stage,reads);
        VK_TRY(vkEndCommandBuffer(cmd));
        VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        submit.commandBufferCount = 1;
        submit.pCommandBuffers = &cmd;
        VK_TRY(vkQueueSubmit(queue,1,&submit,VK_NULL_HANDLE));
        VK_TRY(vkQueueWaitIdle(queue));
    }
}

void Renderer::Impl::sendPixels(Target& target,VkExtent2D extent,VkFormat fmt,uint32_t levels,const std::vector<uint8_t>& pixels){
        allocateImage(target,extent,fmt,sampledUsage,levels);
        target.view = view(target.image,fmt,levels);
        Buffer transfer;
        allocate(transfer,pixels.size(),VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                 VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT);
        try {
            writeStatic(transfer,pixels.data(),pixels.size(),VK_PIPELINE_STAGE_TRANSFER_BIT,
                        VK_ACCESS_TRANSFER_READ_BIT);
            auto cmd = flights[0].commands;
            if (commandUploads) VK_TRY(vkResetCommandBuffer(cmd,0));
            VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
            bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
            VK_TRY(vkBeginCommandBuffer(cmd,&bi));
            if(&target==&globe){
                vkCmdFillBuffer(cmd,state.handle,0,VK_WHOLE_SIZE,0);
                dependency(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_ACCESS_TRANSFER_WRITE_BIT,
                           VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_ACCESS_SHADER_READ_BIT|VK_ACCESS_SHADER_WRITE_BIT);
            }
            imageBarrier(cmd,target.image,0,1,VK_IMAGE_LAYOUT_UNDEFINED,destLayout);
            VkBufferImageCopy copy{};
            copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};
            copy.imageExtent = {extent.width,extent.height,1};
            vkCmdCopyBufferToImage(cmd,transfer.handle,target.image,destLayout,1,&copy);
            imageBarrier(cmd,target.image,0,1,destLayout,sourceLayout);
            mipmaps(cmd,target.image,extent,levels);
            VK_TRY(vkEndCommandBuffer(cmd));
            VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
            submit.commandBufferCount = 1;
            submit.pCommandBuffers = &cmd;
            VK_TRY(vkQueueSubmit(queue,1,&submit,VK_NULL_HANDLE));
            VK_TRY(vkQueueWaitIdle(queue));
        } catch (...) {
            vmaDestroyBuffer(allocator,transfer.handle,transfer.allocation);
            throw;
        }
        vmaDestroyBuffer(allocator,transfer.handle,transfer.allocation);
}

void Renderer::Impl::setCity(const city::Mesh* m){
    if(m?m->identity==loadedCity.lock():!geometry.handle)return;
    VK_TRY(vkDeviceWaitIdle(device));
    for(auto b:{&geometry,&elements}){
        if(b->handle)vmaDestroyBuffer(allocator,b->handle,b->allocation);
        *b={};
    }
    release(photo);release(sunlight);
    loadedCity.reset();
    if(!m){bindCityImages();return;}
    constexpr auto write=VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT;
    allocate(geometry,m->vertices.size()*sizeof(city::Vertex),VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,write);
    allocate(elements,m->indices.size()*sizeof(uint32_t),VK_BUFFER_USAGE_INDEX_BUFFER_BIT,write);
    writeStatic(geometry,m->vertices.data(),geometry.size,VK_PIPELINE_STAGE_VERTEX_INPUT_BIT,VK_ACCESS_VERTEX_ATTRIBUTE_READ_BIT);
    writeStatic(elements,m->indices.data(),elements.size,VK_PIPELINE_STAGE_VERTEX_INPUT_BIT,VK_ACCESS_INDEX_READ_BIT);
    if(m->key<100000||m->key>200000)sendPixels(sunlight,{2048,2048},VK_FORMAT_R8G8B8A8_UNORM,1,city::visibility(*m));
    if(!m->wall.empty())sendPixels(sunlight,{1024,512},VK_FORMAT_R8G8B8A8_UNORM,10,m->wall);
    if(!m->texture.empty()){
        uint32_t n=uint32_t(std::sqrt(m->texture.size()/4));
        sendPixels(photo,{n,n},VK_FORMAT_R8G8B8A8_UNORM,1+uint32_t(std::log2(n)),m->texture);
    }
    bindCityImages();
    loadedCity=m->identity;
}

// The sky pipeline statically references the city shadow sampler even on
// other planets. Keep a valid 2D fallback before the first visit and on exit.
void Renderer::Impl::bindCityImages(){
    for(auto& flight:flights)for(int slot:{14,15}){
        auto view=(slot==14?sunlight:photo).view;
        if(slot==15&&!view)view=ellenAtlas.view?ellenAtlas.view:faceAtlas.view;
        VkDescriptorImageInfo img{sampler,view?view:sites.view,sampledLayout};
        VkWriteDescriptorSet d{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        d.dstSet=flight.set;d.dstBinding=slot;d.descriptorCount=1;
        d.descriptorType=VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        d.pImageInfo=&img;
        vkUpdateDescriptorSets(device,1,&d,0,nullptr);
    }
}

void Renderer::Impl::upload(Reader& reader) {
    constexpr VkExtent2D extent{2048,2048};
    readSprites=reader;
    auto pixels = reader("earth.rgba");
    auto lunar = reader("moon.rgba");
    if (pixels.size()!=extent.width*extent.height*2 || lunar.size()!=pixels.size())
        throw std::runtime_error("Expected two 2048×1024 RGBA8 maps");
    // The Earth alpha channel stores a simulated night-light footprint.
    // Locations and populations are from Natural Earth, not measured light.
    auto towns=reader("towns.bin");
    for(size_t i=3;i<pixels.size();i+=4)pixels[i]=0;
    std::istringstream rows(std::string(towns.begin(),towns.end()));
    std::string line;
    while(std::getline(rows,line)){
        std::istringstream row(line);
        double lat,lon,population;
        if(!(row>>lat>>lon>>population))continue;
        double x=(.5+lon/360.)*2048-.5,y=(.5-lat/180.)*1024-.5;
        double intensity=std::clamp(std::sqrt(population/2200000.),.02,1.);
        double spread=.34+.73*intensity;
        for(int j=int(y)-3;j<=int(y)+3;++j)for(int i=int(x)-3;i<=int(x)+3;++i){
            if(j<0||j>=1024)continue;
            auto& a=pixels[4*(j*2048+((i+2048)%2048))+3];
            double falloff=std::exp(-((x-i)*(x-i)+(y-j)*(y-j))/(spread*spread));
            a=uint8_t(std::min(255.,a+255.*intensity*falloff));
        }
    }
    pixels.insert(pixels.end(),lunar.begin(),lunar.end());
    lunar.clear();
    lunar.shrink_to_fit();
    auto sendMap=[&](Target& target,VkExtent2D extent,VkFormat fmt,uint32_t levels){
        sendPixels(target,extent,fmt,levels,pixels);
    };
    sendMap(globe,extent,VK_FORMAT_R8G8B8A8_SRGB,12);
    auto layers=[&](Target& image, uint32_t width, std::array<const char*,4> names, uint32_t levels){
        const size_t size=width*width/2;
        pixels.assign(4*size,0);
        for(size_t channel=0;channel<4;++channel){
            if(!names[channel])continue;
            auto bytes=reader(names[channel]);
            if(bytes.size()!=size)throw std::runtime_error("Invalid environmental raster dimensions");
            for(size_t i=0;i<size;++i)pixels[4*i+channel]=bytes[i];
        }
        sendMap(image,{width,width/2},VK_FORMAT_R8G8B8A8_UNORM,levels);
    };
    layers(relief,2048,{"earth.height","moon.height","mars.height","clouds.map"},12);
    layers(environment,1024,{"plates.map","oceans.map","vegetation.map","fauna.map"},11);
    pixels=reader("cloud-days.rgba");
    if(pixels.size()!=1024*512*4)throw std::runtime_error("Invalid MODIS sequence");
    sendMap(daily,{1024,512},VK_FORMAT_R8G8B8A8_UNORM,11);
    pixels=reader("weather.rgba");
    if(pixels.size()!=512*256*4)throw std::runtime_error("Invalid meteorology map");
    sendMap(meteorology,{512,256},VK_FORMAT_R8G8B8A8_UNORM,10);
    pixels=reader("sites.rgba");
    if(pixels.size()!=512*512*4)throw std::runtime_error("Invalid SRTM tiles");
    sendMap(sites,{512,512},VK_FORMAT_R8G8B8A8_UNORM,1);
    ellenPixels=reader("ellen.rgba.z");
    pixels=reader("onizaki.rgba");
    if(pixels.size()!=1024*1024*4)throw std::runtime_error("Invalid character atlas");
    sendMap(faceAtlas,{1024,1024},VK_FORMAT_R8G8B8A8_UNORM,11);

}

void Renderer::Impl::resize(float scale, bool taa) {
    scale = std::clamp(scale,0.20f,1.f);
    VkExtent2D extent{std::max(1u,uint32_t(std::round(size.width*scale))),
                      std::max(1u,uint32_t(std::round(size.height*scale)))};
    if (internal.width==extent.width && internal.height==extent.height && temporal==taa) return;
    if (radiance[0].image) {
        VK_TRY(vkDeviceWaitIdle(device));
        for (auto v : hdrChain) vkDestroyImageView(device,v,nullptr);
        hdrChain = {};
        for (auto& image : radiance) release(image);
        release(depth);
    }
    temporal = taa;
    historyValid = false;
    internal = extent;
    allocateImage(depth,internal,VK_FORMAT_D32_SFLOAT,VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT|VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT,1);
    depth.view=view(depth.image,VK_FORMAT_D32_SFLOAT);
    mipCount = std::min(5u,1u+uint32_t(std::log2(std::max(internal.width,internal.height))));
    // Alternate HDR targets, so the previous full-resolution linear image
    // remains available without a copy. Low profile allocates only one target.
    for (uint32_t i=0; i<(temporal?2u:1u); ++i) {
        auto& hdr = radiance[i];
        allocateImage(hdr,internal,hdrFormat,sampledUsage|VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,mipCount);
        framebuffer(hdr,internal,hdrPass,hdrFormat);
        hdrChain[i] = view(hdr.image,hdrFormat,mipCount);
    }
    for (uint32_t i=0; i<flights.size(); ++i) {
        for (uint32_t slot : {3,6}) {
            uint32_t index = temporal ? (slot==3 ? i : 1-i) : 0;
            VkDescriptorImageInfo info{sampler,hdrChain[index],sampledLayout};
            VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
            write.dstSet = flights[i].set;
            write.dstBinding = slot;
            write.descriptorCount = 1;
            write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
            write.pImageInfo = &info;
            vkUpdateDescriptorSets(device,1,&write,0,nullptr);
        }
    }
}

void Renderer::Impl::setupDescriptors() {
    constexpr auto ubo = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    constexpr auto ssbo = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    constexpr auto tex = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    const VkDescriptorType types[]{ubo,ssbo,ssbo,tex,tex,ssbo,tex,ubo,tex,tex,tex,ssbo,tex,tex,tex,tex};
    VkDescriptorSetLayoutBinding bindings[16]{};
    for (uint32_t i=0;i<16;++i)
        bindings[i] = {i,types[i],1,VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT |
                                      VK_SHADER_STAGE_COMPUTE_BIT,nullptr};
    VkDescriptorSetLayoutCreateInfo ci{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    ci.bindingCount = 16;
    ci.pBindings = bindings;
    VK_TRY(vkCreateDescriptorSetLayout(device,&ci,nullptr,&descriptors));
    VkPipelineLayoutCreateInfo li{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    li.setLayoutCount = 1;
    li.pSetLayouts = &descriptors;
    VK_TRY(vkCreatePipelineLayout(device,&li,nullptr,&layout));
    constexpr uint32_t n = 2;
    VkDescriptorPoolSize sizes[]{{ubo,2*n},{ssbo,4*n},{tex,10*n}};
    VkDescriptorPoolCreateInfo pi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    pi.poolSizeCount = 3;
    pi.pPoolSizes = sizes;
    pi.maxSets = n;
    VK_TRY(vkCreateDescriptorPool(device,&pi,nullptr,&pool));
    VkSamplerCreateInfo si{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    si.magFilter = si.minFilter = VK_FILTER_LINEAR;
    si.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    si.addressModeU = si.addressModeV = si.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    si.maxLod = VK_LOD_CLAMP_NONE;
    VK_TRY(vkCreateSampler(device,&si,nullptr,&sampler));
    si.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    VK_TRY(vkCreateSampler(device,&si,nullptr,&globeSampler));
    for (auto& f : flights) {
        VkDescriptorSetAllocateInfo ai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        ai.descriptorPool = pool;
        ai.pSetLayouts = &descriptors;
        ai.descriptorSetCount = 1;
        VK_TRY(vkAllocateDescriptorSets(device,&ai,&f.set));
        const Buffer* buffers[] = {&f.uniform,&state,&pressure,nullptr,nullptr,&stars,nullptr,&f.previous,nullptr,nullptr,nullptr,&f.water,nullptr,nullptr};
        for (uint32_t i : {0,1,2,4,5,7,8,9,10,11,12,13}) {
            VkDescriptorBufferInfo buf{};
            if (buffers[i]) buf = {buffers[i]->handle,0,buffers[i]->size};
            VkDescriptorImageInfo img{globeSampler,i==13?sites.view:i==12?meteorology.view:i==10?daily.view:i==9?environment.view:i==8?relief.view:globe.view,sampledLayout};
            VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
            write.dstSet = f.set;
            write.dstBinding = i;
            write.descriptorCount = 1;
            write.descriptorType = types[i];
            write.pBufferInfo = &buf;
            write.pImageInfo = &img;
            vkUpdateDescriptorSets(device,1,&write,0,nullptr);
        }
    }
}

void Renderer::Impl::pipelines(Reader& reader) {
    std::vector<VkShaderModule> modules;
    auto shader = [&](const char* file, VkShaderStageFlagBits type) {
        auto bytes = reader(file);
        if (bytes.empty() || bytes.size()%4) throw std::runtime_error(std::string("Bad shader: ")+file);
        VkShaderModuleCreateInfo ci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
        ci.codeSize = bytes.size();
        ci.pCode = reinterpret_cast<const uint32_t*>(bytes.data());
        VkPipelineShaderStageCreateInfo stage{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};
        stage.stage = type;
        stage.pName = "main";
        VK_TRY(vkCreateShaderModule(device,&ci,nullptr,&stage.module));
        modules.push_back(stage.module);
        return stage;
    };
    auto compute = [&](VkPipeline& pipeline, const char* name) {
        VkComputePipelineCreateInfo ci{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        ci.stage = shader(name,VK_SHADER_STAGE_COMPUTE_BIT);
        ci.layout = layout;
        VK_TRY(vkCreateComputePipelines(device,VK_NULL_HANDLE,1,&ci,nullptr,&pipeline));
    };
    auto graphics = [&](VkPipeline& pipeline, VkRenderPass pass, const char* vert, const char* frag,
                        bool blend=false) {
        VkPipelineShaderStageCreateInfo stages[]{shader(vert,VK_SHADER_STAGE_VERTEX_BIT),
                                                 shader(frag,VK_SHADER_STAGE_FRAGMENT_BIT)};
        VkPipelineVertexInputStateCreateInfo vertex{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
        VkPipelineInputAssemblyStateCreateInfo assembly{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
        assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkPipelineViewportStateCreateInfo viewport{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
        viewport.viewportCount = viewport.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo raster{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
        raster.lineWidth = 1;
        VkPipelineMultisampleStateCreateInfo samples{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
        samples.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        VkPipelineColorBlendAttachmentState ba{};
        ba.blendEnable = blend;
        ba.srcColorBlendFactor = VK_BLEND_FACTOR_DST_ALPHA;
        ba.dstColorBlendFactor = VK_BLEND_FACTOR_ONE;
        ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        if(&pipeline==&nebulae){
            // The deep-sky pass emits integrated radiance and extinction.
            ba.srcColorBlendFactor=VK_BLEND_FACTOR_ONE;
            ba.dstColorBlendFactor=VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        }
        ba.colorWriteMask = 15;
        VkPipelineColorBlendStateCreateInfo color{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
        color.attachmentCount = 1;
        color.pAttachments = &ba;
        VkDynamicState dynamic[]{VK_DYNAMIC_STATE_VIEWPORT,VK_DYNAMIC_STATE_SCISSOR};
        VkPipelineDynamicStateCreateInfo dyn{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
        dyn.dynamicStateCount = 2;
        dyn.pDynamicStates = dynamic;
        VkGraphicsPipelineCreateInfo ci{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
        ci.stageCount = 2;
        ci.pStages = stages;
        VkPipelineDepthStencilStateCreateInfo test{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
        VkVertexInputBindingDescription stream{0,sizeof(city::Vertex),VK_VERTEX_INPUT_RATE_VERTEX};
        VkVertexInputAttributeDescription fields[]={{0,0,VK_FORMAT_R32G32B32_SFLOAT,0},
            {1,0,VK_FORMAT_R32G32_SFLOAT,12},{2,0,VK_FORMAT_R32_UINT,20},{3,0,VK_FORMAT_R8G8B8A8_UINT,24}};
        if(&pipeline==&paper){
            test.depthTestEnable=VK_TRUE;
            test.depthCompareOp=VK_COMPARE_OP_GREATER;
            ba.srcColorBlendFactor=VK_BLEND_FACTOR_SRC_ALPHA;
            ba.dstColorBlendFactor=VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
            // Attenuate the backdrop blur mask by the paper silhouette.
            ba.srcAlphaBlendFactor=VK_BLEND_FACTOR_ZERO;
            ba.dstAlphaBlendFactor=VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        }
        if(&pipeline==&buildings){
            test.depthTestEnable=test.depthWriteEnable=VK_TRUE;
            test.depthCompareOp=VK_COMPARE_OP_GREATER;
            vertex.vertexBindingDescriptionCount=1;
            vertex.pVertexBindingDescriptions=&stream;
            vertex.vertexAttributeDescriptionCount=4;
            vertex.pVertexAttributeDescriptions=fields;
        }
        VkVertexInputAttributeDescription modelFields[]={{0,0,VK_FORMAT_R32G32B32_SFLOAT,0},
            {1,0,VK_FORMAT_R32G32_SFLOAT,12},{2,0,VK_FORMAT_R32_UINT,20},
            {3,0,VK_FORMAT_R32G32B32_SFLOAT,24},{4,0,VK_FORMAT_R32_SFLOAT,36}};
        if(&pipeline==&figure||&pipeline==&edges){
            stream.stride=sizeof(atelier::Sample);
            test.depthTestEnable=test.depthWriteEnable=VK_TRUE;
            test.depthCompareOp=VK_COMPARE_OP_GREATER_OR_EQUAL;
            vertex.vertexBindingDescriptionCount=1;
            vertex.pVertexBindingDescriptions=&stream;
            vertex.vertexAttributeDescriptionCount=5;
            vertex.pVertexAttributeDescriptions=modelFields;
            if(&pipeline==&edges)assembly.topology=VK_PRIMITIVE_TOPOLOGY_LINE_LIST;
        }
        ci.pDepthStencilState=&test;
        ci.pVertexInputState = &vertex;
        ci.pInputAssemblyState = &assembly;
        ci.pViewportState = &viewport;
        ci.pRasterizationState = &raster;
        ci.pMultisampleState = &samples;
        ci.pColorBlendState = &color;
        ci.pDynamicState = &dyn;
        ci.layout = layout;
        ci.renderPass = pass;
        VK_TRY(vkCreateGraphicsPipelines(device,VK_NULL_HANDLE,1,&ci,nullptr,&pipeline));
    };
    try {
        compute(density,"density.comp.spv");
        compute(update,"particles.comp.spv");
        graphics(scene,hdrPass,"fullscreen.vert.spv","scene.frag.spv");
        graphics(nebulae,hdrPass,"fullscreen.vert.spv","nebulae.frag.spv",true);
        graphics(backdrop,hdrPass,"fullscreen.vert.spv","studio.frag.spv");
        graphics(figure,hdrPass,"model.vert.spv","model.frag.spv");
        graphics(edges,hdrPass,"model.vert.spv","model.frag.spv");
        graphics(buildings,hdrPass,"city.vert.spv","city.frag.spv");
        graphics(paper,hdrPass,"paper.vert.spv","paper.frag.spv",true);
        graphics(skies,hdrPass,"fullscreen.vert.spv","skies.frag.spv");
        graphics(landscape,hdrPass,"fullscreen.vert.spv","landscape.frag.spv");
        graphics(grid,hdrPass,"grid.vert.spv","grid.frag.spv",true);
        graphics(particles,hdrPass,"particles.vert.spv","particles.frag.spv",true);
        graphics(post,outputPass,"fullscreen.vert.spv","post.frag.spv");
    } catch (...) {
        for (auto m : modules) vkDestroyShaderModule(device,m,nullptr);
        throw;
    }
    for (auto m : modules) vkDestroyShaderModule(device,m,nullptr);
}

void Renderer::Impl::init(ANativeWindow* window, Reader& reader, uint32_t w, uint32_t h) {
    size = {w,h};
    selectDevice(window);
    surfaceImages(window);
    makePass(hdrPass,hdrFormat,sourceLayout);
    makePass(outputPass,format,surface ? VK_IMAGE_LAYOUT_PRESENT_SRC_KHR : sourceLayout);
    for (auto& t : targets) framebuffer(t,size,outputPass,format);
    VkCommandPoolCreateInfo poolInfo{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    poolInfo.queueFamilyIndex = family;
    VK_TRY(vkCreateCommandPool(device,&poolInfo,nullptr,&commandPool));
    constexpr auto write = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT;
    for (auto& f : flights) {
        VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        ai.commandPool = commandPool;
        ai.commandBufferCount = 1;
        ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        VK_TRY(vkAllocateCommandBuffers(device,&ai,&f.commands));
        VkFenceCreateInfo fi{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
        fi.flags = VK_FENCE_CREATE_SIGNALED_BIT;
        VK_TRY(vkCreateFence(device,&fi,nullptr,&f.fence));
        VkSemaphoreCreateInfo si{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        VK_TRY(vkCreateSemaphore(device,&si,nullptr,&f.acquired));
        allocate(f.uniform,sizeof(UniformFrame),VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,write);
        allocate(f.previous,sizeof(UniformFrame),VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,write);
        allocate(f.water,sizeof(WaterGrid),VK_BUFFER_USAGE_STORAGE_BUFFER_BIT|VK_BUFFER_USAGE_TRANSFER_DST_BIT,write);
        allocate(f.indirect,sizeof(VkDrawIndirectCommand),VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT,write);
    }
    constexpr auto simulation = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT
                              | VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    allocate(state,maxParticles*32,simulation);
    allocate(pressure,pressureBytes,simulation);
    allocate(stars,maxStars*sizeof(Star),VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,write);
    // Same two triangles per segment, sharing both diagonal vertices. Each
    // instance reuses this 2.25 KiB index buffer for a different grid line.
    uint16_t indices[192*6];
    constexpr uint16_t corners[]={0,1,2,2,1,3};
    for(int i=0;i<192*6;i++)indices[i]=4*(i/6)+corners[i%6];
    allocate(gridIndices,sizeof(indices),VK_BUFFER_USAGE_INDEX_BUFFER_BIT|VK_BUFFER_USAGE_TRANSFER_DST_BIT,write);
    writeStatic(gridIndices,indices,sizeof(indices),VK_PIPELINE_STAGE_VERTEX_INPUT_BIT,VK_ACCESS_INDEX_READ_BIT);
    upload(reader);
    setupDescriptors();
    bindCityImages();
    pipelines(reader);
}

Renderer::Impl::~Impl() {
    if (device) {
        vkDeviceWaitIdle(device);
        vkDestroyCommandPool(device,commandPool,nullptr);
        for (auto p : {scene,skies,buildings,paper,backdrop,figure,edges,landscape,nebulae,grid,particles,post,density,update}) vkDestroyPipeline(device,p,nullptr);
        vkDestroyPipelineLayout(device,layout,nullptr);
        vkDestroyDescriptorPool(device,pool,nullptr);
        vkDestroyDescriptorSetLayout(device,descriptors,nullptr);
        vkDestroySampler(device,sampler,nullptr);
        vkDestroySampler(device,globeSampler,nullptr);
        for (auto v : hdrChain) vkDestroyImageView(device,v,nullptr);
        for (auto& image : radiance) release(image);
        release(depth);
        release(photo);release(sunlight);release(faceAtlas);release(ellenAtlas);release(globe); release(relief); release(environment); release(daily); release(meteorology); release(sites);
        for (auto& t : targets) release(t);
        vkDestroyRenderPass(device,hdrPass,nullptr);
        vkDestroyRenderPass(device,outputPass,nullptr);
        for (auto& f : flights) {
            vkDestroySemaphore(device,f.acquired,nullptr);
            vkDestroyFence(device,f.fence,nullptr);
            if (f.uniform.handle) vmaDestroyBuffer(allocator,f.uniform.handle,f.uniform.allocation);
            if (f.previous.handle) vmaDestroyBuffer(allocator,f.previous.handle,f.previous.allocation);
            if (f.model.handle) vmaDestroyBuffer(allocator,f.model.handle,f.model.allocation);
            if (f.water.handle) vmaDestroyBuffer(allocator,f.water.handle,f.water.allocation);
            if (f.indirect.handle) vmaDestroyBuffer(allocator,f.indirect.handle,f.indirect.allocation);
        }
        for (auto b : {state,pressure,stars,staging,gridIndices,geometry,elements})
            if (b.handle) vmaDestroyBuffer(allocator,b.handle,b.allocation);
        if (allocator) vmaDestroyAllocator(allocator);
        if (swap) vkDestroySwapchainKHR(device,swap,nullptr);
        vkDestroyDevice(device,nullptr);
    }
    if (surface) vkDestroySurfaceKHR(instance,surface,nullptr);
    if (instance) vkDestroyInstance(instance,nullptr);
}

void Renderer::Impl::record(Flight& flight, uint32_t image, const Frame& frame) {
    auto cmd = flight.commands;
    VK_TRY(vkResetCommandBuffer(cmd,0));
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    VK_TRY(vkBeginCommandBuffer(cmd,&bi));
    if (commandUploads) {
        VkDrawIndirectCommand draw{6,frame.counts[0]+frame.counts[1],0,0};
        if(frame.water){
            auto* bytes=reinterpret_cast<const uint8_t*>(frame.water);
            for(size_t offset=0;offset<sizeof(WaterGrid);offset+=65536)
                vkCmdUpdateBuffer(cmd,flight.water.handle,offset,std::min<size_t>(65536,sizeof(WaterGrid)-offset),bytes+offset);
        }
        if(frame.portrait){
            auto updateModel=[&](size_t base,const void* data,size_t bytes){
                for(size_t pos=0;pos<bytes;pos+=65536)
                    vkCmdUpdateBuffer(cmd,flight.model.handle,base+pos,std::min<size_t>(65536,bytes-pos),
                                      static_cast<const uint8_t*>(data)+pos);
            };
            auto& model=*frame.portrait;
            updateModel(0,model.samples.data(),model.vertexBytes());
            updateModel(model.vertexBytes(),model.order.data(),model.bytes()-model.vertexBytes());
            dependency(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_ACCESS_TRANSFER_WRITE_BIT,
                VK_PIPELINE_STAGE_VERTEX_INPUT_BIT,VK_ACCESS_VERTEX_ATTRIBUTE_READ_BIT|VK_ACCESS_INDEX_READ_BIT);
        }
        vkCmdUpdateBuffer(cmd,flight.uniform.handle,0,sizeof(UniformFrame),&frame);
        vkCmdUpdateBuffer(cmd,flight.previous.handle,0,sizeof previousFrame,&previousFrame);
        vkCmdUpdateBuffer(cmd,flight.indirect.handle,0,sizeof draw,&draw);
        dependency(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_ACCESS_TRANSFER_WRITE_BIT,
                   VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_VERTEX_SHADER_BIT |
                   VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_DRAW_INDIRECT_BIT,
                   VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_UNIFORM_READ_BIT | VK_ACCESS_INDIRECT_COMMAND_READ_BIT);
    }
    const uint32_t current = temporal ? serial%2 : 0;
    auto& hdr = radiance[current];
    if (temporal && !historyValid)
        imageBarrier(cmd,radiance[1-current].image,0,mipCount,VK_IMAGE_LAYOUT_UNDEFINED,sampledLayout);
    const uint32_t num = frame.counts[0];
    constexpr auto cs = VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT;
    constexpr auto vs = VK_PIPELINE_STAGE_VERTEX_SHADER_BIT;
    constexpr auto transfer = VK_PIPELINE_STAGE_TRANSFER_BIT;
    constexpr auto rw = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
    if (num) {
        vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,layout,0,1,&flight.set,0,nullptr);
        // Simulation state persists across frames. Its next update must wait
        // until all billboards have consumed the last integrated positions.
        dependency(cmd,cs|vs,VK_ACCESS_SHADER_WRITE_BIT,cs|transfer,rw|VK_ACCESS_TRANSFER_WRITE_BIT);
        if (frame.state[0]==0) {
            vkCmdFillBuffer(cmd,pressure.handle,0,VK_WHOLE_SIZE,0);
            dependency(cmd,transfer,VK_ACCESS_TRANSFER_WRITE_BIT,cs,rw);
            vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,density);
            vkCmdDispatch(cmd,(num+127)/128,1,1);
            dependency(cmd,cs,VK_ACCESS_SHADER_WRITE_BIT,cs,rw);
        }
        vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,update);
        vkCmdDispatch(cmd,(num+127)/128,1,1);
        dependency(cmd,cs,VK_ACCESS_SHADER_WRITE_BIT,vs,VK_ACCESS_SHADER_READ_BIT);
    }
    vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,layout,0,1,&flight.set,0,nullptr);
    auto begin = [&](VkRenderPass pass, VkFramebuffer fb, VkExtent2D extent) {
        VkRenderPassBeginInfo info{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
        info.renderPass = pass;
        info.framebuffer = fb;
        info.renderArea.extent = extent;
        VkClearValue clear[2]{};
        if(pass==hdrPass){info.clearValueCount=2;info.pClearValues=clear;}
        vkCmdBeginRenderPass(cmd,&info,VK_SUBPASS_CONTENTS_INLINE);
        VkViewport viewport{0,0,float(extent.width),float(extent.height),0,1};
        vkCmdSetViewport(cmd,0,1,&viewport);
        vkCmdSetScissor(cmd,0,1,&info.renderArea);
    };
    begin(hdrPass,hdr.fb,internal);
    vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,frame.portrait?backdrop:frame.sky[0]>0?skies:frame.water?landscape:scene);
    vkCmdDraw(cmd,3,1,0,0);
    if(frame.portrait){
        const auto& m=*frame.portrait;
        VkDeviceSize offset=0;
        vkCmdBindVertexBuffers(cmd,0,1,&flight.model.handle,&offset);
        vkCmdBindIndexBuffer(cmd,flight.model.handle,m.vertexBytes(),VK_INDEX_TYPE_UINT32);
        vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,figure);
        vkCmdDrawIndexed(cmd,m.solid,1,0,0,0);
        if(m.order.size()>m.solid){
            vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,edges);
            vkCmdDrawIndexed(cmd,uint32_t(m.order.size()-m.solid),1,m.solid,0,1);
        }
    }
    if(frame.cityMesh && frame.transit[1]<7000.f){
        vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,buildings);
        VkDeviceSize offset=0;
        vkCmdBindVertexBuffers(cmd,0,1,&geometry.handle,&offset);
        vkCmdBindIndexBuffer(cmd,elements.handle,0,VK_INDEX_TYPE_UINT32);
        vkCmdDrawIndexed(cmd,uint32_t(frame.cityMesh->indices.size()),1,0,0,0);
        if(frame.geoView[3]>0.f){
            vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,paper);
            vkCmdDraw(cmd,6,4,0,0);
        }
    }
    if (frame.counts[2]) {
        vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,grid);
        vkCmdBindIndexBuffer(cmd,gridIndices.handle,0,VK_INDEX_TYPE_UINT16);
        vkCmdDrawIndexed(cmd,192*6,258,0,0,0);
    }
    if (num || frame.counts[1] || (!frame.cityMesh&&frame.transit[0]>0)) {
        vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,particles);
        vkCmdDrawIndirect(cmd,flight.indirect.handle,0,1,sizeof(VkDrawIndirectCommand));
        if(!frame.cityMesh&&(frame.transit[0]>0||frame.transit[1]>0))
            vkCmdDraw(cmd,6,std::min(128u,uint32_t(frame.transit[0]))+48u*std::min(24u,uint32_t(frame.transit[1])),0,num+frame.counts[1]);
    }
    if(frame.nebula[0]>0){
        vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,nebulae);
        vkCmdDraw(cmd,3,1,0,0);
    }
    vkCmdEndRenderPass(cmd);
    mipmaps(cmd,hdr.image,internal,mipCount);
    begin(outputPass,targets[image].fb,size);
    vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,post);
    vkCmdDraw(cmd,3,1,0,0);
    vkCmdEndRenderPass(cmd);
#ifndef __ANDROID__
    dependency(cmd,transfer,VK_ACCESS_TRANSFER_WRITE_BIT,transfer,VK_ACCESS_TRANSFER_WRITE_BIT);
    VkBufferImageCopy copy{};
    copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};
    copy.imageExtent = {size.width,size.height,1};
    vkCmdCopyImageToBuffer(cmd,targets[0].image,sourceLayout,staging.handle,1,&copy);
    dependency(cmd,transfer,VK_ACCESS_TRANSFER_WRITE_BIT,VK_PIPELINE_STAGE_HOST_BIT,VK_ACCESS_HOST_READ_BIT);
#endif
    VK_TRY(vkEndCommandBuffer(cmd));
}

bool Renderer::Impl::draw(const Frame& given, float scale) {
    const bool useEllen=given.portrait&&given.portrait->ellen;
    if(useEllen!=bool(ellenAtlas.view)){
        VK_TRY(vkDeviceWaitIdle(device));
        if(useEllen){
            std::vector<uint8_t> rgba(4096*4096*4);
            uLongf n=rgba.size();
            if(uncompress(rgba.data(),&n,ellenPixels.data(),ellenPixels.size())!=Z_OK||n!=rgba.size())
                throw std::runtime_error("Invalid Ellen atlas");
            sendPixels(ellenAtlas,{4096,4096},VK_FORMAT_R8G8B8A8_UNORM,13,rgba);
        }else release(ellenAtlas);
        bindCityImages();
    }
    setCity(given.cityMesh);
    // Only generated streets use the paper cast. Their photo slot is otherwise
    // empty. Allocate on first street entry and release with this district.
    if(given.cityMesh && given.geoView[3]>0.f && !photo.view){
        VK_TRY(vkDeviceWaitIdle(device));
        auto pixels=readSprites("reparto.rgba.z");
        std::vector<uint8_t> raw(4032*3920*4);
        uLongf n=raw.size();
        if(uncompress(raw.data(),&n,pixels.data(),pixels.size())!=Z_OK||n!=raw.size())
            throw std::runtime_error("Invalid character frames");
        sendPixels(photo,{4032,3920},VK_FORMAT_R8G8B8A8_UNORM,4,raw);
        bindCityImages();
    }
    resize(scale,given.state[3]!=0);
    Flight& flight = flights[serial % flights.size()];
    VK_TRY(vkWaitForFences(device,1,&flight.fence,VK_TRUE,UINT64_MAX));
    // Only mutate the buffer belonging to the completed flight. No device-wide
    // wait when changing pose, garment, or view.
    auto& model=flight.model;
    if(model.handle&&(!given.portrait||given.portrait->bytes()>model.size)){
        vmaDestroyBuffer(allocator,model.handle,model.allocation);
        model={};
    }
    if(given.portrait){
        const auto& src=*given.portrait;
        if(!model.handle)allocate(model,(src.bytes()+65535)&~size_t(65535),
            VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
            VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT);
        if(!commandUploads){
            std::memcpy(model.mapped,src.samples.data(),src.vertexBytes());
            std::memcpy(static_cast<uint8_t*>(model.mapped)+src.vertexBytes(),
                        src.order.data(),src.bytes()-src.vertexBytes());
            VK_TRY(vmaFlushAllocation(allocator,model.allocation,0,VK_WHOLE_SIZE));
        }
    }
    uint32_t image = 0;
    if (swap) {
        VkResult acquired = vkAcquireNextImageKHR(device,swap,UINT64_MAX,flight.acquired,VK_NULL_HANDLE,&image);
        if (acquired==VK_ERROR_OUT_OF_DATE_KHR || acquired==VK_ERROR_SURFACE_LOST_KHR) return false;
        if (acquired!=VK_SUBOPTIMAL_KHR) check(acquired,"acquire");
    }
    auto frame = given;
    frame.screen[0] = float(internal.width);
    frame.screen[1] = float(internal.height);
    frame.counts[0] = std::min(frame.counts[0],maxParticles);
    uint32_t firstStar=std::min(loadedStars,uint32_t(frame.geoView[3]));
    frame.counts[1] = std::min(frame.counts[1],loadedStars-firstStar);
    if (!serial) frame.state[1] = 1;
    if (!historyValid || frame.state[1]) previousFrame.screen[0] = 0;
    if (!commandUploads) {
        if(frame.water){
            std::memcpy(flight.water.mapped,frame.water,sizeof(WaterGrid));
            VK_TRY(vmaFlushAllocation(allocator,flight.water.allocation,0,VK_WHOLE_SIZE));
        }
        std::memcpy(flight.uniform.mapped,&frame,sizeof(UniformFrame));
        std::memcpy(flight.previous.mapped,&previousFrame,sizeof previousFrame);
        VK_TRY(vmaFlushAllocation(allocator,flight.previous.allocation,0,VK_WHOLE_SIZE));
        VkDrawIndirectCommand draw{6,frame.counts[0]+frame.counts[1],0,0};
        std::memcpy(flight.indirect.mapped,&draw,sizeof draw);
        VK_TRY(vmaFlushAllocation(allocator,flight.uniform.allocation,0,VK_WHOLE_SIZE));
        VK_TRY(vmaFlushAllocation(allocator,flight.indirect.allocation,0,VK_WHOLE_SIZE));
    }
    record(flight,image,frame);
    VkSubmitInfo info{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    info.commandBufferCount = 1;
    info.pCommandBuffers = &flight.commands;
    VkPipelineStageFlags wait = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    if (swap) {
        info.waitSemaphoreCount = 1;
        info.pWaitSemaphores = &flight.acquired;
        info.pWaitDstStageMask = &wait;
        info.signalSemaphoreCount = 1;
        // The signalled semaphore belongs to this swapchain image. Only
        // reacquiring that image guarantees presentation has consumed it.
        info.pSignalSemaphores = &targets[image].finished;
    }
    VK_TRY(vkResetFences(device,1,&flight.fence));
    VK_TRY(vkQueueSubmit(queue,1,&info,flight.fence));
    previousFrame = frame;
    historyValid = temporal;
    ++serial;
    if (swap) {
        VkPresentInfoKHR pi{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
        pi.waitSemaphoreCount = 1;
        pi.pWaitSemaphores = &targets[image].finished;
        pi.swapchainCount = 1;
        pi.pSwapchains = &swap;
        pi.pImageIndices = &image;
        VkResult result = vkQueuePresentKHR(queue,&pi);
        if (result==VK_ERROR_OUT_OF_DATE_KHR || result==VK_ERROR_SURFACE_LOST_KHR) return false;
        if (result!=VK_SUBOPTIMAL_KHR) check(result,"present");
    }
    return true;
}

Renderer::Renderer(ANativeWindow* window, Reader reader, uint32_t w, uint32_t h)
    : impl(std::make_unique<Impl>()) {
    impl->init(window,reader,w,h);
}

Renderer::~Renderer() = default;
uint32_t Renderer::width() const { return impl->size.width; }
uint32_t Renderer::height() const { return impl->size.height; }
const std::string& Renderer::deviceName() const { return impl->name; }
uint64_t Renderer::allocatedBytes() const {
    VmaTotalStatistics stats{};
    vmaCalculateStatistics(impl->allocator,&stats);
    return stats.total.statistics.allocationBytes;
}
void Renderer::setStars(const std::vector<Star>& stars) {
    if (stars.size() > maxStars) throw std::out_of_range("Star catalog exceeds GPU capacity");
    VK_TRY(vkDeviceWaitIdle(impl->device));
    impl->loadedStars = uint32_t(stars.size());
    if (!stars.empty()) {
        impl->writeStatic(impl->stars,stars.data(),stars.size()*sizeof(Star),
                           VK_PIPELINE_STAGE_VERTEX_SHADER_BIT,VK_ACCESS_SHADER_READ_BIT);
    }
}
bool Renderer::draw(const Frame& frame, float scale) { return impl->draw(frame,scale); }
#ifndef __ANDROID__
std::vector<uint8_t> Renderer::readback() {
    if (!impl->serial) throw std::runtime_error("Render a frame before readback");
    VK_TRY(vkQueueWaitIdle(impl->queue));
    VK_TRY(vmaInvalidateAllocation(impl->allocator,impl->staging.allocation,0,VK_WHOLE_SIZE));
    auto bytes = static_cast<uint8_t*>(impl->staging.mapped);
    return {bytes,bytes+impl->staging.size};
}

std::vector<float> Renderer::readParticles(uint32_t count) {
    if (!impl->serial || count==0 || count>maxParticles)
        throw std::invalid_argument("Invalid particle readback");
    VK_TRY(vkQueueWaitIdle(impl->queue));
    std::vector<float> result(count*8);
    Buffer dst;
    impl->allocate(dst,result.size()*sizeof(float),VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                   VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT);
    try {
        VkCommandBuffer cmd = impl->flights[0].commands;
        VK_TRY(vkResetCommandBuffer(cmd,0));
        VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        VK_TRY(vkBeginCommandBuffer(cmd,&bi));
        dependency(cmd,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_ACCESS_SHADER_WRITE_BIT,
                   VK_PIPELINE_STAGE_TRANSFER_BIT,VK_ACCESS_TRANSFER_READ_BIT);
        VkBufferCopy copy{0,0,dst.size};
        vkCmdCopyBuffer(cmd,impl->state.handle,dst.handle,1,&copy);
        dependency(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_ACCESS_TRANSFER_WRITE_BIT,
                   VK_PIPELINE_STAGE_HOST_BIT,VK_ACCESS_HOST_READ_BIT);
        VK_TRY(vkEndCommandBuffer(cmd));
        VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        si.commandBufferCount = 1;
        si.pCommandBuffers = &cmd;
        VK_TRY(vkQueueSubmit(impl->queue,1,&si,VK_NULL_HANDLE));
        VK_TRY(vkQueueWaitIdle(impl->queue));
        VK_TRY(vmaInvalidateAllocation(impl->allocator,dst.allocation,0,VK_WHOLE_SIZE));
        std::memcpy(result.data(),dst.mapped,dst.size);
    } catch (...) {
        vmaDestroyBuffer(impl->allocator,dst.handle,dst.allocation);
        throw;
    }
    vmaDestroyBuffer(impl->allocator,dst.handle,dst.allocation);
    return result;
}
#endif
