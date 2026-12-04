#pragma once
#include <string>
// puts the "Miami SpotifyRadio" tile on the home screen (once; again when its files changed or were removed)
void home_app_install(int port);
// the QR code of text as an SVG document; empty when it does not fit
std::string qr_svg(const std::string &text);
// the page the tile opens in the console's browser: QR code and address of the settings page
std::string app_page(const std::string &ip, int port);
// the logo (the tile icon, 512x512 PNG), served as /logo.png
std::string app_icon_png();
