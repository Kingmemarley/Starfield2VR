#include "mods/vr/ScopeSight.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <format>

#include <d3dcompiler.h>
#include <spdlog/spdlog.h>

#include "Framework.hpp"

namespace vrmod {
namespace {
// (fix213) The eyepiece. Each pixel of the eye's image is a line of sight (its tangents from the picture's lens). Outside a round
// window around the sight line's way: black (the scope's tube, as a real scope shows the eye behind it). Inside: the scoped eye's
// picture as it is (the scope's own view, drawn by the game) or a magnified crop of another picture (each pixel's line of sight
// turned toward the shots' point by the magnification), darkened toward its rim; a thin crosshair with thicker posts toward the
// edge (a duplex reticle) on where the shots land. Numbers (6 rows) as root constants:
//   c[0] the image's lens (tan left, right, up, down)
//   c[1] the eyepiece: centre x, y, radius, mode (0 the picture as it is, 1 the crop)
//   c[2] the crosshair: x, y, one pixel's size (tangent), on
//   c[3] the crop's source lens (tan left, right, up, down)
//   c[4] the shots' point in the source's view x, y, and in this image's view x, y
//   c[5] 1 / magnification, decode (the source's values are sRGB-encoded, the target linear), encode (the other way), unused
// Output premultiplied by its coverage (blend: one, one minus source alpha).
constexpr const char* kScopeShader = R"(
cbuffer Scope : register(b0) { float4 c[6]; };
Texture2D<float4> Source : register(t0);
SamplerState Linear : register(s0);
struct VsOut { float4 position : SV_Position; float2 uv : TEXCOORD0; };
VsOut vs_main(uint id : SV_VertexID)
{
    VsOut o;
    const float2 uv = float2((id << 1) & 2, id & 2);
    o.uv = uv;
    o.position = float4(uv.x * 2.0 - 1.0, 1.0 - uv.y * 2.0, 0.0, 1.0);
    return o;
}
float3 ToLinear(float3 v)
{
    v = saturate(v);
    return (v <= 0.04045) ? v / 12.92 : pow((v + 0.055) / 1.055, 2.4);
}
float3 ToSrgb(float3 v)
{
    v = saturate(v);
    return (v <= 0.0031308) ? v * 12.92 : 1.055 * pow(v, 1.0 / 2.4) - 0.055;
}
float4 ps_main(VsOut i) : SV_Target0
{
    const float2 t = float2(lerp(c[0].x, c[0].y, i.uv.x), lerp(c[0].z, c[0].w, i.uv.y));
    const float radius = max(c[1].z, 1e-5);
    const float r = length(t - c[1].xy) / radius;
    const float px = max(c[2].z, 1e-6) / radius; // (one pixel, in the eyepiece's radii)
    const float edge = max(px * 1.5, 0.02);
    const float outside = smoothstep(1.0 - edge, 1.0, r);
    const float rim = smoothstep(0.78, 1.0, r) * 0.65;
    float3 rgb = float3(0.0, 0.0, 0.0);
    float a = rim;
    if (c[1].w > 0.5) {
        const float2 s = c[4].xy + (t - c[4].zw) * c[5].x;
        const float2 suv = float2((s.x - c[3].x) / (c[3].y - c[3].x), (c[3].z - s.y) / (c[3].z - c[3].w));
        float3 v = Source.SampleLevel(Linear, suv, 0).rgb;
        if (c[5].y > 0.5) {
            v = ToLinear(v);
        }
        if (c[5].z > 0.5) {
            v = ToSrgb(v);
        }
        if (any(suv < 0.0) || any(suv > 1.0)) {
            v = float3(0.0, 0.0, 0.0);
        }
        rgb = v * (1.0 - rim);
        a = 1.0;
    }
    if (c[2].w > 0.5 && outside < 1.0) {
        const float2 q = abs((t - c[2].xy) / radius);
        const float fine = max(0.006, px * 0.75);
        const float heavy = max(0.03, px * 1.5);
        const bool hair = q.x < fine || q.y < fine;
        const bool post = (q.y < heavy && q.x > 0.45) || (q.x < heavy && q.y > 0.45);
        if (hair || post) {
            rgb = float3(0.0, 0.0, 0.0);
            a = 1.0;
        }
    }
    rgb = lerp(rgb, float3(0.0, 0.0, 0.0), outside);
    a = lerp(a, 1.0, outside);
    return float4(rgb, a);
}
)";

constexpr int kRing = 16; // (views made afresh each draw: 16 draws, several frames, before one is used again)

// A typeless picture's view: the plain (not sRGB) one, so its values are copied as they are.
DXGI_FORMAT ViewFormat(DXGI_FORMAT f) {
    switch (f) {
    case DXGI_FORMAT_R8G8B8A8_TYPELESS:
        return DXGI_FORMAT_R8G8B8A8_UNORM;
    case DXGI_FORMAT_B8G8R8A8_TYPELESS:
        return DXGI_FORMAT_B8G8R8A8_UNORM;
    case DXGI_FORMAT_R10G10B10A2_TYPELESS:
        return DXGI_FORMAT_R10G10B10A2_UNORM;
    case DXGI_FORMAT_R16G16B16A16_TYPELESS:
        return DXGI_FORMAT_R16G16B16A16_FLOAT;
    case DXGI_FORMAT_R8G8B8A8_UNORM:
    case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB:
    case DXGI_FORMAT_B8G8R8A8_UNORM:
    case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB:
    case DXGI_FORMAT_R10G10B10A2_UNORM:
    case DXGI_FORMAT_R16G16B16A16_FLOAT:
        return f;
    default:
        return DXGI_FORMAT_UNKNOWN;
    }
}

bool IsSrgb(DXGI_FORMAT f) {
    return f == DXGI_FORMAT_R8G8B8A8_UNORM_SRGB || f == DXGI_FORMAT_B8G8R8A8_UNORM_SRGB;
}

bool Finite(float v) {
    return std::isfinite(v);
}

bool FiniteEyepiece(const ScopeSight::Eyepiece& e) {
    return Finite(e.centre[0]) && Finite(e.centre[1]) && Finite(e.radius) && e.radius > 1e-4f && e.radius < 2.0f && Finite(e.point[0]) &&
           Finite(e.point[1]);
}
} // namespace

