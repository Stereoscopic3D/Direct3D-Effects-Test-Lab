#include <d3d10_1.h>
#include <d3d11.h>
#include <d3d9.h>
#include <d3dcompiler.h>
#include <dxgi.h>
#include <windows.h>

#include <cmath>
#include <cstring>
#include <memory>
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
  E_COUNT
};
static const wchar_t* effectNames[E_COUNT] = {L"Scene / baseline",
                                              L"Direct lighting (Lambert)",
                                              L"Phong specular",
                                              L"Projected shadow",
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
                                              L"Procedural normal detail"};
struct Vertex {
  float x, y, z, w, u, v;
};
static Vertex quad[4] = {{-1, -1, 0, 1, 0, 1},
                         {-1, 1, 0, 1, 0, 0},
                         {1, -1, 0, 1, 1, 1},
                         {1, 1, 0, 1, 1, 0}};
static HWND g_window = nullptr, g_apiBox = nullptr, g_effectBox = nullptr,
            g_status = nullptr;
static Api g_api = API11;
static Effect g_effect = E_BASE;
static bool g_ready = false;
static std::wstring g_error;
static IDirect3D9* d9 = nullptr;
static IDirect3DDevice9* dev9 = nullptr;
static IDirect3DVertexBuffer9* vb9 = nullptr;
static IDirect3DVertexDeclaration9* decl9 = nullptr;
static IDirect3DVertexShader9* vs9 = nullptr;
static IDirect3DPixelShader9* ps9 = nullptr;
static ID3D10Device* dev10 = nullptr;
static ID3D10Buffer* cb10 = nullptr;
static IDXGISwapChain* sc10 = nullptr;
static ID3D10RenderTargetView* rtv10 = nullptr;
static ID3D10Buffer* vb10 = nullptr;
static ID3D10VertexShader* vs10 = nullptr;
static ID3D10PixelShader* ps10 = nullptr;
static ID3D10InputLayout* layout10 = nullptr;
static ID3D11Device* dev11 = nullptr;
static ID3D11Buffer* cb11 = nullptr;
static ID3D11DeviceContext* ctx11 = nullptr;
static IDXGISwapChain* sc11 = nullptr;
static ID3D11RenderTargetView* rtv11 = nullptr;
static ID3D11Buffer* vb11 = nullptr;
static ID3D11VertexShader* vs11 = nullptr;
static ID3D11PixelShader* ps11 = nullptr;
static ID3D11InputLayout* layout11 = nullptr;
static void releaseAll() {
#define REL(x)    \
  if (x) {        \
    x->Release(); \
    x = nullptr;  \
  }
  REL(ps9)
  REL(vs9)
  REL(decl9) REL(vb9) REL(dev9) REL(d9) REL(cb10) REL(layout10) REL(ps10)
      REL(vs10) REL(vb10) REL(rtv10) REL(sc10) REL(dev10) REL(cb11)
          REL(layout11) REL(ps11) REL(vs11) REL(vb11) REL(rtv11) REL(sc11)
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
              std::to_wstring((unsigned long)hr) + L"):\n";
    if (errors) {
      int n = MultiByteToWideChar(CP_UTF8, 0, (char*)errors->GetBufferPointer(),
                                  (int)errors->GetBufferSize(), nullptr, 0);
      if (n > 0) {
        std::wstring msg(n, L'\0');
        MultiByteToWideChar(CP_UTF8, 0, (char*)errors->GetBufferPointer(),
                            (int)errors->GetBufferSize(), &msg[0], n);
        g_error += msg;
      }
      errors->Release();
    }
    return false;
  }
  if (errors) errors->Release();
  return true;
}
static bool init9() {
  d9 = Direct3DCreate9(D3D_SDK_VERSION);
  if (!d9) return false;
  D3DPRESENT_PARAMETERS p = {};
  p.Windowed = TRUE;
  p.SwapEffect = D3DSWAPEFFECT_DISCARD;
  p.hDeviceWindow = g_window;
  p.BackBufferFormat = D3DFMT_UNKNOWN;
  p.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
  if (FAILED(d9->CreateDevice(
          D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, g_window,
          D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_MULTITHREADED, &p,
          &dev9)))
    return false;
  if (FAILED(dev9->CreateVertexBuffer(sizeof(quad), 0, 0, D3DPOOL_MANAGED, &vb9,
                                      nullptr)))
    return false;
  void* data = nullptr;
  vb9->Lock(0, 0, &data, 0);
  memcpy(data, quad, sizeof(quad));
  vb9->Unlock();
  D3DVERTEXELEMENT9 elements[] = {
      {0, 0, D3DDECLTYPE_FLOAT4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION,
       0},
      {0, 16, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD,
       0},
      D3DDECL_END()};
  if (FAILED(dev9->CreateVertexDeclaration(elements, &decl9))) return false;
  ID3DBlob *v = nullptr, *pblob = nullptr;
  if (!compileShader("VSMain", "vs_3_0", &v, true) ||
      !compileShader("PSMain", "ps_3_0", &pblob, true))
    return false;
  HRESULT hr = dev9->CreateVertexShader((DWORD*)v->GetBufferPointer(), &vs9);
  if (SUCCEEDED(hr))
    hr = dev9->CreatePixelShader((DWORD*)pblob->GetBufferPointer(), &ps9);
  v->Release();
  pblob->Release();
  return SUCCEEDED(hr);
}
static bool init10() {
  DXGI_SWAP_CHAIN_DESC sd = {};
  sd.BufferCount = 1;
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
  D3D10_BUFFER_DESC bd = {};
  bd.ByteWidth = sizeof(quad);
  bd.Usage = D3D10_USAGE_DEFAULT;
  bd.BindFlags = D3D10_BIND_VERTEX_BUFFER;
  D3D10_SUBRESOURCE_DATA init = {};
  init.pSysMem = quad;
  if (FAILED(dev10->CreateBuffer(&bd, &init, &vb10))) return false;
  ID3DBlob *v = nullptr, *p = nullptr;
  if (!compileShader("VSMain", "vs_4_0", &v) ||
      !compileShader("PSMain", "ps_4_0", &p))
    return false;
  hr = dev10->CreateVertexShader(v->GetBufferPointer(), v->GetBufferSize(),
                                 &vs10);
  if (SUCCEEDED(hr))
    hr = dev10->CreatePixelShader(p->GetBufferPointer(), p->GetBufferSize(),
                                  &ps10);
  D3D10_INPUT_ELEMENT_DESC elems[] = {
      {"POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 0,
       D3D10_INPUT_PER_VERTEX_DATA, 0},
      {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 16,
       D3D10_INPUT_PER_VERTEX_DATA, 0}};
  if (SUCCEEDED(hr))
    hr = dev10->CreateInputLayout(elems, 2, v->GetBufferPointer(),
                                  v->GetBufferSize(), &layout10);
  D3D10_BUFFER_DESC cbd = {};
  cbd.ByteWidth = 16;
  cbd.Usage = D3D10_USAGE_DEFAULT;
  cbd.BindFlags = D3D10_BIND_CONSTANT_BUFFER;
  if (SUCCEEDED(hr)) hr = dev10->CreateBuffer(&cbd, nullptr, &cb10);
  v->Release();
  p->Release();
  return SUCCEEDED(hr);
}
static bool init11() {
  DXGI_SWAP_CHAIN_DESC sd = {};
  sd.BufferCount = 1;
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
  D3D11_BUFFER_DESC bd = {};
  bd.ByteWidth = sizeof(quad);
  bd.Usage = D3D11_USAGE_DEFAULT;
  bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
  D3D11_SUBRESOURCE_DATA init = {};
  init.pSysMem = quad;
  if (FAILED(dev11->CreateBuffer(&bd, &init, &vb11))) return false;
  ID3DBlob *v = nullptr, *p = nullptr;
  if (!compileShader("VSMain", "vs_4_0", &v) ||
      !compileShader("PSMain", "ps_4_0", &p))
    return false;
  hr = dev11->CreateVertexShader(v->GetBufferPointer(), v->GetBufferSize(),
                                 nullptr, &vs11);
  if (SUCCEEDED(hr))
    hr = dev11->CreatePixelShader(p->GetBufferPointer(), p->GetBufferSize(),
                                  nullptr, &ps11);
  D3D11_INPUT_ELEMENT_DESC elems[] = {
      {"POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 0,
       D3D11_INPUT_PER_VERTEX_DATA, 0},
      {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 16,
       D3D11_INPUT_PER_VERTEX_DATA, 0}};
  if (SUCCEEDED(hr))
    hr = dev11->CreateInputLayout(elems, 2, v->GetBufferPointer(),
                                  v->GetBufferSize(), &layout11);
  D3D11_BUFFER_DESC cbd = {};
  cbd.ByteWidth = 16;
  cbd.Usage = D3D11_USAGE_DEFAULT;
  cbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
  if (SUCCEEDED(hr)) hr = dev11->CreateBuffer(&cbd, nullptr, &cb11);
  v->Release();
  p->Release();
  return SUCCEEDED(hr);
}
static void initRenderer() {
  releaseAll();
  g_error.clear();
  bool ok = g_api == API9 ? init9() : g_api == API10 ? init10() : init11();
  g_ready = ok;
  if (!ok && g_error.empty())
    g_error =
        L"Could not initialize selected Direct3D device. Check GPU/driver "
        L"support.";
  SetWindowTextW(g_status, g_ready ? L"Ready — select an effect to render."
                                   : g_error.c_str());
}
static void render() {
  if (!g_ready) return;
  float params[4] = {0, (float)g_effect, 0, 0};
  if (g_api == API9) {
    D3DVIEWPORT9 vp = {0, 0, 800, 560, 0, 1};
    RECT r;
    GetClientRect(g_window, &r);
    vp.Width = (DWORD)(r.right - r.left);
    vp.Height = (DWORD)(r.bottom - r.top - 95);
    dev9->SetViewport(&vp);
    dev9->Clear(0, nullptr, D3DCLEAR_TARGET, D3DCOLOR_XRGB(18, 22, 30), 1, 0);
    if (SUCCEEDED(dev9->BeginScene())) {
      dev9->SetStreamSource(0, vb9, 0, sizeof(Vertex));
      dev9->SetVertexDeclaration(decl9);
      dev9->SetVertexShader(vs9);
      dev9->SetPixelShader(ps9);
      dev9->SetPixelShaderConstantF(0, params, 1);
      dev9->DrawPrimitive(D3DPT_TRIANGLESTRIP, 0, 2);
      dev9->EndScene();
    }
    dev9->Present(nullptr, nullptr, nullptr, nullptr);
  } else if (g_api == API10) {
    RECT r;
    GetClientRect(g_window, &r);
    D3D10_VIEWPORT vp = {0, 0, (UINT)r.right, (UINT)(r.bottom - 95), 0, 1};
    dev10->RSSetViewports(1, &vp);
    float clear[4] = {.07f, .08f, .11f, 1};
    dev10->ClearRenderTargetView(rtv10, clear);
    UINT stride = sizeof(Vertex), offset = 0;
    dev10->OMSetRenderTargets(1, &rtv10, nullptr);
    dev10->IASetInputLayout(layout10);
    dev10->IASetVertexBuffers(0, 1, &vb10, &stride, &offset);
    dev10->IASetPrimitiveTopology(D3D10_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    dev10->VSSetShader(vs10);
    dev10->PSSetShader(ps10);
    dev10->UpdateSubresource(cb10, 0, nullptr, params, 0, 0);
    dev10->PSSetConstantBuffers(0, 1, &cb10);
    dev10->Draw(4, 0);
    sc10->Present(1, 0);
  } else {
    RECT r;
    GetClientRect(g_window, &r);
    D3D11_VIEWPORT vp = {0, 0, (float)r.right, (float)(r.bottom - 95), 0, 1};
    ctx11->RSSetViewports(1, &vp);
    float clear[4] = {.07f, .08f, .11f, 1};
    ctx11->ClearRenderTargetView(rtv11, clear);
    UINT stride = sizeof(Vertex), offset = 0;
    ctx11->OMSetRenderTargets(1, &rtv11, nullptr);
    ctx11->IASetInputLayout(layout11);
    ctx11->IASetVertexBuffers(0, 1, &vb11, &stride, &offset);
    ctx11->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    ctx11->VSSetShader(vs11, nullptr, 0);
    ctx11->PSSetShader(ps11, nullptr, 0);
    ctx11->UpdateSubresource(cb11, 0, nullptr, params, 0, 0);
    ctx11->PSSetConstantBuffers(0, 1, &cb11);
    ctx11->Draw(4, 0);
    sc11->Present(1, 0);
  }
}
static void resizeRenderer() {
  if (!g_ready) return;
  if (g_api == API9) {
    initRenderer();
    return;
  }
  if (g_api == API10) {
    if (rtv10) {
      rtv10->Release();
      rtv10 = nullptr;
    }
    sc10->ResizeBuffers(0, 0, 0, DXGI_FORMAT_UNKNOWN, 0);
    ID3D10Texture2D* b = nullptr;
    if (SUCCEEDED(sc10->GetBuffer(0, __uuidof(ID3D10Texture2D), (void**)&b))) {
      dev10->CreateRenderTargetView(b, nullptr, &rtv10);
      b->Release();
    }
  } else {
    if (rtv11) {
      rtv11->Release();
      rtv11 = nullptr;
    }
    sc11->ResizeBuffers(0, 0, 0, DXGI_FORMAT_UNKNOWN, 0);
    ID3D11Texture2D* b = nullptr;
    if (SUCCEEDED(sc11->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&b))) {
      dev11->CreateRenderTargetView(b, nullptr, &rtv11);
      b->Release();
    }
  }
}
static void addItems(HWND combo, const wchar_t** names, int count) {
  for (int i = 0; i < count; i++)
    SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)names[i]);
}
static void selectApi() {
  int x = (int)SendMessageW(g_apiBox, CB_GETCURSEL, 0, 0);
  g_api = x == 0 ? API9 : x == 1 ? API10 : API11;
  initRenderer();
}
static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
  switch (m) {
    case WM_CREATE: {
      g_apiBox = CreateWindowW(
          L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST, 130, 14,
          150, 180, h, (HMENU)100, GetModuleHandleW(nullptr), nullptr);
      const wchar_t* apis[] = {L"Direct3D 9", L"Direct3D 10", L"Direct3D 11"};
      addItems(g_apiBox, apis, 3);
      SendMessageW(g_apiBox, CB_SETCURSEL, 2, 0);
      CreateWindowW(L"STATIC", L"API", WS_CHILD | WS_VISIBLE, 25, 18, 90, 22, h,
                    nullptr, nullptr, nullptr);
      g_effectBox = CreateWindowW(
          L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST, 365, 14,
          270, 300, h, (HMENU)101, GetModuleHandleW(nullptr), nullptr);
      addItems(g_effectBox, effectNames, E_COUNT);
      SendMessageW(g_effectBox, CB_SETCURSEL, 0, 0);
      CreateWindowW(L"STATIC", L"Effect", WS_CHILD | WS_VISIBLE, 300, 18, 60,
                    22, h, nullptr, nullptr, nullptr);
      CreateWindowW(L"BUTTON", L"Run selected test",
                    WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 655, 12, 130, 28, h,
                    (HMENU)102, GetModuleHandleW(nullptr), nullptr);
      g_status =
          CreateWindowW(L"STATIC", L"Initializing...", WS_CHILD | WS_VISIBLE,
                        25, 53, 760, 25, h, nullptr, nullptr, nullptr);
      initRenderer();
      return 0;
    }
    case WM_COMMAND:
      if (LOWORD(w) == 100 && HIWORD(w) == CBN_SELCHANGE) {
        selectApi();
        return 0;
      }
      if (LOWORD(w) == 101 && HIWORD(w) == CBN_SELCHANGE) {
        g_effect = (Effect)SendMessageW(g_effectBox, CB_GETCURSEL, 0, 0);
        render();
        return 0;
      }
      if (LOWORD(w) == 102) {
        g_effect = (Effect)SendMessageW(g_effectBox, CB_GETCURSEL, 0, 0);
        render();
        return 0;
      }
      break;
    case WM_SIZE:
      if (g_ready) resizeRenderer();
      return 0;
    case WM_PAINT: {
      PAINTSTRUCT ps;
      BeginPaint(h, &ps);
      EndPaint(h, &ps);
      render();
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
  WNDCLASSW wc = {};
  wc.lpfnWndProc = wndProc;
  wc.hInstance = instance;
  wc.lpszClassName = L"EffectLabWindow";
  wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
  wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
  RegisterClassW(&wc);
  g_window = CreateWindowW(wc.lpszClassName, L"Direct3D Effects Test Lab",
                           WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT,
                           CW_USEDEFAULT, 830, 680, nullptr, nullptr, instance,
                           nullptr);
  if (!g_window) return 1;
  ShowWindow(g_window, show);
  UpdateWindow(g_window);
  MSG msg;
  while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
    TranslateMessage(&msg);
    DispatchMessageW(&msg);
  }
  return (int)msg.wParam;
}
