/**
 * QR Code Creator - Generate QR codes with contact information and custom styling.
 * 
 * Dependencies:
 * - qrcodegen (QR Code Generator Library): https://github.com/nayuki/QR-Code-generator
 * - stb_image.h and stb_image_write.h: https://github.com/nothings/stb
 * 
 * Build with CMake (see CMakeLists.txt)
 */

#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <cstdint>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <regex>

// QR Code Generator library (header-only implementation included below)
#include "qrcodegen.hpp"

// STB image libraries for PNG handling
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

using namespace qrcodegen;

// Command line argument structure
struct Arguments {
    std::string url;
    std::string name;
    std::string phone;
    std::string email;
    std::string affiliation;
    std::string city;
    std::string country;
    std::string icon;
    std::string colour = "0,0,0";  // Default black
    std::string bg_colour;          // Default transparent
    std::string output = "qrcode.png";
};

// RGBA Color structure
struct RGBA {
    uint8_t r, g, b, a;
    RGBA(uint8_t r = 0, uint8_t g = 0, uint8_t b = 0, uint8_t a = 255) : r(r), g(g), b(b), a(a) {}
};

// Simple image class
class Image {
public:
    int width, height, channels;
    std::vector<uint8_t> data;
    
    Image() : width(0), height(0), channels(0) {}
    Image(int w, int h, int c = 4) : width(w), height(h), channels(c), data(w * h * c, 0) {}

    void setPixel(int x, int y, RGBA color) {
        if (x >= 0 && x < width && y >= 0 && y < height) {
            int idx = (y * width + x) * channels;
            data[idx] = color.r;
            data[idx + 1] = color.g;
            data[idx + 2] = color.b;
            if (channels == 4) data[idx + 3] = color.a;
        }
    }

    RGBA getPixel(int x, int y) const {
        if (x >= 0 && x < width && y >= 0 && y < height) {
            int idx = (y * width + x) * channels;
            uint8_t a = (channels == 4) ? data[idx + 3] : 255;
            return RGBA(data[idx], data[idx + 1], data[idx + 2], a);
        }
        return RGBA(255, 255, 255, 255);
    }

    bool load(const std::string& filename) {
        int w, h, c;
        uint8_t* imgData = stbi_load(filename.c_str(), &w, &h, &c, 4);
        if (!imgData) return false;

        width = w;
        height = h;
        channels = 4;
        data.assign(imgData, imgData + w * h * 4);
        stbi_image_free(imgData);
        return true;
    }

    bool save(const std::string& filename) const {
        return stbi_write_png(filename.c_str(), width, height, channels, data.data(), width * channels) != 0;
    }
};

// Parse color string to RGBA
RGBA parseColor(const std::string& colorStr) {
    std::string s = colorStr;

    // Remove leading # if present
    if (!s.empty() && s[0] == '#') {
        s = s.substr(1);
    }

    // Try 8-digit hex RGBA format (e.g., "FF573380")
    if (s.length() == 8) {
        bool isHex = true;
        for (char c : s) {
            if (!std::isxdigit(c)) { isHex = false; break; }
        }
        if (isHex) {
            int r = std::stoi(s.substr(0, 2), nullptr, 16);
            int g = std::stoi(s.substr(2, 2), nullptr, 16);
            int b = std::stoi(s.substr(4, 2), nullptr, 16);
            int a = std::stoi(s.substr(6, 2), nullptr, 16);
            return RGBA(r, g, b, a);
        }
    }

    // Try 6-digit hex RGB format (e.g., "FF5733")
    if (s.length() == 6) {
        bool isHex = true;
        for (char c : s) {
            if (!std::isxdigit(c)) { isHex = false; break; }
        }
        if (isHex) {
            int r = std::stoi(s.substr(0, 2), nullptr, 16);
            int g = std::stoi(s.substr(2, 2), nullptr, 16);
            int b = std::stoi(s.substr(4, 2), nullptr, 16);
            return RGBA(r, g, b);
        }
    }

    // Try RGBA format (e.g., "10,30,91,128")
    std::regex rgbaPattern(R"((\d{1,3})\s*,\s*(\d{1,3})\s*,\s*(\d{1,3})\s*,\s*(\d{1,3}))");
    std::smatch match;
    if (std::regex_match(s, match, rgbaPattern)) {
        int r = std::stoi(match[1]);
        int g = std::stoi(match[2]);
        int b = std::stoi(match[3]);
        int a = std::stoi(match[4]);
        if (r <= 255 && g <= 255 && b <= 255 && a <= 255) {
            return RGBA(r, g, b, a);
        }
    }

    // Try RGB format (e.g., "10,30,91")
    std::regex rgbPattern(R"((\d{1,3})\s*,\s*(\d{1,3})\s*,\s*(\d{1,3}))");
    if (std::regex_match(s, match, rgbPattern)) {
        int r = std::stoi(match[1]);
        int g = std::stoi(match[2]);
        int b = std::stoi(match[3]);
        if (r <= 255 && g <= 255 && b <= 255) {
            return RGBA(r, g, b);
        }
    }

    // Default to black
    std::cerr << "Warning: Invalid color format '" << colorStr << "'. Using black." << std::endl;
    return RGBA(0, 0, 0);
}