ScopeSight& ScopeSight::get() {
    static ScopeSight instance{};
    return instance;
}

ScopeSight::Entry& ScopeSight::entry_for(uint32_t frame) {
    auto& e = m_entries[frame % m_entries.size()];
    if (e.frame != frame) {
        e = Entry{};
        e.frame = frame;
    }
    return e;
}

bool ScopeSight::set_scope_picture(uint32_t frame, const Eyepiece& eyepiece, float magnification) {
    if (!ready() || !FiniteEyepiece(eyepiece) || !Finite(magnification) || magnification < 1.0f) {
        return false;
    }
    std::scoped_lock _{m_mtx};
    auto& e = entry_for(frame);
    e.scope = true;
    e.scope_eyepiece = eyepiece;
    e.scope_m = magnification;
    return true;
}

void ScopeSight::set_crop(uint32_t frame, int eye, bool from_other, const Eyepiece& eyepiece, const float source_point[2], float magnification) {
    if (eye < 0 || eye > 1 || source_point == nullptr || !FiniteEyepiece(eyepiece) || !Finite(source_point[0]) || !Finite(source_point[1]) ||
        !Finite(magnification) || magnification < 1.0f) {
        return;
    }
    std::scoped_lock _{m_mtx};
    auto& e = entry_for(frame);
    e.crop = true;
    e.crop_eye = eye;
    e.crop_other = from_other;
    e.crop_eyepiece = eyepiece;
    e.crop_source_point[0] = source_point[0];
    e.crop_source_point[1] = source_point[1];
    e.crop_m = magnification;
}

bool ScopeSight::is_scope_picture(uint32_t frame) const {
    std::scoped_lock _{m_mtx};
    const auto& e = m_entries[frame % m_entries.size()];
    return e.frame == frame && e.scope;
}

namespace {
int64_t SteadyMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
} // namespace

