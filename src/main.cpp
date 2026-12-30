#include <d3d10_1.h>
#include <d3d11.h>
#include <d3d9.h>
#include <d3dcompiler.h>
#include <dxgi.h>
#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>
#pragma comment(lib, "d3d9.lib")
#pragma comment(lib, "d3d10.lib")
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")
enum Api { API9, API10, API11 };
enum Effect {
  E_BASE,
  E_LAMBERT,
  E_PHONG,
  E_SHADOW,
  E_AO,
  E_REFLECTION,
  E_TOON,
  E_FOG,
  E_BLOOM,
  E_DEFERRED,
  E_NORMAL,
  E_LIGHTING,
  E_DEPTH,
  E_RIM,
  E_BUMP,
  E_BLINN_PHONG,
  E_GGX,
  E_OREN_NAYAR,
  E_MULTI_LIGHT,
  E_SPOTLIGHT,
  E_INVERSE_SQUARE,
  E_SOFT_SHADOW_3,
  E_SOFT_SHADOW_WIDE,
  E_SOFT_SHADOW_5,
  E_CONTACT_SHADOW,
  E_COUNT
};
static const wchar_t* apiNames[] = {L"Direct3D 9", L"Direct3D 10",
                                    L"Direct3D 11"};
static const wchar_t* effectNames[] = {L"Scene / baseline",
                                       L"Direct lighting (Lambert)",
                                       L"Phong specular",
                                       L"Cube silhouette shadow (ray-box projection)",
                                       L"Screen-space AO (approx.)",
                                       L"Environment reflection",
                                       L"Toon shading",
                                       L"Distance fog",
                                       L"Bloom / HDR-style",
                                       L"Deferred-style lighting",
                                       L"Normal visualization",
                                       L"Ambient + direct light",
                                       L"Depth visualization",
                                       L"Rim lighting",
                                       L"Procedural normal detail",
                                       L"Blinn-Phong lighting",
                                       L"GGX microfacet lighting",
                                       L"Oren-Nayar diffuse",
                                       L"Multiple point lights",
                                       L"Spotlight with cone falloff",
                                       L"Inverse-square point light",
                                       L"Soft cube shadow (3x3)",
                                       L"Wide soft cube shadow (3x3)",
                                       L"Soft cube shadow (5x5)",
                                       L"Contact-hardening approximation"};