// Build QR code content from arguments
std::string buildContent(const Arguments& args) {
    // If only URL is provided, just return it
    bool hasContactInfo = !args.name.empty() || !args.phone.empty() || 
                          !args.email.empty() || !args.affiliation.empty() || 
                          !args.city.empty() || !args.country.empty();
    
    if (!args.url.empty() && !hasContactInfo) {
        return args.url;
    }
    
    // Build vCard format
    if (hasContactInfo) {
        std::ostringstream vcard;
        vcard << "BEGIN:VCARD\n";
        vcard << "VERSION:3.0\n";
        
        if (!args.name.empty()) {
            vcard << "FN:" << args.name << "\n";
            vcard << "N:" << args.name << ";;;\n";
        }
        
        if (!args.phone.empty()) {
            vcard << "TEL:" << args.phone << "\n";
        }
        
        if (!args.email.empty()) {
            vcard << "EMAIL:" << args.email << "\n";
        }
        
        if (!args.affiliation.empty()) {
            vcard << "ORG:" << args.affiliation << "\n";
        }
        
        if (!args.city.empty() || !args.country.empty()) {
            vcard << "ADR:;;" << ";" << args.city << ";;;" << args.country << "\n";
        }
        
        if (!args.url.empty()) {
            vcard << "URL:" << args.url << "\n";
        }
        
        vcard << "END:VCARD";
        return vcard.str();
    }
    
    return args.url;
}

// Create QR code image
Image createQRImage(const QrCode& qr, RGBA color, RGBA bgColor, int scale = 10, int border = 4) {
    int size = qr.getSize();
    int imgSize = (size + border * 2) * scale;
    Image img(imgSize, imgSize, 4);

    // Fill with background color
    for (int y = 0; y < imgSize; y++) {
        for (int x = 0; x < imgSize; x++) {
            img.setPixel(x, y, bgColor);
        }
    }

    // Draw QR code modules
    for (int qy = 0; qy < size; qy++) {
        for (int qx = 0; qx < size; qx++) {
            if (qr.getModule(qx, qy)) {
                int px = (qx + border) * scale;
                int py = (qy + border) * scale;
                for (int dy = 0; dy < scale; dy++) {
                    for (int dx = 0; dx < scale; dx++) {
                        img.setPixel(px + dx, py + dy, color);
                    }
                }
            }
        }
    }

    return img;
}

// Add icon to center of QR code
void addIcon(Image& qrImg, const std::string& iconPath, RGBA bgColor) {
    Image icon;
    if (!icon.load(iconPath)) {
        std::cerr << "Warning: Could not load icon: " << iconPath << std::endl;
        return;
    }

    // Calculate icon size (about 20-25% of QR code)
    int maxIconSize = std::min(qrImg.width, qrImg.height) / 4;

    // Calculate scale to fit icon
    double scale = std::min((double)maxIconSize / icon.width, (double)maxIconSize / icon.height);
    int newWidth = (int)(icon.width * scale);
    int newHeight = (int)(icon.height * scale);

    // Calculate position to center the icon
    int posX = (qrImg.width - newWidth) / 2;
    int posY = (qrImg.height - newHeight) / 2;

    // Draw background with padding
    int padding = 5;
    for (int y = posY - padding; y < posY + newHeight + padding; y++) {
        for (int x = posX - padding; x < posX + newWidth + padding; x++) {
            qrImg.setPixel(x, y, bgColor);
        }
    }

    // Simple nearest-neighbor scaling and copy
    for (int y = 0; y < newHeight; y++) {
        for (int x = 0; x < newWidth; x++) {
            int srcX = (int)(x / scale);
            int srcY = (int)(y / scale);
            RGBA pixel = icon.getPixel(srcX, srcY);
            qrImg.setPixel(posX + x, posY + y, pixel);
        }
    }
}