void ScopeSight::note_crop(bool drawn) {
    // (Counted in two-second windows: the last whole one kept for crop_failing.)
    const int64_t now = SteadyMs();
    const int64_t at = m_crop_window_ms.load(std::memory_order_relaxed);
    if (at == 0 || now - at >= 2000) {
        m_last_ok.store(m_crop_ok.exchange(0), std::memory_order_relaxed);
        m_last_failed.store(m_crop_failed.exchange(0), std::memory_order_relaxed);
        m_crop_window_ms.store(now, std::memory_order_relaxed);
    }
    (drawn ? m_crop_ok : m_crop_failed).fetch_add(1, std::memory_order_relaxed);
    m_last_crop_failed.store(!drawn, std::memory_order_relaxed);
}

bool ScopeSight::crop_failing() const {
    if (m_last_crop_failed.load(std::memory_order_relaxed)) {
        return true;
    }
    const uint32_t ok = m_crop_ok.load(std::memory_order_relaxed) + m_last_ok.load(std::memory_order_relaxed);
    const uint32_t failed = m_crop_failed.load(std::memory_order_relaxed) + m_last_failed.load(std::memory_order_relaxed);
    return failed > 0 && failed >= ok;
}

void ScopeSight::set_enabled(bool on) {
    m_enabled.store(on, std::memory_order_relaxed);
}

std::string ScopeSight::status() const {
    std::scoped_lock _{m_mtx};
    return m_status;
}

