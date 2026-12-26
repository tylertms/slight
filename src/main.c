#include <stdint.h>
#include <stdio.h>

#define SDL_MAIN_USE_CALLBACKS
#include <SDL3/SDL_main.h>
#include <SDL3/SDL.h>
#include <SDL3_shadercross/SDL_shadercross.h>

typedef struct Slight {
    SDL_Window* window;
    SDL_GPUDevice* gpuDevice;
    uint32_t width, height;
    SDL_GPUGraphicsPipeline* pipeline;
} Slight;

SDL_AppResult SDL_AppInit(void** state, int argc, char** argv) {
    Slight* slight = *state = SDL_calloc(1, sizeof(Slight));
    if (*state == NULL) {
        SDL_LogError(SDL_LOG_PRIORITY_CRITICAL, "Failed to allocate slight state. %s\n", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    slight->window = SDL_CreateWindow("slight", 960, 540, SDL_WINDOW_RESIZABLE);
    slight->gpuDevice = SDL_CreateGPUDevice(SDL_ShaderCross_GetSPIRVShaderFormats(), true, NULL);
    if (slight->window == NULL || slight->gpuDevice == NULL) {
        SDL_LogError(SDL_LOG_PRIORITY_CRITICAL, "Failed to initialize window or GPU device. %s\n", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    if (!SDL_ClaimWindowForGPUDevice(slight->gpuDevice, slight->window)) {
        SDL_LogError(SDL_LOG_PRIORITY_CRITICAL, "Failed to claim window for GPU device. %s\n", SDL_GetError());
        return SDL_APP_FAILURE;
    };

    size_t vertexShaderCodeSize;
    void* vertexShaderCode = SDL_LoadFile("./build/main.vert.spv", &vertexShaderCodeSize);
    if (vertexShaderCode == NULL) {
        SDL_LogError(SDL_LOG_PRIORITY_CRITICAL, "Failed to load vertex shader file. %s\n", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    SDL_ShaderCross_SPIRV_Info vertexShaderInfo = {0};
    vertexShaderInfo.bytecode = (uint8_t*)vertexShaderCode;
    vertexShaderInfo.bytecode_size = vertexShaderCodeSize;
    vertexShaderInfo.entrypoint = "main";
    vertexShaderInfo.shader_stage = SDL_SHADERCROSS_SHADERSTAGE_VERTEX;

    SDL_ShaderCross_GraphicsShaderMetadata* vertexShaderMetadata = SDL_ShaderCross_ReflectGraphicsSPIRV((uint8_t*)vertexShaderCode, vertexShaderCodeSize, 0);
    SDL_GPUShader* vertexShader = SDL_ShaderCross_CompileGraphicsShaderFromSPIRV(slight->gpuDevice, &vertexShaderInfo, &vertexShaderMetadata->resource_info, 0);
    if (vertexShader == NULL) {
        SDL_LogError(SDL_LOG_PRIORITY_CRITICAL, "Failed to create vertex shader. %s\n", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    SDL_free(vertexShaderCode);
    SDL_free(vertexShaderMetadata);

    size_t fragmentShaderCodeSize;
    void* fragmentShaderCode = SDL_LoadFile("./build/main.frag.spv", &fragmentShaderCodeSize);
    if (fragmentShaderCode == NULL) {
        SDL_LogError(SDL_LOG_PRIORITY_CRITICAL, "Failed to load fragment shader file. %s\n", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    SDL_ShaderCross_SPIRV_Info fragmentShaderInfo = {0};
    fragmentShaderInfo.bytecode = (uint8_t*)fragmentShaderCode;
    fragmentShaderInfo.bytecode_size = fragmentShaderCodeSize;
    fragmentShaderInfo.entrypoint = "main";
    fragmentShaderInfo.shader_stage = SDL_SHADERCROSS_SHADERSTAGE_FRAGMENT;

    SDL_ShaderCross_GraphicsShaderMetadata* fragmentShaderMetadata = SDL_ShaderCross_ReflectGraphicsSPIRV((uint8_t*)fragmentShaderCode, fragmentShaderCodeSize, 0);
    SDL_GPUShader* fragmentShader = SDL_ShaderCross_CompileGraphicsShaderFromSPIRV(slight->gpuDevice, &fragmentShaderInfo, &fragmentShaderMetadata->resource_info, 0);
    if (fragmentShader == NULL) {
        SDL_LogError(SDL_LOG_PRIORITY_CRITICAL, "Failed to create fragment shader. %s\n", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    SDL_free(fragmentShaderCode);
    SDL_free(fragmentShaderMetadata);

    SDL_GPUGraphicsPipelineCreateInfo pipelineInfo = {0};
    pipelineInfo.vertex_shader = vertexShader;
    pipelineInfo.fragment_shader = fragmentShader;
    pipelineInfo.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;

    SDL_GPUColorTargetDescription colorTargetDescriptions[1] = {0};
    colorTargetDescriptions[0].format = SDL_GetGPUSwapchainTextureFormat(slight->gpuDevice, slight->window);

    pipelineInfo.target_info.num_color_targets = 1;
    pipelineInfo.target_info.color_target_descriptions = colorTargetDescriptions;

    slight->pipeline = SDL_CreateGPUGraphicsPipeline(slight->gpuDevice, &pipelineInfo);
    if (slight->pipeline == NULL) {
        SDL_LogError(SDL_LOG_PRIORITY_CRITICAL, "Failed to create graphics pipeline. %s\n", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    SDL_ReleaseGPUShader(slight->gpuDevice, vertexShader);
    SDL_ReleaseGPUShader(slight->gpuDevice, fragmentShader);

    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void* state) {
    Slight* slight = state;

    SDL_GPUCommandBuffer* commandBuffer = SDL_AcquireGPUCommandBuffer(slight->gpuDevice);
    if (commandBuffer == NULL) {
        SDL_LogError(SDL_LOG_PRIORITY_ERROR, "Failed to acquire command buffer. %s\n", SDL_GetError());
        return SDL_APP_CONTINUE;
    }

    SDL_GPUTexture* texture;
    SDL_WaitAndAcquireGPUSwapchainTexture(commandBuffer, slight->window, &texture, &slight->width, &slight->height);
    if (texture == NULL) {
        SDL_SubmitGPUCommandBuffer(commandBuffer);
        return SDL_APP_CONTINUE;
    }

    SDL_GPUColorTargetInfo colorTargetInfo = {0};
    colorTargetInfo.load_op = SDL_GPU_LOADOP_CLEAR;
    colorTargetInfo.store_op = SDL_GPU_STOREOP_STORE;
    colorTargetInfo.texture = texture;

    SDL_GPURenderPass* renderPass = SDL_BeginGPURenderPass(commandBuffer, &colorTargetInfo, 1, NULL);

    SDL_BindGPUGraphicsPipeline(renderPass, slight->pipeline);
    SDL_DrawGPUPrimitives(renderPass, 3, 1, 0, 0);

    SDL_EndGPURenderPass(renderPass);
    SDL_SubmitGPUCommandBuffer(commandBuffer);

    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void* state, SDL_Event* event) {
    if (event->type == SDL_EVENT_WINDOW_CLOSE_REQUESTED || event->type == SDL_EVENT_QUIT) {
        return SDL_APP_SUCCESS;
    }

    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void* state, SDL_AppResult result) {
    Slight* slight = state;

    SDL_ReleaseGPUGraphicsPipeline(slight->gpuDevice, slight->pipeline);
    SDL_DestroyGPUDevice(slight->gpuDevice);
    SDL_DestroyWindow(slight->window);
}