struct V {
  float x, y, z, nx, ny, nz, u, v;
};
struct M {
  float m[4][4];
};
struct CB {
  M world;
  M wvp;
  float params[4];
};
static HWND g_window = nullptr, g_overlay = nullptr, g_fullButton = nullptr;
static Api g_api = API11;
static Effect g_effect = E_BASE;
static bool g_ready = false, g_fullscreen = false, g_minimized = false;
static DWORD g_windowStyle = 0;
static RECT g_windowRect = {};
static std::wstring g_error;
static IDirect3D9* d9 = nullptr;
static IDirect3DDevice9* dev9 = nullptr;
static IDirect3DVertexBuffer9* vb9 = nullptr;
static IDirect3DVertexDeclaration9* decl9 = nullptr;
static IDirect3DVertexShader9* vs9 = nullptr;
static IDirect3DPixelShader9* ps9 = nullptr;
static ID3D10Device* dev10 = nullptr;
static IDXGISwapChain* sc10 = nullptr;
static ID3D10RenderTargetView* rtv10 = nullptr;
static ID3D10Texture2D* depthTex10 = nullptr;
static ID3D10DepthStencilView* dsv10 = nullptr;
static ID3D10Buffer* vb10 = nullptr;
static ID3D10Buffer* cb10 = nullptr;
static ID3D10VertexShader* vs10 = nullptr;
static ID3D10PixelShader* ps10 = nullptr;
static ID3D10InputLayout* layout10 = nullptr;
static ID3D10DepthStencilState* depthState10 = nullptr;
static ID3D10RasterizerState* rasterState10 = nullptr;
static ID3D11Device* dev11 = nullptr;
static ID3D11DeviceContext* ctx11 = nullptr;
static IDXGISwapChain* sc11 = nullptr;
static ID3D11RenderTargetView* rtv11 = nullptr;
static ID3D11Texture2D* depthTex11 = nullptr;
static ID3D11DepthStencilView* dsv11 = nullptr;
static ID3D11Buffer* vb11 = nullptr;
static ID3D11Buffer* cb11 = nullptr;
static ID3D11VertexShader* vs11 = nullptr;
static ID3D11PixelShader* ps11 = nullptr;
static ID3D11InputLayout* layout11 = nullptr;
static ID3D11DepthStencilState* depthState11 = nullptr;
static ID3D11RasterizerState* rasterState11 = nullptr;
static std::vector<V> mesh;
static float g_time = 0;
static M identity() {
  M a = {};
  for (int i = 0; i < 4; i++) a.m[i][i] = 1;
  return a;
}
static M multiply(const M& a, const M& b) {
  M r = {};
  for (int i = 0; i < 4; i++)
    for (int j = 0; j < 4; j++)
      for (int k = 0; k < 4; k++) r.m[i][j] += a.m[i][k] * b.m[k][j];
  return r;
}
static M rotationY(float a) {
  M r = identity();
  r.m[0][0] = cosf(a);
  r.m[0][2] = -sinf(a);
  r.m[2][0] = sinf(a);
  r.m[2][2] = cosf(a);
  return r;
}
static M translation(float x, float y, float z) {
  M r = identity();
  r.m[3][0] = x;
  r.m[3][1] = y;
  r.m[3][2] = z;
  return r;
}
static M perspective(float fov, float aspect, float zn, float zf) {
  M r = {};
  float y = 1 / tanf(fov * .5f);
  r.m[0][0] = y / aspect;
  r.m[1][1] = y;
  r.m[2][2] = zf / (zf - zn);
  r.m[2][3] = 1;
  r.m[3][2] = -zn * zf / (zf - zn);
  return r;
}
static M lookAt(float ex, float ey, float ez, float tx, float ty, float tz) {
  float zx = tx - ex, zy = ty - ey, zz = tz - ez;
  float l = sqrtf(zx * zx + zy * zy + zz * zz);
  zx /= l;
  zy /= l;
  zz /= l;
  float xx = zz, xy = 0, xz = -zx;
  l = sqrtf(xx * xx + xz * xz);
  xx /= l;
  xz /= l;
  float yx = zy * xz, yy = zz * xx - zx * xz, yz = -zy * xx;
  M r = identity();
  r.m[0][0] = xx;
  r.m[0][1] = yx;
  r.m[0][2] = zx;
  r.m[1][0] = xy;
  r.m[1][1] = yy;
  r.m[1][2] = zy;
  r.m[2][0] = xz;
  r.m[2][1] = yz;
  r.m[2][2] = zz;
  r.m[3][0] = -(ex * xx + ey * xy + ez * xz);
  r.m[3][1] = -(ex * yx + ey * yy + ez * yz);
  r.m[3][2] = -(ex * zx + ey * zy + ez * zz);
  return r;
}
static void addTri(V a, V b, V c) {
  mesh.push_back(a);
  mesh.push_back(b);
  mesh.push_back(c);
}
static void face(float x, float y, float z, float ax, float ay, float az,
                 float bx, float by, float bz, float nx, float ny, float nz) {
  V a = {x, y, z, nx, ny, nz, 0, 1},
    b = {x + ax, y + ay, z + az, nx, ny, nz, 1, 1},
    c = {x + bx, y + by, z + bz, nx, ny, nz, 0, 0},
    d = {x + ax + bx, y + ay + by, z + az + bz, nx, ny, nz, 1, 0};
  addTri(a, b, c);
  addTri(c, b, d);
}
static void buildMesh() {
  mesh.clear();
  float s = .7f;
  face(-s, -s, s, 2 * s, 0, 0, 0, 2 * s, 0, 0, 0, 1);
  face(s, -s, -s, -2 * s, 0, 0, 0, 2 * s, 0, 0, 0, -1);
  face(s, -s, s, 0, 0, -2 * s, 0, 2 * s, 0, 1, 0, 0);
  face(-s, -s, -s, 0, 0, 2 * s, 0, 2 * s, 0, -1, 0, 0);
  face(-s, s, s, 2 * s, 0, 0, 0, 0, -2 * s, 0, 1, 0);
  face(-s, -s, -s, 2 * s, 0, 0, 0, 0, 2 * s, 0, -1, 0);
  V a = {-5, -.72f, -5, 0, 1, 0, 0, 0}, b = {5, -.72f, -5, 0, 1, 0, 5, 0},
    c = {-5, -.72f, 8, 0, 1, 0, 0, 8}, d = {5, -.72f, 8, 0, 1, 0, 5, 8};
  addTri(a, c, b);
  addTri(b, c, d);
}
static void releaseAll() {
#define REL(x)    \
  if (x) {        \
    x->Release(); \
    x = nullptr;  \
  }
  REL(ps9)
  REL(vs9)
  REL(decl9) REL(vb9) REL(dev9) REL(d9) REL(depthState10) REL(rasterState10)
      REL(layout10) REL(ps10) REL(vs10) REL(cb10) REL(vb10) REL(dsv10)
          REL(depthTex10) REL(rtv10) REL(sc10) REL(dev10) REL(depthState11)
              REL(rasterState11) REL(layout11) REL(ps11) REL(vs11) REL(cb11)
                  REL(vb11) REL(dsv11) REL(depthTex11) REL(rtv11) REL(sc11)
                      REL(ctx11) REL(dev11)
#undef REL
                          g_ready = false;
}
static bool compileShader(const char* entry, const char* profile,
                          ID3DBlob** blob, bool legacy = false) {
  ID3DBlob* errors = nullptr;
  D3D_SHADER_MACRO macros[] = {{"LEGACY9", legacy ? "1" : "0"},
                               {nullptr, nullptr}};
  wchar_t exe[MAX_PATH] = {};
  GetModuleFileNameW(nullptr, exe, MAX_PATH);
  std::wstring path(exe);
  size_t pos = path.find_last_of(L"\\/");
  path = path.substr(0, pos + 1) + L"shaders\\effects.hlsl";
  HRESULT hr = D3DCompileFromFile(
      path.c_str(), macros, D3D_COMPILE_STANDARD_FILE_INCLUDE, entry, profile,
      D3DCOMPILE_ENABLE_STRICTNESS, 0, blob, &errors);
  if (FAILED(hr)) {
    g_error = L"Shader compile failed (HRESULT " +
              std::to_wstring((unsigned long)hr) + L"): ";
    if (errors) {
      int n = MultiByteToWideChar(CP_UTF8, 0, (char*)errors->GetBufferPointer(),
                                  (int)errors->GetBufferSize(), nullptr, 0);
      if (n > 0) {
        std::wstring s(n, L'\0');
        MultiByteToWideChar(CP_UTF8, 0, (char*)errors->GetBufferPointer(),
                            (int)errors->GetBufferSize(), &s[0], n);
        g_error += s;
      }
      errors->Release();
    }
    return false;
  }
  if (errors) errors->Release();
  return true;
}
static void makeDepth10(UINT w, UINT h) {
  D3D10_TEXTURE2D_DESC d = {};
  d.Width = w;
  d.Height = h;
  d.MipLevels = 1;
  d.ArraySize = 1;
  d.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
  d.SampleDesc.Count = 1;
  d.Usage = D3D10_USAGE_DEFAULT;
  d.BindFlags = D3D10_BIND_DEPTH_STENCIL;
  if (SUCCEEDED(dev10->CreateTexture2D(&d, nullptr, &depthTex10)))
    dev10->CreateDepthStencilView(depthTex10, nullptr, &dsv10);
}
static void makeDepth11(UINT w, UINT h) {
  D3D11_TEXTURE2D_DESC d = {};
  d.Width = w;
  d.Height = h;
  d.MipLevels = 1;
  d.ArraySize = 1;
  d.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
  d.SampleDesc.Count = 1;
  d.Usage = D3D11_USAGE_DEFAULT;
  d.BindFlags = D3D11_BIND_DEPTH_STENCIL;
  if (SUCCEEDED(dev11->CreateTexture2D(&d, nullptr, &depthTex11)))
    dev11->CreateDepthStencilView(depthTex11, nullptr, &dsv11);
}
static bool init9() {
  d9 = Direct3DCreate9(D3D_SDK_VERSION);
  if (!d9) return false;
  RECT r;
  GetClientRect(g_window, &r);
  D3DPRESENT_PARAMETERS p = {};
  p.Windowed = TRUE;
  p.SwapEffect = D3DSWAPEFFECT_DISCARD;
  p.hDeviceWindow = g_window;
  p.BackBufferFormat = D3DFMT_UNKNOWN;
  p.BackBufferWidth = (UINT)std::max(1L, r.right);
  p.BackBufferHeight = (UINT)std::max(1L, r.bottom);
  p.EnableAutoDepthStencil = TRUE;
  p.AutoDepthStencilFormat = D3DFMT_D24S8;
  p.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
  if (FAILED(d9->CreateDevice(
          D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, g_window,
          D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_MULTITHREADED, &p,
          &dev9)))
    return false;
  if (FAILED(dev9->CreateVertexBuffer((UINT)(mesh.size() * sizeof(V)), 0, 0,
                                      D3DPOOL_MANAGED, &vb9, nullptr)))
    return false;
  void* data = nullptr;
  vb9->Lock(0, 0, &data, 0);
  memcpy(data, mesh.data(), mesh.size() * sizeof(V));
  vb9->Unlock();
  D3DVERTEXELEMENT9 e[] = {{0, 0, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT,
                            D3DDECLUSAGE_POSITION, 0},
                           {0, 12, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT,
                            D3DDECLUSAGE_NORMAL, 0},
                           {0, 24, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT,
                            D3DDECLUSAGE_TEXCOORD, 0},
                           D3DDECL_END()};
  if (FAILED(dev9->CreateVertexDeclaration(e, &decl9))) return false;
  ID3DBlob *v = nullptr, *pblob = nullptr;
  if (!compileShader("VSMain", "vs_3_0", &v, true) ||
      !compileShader("PSMain", "ps_3_0", &pblob, true)) {
    if (v) v->Release();
    if (pblob) pblob->Release();
    return false;
  }
  HRESULT hr = dev9->CreateVertexShader((DWORD*)v->GetBufferPointer(), &vs9);
  if (SUCCEEDED(hr))
    hr = dev9->CreatePixelShader((DWORD*)pblob->GetBufferPointer(), &ps9);
  v->Release();
  pblob->Release();
  return SUCCEEDED(hr);
}
static bool init10() {
  RECT r;
  GetClientRect(g_window, &r);
  DXGI_SWAP_CHAIN_DESC sd = {};
  sd.BufferCount = 1;
  sd.BufferDesc.Width = (UINT)std::max(1L, r.right);
  sd.BufferDesc.Height = (UINT)std::max(1L, r.bottom);
  sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
  sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
  sd.OutputWindow = g_window;
  sd.SampleDesc.Count = 1;
  sd.Windowed = TRUE;
  HRESULT hr = D3D10CreateDeviceAndSwapChain(
      nullptr, D3D10_DRIVER_TYPE_HARDWARE, nullptr, 0, D3D10_SDK_VERSION, &sd,
      &sc10, &dev10);
  if (FAILED(hr)) return false;
  ID3D10Texture2D* back = nullptr;
  hr = sc10->GetBuffer(0, __uuidof(ID3D10Texture2D), (void**)&back);
  if (SUCCEEDED(hr)) hr = dev10->CreateRenderTargetView(back, nullptr, &rtv10);
  if (back) back->Release();
  if (FAILED(hr)) return false;
  makeDepth10(sd.BufferDesc.Width, sd.BufferDesc.Height);
  D3D10_BUFFER_DESC bd = {};
  bd.ByteWidth = (UINT)(mesh.size() * sizeof(V));
  bd.Usage = D3D10_USAGE_DEFAULT;
  bd.BindFlags = D3D10_BIND_VERTEX_BUFFER;
  D3D10_SUBRESOURCE_DATA init = {};
  init.pSysMem = mesh.data();
  if (FAILED(dev10->CreateBuffer(&bd, &init, &vb10))) return false;
  ID3DBlob *v = nullptr, *p = nullptr;
  if (!compileShader("VSMain", "vs_4_0", &v) ||
      !compileShader("PSMain", "ps_4_0", &p)) {
    if (v) v->Release();
    if (p) p->Release();
    return false;
  }
  hr = dev10->CreateVertexShader(v->GetBufferPointer(), v->GetBufferSize(),
                                 &vs10);
  if (SUCCEEDED(hr))
    hr = dev10->CreatePixelShader(p->GetBufferPointer(), p->GetBufferSize(),
                                  &ps10);
  D3D10_INPUT_ELEMENT_DESC e[] = {{"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,
                                   0, 0, D3D10_INPUT_PER_VERTEX_DATA, 0},
                                  {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0,
                                   12, D3D10_INPUT_PER_VERTEX_DATA, 0},
                                  {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0,
                                   24, D3D10_INPUT_PER_VERTEX_DATA, 0}};
  if (SUCCEEDED(hr))
    hr = dev10->CreateInputLayout(e, 3, v->GetBufferPointer(),
                                  v->GetBufferSize(), &layout10);
  D3D10_BUFFER_DESC cbd = {};
  cbd.ByteWidth = sizeof(CB);
  cbd.Usage = D3D10_USAGE_DEFAULT;
  cbd.BindFlags = D3D10_BIND_CONSTANT_BUFFER;
  if (SUCCEEDED(hr)) hr = dev10->CreateBuffer(&cbd, nullptr, &cb10);
  v->Release();
  p->Release();
  D3D10_DEPTH_STENCIL_DESC ds = {};
  ds.DepthEnable = TRUE;
  ds.DepthWriteMask = D3D10_DEPTH_WRITE_MASK_ALL;
  ds.DepthFunc = D3D10_COMPARISON_LESS;
  if (SUCCEEDED(hr)) hr = dev10->CreateDepthStencilState(&ds, &depthState10);
  D3D10_RASTERIZER_DESC rs = {};
  rs.FillMode = D3D10_FILL_SOLID;
  rs.CullMode = D3D10_CULL_NONE;
  rs.DepthClipEnable = TRUE;
  if (SUCCEEDED(hr)) hr = dev10->CreateRasterizerState(&rs, &rasterState10);
  return SUCCEEDED(hr) && dsv10;
}
static bool init11() {
  RECT r;
  GetClientRect(g_window, &r);
  DXGI_SWAP_CHAIN_DESC sd = {};
  sd.BufferCount = 1;
  sd.BufferDesc.Width = (UINT)std::max(1L, r.right);
  sd.BufferDesc.Height = (UINT)std::max(1L, r.bottom);
  sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
  sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
  sd.OutputWindow = g_window;
  sd.SampleDesc.Count = 1;
  sd.Windowed = TRUE;
  D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0};
  D3D_FEATURE_LEVEL got;
  HRESULT hr = D3D11CreateDeviceAndSwapChain(
      nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, levels, 2,
      D3D11_SDK_VERSION, &sd, &sc11, &dev11, &got, &ctx11);
  if (FAILED(hr)) return false;
  ID3D11Texture2D* back = nullptr;
  hr = sc11->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&back);
  if (SUCCEEDED(hr)) hr = dev11->CreateRenderTargetView(back, nullptr, &rtv11);
  if (back) back->Release();
  if (FAILED(hr)) return false;
  makeDepth11(sd.BufferDesc.Width, sd.BufferDesc.Height);
  D3D11_BUFFER_DESC bd = {};
  bd.ByteWidth = (UINT)(mesh.size() * sizeof(V));
  bd.Usage = D3D11_USAGE_DEFAULT;
  bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
  D3D11_SUBRESOURCE_DATA init = {};
  init.pSysMem = mesh.data();
  if (FAILED(dev11->CreateBuffer(&bd, &init, &vb11))) return false;
  ID3DBlob *v = nullptr, *p = nullptr;
  if (!compileShader("VSMain", "vs_4_0", &v) ||
      !compileShader("PSMain", "ps_4_0", &p)) {
    if (v) v->Release();
    if (p) p->Release();
    return false;
  }
  hr = dev11->CreateVertexShader(v->GetBufferPointer(), v->GetBufferSize(),
                                 nullptr, &vs11);
  if (SUCCEEDED(hr))
    hr = dev11->CreatePixelShader(p->GetBufferPointer(), p->GetBufferSize(),
                                  nullptr, &ps11);
  D3D11_INPUT_ELEMENT_DESC e[] = {{"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,
                                   0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
                                  {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0,
                                   12, D3D11_INPUT_PER_VERTEX_DATA, 0},
                                  {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0,
                                   24, D3D11_INPUT_PER_VERTEX_DATA, 0}};
  if (SUCCEEDED(hr))
    hr = dev11->CreateInputLayout(e, 3, v->GetBufferPointer(),
                                  v->GetBufferSize(), &layout11);
  D3D11_BUFFER_DESC cbd = {};
  cbd.ByteWidth = sizeof(CB);
  cbd.Usage = D3D11_USAGE_DEFAULT;
  cbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
  if (SUCCEEDED(hr)) hr = dev11->CreateBuffer(&cbd, nullptr, &cb11);
  v->Release();
  p->Release();
  D3D11_DEPTH_STENCIL_DESC ds = {};
  ds.DepthEnable = TRUE;
  ds.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
  ds.DepthFunc = D3D11_COMPARISON_LESS;
  if (SUCCEEDED(hr)) hr = dev11->CreateDepthStencilState(&ds, &depthState11);
  D3D11_RASTERIZER_DESC rs = {};
  rs.FillMode = D3D11_FILL_SOLID;
  rs.CullMode = D3D11_CULL_NONE;
  rs.DepthClipEnable = TRUE;
  if (SUCCEEDED(hr)) hr = dev11->CreateRasterizerState(&rs, &rasterState11);
  return SUCCEEDED(hr) && dsv11;
}
static void updateOverlay() {
  wchar_t s[256];
  swprintf_s(s, L"%s  |  %s  |  %s", apiNames[g_api], effectNames[g_effect],
             g_ready ? L"RUNNING" : L"UNAVAILABLE");
  SetWindowTextW(g_overlay, s);
}
static void initRenderer() {
  releaseAll();
  g_error.clear();
  bool ok = g_api == API9 ? init9() : g_api == API10 ? init10() : init11();
  g_ready = ok;
  if (!ok && g_error.empty())
    g_error = L"Could not initialize selected Direct3D device or depth buffer.";
  updateOverlay();
  if (!ok) SetWindowTextW(g_overlay, g_error.c_str());
}
static void render() {
  if (!g_ready || g_minimized) return;
  RECT r;
  GetClientRect(g_window, &r);
  UINT w = (UINT)std::max(1L, r.right), h = (UINT)std::max(1L, r.bottom);
  float aspect = (float)w / (float)h;
  M world = multiply(rotationY(g_time * .55f), translation(0, 0, 1.6f));
  M view = lookAt(3.1f, 2.25f, -5.1f, 0, 0, 1.1f);
  M proj = perspective(1.0f, aspect, .1f, 100);
  CB cb = {};
  cb.world = world;
  cb.wvp = multiply(multiply(world, view), proj);
  cb.params[0] = g_time;
  cb.params[1] = (float)g_effect;
  cb.params[2] = 0;
  cb.params[3] = 0;
  float clear[4] = {.055f, .07f, .095f, 1};
  if (g_api == API9) {
    D3DVIEWPORT9 vp = {0, 0, w, h, 0, 1};
    dev9->SetViewport(&vp);
    dev9->Clear(0, nullptr, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER,
                D3DCOLOR_XRGB(14, 18, 24), 1, 0);
    if (SUCCEEDED(dev9->BeginScene())) {
      dev9->SetRenderState(D3DRS_ZENABLE, TRUE);
      dev9->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
      dev9->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
      dev9->SetStreamSource(0, vb9, 0, sizeof(V));
      dev9->SetVertexDeclaration(decl9);
      dev9->SetVertexShader(vs9);
      dev9->SetPixelShader(ps9);
      dev9->SetVertexShaderConstantF(0, (float*)&cb.world, 4);
      dev9->SetVertexShaderConstantF(4, (float*)&cb.wvp, 4);
      dev9->SetPixelShaderConstantF(0, cb.params, 1);
      dev9->DrawPrimitive(D3DPT_TRIANGLELIST, 0, (UINT)mesh.size() / 3);
      dev9->EndScene();
    }
    dev9->Present(nullptr, nullptr, nullptr, nullptr);
  } else if (g_api == API10) {
    D3D10_VIEWPORT vp = {0, 0, w, h, 0, 1};
    dev10->RSSetViewports(1, &vp);
    dev10->ClearRenderTargetView(rtv10, clear);
    dev10->ClearDepthStencilView(dsv10, D3D10_CLEAR_DEPTH | D3D10_CLEAR_STENCIL,
                                 1, 0);
    dev10->OMSetRenderTargets(1, &rtv10, dsv10);
    dev10->OMSetDepthStencilState(depthState10, 0);
    dev10->RSSetState(rasterState10);
    UINT stride = sizeof(V), offset = 0;
    dev10->IASetInputLayout(layout10);
    dev10->IASetVertexBuffers(0, 1, &vb10, &stride, &offset);
    dev10->IASetPrimitiveTopology(D3D10_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    dev10->VSSetShader(vs10);
    dev10->PSSetShader(ps10);
    dev10->UpdateSubresource(cb10, 0, nullptr, &cb, 0, 0);
    dev10->VSSetConstantBuffers(0, 1, &cb10);
    dev10->PSSetConstantBuffers(0, 1, &cb10);
    dev10->Draw((UINT)mesh.size(), 0);
    sc10->Present(1, 0);
  } else {
    D3D11_VIEWPORT vp = {0, 0, (float)w, (float)h, 0, 1};
    ctx11->RSSetViewports(1, &vp);
    ctx11->ClearRenderTargetView(rtv11, clear);
    ctx11->ClearDepthStencilView(dsv11, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL,
                                 1, 0);
    ctx11->OMSetRenderTargets(1, &rtv11, dsv11);
    ctx11->OMSetDepthStencilState(depthState11, 0);
    ctx11->RSSetState(rasterState11);
    UINT stride = sizeof(V), offset = 0;
    ctx11->IASetInputLayout(layout11);
    ctx11->IASetVertexBuffers(0, 1, &vb11, &stride, &offset);
    ctx11->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ctx11->VSSetShader(vs11, nullptr, 0);
    ctx11->PSSetShader(ps11, nullptr, 0);
    ctx11->UpdateSubresource(cb11, 0, nullptr, &cb, 0, 0);
    ctx11->VSSetConstantBuffers(0, 1, &cb11);
    ctx11->PSSetConstantBuffers(0, 1, &cb11);
    ctx11->Draw((UINT)mesh.size(), 0);
    sc11->Present(1, 0);
  }
}
static void resizeRenderer() {
  if (!g_ready || g_minimized) return;
  if (g_api == API9) {
    initRenderer();
    return;
  }
  if (g_api == API10) {
    if (rtv10) {
      rtv10->Release();
      rtv10 = nullptr;
    }
    if (dsv10) {
      dsv10->Release();
      dsv10 = nullptr;
    }
    if (depthTex10) {
      depthTex10->Release();
      depthTex10 = nullptr;
    }
    if (FAILED(sc10->ResizeBuffers(0, 0, 0, DXGI_FORMAT_UNKNOWN, 0))) {
      initRenderer();
      return;
    }
    ID3D10Texture2D* b = nullptr;
    if (SUCCEEDED(sc10->GetBuffer(0, __uuidof(ID3D10Texture2D), (void**)&b))) {
      dev10->CreateRenderTargetView(b, nullptr, &rtv10);
      D3D10_TEXTURE2D_DESC d;
      b->GetDesc(&d);
      makeDepth10(d.Width, d.Height);
      b->Release();
    }
  } else {
    if (rtv11) {
      rtv11->Release();
      rtv11 = nullptr;
    }
    if (dsv11) {
      dsv11->Release();
      dsv11 = nullptr;
    }
    if (depthTex11) {
      depthTex11->Release();
      depthTex11 = nullptr;
    }
    if (FAILED(sc11->ResizeBuffers(0, 0, 0, DXGI_FORMAT_UNKNOWN, 0))) {
      initRenderer();
      return;
    }
    ID3D11Texture2D* b = nullptr;
    if (SUCCEEDED(sc11->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&b))) {
      dev11->CreateRenderTargetView(b, nullptr, &rtv11);
      D3D11_TEXTURE2D_DESC d;
      b->GetDesc(&d);
      makeDepth11(d.Width, d.Height);
      b->Release();
    }
  }
}
static void toggleFullscreen() {
  if (!g_fullscreen) {
    g_windowStyle = (DWORD)GetWindowLongPtrW(g_window, GWL_STYLE);
    GetWindowRect(g_window, &g_windowRect);
    MONITORINFO mi = {sizeof(mi)};
    GetMonitorInfoW(MonitorFromWindow(g_window, MONITOR_DEFAULTTONEAREST), &mi);
    SetWindowLongPtrW(g_window, GWL_STYLE,
                      g_windowStyle & ~WS_OVERLAPPEDWINDOW);
    SetWindowPos(g_window, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top,
                 mi.rcMonitor.right - mi.rcMonitor.left,
                 mi.rcMonitor.bottom - mi.rcMonitor.top,
                 SWP_FRAMECHANGED | SWP_NOOWNERZORDER);
    g_fullscreen = true;
  } else {
    SetWindowLongPtrW(g_window, GWL_STYLE, g_windowStyle);
    SetWindowPos(g_window, nullptr, g_windowRect.left, g_windowRect.top,
                 g_windowRect.right - g_windowRect.left,
                 g_windowRect.bottom - g_windowRect.top,
                 SWP_FRAMECHANGED | SWP_NOZORDER | SWP_NOOWNERZORDER);
    g_fullscreen = false;
  }
  SetWindowTextW(g_fullButton,
                 g_fullscreen ? L"Exit full screen (F)" : L"Full screen (F)");
}
static void cycleApi(int d) {
  int n = ((int)g_api + d + 3) % 3;
  g_api = (Api)n;
  initRenderer();
}
static void cycleEffect(int d) {
  g_effect = (Effect)(((int)g_effect + d + E_COUNT) % E_COUNT);
  updateOverlay();
}
static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
  switch (m) {
    case WM_CREATE:
      g_overlay = CreateWindowW(
          L"STATIC", L"Initializing...", WS_CHILD | WS_VISIBLE | SS_LEFT, 14,
          12, 640, 24, h, nullptr, GetModuleHandleW(nullptr), nullptr);
      g_fullButton = CreateWindowW(
          L"BUTTON", L"Full screen (F)", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
          0, 0, 130, 26, h, (HMENU)1, GetModuleHandleW(nullptr), nullptr);
      return 0;
    case WM_SIZE:
      g_minimized = (w == SIZE_MINIMIZED);
      if (!g_minimized) {
        RECT cr;
        GetClientRect(h, &cr);
        SetWindowPos(g_fullButton, nullptr, std::max(8L, cr.right - 138), 8,
                     130, 26, SWP_NOZORDER | SWP_NOACTIVATE);
        if (g_ready) resizeRenderer();
      }
      return 0;
    case WM_COMMAND:
      if (LOWORD(w) == 1) {
        SetFocus(h);
        toggleFullscreen();
        return 0;
      }
      break;
    case WM_KEYDOWN:
      if (l & (1LL << 30)) return 0;
      if (w == VK_UP) {
        cycleApi(-1);
        return 0;
      }
      if (w == VK_DOWN) {
        cycleApi(1);
        return 0;
      }
      if (w == VK_LEFT) {
        cycleEffect(-1);
        return 0;
      }
      if (w == VK_RIGHT) {
        cycleEffect(1);
        return 0;
      }
      if (w == 'F') {
        toggleFullscreen();
        return 0;
      }
      break;
    case WM_SYSKEYDOWN:
      if (w == VK_RETURN && (l & (1 << 29))) {
        toggleFullscreen();
        return 0;
      }
      break;
    case WM_CTLCOLORSTATIC:
      SetTextColor((HDC)w, RGB(245, 248, 255));
      SetBkMode((HDC)w, TRANSPARENT);
      return (LRESULT)GetStockObject(NULL_BRUSH);
    case WM_PAINT: {
      PAINTSTRUCT ps;
      BeginPaint(h, &ps);
      EndPaint(h, &ps);
      return 0;
    }
    case WM_DESTROY:
      releaseAll();
      PostQuitMessage(0);
      return 0;
  }
  return DefWindowProcW(h, m, w, l);
}
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
  buildMesh();
  WNDCLASSW wc = {};
  wc.lpfnWndProc = wndProc;
  wc.hInstance = instance;
  wc.lpszClassName = L"EffectLabWindow";
  wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
  wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
  RegisterClassW(&wc);
  g_window = CreateWindowW(wc.lpszClassName, L"Direct3D Effects Test Lab",
                           WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT,
                           CW_USEDEFAULT, 1100, 760, nullptr, nullptr, instance,
                           nullptr);
  if (!g_window) return 1;
  ShowWindow(g_window, show);
  UpdateWindow(g_window);
  initRenderer();
  LARGE_INTEGER freq, last, now;
  QueryPerformanceFrequency(&freq);
  QueryPerformanceCounter(&last);
  MSG msg = {};
  bool running = true;
  while (running) {
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
      if (msg.message == WM_QUIT) {
        running = false;
        break;
      }
      TranslateMessage(&msg);
      DispatchMessageW(&msg);
    }
    if (!running) break;
    QueryPerformanceCounter(&now);
    float dt = (float)(now.QuadPart - last.QuadPart) / (float)freq.QuadPart;
    last = now;
    g_time += dt;
    render();
    Sleep(1);
  }
  return (int)msg.wParam;
}
