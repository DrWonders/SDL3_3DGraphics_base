// DoctorTriangle.frag.hlsl
//
// The doctor's test fragment shader: every pixel of the triangle is pure
// green, so the C++ side can find it in the downloaded image.

float4 main() : SV_Target0
{
    return float4(0.0, 1.0, 0.0, 1.0);
}
