// DoctorTriangle.vert.hlsl
//
// The doctor's test vertex shader. It makes a triangle without a vertex
// buffer, by choosing a corner from SV_VertexID (0, 1 or 2), then moves it
// with a model matrix that the C++ side builds with glm::translate.
//
// Vertex shader uniform buffers live in space1 (see CONVENTIONS.md).

cbuffer Transform : register(b0, space1)
{
    float4x4 model;
};

struct VertexOutput
{
    float4 position : SV_Position;
};

VertexOutput main(uint vertexId : SV_VertexID)
{
    // Counter clockwise when seen with X right and Y up, which is the
    // default front face in SDL_GPU.
    float2 corners[3] =
    {
        float2(-0.25, -0.25),
        float2( 0.25, -0.25),
        float2( 0.00,  0.25)
    };

    VertexOutput output;
    output.position = mul(model, float4(corners[vertexId], 0.0, 1.0));
    return output;
}