// Print usage information
void printUsage(const char* programName) {
    std::cout << "QR Code Creator - Generate QR codes with contact information\n\n";
    std::cout << "Usage: " << programName << " [options]\n\n";
    std::cout << "At least one content option is required:\n";
    std::cout << "  -w, --www, --url <url>         URL/website address\n";
    std::cout << "  -n, --name <name>              Full name\n";
    std::cout << "  -p, --phone-number <phone>     Phone number\n";
    std::cout << "  -e, --email <email>            Email address\n";
    std::cout << "  -a, --affiliation <org>        Organization/Institution\n";
    std::cout << "  -c, --city <city>              City\n";
    std::cout << "  -H, --country <country>        Country\n\n";
    std::cout << "Styling options:\n";
    std::cout << "  -i, --icon <path>              Path to icon image for center\n";
    std::cout << "  --colour, --color <color>      QR code color (hex: #FF5733, #FF573380, or RGB(A): 10,30,91[,128])\n";
    std::cout << "  --bg-colour, --bg-color <color> Background color (same formats, default: transparent)\n";
    std::cout << "  -o, --output <file>            Output filename (default: qrcode.png)\n\n";
    std::cout << "Examples:\n";
    std::cout << "  " << programName << " --url https://example.com\n";
    std::cout << "  " << programName << " --name \"John Doe\" --email john@example.com\n";
    std::cout << "  " << programName << " --url https://example.com --colour \"#FF5733\" --icon logo.png\n";
}

// Parse command line arguments
Arguments parseArguments(int argc, char* argv[]) {
    Arguments args;
    
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        
        auto getNextArg = [&]() -> std::string {
            if (i + 1 < argc) {
                return argv[++i];
            }
            throw std::runtime_error("Missing argument for " + arg);
        };
        
        if (arg == "-w" || arg == "--www" || arg == "--url") {
            args.url = getNextArg();
        } else if (arg == "-n" || arg == "--name") {
            args.name = getNextArg();
        } else if (arg == "-p" || arg == "--phone-number") {
            args.phone = getNextArg();
        } else if (arg == "-e" || arg == "--email") {
            args.email = getNextArg();
        } else if (arg == "-a" || arg == "--affiliation" || arg == "--institution") {
            args.affiliation = getNextArg();
        } else if (arg == "-c" || arg == "--city") {
            args.city = getNextArg();
        } else if (arg == "-H" || arg == "--country") {
            args.country = getNextArg();
        } else if (arg == "-i" || arg == "--icon") {
            args.icon = getNextArg();
        } else if (arg == "--colour" || arg == "--color") {
            args.colour = getNextArg();
        } else if (arg == "--bg-colour" || arg == "--bg-color") {
            args.bg_colour = getNextArg();
        } else if (arg == "-o" || arg == "--output") {
            args.output = getNextArg();
        } else if (arg == "-h" || arg == "--help") {
            printUsage(argv[0]);
            exit(0);
        } else {
            std::cerr << "Unknown option: " << arg << std::endl;
            printUsage(argv[0]);
            exit(1);
        }
    }
    
    return args;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage(argv[0]);
        return 1;
    }
    
    try {
        Arguments args = parseArguments(argc, argv);
        
        // Check if at least one content argument is provided
        bool hasContent = !args.url.empty() || !args.name.empty() || 
                          !args.phone.empty() || !args.email.empty() ||
                          !args.affiliation.empty() || !args.city.empty() || 
                          !args.country.empty();
        
        if (!hasContent) {
            std::cerr << "Error: At least one content option is required.\n";
            printUsage(argv[0]);
            return 1;
        }
        
        // Build content
        std::string content = buildContent(args);
        if (content.empty()) {
            std::cerr << "Error: Could not generate QR code content.\n";
            return 1;
        }
        
        // Parse colors
        RGBA color = parseColor(args.colour);
        RGBA bgColor = args.bg_colour.empty() ? RGBA(0, 0, 0, 0) : parseColor(args.bg_colour);

        // Generate QR code
        QrCode qr = QrCode::encodeText(content.c_str(), QrCode::Ecc::HIGH);

        // Create image
        Image img = createQRImage(qr, color, bgColor);

        // Add icon if specified
        if (!args.icon.empty()) {
            addIcon(img, args.icon, bgColor);
        }
        
        // Save image
        if (!img.save(args.output)) {
            std::cerr << "Error: Could not save image to " << args.output << std::endl;
            return 1;
        }
        
        std::cout << "QR code successfully created: " << args.output << std::endl;
        std::cout << "Content encoded:\n" << content << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
