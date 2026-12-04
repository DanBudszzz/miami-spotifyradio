// Home screen tile and the page it opens.
// The tile is a "web app" like Payload Manager's or Kraken Mount's: /user/app/<id>/sce_sys/param.json with
// applicationCategoryType 65536 and a deeplinkUri, plus icon0.png, registered with sceAppInstUtilAppInstallTitleDir
// (the SDK's samples/install_app). Opening it starts the console's browser on deeplinkUri: http://127.0.0.1:9201/app,
// a page with a QR code and the address to set the radio up from a phone or a computer.
#include "homeapp.h"
#include "app_icon.h"
#include "lang.h"
#include "yt/log.hpp"
#include "../vendor/qrcodegen/qrcodegen.h"
#include <cstdio>
#include <cstring>
#include <string>
#include <sys/stat.h>

extern "C" {
int sceAppInstUtilInitialize(void);
int sceAppInstUtilAppInstallTitleDir(const char *title_id, const char *dir, void *unused);
}

static const char *APP_ID = "VYTM00001";

static bool same_file(const char *path, const void *data, size_t n) {
    FILE *f = fopen(path, "rb"); if (!f) return false;
    std::string cur; char b[4096]; size_t r;
    while ((r = fread(b, 1, sizeof b, f)) > 0) cur.append(b, r);
    fclose(f);
    return cur.size() == n && !memcmp(cur.data(), data, n);
}
static bool write_file(const char *path, const void *data, size_t n) {
    std::string tmp = std::string(path) + ".tmp";
    FILE *f = fopen(tmp.c_str(), "wb"); if (!f) return false;
    bool ok = fwrite(data, 1, n, f) == n; if (fclose(f)) ok = false;
    return ok && !rename(tmp.c_str(), path);
}

void home_app_install(int port) {
    std::string dir = std::string("/user/app/") + APP_ID, sys = dir + "/sce_sys";
    std::string param = std::string("{\"applicationCategoryType\":65536,\"titleId\":\"") + APP_ID +
        "\",\"deeplinkUri\":\"http://127.0.0.1:" + std::to_string(port) + "/app\",\"localizedParameters\":{\"defaultLanguage\":\"en-US\","
        "\"en-US\":{\"titleName\":\"YT Music Radio\"},\"es-ES\":{\"titleName\":\"Radio YT Music\"},\"es-419\":{\"titleName\":\"Radio YT Music\"}}}";
    std::string pj = sys + "/param.json", ic = sys + "/icon0.png";
    bool fresh = same_file(pj.c_str(), param.data(), param.size()) && same_file(ic.c_str(), APP_ICON_PNG, sizeof APP_ICON_PNG);
    struct stat st;
    if (fresh && !stat("/data/vi-ytm/app-registered", &st)) return;          // in place and registered by an earlier run
    mkdir(dir.c_str(), 0755); mkdir(sys.c_str(), 0755);
    if (!write_file(pj.c_str(), param.data(), param.size()) || !write_file(ic.c_str(), APP_ICON_PNG, sizeof APP_ICON_PNG)) {
        yt::log::line("home app: could not write %s", sys.c_str()); return;
    }
    int e = sceAppInstUtilInitialize();
    if (e) { yt::log::line("home app: sceAppInstUtilInitialize %x", (unsigned)e); return; }
    e = sceAppInstUtilAppInstallTitleDir(APP_ID, "/user/app/", nullptr);
    yt::log::line("home app: %s registered (sceAppInstUtilAppInstallTitleDir %x)", APP_ID, (unsigned)e);
    if (!e) { FILE *f = fopen("/data/vi-ytm/app-registered", "w"); if (f) fclose(f); }
}

std::string qr_svg(const std::string &text) {
    uint8_t qr[qrcodegen_BUFFER_LEN_MAX], tmp[qrcodegen_BUFFER_LEN_MAX];
    if (!qrcodegen_encodeText(text.c_str(), tmp, qr, qrcodegen_Ecc_MEDIUM, qrcodegen_VERSION_MIN, qrcodegen_VERSION_MAX, qrcodegen_Mask_AUTO, true)) return "";
    int n = qrcodegen_getSize(qr), q = 4, w = n + 2 * q;
    std::string p;
    for (int y = 0; y < n; y++) for (int x = 0; x < n; x++)
        if (qrcodegen_getModule(qr, x, y)) p += "M" + std::to_string(x + q) + "," + std::to_string(y + q) + "h1v1h-1z";
    return "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 " + std::to_string(w) + " " + std::to_string(w) +
           "\" shape-rendering=\"crispEdges\"><rect width=\"100%\" height=\"100%\" fill=\"#fff\"/><path fill=\"#000\" d=\"" + p + "\"/></svg>";
}

