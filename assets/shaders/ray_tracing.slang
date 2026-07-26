struct CameraData {
    float3 eye;
    float3 target;
    float3 up;
    float fov;
};

ParameterBlock<CameraData> g_cam;

struct RayPayload {
    float3 color;
    float hit_distance;
};

RaytracingAccelerationStructure tlas;

RWTexture2D<float4> g_output;

[shader("raygeneration")]
void rgenMain() {
    uint2 window_size = DispatchRaysDimensions().xy;
    uint2 idx = DispatchRaysIndex().xy;

    float3 n_cam_dir = normalize(g_cam.target - g_cam.eye);
    float3 n_up      = normalize(g_cam.up);
    float3 n_right   = cross(n_cam_dir, n_up);

    float half_viewport_x = tan(g_cam.fov / 2);
    float half_viewport_y = half_viewport_x * (float)window_size.x / (float)window_size.y;

    float3 shift_x = 2 * half_viewport_x * n_right / (window_size.x - 1);
    float3 shift_y = 2 * half_viewport_y * n_up    / (window_size.y - 1);
    float3 upper_left = n_cam_dir - half_viewport_x * n_right +  half_viewport_y * n_up;

    float3 n_ray_dir = normalize(upper_left + shift_x * idx.x - shift_y * idx.y);
    RayDesc ray;
    ray.Origin = g_cam.eye;
    ray.Direction = n_ray_dir;
    ray.TMin = 0.001f;
    ray.TMax = 10000.0f;

    RayPayload payload;
    payload.color = float3(.0f, .0f, .0f);
    payload.hit_distance = -1.0f;

    TraceRay(tlas, RAY_FLAG_NONE, 0xFF, 0, 1, 0, ray, payload);

    g_output[idx] = float4(payload.color, 1.0f);
}

[shader("miss")]
void rmissMain(inout RayPayload payload) {
    payload.color = float3(.0f, .0f, .0f);
    payload.hit_distance = -1.0f;
}

[shader("closesthit")]
void rchitMain(inout RayPayload payload, BuiltInTriangleIntersectionAttributes attributes) {
    float3 barycenter = float3(
        1.0f - attributes.barycentrics.x - attributes.barycentrics.y,
        attributes.barycentrics.x,
        attributes.barycentrics.y
    );

    payload.color = barycenter;
    payload.hit_distance = RayTCurrent();
}
