# Course conventions

One page to keep open while you work. Items marked **(doctor)** are checked automatically every time you run the doctor program, so if it passes, they hold on your machine.

## Coordinates

* **World space** is right handed, as GLM assumes by default: X right, Y up, and the camera looks down negative Z.
* **Normalised device coordinates (NDC)**, what the vertex shader outputs after the divide by w:
  * X runs from minus 1 (left) to 1 (right).
  * Y runs from minus 1 (bottom) to 1 (top). **Y points up.** **(doctor)**
  * Z runs from 0 (near) to 1 (far).
* **Textures and the window**: pixel (0, 0) is the **top left**, and row 0 is the top row. **(doctor)** Texture coordinates (0, 0) are also the top left of an image.

## Depth range

SDL_GPU uses a depth range of **0 to 1**. The project defines `GLM_FORCE_DEPTH_ZERO_TO_ONE` for every file, so `glm::perspective` and `glm::ortho` already produce 0 to 1 depth. Never define it yourself and never remove it.

## Winding and culling

* The default front face is **counter clockwise** (`SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE`), as seen on screen with Y up. **(doctor)**
* The default cull mode is **none** (`SDL_GPU_CULLMODE_NONE`). Both defaults are what you get from a zeroed `SDL_GPUGraphicsPipelineCreateInfo`. Turn on `SDL_GPU_CULLMODE_BACK` once your meshes are wound counter clockwise.

## Matrices: GLM to HLSL

* GLM stores matrices column by column. HLSL constant buffers also read matrices column by column by default. So **upload a `glm::mat4` as raw bytes**, with no transpose. **(doctor)**
* Both treat vectors as columns, so in HLSL write **`mul(matrix, vector)`**, matrix first. **(doctor)**
* Combine in C++ right to left, in the order the transforms happen to a vertex: `glm::mat4 mvp = projection * view * model;`

```hlsl
cbuffer Transform : register(b0, space1)
{
    float4x4 mvp;
};
// ...
output.position = mul(mvp, float4(input.position, 1.0));
```

```cpp
SDL_PushGPUVertexUniformData(cmd, 0, &mvp, sizeof(mvp)); // slot 0 is b0
```

## Register spaces

SDL_GPU requires each kind of resource to live in a particular register space. These are taken from the documentation of `SDL_CreateGPUShader` in `SDL_gpu.h` at SDL 3.4.20.

**Vertex shaders**

| Resource | Register | Space |
|---|---|---|
| Sampled textures, then storage textures, then storage buffers | `t0`, `t1`, ... | `space0` |
| Samplers, same index as the texture they sample | `s0`, `s1`, ... | `space0` |
| Uniform buffers | `b0`, `b1`, ... | `space1` |

**Fragment (pixel) shaders**

| Resource | Register | Space |
|---|---|---|
| Sampled textures, then storage textures, then storage buffers | `t0`, `t1`, ... | `space2` |
| Samplers, same index as the texture they sample | `s0`, `s1`, ... | `space2` |
| Uniform buffers | `b0`, `b1`, ... | `space3` |

The register number is the slot you pass to SDL. For example a fragment shader's `register(b1, space3)` is filled by `SDL_PushGPUFragmentUniformData(cmd, 1, ...)`, and `register(t0, space2)` with `register(s0, space2)` is filled by the first entry you pass to `SDL_BindGPUFragmentSamplers`.

```hlsl
// Fragment shader
Texture2D    albedo        : register(t0, space2);
SamplerState albedoSampler : register(s0, space2);
cbuffer Material : register(b0, space3) { float4 tint; };
```

You never fill in resource counts by hand: `app.LoadShader` counts them for you.

## Vertex inputs and stage outputs

The course's shaders go through SPIR-V on the way to DXIL, and that changes how inputs are matched:

* **Vertex attribute locations come from the order of fields in the vertex shader's input struct**, not from their semantic names. The first field is location 0, the second location 1, and so on. That number is `location` in your `SDL_GPUVertexAttribute`.
* **Vertex shader outputs are matched to fragment shader inputs by order too.** The easiest way to keep them in step is to declare the struct once and use it in both shaders, for example in a shared `.hlsli` include file.
* Semantic names are still required by HLSL. Use meaningful ones such as `POSITION`, `NORMAL` and `TEXCOORD0`; they just don't decide the matching.

## Constant buffer packing

HLSL packs constant buffers in 16 byte rows, and a value never straddles two rows. A `float3` followed by a `float` fits one row, but a `float3` followed by another `float3` does not. When a C++ struct must match a `cbuffer`, use `glm::vec4` (or pad with a `float`) after every `glm::vec3`.

## Shader files

* One file per stage: `Name.vert.hlsl` and `Name.frag.hlsl`.
* The entry point is always `main`.
* Load with `app.LoadShader("shaders/Name.vert.hlsl", SDL_GPU_SHADERSTAGE_VERTEX)`.
