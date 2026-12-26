// The menu is one ready-made picture; every pixel is copied 1:1 with a common fade.
cbuffer C : register(b0) { float4 rect; float2 origin; float fade; float pad; };   // rect: left, top, right, bottom in clip space
Texture2D<float4> pic : register(t0);
float4 vs(uint i : SV_VertexID) : SV_Position { return float4((i & 1) ? rect.z : rect.x, (i & 2) ? rect.w : rect.y, 0, 1); }
float4 ps(float4 p : SV_Position) : SV_Target { return pic.Load(int3(p.xy - origin, 0)) * fade; }
