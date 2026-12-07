// DeliberatelyBroken.frag.hlsl
//
// This shader is broken on purpose. The doctor loads it to check that a
// shader error is reported with the file name and line number, and that the
// program carries on instead of crashing. Please leave the mistake in.

float4 main() : SV_Target0
{
    return float4(1.0, 0.0, 0.0, 1.0)
}
