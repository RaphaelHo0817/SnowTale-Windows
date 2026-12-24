// One independent D3D11/D2D target per monitor. Copy BGRA back for layered
// window hit testing, including the one-alpha interaction surface.
#include <windows.h>
#include <d3d11.h>
#include <d2d1.h>
#include <stdlib.h>
struct Target {
  ID3D11Device *dev;
  ID3D11DeviceContext *ctx;
  ID3D11Texture2D *tex, *host;
  ID2D1Factory *factory;
  ID2D1RenderTarget *rt;
  ID2D1SolidColorBrush *brush;
  unsigned w, h, last;
  ID2D1SolidColorBrush *color(unsigned c, int a) {
    unsigned k = (c & 0xffffff) | ((unsigned)a << 24);
    if (k != last) {
      brush->SetColor(D2D1::ColorF(c, a / 255.f));
      last = k;
    }
    return brush;
  }
};
template <class T> static void release(T *p) {
  if (p)
    p->Release();
}
extern "C" void gpuFree(Target *g) {
  if (!g)
    return;
  release(g->brush);
  release(g->rt);
  release(g->factory);
  release(g->host);
  release(g->tex);
  release(g->ctx);
  release(g->dev);
  free(g);
}
extern "C" Target *gpuCreate(unsigned w, unsigned h) {
  Target *g = (Target *)calloc(1, sizeof(Target));
  if (!g)
    return nullptr;
  g->w = w;
  g->h = h;
  D3D11_TEXTURE2D_DESC desc = {};
  desc.Width = w;
  desc.Height = h;
  desc.MipLevels = 1;
  desc.ArraySize = 1;
  desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
  desc.SampleDesc.Count = 1;
  desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
  IDXGISurface *surface = nullptr;
  auto props = D2D1::RenderTargetProperties(
      D2D1_RENDER_TARGET_TYPE_DEFAULT,
      D2D1::PixelFormat(desc.Format, D2D1_ALPHA_MODE_PREMULTIPLIED), 96, 96);
  if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr,
                               D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0,
                               D3D11_SDK_VERSION, &g->dev, nullptr, &g->ctx)) ||
      FAILED(g->dev->CreateTexture2D(&desc, nullptr, &g->tex)) ||
      FAILED(
          D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &g->factory)) ||
      FAILED(g->tex->QueryInterface(__uuidof(IDXGISurface), (void **)&surface)))
    goto fail;
  desc.BindFlags = 0;
  desc.Usage = D3D11_USAGE_STAGING;
  desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
  if (FAILED(g->dev->CreateTexture2D(&desc, nullptr, &g->host)) ||
      FAILED(
          g->factory->CreateDxgiSurfaceRenderTarget(surface, &props, &g->rt)) ||
      FAILED(g->rt->CreateSolidColorBrush(D2D1::ColorF(0, 0, 0, 0), &g->brush)))
    goto fail;
  release(surface);
  return g;
fail:
  release(surface);
  gpuFree(g);
  return nullptr;
}
extern "C" void gpuBegin(Target *g, int active) {
  g->rt->BeginDraw();
  g->rt->Clear(D2D1::ColorF(0, 0, 0, active ? 1.f / 255 : 0));
}
extern "C" int gpuEnd(Target *g, unsigned *dst) {
  if (FAILED(g->rt->EndDraw()))
    return 0;
  g->ctx->CopyResource(g->host, g->tex);
  D3D11_MAPPED_SUBRESOURCE map;
  if (FAILED(g->ctx->Map(g->host, 0, D3D11_MAP_READ, 0, &map)))
    return 0;
  for (unsigned y = 0; y < g->h; ++y)
    memcpy(dst + g->w * y, (BYTE *)map.pData + (size_t)y * map.RowPitch,
           g->w * 4);
  g->ctx->Unmap(g->host, 0);
  return 1;
}
extern "C" void gpuCircle(Target *g, float x, float y, float r, unsigned c,
                          int a) {
  g->rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(x + .5f, y + .5f), r, r),
                     g->color(c, a));
}
extern "C" void gpuRect(Target *g, int x, int y, int w, int h, unsigned c,
                        int a) {
  g->rt->FillRectangle(D2D1::RectF(x, y, x + w, y + h), g->color(c, a));
}
extern "C" void gpuLine(Target *g, float x, float y, float X, float Y, float r,
                        unsigned c) {
  g->rt->DrawLine(D2D1::Point2F(x, y), D2D1::Point2F(X, Y), g->color(c, 255),
                  2 * r);
  if (r > 1.3f) {
    gpuCircle(g, x, y, r, c, 255);
    gpuCircle(g, X, Y, r, c, 255);
  }
}