// the page the tile opens (console browser, TV distance): QR + address, in the console's language
std::string app_page(const std::string &ip, int port) {
    std::string url = ip.empty() ? std::string(L("http://IP-de-la-PS5:", "http://PS5-IP:")) + std::to_string(port) : "http://" + ip + ":" + std::to_string(port);
    std::string svg = ip.empty() ? "" : qr_svg(url + "/");
    std::string h = std::string("<!doctype html><html lang=\"") + L("es", "en") + "\"><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width,initial-scale=1\"><title>YT Music Radio</title><style>"
        "*{box-sizing:border-box}html{background:#9a7fd6}body{margin:0;min-height:100vh;display:flex;align-items:center;justify-content:center;color:#fff4f8;font:22px/1.45 system-ui,-apple-system,Segoe UI,Roboto,sans-serif}"
        "body:before{content:'';position:fixed;inset:0;z-index:-2;background:#b58ad8 url(/bg.jpg) center bottom/cover no-repeat}"
        "body:after{content:'';position:fixed;inset:0;z-index:-1;background:linear-gradient(180deg,rgba(59,20,107,.3),rgba(59,20,107,.06) 45%,rgba(59,20,107,.14))}"
        ".box{display:flex;gap:64px;align-items:center;padding:48px 56px;max-width:1500px;background:rgba(52,16,96,.52);border:1px solid rgba(255,190,220,.18);border-radius:36px;-webkit-backdrop-filter:blur(16px) saturate(1.25);backdrop-filter:blur(16px) saturate(1.25);box-shadow:0 24px 70px rgba(30,6,60,.4)}"
        ".qr{width:420px;height:420px;background:#fff;border-radius:28px;padding:18px;flex:none;box-shadow:0 0 0 6px rgba(243,106,120,.35),0 20px 60px rgba(30,6,60,.5)}.qr svg{width:100%;height:100%;display:block}"
        ".logo{display:flex;align-items:center;gap:18px;margin-bottom:18px}.logo i{width:64px;height:64px;border-radius:50%;background:linear-gradient(135deg,#C9349B,#F36A78 55%,#FFB458);display:grid;place-items:center;box-shadow:0 0 0 10px rgba(243,106,120,.2),0 8px 28px rgba(201,52,155,.5)}"
        ".logo i:after{content:'';border-left:22px solid #fff;border-top:14px solid transparent;border-bottom:14px solid transparent;margin-left:6px}"
        "h1{font-size:46px;margin:0;line-height:1.1;font-weight:800;letter-spacing:.02em;text-transform:uppercase}.sub{color:#ecd0e2;margin:4px 0 30px}"
        ".step{display:flex;gap:16px;margin:16px 0;align-items:flex-start}.n{width:40px;height:40px;border-radius:50%;background:linear-gradient(135deg,#C9349B,#F36A78);display:grid;place-items:center;font-weight:700;font-style:normal;flex:none}"
        ".url{font:700 34px ui-monospace,Menlo,monospace;color:#FFB458;background:rgba(20,4,40,.5);border:1px dashed rgba(255,180,88,.55);border-radius:16px;padding:12px 18px;display:inline-block;margin-top:8px}"
        ".note{color:#e0bfd6;font-size:18px;margin-top:26px}a.btn{display:inline-block;margin-top:26px;padding:16px 28px;border-radius:14px;background:rgba(255,255,255,.1);border:1px solid rgba(255,190,220,.25);color:#fff4f8;text-decoration:none;font-size:20px}a.btn:focus,a.btn:hover{background:linear-gradient(135deg,#C9349B,#F36A78 55%,#FF9B55);border-color:transparent}"
        "</style><div class=\"box\">";
    if (!svg.empty()) h += "<div class=\"qr\">" + svg + "</div>";
    h += std::string("<div><div class=\"logo\"><i></i><div><h1>") + L("Radio YT Music", "YT Music Radio") + "</h1></div></div><p class=\"sub\">" +
         L("Configura la emisora de Miami Simulator desde tu móvil o tu ordenador.", "Set up the Miami Simulator station from your phone or computer.") + "</p>";
    if (!svg.empty()) h += std::string("<div class=\"step\"><i class=\"n\">1</i><div>") + L("Escanea el código QR con la cámara del móvil.", "Scan the QR code with your phone's camera.") + "</div></div>";
    h += std::string("<div class=\"step\"><i class=\"n\">") + (svg.empty() ? "1" : "2") + "</i><div>" +
         L("O escribe esta dirección en el navegador de tu ordenador:", "Or type this address in your computer's browser:") + "<br><span class=\"url\">" + url + "</span></div></div>" +
         "<p class=\"note\">" + L("El móvil o el ordenador tienen que estar en la misma red Wi-Fi que la PS5.", "Your phone or computer must be on the same Wi-Fi network as the PS5.") + "</p>" +
         "<a class=\"btn\" href=\"/\">" + L("Configurar aquí, en la consola", "Set it up here, on the console") + "</a></div></div></html>";
    return h;
}