bool ScopeSight::setup(DXGI_FORMAT target_format) {
    if (m_pso != nullptr) {
        return target_format == m_format;
    }
    if (m_failed) {
        return false;
    }
    auto device = g_framework->get_d3d12_hook()->get_device();
    if (device == nullptr) {
        return false;
    }
    // (A failure: no scope for the session; the game side then never narrows the right eye's view.)
    const auto fail = [&](const std::string& why) {
        m_failed = true;
        m_root.Reset();
        m_pso.Reset();
        m_views.reset();
        m_targets.reset();
        spdlog::error("[Scope] (fix213) the eyepiece cannot be drawn ({}): no scopes this session", why);
        std::scoped_lock _{m_mtx};
        m_status = "off: " + why;
        return false;
    };
    const auto compile = [&](const char* entry, const char* target) -> Microsoft::WRL::ComPtr<ID3DBlob> {
        Microsoft::WRL::ComPtr<ID3DBlob> code{}, errors{};
        const HRESULT hr = D3DCompile(kScopeShader, std::strlen(kScopeShader), "vr_scope", nullptr, nullptr, entry, target,
            D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &errors);
        if (FAILED(hr) || code == nullptr) {
            std::string message{};
            if (errors != nullptr) {
                message.assign(static_cast<const char*>(errors->GetBufferPointer()), errors->GetBufferSize());
            }
            spdlog::error("[Scope] (fix213) the eyepiece's shader {} could not be compiled (hr {:x}): {}", entry, (uint32_t)hr, message);
            return nullptr;
        }
        return code;
    };
    {
        D3D12_DESCRIPTOR_RANGE range{};
        range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
        range.NumDescriptors = 1;
        range.BaseShaderRegister = 0;
        range.OffsetInDescriptorsFromTableStart = 0;
        D3D12_ROOT_PARAMETER params[2]{};
        params[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
        params[0].Constants.ShaderRegister = 0;
        params[0].Constants.RegisterSpace = 0;
        params[0].Constants.Num32BitValues = 6 * 4;
        params[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
        params[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
        params[1].DescriptorTable.NumDescriptorRanges = 1;
        params[1].DescriptorTable.pDescriptorRanges = &range;
        params[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
        D3D12_STATIC_SAMPLER_DESC sampler{};
        sampler.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
        sampler.AddressU = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
        sampler.AddressV = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
        sampler.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
        sampler.MaxLOD = D3D12_FLOAT32_MAX;
        sampler.ShaderRegister = 0;
        sampler.RegisterSpace = 0;
        sampler.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
        D3D12_ROOT_SIGNATURE_DESC desc{};
        desc.NumParameters = 2;
        desc.pParameters = params;
        desc.NumStaticSamplers = 1;
        desc.pStaticSamplers = &sampler;
        desc.Flags = D3D12_ROOT_SIGNATURE_FLAG_NONE;
        Microsoft::WRL::ComPtr<ID3DBlob> blob{}, errors{};
        if (FAILED(D3D12SerializeRootSignature(&desc, D3D_ROOT_SIGNATURE_VERSION_1, &blob, &errors)) ||
            FAILED(device->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&m_root)))) {
            return fail("its root signature");
        }
    }
    const auto vs = compile("vs_main", "vs_5_0");
    const auto ps = compile("ps_main", "ps_5_0");
    if (vs == nullptr || ps == nullptr) {
        return fail("its shaders");
    }
    D3D12_GRAPHICS_PIPELINE_STATE_DESC pd{};
    pd.pRootSignature = m_root.Get();
    pd.VS = D3D12_SHADER_BYTECODE{vs->GetBufferPointer(), vs->GetBufferSize()};
    pd.PS = D3D12_SHADER_BYTECODE{ps->GetBufferPointer(), ps->GetBufferSize()};
    auto& blend = pd.BlendState.RenderTarget[0];
    blend.BlendEnable = TRUE;
    blend.SrcBlend = D3D12_BLEND_ONE; // (premultiplied: black over the picture as much as it covers)
    blend.DestBlend = D3D12_BLEND_INV_SRC_ALPHA;
    blend.BlendOp = D3D12_BLEND_OP_ADD;
    blend.SrcBlendAlpha = D3D12_BLEND_ZERO; // (the picture's own alpha kept)
    blend.DestBlendAlpha = D3D12_BLEND_ONE;
    blend.BlendOpAlpha = D3D12_BLEND_OP_ADD;
    blend.LogicOp = D3D12_LOGIC_OP_NOOP;
    blend.RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
    pd.SampleMask = UINT_MAX;
    pd.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
    pd.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
    pd.RasterizerState.DepthClipEnable = TRUE;
    pd.DepthStencilState.DepthEnable = FALSE;
    pd.DepthStencilState.StencilEnable = FALSE;
    pd.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    pd.NumRenderTargets = 1;
    pd.RTVFormats[0] = target_format;
    pd.SampleDesc.Count = 1;
    if (FAILED(device->CreateGraphicsPipelineState(&pd, IID_PPV_ARGS(&m_pso)))) {
        return fail(std::format("its pipeline for the headset images' format {}", (int)target_format));
    }
    try {
        m_views = std::make_unique<DirectX::DescriptorHeap>(device, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV,
            D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE, (size_t)kRing);
        m_targets = std::make_unique<DirectX::DescriptorHeap>(device, D3D12_DESCRIPTOR_HEAP_TYPE_RTV, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, (size_t)kRing);
    } catch (...) {
        return fail("its views");
    }
    m_format = target_format;
    m_ready.store(true, std::memory_order_release);
    spdlog::info("[Scope] (fix213) the eyepiece can be drawn into the headset images (their format {}): the scoped eye and the magnified "
                 "crop are ready",
        (int)target_format);
    std::scoped_lock _{m_mtx};
    m_status = "ready";
    return true;
}

void ScopeSight::refuse_scope(const char* why) {
    // (A scoped frame's picture that could not get its eyepiece: the game side narrows the right eye's view no more this session, so
    // that never shows again (at most the frames already drawn).)
    m_ready.store(false, std::memory_order_release);
    m_failed = true;
    spdlog::error("[Scope] (fix213) a scoped frame's picture could not get its eyepiece ({}): no scoped eye from now on this session", why);
    std::scoped_lock _{m_mtx};
    m_status = std::string{"off: "} + why;
}

bool ScopeSight::draw(ID3D12GraphicsCommandList* list, ID3D12Resource* target, uint32_t eye, const float frustum[4], uint32_t frame, int picture,
    const Source& same, const Source& other, uint32_t images) {
    if (list == nullptr || target == nullptr || frustum == nullptr || eye > 1) {
        return false;
    }
    Entry entry{};
    bool have = false;
    {
        std::scoped_lock _{m_mtx};
        const auto& e = m_entries[frame % m_entries.size()];
        if (e.frame == frame) {
            entry = e;
            have = true;
        }
    }
    // What this image gets: the scope's own view (the right view's picture of a scoped frame, whichever image it is copied to), else
    // this eye's crop. (A scoped frame's picture gets its eyepiece even if the setting was just turned off: never the narrowed view bare.)
    const bool scope = have && picture == 1 && entry.scope;
    if (!enabled() && !scope) {
        return false;
    }
    // (Each draw takes the next of kRing views; each eye's swapchain image may have a list in flight with its view, two eyes: with more
    // than 7 images a view could be made again while a list still reads it. No runtime seen has more than 3.)
    if (images > (uint32_t)(kRing / 2 - 1)) {
        if (m_logs < 3) {
            ++m_logs;
            spdlog::warn("[Scope] (fix213) the headset's swapchain has {} images, more than the eyepiece's views allow: no scopes", images);
        }
        if (scope) {
            refuse_scope("too many swapchain images");
        }
        return false;
    }
    const auto target_desc = target->GetDesc();
    const DXGI_FORMAT target_view = ViewFormat(target_desc.Format);
    if (target_view == DXGI_FORMAT_UNKNOWN || target_desc.SampleDesc.Count != 1) {
        if (m_logs < 3) {
            ++m_logs;
            spdlog::warn("[Scope] (fix213) the headset image (format {}, {} samples) is not one the eyepiece is drawn into: no scopes", (int)target_desc.Format, target_desc.SampleDesc.Count);
        }
        if (scope) {
            refuse_scope("the headset image's format");
        }
        return false;
    }
    // (Made the first time, as the headset's images are first filled: the game side waits for it.)
    if (!setup(target_view)) {
        if (scope) {
            refuse_scope("no pipeline for the headset image's format");
        }
        return false;
    }
    const bool crop = !scope && have && entry.crop && entry.crop_eye == (int)eye;
    if (!scope && !crop) {
        return false;
    }
    const Eyepiece& ep = scope ? entry.scope_eyepiece : entry.crop_eyepiece;
    const Source* source = nullptr;
    if (crop) {
        source = entry.crop_other ? &other : &same;
        if (source->resource == nullptr || source->resource == target) {
            note_crop(false);
            std::scoped_lock _{m_mtx};
            ++m_stat_no_source;
            return false;
        }
    }
    auto device = g_framework->get_d3d12_hook()->get_device();
    const uint32_t width = (uint32_t)target_desc.Width, height = target_desc.Height;
    if (device == nullptr || width == 0 || height == 0 || !(frustum[1] > frustum[0]) || !(frustum[2] > frustum[3])) {
        if (scope) {
            refuse_scope("no device, or the image's size or lens not known");
        } else {
            note_crop(false);
        }
        return false;
    }
    float k[6][4]{};
    k[0][0] = frustum[0];
    k[0][1] = frustum[1];
    k[0][2] = frustum[2];
    k[0][3] = frustum[3];
    k[1][0] = ep.centre[0];
    k[1][1] = ep.centre[1];
    k[1][2] = ep.radius;
    k[1][3] = crop ? 1.0f : 0.0f;
    k[2][0] = ep.point[0];
    k[2][1] = ep.point[1];
    k[2][2] = (frustum[1] - frustum[0]) / (float)width;
    k[2][3] = ep.reticle ? 1.0f : 0.0f;
    const uint32_t slot = m_next++ % (uint32_t)kRing;
    D3D12_SHADER_RESOURCE_VIEW_DESC view{};
    view.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    view.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    view.Texture2D.MipLevels = 1;
    bool barrier = false;
    if (crop) {
        const auto source_desc = source->resource->GetDesc();
        const DXGI_FORMAT source_view = ViewFormat(source_desc.Format);
        if (source_view == DXGI_FORMAT_UNKNOWN || source_desc.Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D || source_desc.SampleDesc.Count != 1 ||
            (source_desc.Flags & D3D12_RESOURCE_FLAG_DENY_SHADER_RESOURCE) != 0 || !(source->frustum[1] > source->frustum[0]) ||
            !(source->frustum[2] > source->frustum[3])) {
            note_crop(false);
            std::scoped_lock _{m_mtx};
            ++m_stat_no_source;
            return false;
        }
        k[3][0] = source->frustum[0];
        k[3][1] = source->frustum[1];
        k[3][2] = source->frustum[2];
        k[3][3] = source->frustum[3];
        k[4][0] = entry.crop_source_point[0];
        k[4][1] = entry.crop_source_point[1];
        k[4][2] = ep.point[0];
        k[4][3] = ep.point[1];
        k[5][0] = 1.0f / std::max(entry.crop_m, 1.0f);
        k[5][1] = !IsSrgb(source_view) && IsSrgb(target_view) ? 1.0f : 0.0f;
        k[5][2] = IsSrgb(source_view) && !IsSrgb(target_view) ? 1.0f : 0.0f;
        view.Format = source_view;
        view.Texture2D.MipLevels = source_desc.MipLevels > 0 ? source_desc.MipLevels : 1;
        device->CreateShaderResourceView(source->resource, &view, m_views->GetCpuHandle(slot));
        barrier = (source->state & D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE) == 0;
    } else {
        // (No picture read: an empty view in its place.)
        view.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        device->CreateShaderResourceView(nullptr, &view, m_views->GetCpuHandle(slot));
    }
    D3D12_RENDER_TARGET_VIEW_DESC rtv{};
    rtv.Format = target_view;
    rtv.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
    device->CreateRenderTargetView(target, &rtv, m_targets->GetCpuHandle(slot));
    D3D12_RESOURCE_BARRIER to_read{};
    if (barrier) {
        to_read.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        to_read.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
        to_read.Transition.pResource = source->resource;
        to_read.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        to_read.Transition.StateBefore = source->state;
        to_read.Transition.StateAfter = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
        list->ResourceBarrier(1, &to_read);
    }
    const D3D12_CPU_DESCRIPTOR_HANDLE targets[]{m_targets->GetCpuHandle(slot)};
    list->OMSetRenderTargets(1, targets, FALSE, nullptr);
    const D3D12_VIEWPORT viewport{0.0f, 0.0f, (float)width, (float)height, D3D12_MIN_DEPTH, D3D12_MAX_DEPTH};
    const D3D12_RECT scissor{0, 0, (LONG)width, (LONG)height};
    list->RSSetViewports(1, &viewport);
    list->RSSetScissorRects(1, &scissor);
    ID3D12DescriptorHeap* heaps[]{m_views->Heap()};
    list->SetDescriptorHeaps(1, heaps);
    list->SetGraphicsRootSignature(m_root.Get());
    list->SetPipelineState(m_pso.Get());
    list->SetGraphicsRoot32BitConstants(0, 6 * 4, k, 0);
    list->SetGraphicsRootDescriptorTable(1, m_views->GetGpuHandle(slot));
    list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    list->DrawInstanced(3, 1, 0, 0);
    if (barrier) {
        std::swap(to_read.Transition.StateBefore, to_read.Transition.StateAfter);
        list->ResourceBarrier(1, &to_read);
    }
    if (crop) {
        note_crop(true);
    }
    std::scoped_lock _{m_mtx};
    if (scope) {
        ++m_stat_scope;
    } else {
        ++m_stat_crop;
    }
    const auto now = std::chrono::steady_clock::now();
    if (m_logs < 6) {
        ++m_logs;
        spdlog::info("[Scope] (fix213) the eyepiece drawn into the {} eye's image of frame {} ({}; {:.1f}x; its middle at tan {:.3f},{:.3f}, radius "
                     "{:.3f}; the crosshair at {:.3f},{:.3f}; the image {}x{})",
            eye == 0 ? "left" : "right", frame, scope ? "the scope's own view, drawn by the game" : (entry.crop_other ? "a magnified crop of the other eye's picture" : "a magnified crop of this picture"),
            scope ? entry.scope_m : entry.crop_m, ep.centre[0], ep.centre[1], ep.radius, ep.point[0], ep.point[1], width, height);
    }
    if (m_stats_at == std::chrono::steady_clock::time_point{}) {
        m_stats_at = now;
    } else if (now - m_stats_at >= std::chrono::seconds(10)) {
        m_stats_at = now;
        spdlog::info("[Scope] (fix213) the last 10 s: the eyepiece drawn over the scope's own view {} times, as a magnified crop {} times, a crop "
                     "without its picture {} times",
            m_stat_scope, m_stat_crop, m_stat_no_source);
        m_stat_scope = m_stat_crop = m_stat_no_source = 0;
    }
    m_status = "in use";
    return true;
}
} // namespace vrmod
