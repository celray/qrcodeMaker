# QR Code Creator

A command-line QR code generator available in both C++ and Python. I like this one because I can install it on my linux machine and just call it from terminal anywhere. Should work fine on windows too.

## Features

- Generate QR codes with various contact information:
  - URL/Website
  - Name
  - Phone number
  - Email
  - Organization/Institution
  - City
  - Country
- Custom QR code colors (hex or RGB format)
- Add a logo/icon to the center of the QR code
- vCard format for contact information

## Python Version

### Requirements

- Python 3.7+
- See `Python/requirements.txt` for dependencies

### Installation

```bash
cd Python
pip install -r requirements.txt
```

### Usage

```bash
python qr_creator.py --url https://example.com
python qr_creator.py --name "John Doe" --email john@example.com --phone "+1234567890"
python qr_creator.py --url https://example.com --icon logo.png --colour "#FF5733"
python qr_creator.py --name "Jane" --affiliation "ACME Corp" --colour 10,30,91
```

## C++ Version

### Requirements

- CMake 3.14+
- C++17 compatible compiler
- Git (for fetching dependencies)

### Building

```bash
cd CPP
mkdir build
cd build
cmake ..
cmake --build .
```

The executable will be created in `CPP/build/bin/`.

### Usage

```bash
./qr_creator --url https://example.com
./qr_creator --name "John Doe" --email john@example.com
./qr_creator --url https://example.com --colour "#FF5733" --icon logo.png
```

## Command Line Arguments

| Short | Long | Description |
|-------|------|-------------|
| `-w` | `--www`, `--url` | URL/website address |
| `-n` | `--name` | Full name |
| `-p` | `--phone-number` | Phone number |
| `-e` | `--email` | Email address |
| `-a` | `--affiliation`, `--institution` | Organization/Institution |
| `-c` | `--city` | City |
| `-H` | `--country` | Country |
| `-i` | `--icon` | Path to icon/logo for center |
| | `--colour`, `--color` | QR code color (hex or RGB) |
| `-o` | `--output` | Output filename (default: qrcode.png) |

## Color Format

- **Hex**: `#FF5733` or `FF5733`
- **RGB**: `255,87,51` or `10,30,91`

## License

MIT License
