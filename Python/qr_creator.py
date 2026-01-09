#!/usr/bin/env python3
"""
QR Code Creator - Generate QR codes with contact information and custom styling.
"""

import argparse
import sys
import re
import qrcode
from qrcode.constants import ERROR_CORRECT_H
from PIL import Image


def parse_color(color_str: str) -> tuple:
    """
    Parse color string to RGB tuple.
    Accepts hex (e.g., #FF5733 or FF5733) or RGB (e.g., 255,87,51 or 10,30,91).
    """
    if color_str is None:
        return (0, 0, 0)  # Default black
    
    color_str = color_str.strip()
    
    # Try RGB format (e.g., "10,30,91")
    rgb_match = re.match(r'^(\d{1,3})\s*,\s*(\d{1,3})\s*,\s*(\d{1,3})$', color_str)
    if rgb_match:
        r, g, b = int(rgb_match.group(1)), int(rgb_match.group(2)), int(rgb_match.group(3))
        if all(0 <= c <= 255 for c in (r, g, b)):
            return (r, g, b)
        else:
            raise ValueError(f"RGB values must be between 0 and 255: {color_str}")
    
    # Try hex format (with or without #)
    hex_str = color_str.lstrip('#')
    if len(hex_str) == 6 and all(c in '0123456789ABCDEFabcdef' for c in hex_str):
        return tuple(int(hex_str[i:i+2], 16) for i in (0, 2, 4))
    
    # Try common color names
    color_names = {
        'black': (0, 0, 0),
        'white': (255, 255, 255),
        'red': (255, 0, 0),
        'green': (0, 255, 0),
        'blue': (0, 0, 255),
        'yellow': (255, 255, 0),
        'cyan': (0, 255, 255),
        'magenta': (255, 0, 255),
    }
    if color_str.lower() in color_names:
        return color_names[color_str.lower()]
    
    raise ValueError(f"Invalid color format: {color_str}. Use hex (e.g., #FF5733) or RGB (e.g., 10,30,91)")


def build_qr_content(args) -> str:
    """
    Build the QR code content based on provided arguments.
    Uses vCard format for contact information.
    """
    parts = []
    
    # If only URL is provided, just use the URL directly
    if args.url and not any([args.name, args.phone, args.email, args.affiliation, args.city, args.country]):
        return args.url
    
    # Build vCard format for contact information
    has_contact_info = any([args.name, args.phone, args.email, args.affiliation, args.city, args.country])
    
    if has_contact_info or (args.url and has_contact_info):
        vcard_lines = ["BEGIN:VCARD", "VERSION:3.0"]
        
        if args.name:
            vcard_lines.append(f"FN:{args.name}")
            vcard_lines.append(f"N:{args.name};;;")
        
        if args.phone:
            vcard_lines.append(f"TEL:{args.phone}")
        
        if args.email:
            vcard_lines.append(f"EMAIL:{args.email}")
        
        if args.affiliation:
            vcard_lines.append(f"ORG:{args.affiliation}")
        
        if args.city or args.country:
            addr_parts = ["", "", "", args.city or "", "", "", args.country or ""]
            vcard_lines.append(f"ADR:;;{';'.join(addr_parts[2:])}")
        
        if args.url:
            vcard_lines.append(f"URL:{args.url}")
        
        vcard_lines.append("END:VCARD")
        return "\n".join(vcard_lines)
    
    # Fallback: just return URL if provided
    if args.url:
        return args.url
    
    return ""


def add_icon_to_qr(qr_img: Image.Image, icon_path: str) -> Image.Image:
    """
    Add an icon/logo to the center of the QR code.
    """
    try:
        icon = Image.open(icon_path)
        
        # Convert icon to RGBA if necessary
        if icon.mode != 'RGBA':
            icon = icon.convert('RGBA')
        
        # Calculate icon size (about 20% of QR code size)
        qr_width, qr_height = qr_img.size
        icon_max_size = int(min(qr_width, qr_height) * 0.25)
        
        # Resize icon while maintaining aspect ratio
        icon_width, icon_height = icon.size
        scale = min(icon_max_size / icon_width, icon_max_size / icon_height)
        new_size = (int(icon_width * scale), int(icon_height * scale))
        icon = icon.resize(new_size, Image.Resampling.LANCZOS)
        
        # Calculate position to center the icon
        pos_x = (qr_width - icon.width) // 2
        pos_y = (qr_height - icon.height) // 2
        
        # Create a white background for the icon
        qr_img_with_icon = qr_img.copy()
        if qr_img_with_icon.mode != 'RGBA':
            qr_img_with_icon = qr_img_with_icon.convert('RGBA')
        
        # Create white background slightly larger than icon
        padding = 10
        bg_size = (icon.width + padding * 2, icon.height + padding * 2)
        bg = Image.new('RGBA', bg_size, (255, 255, 255, 255))
        bg_pos = (pos_x - padding, pos_y - padding)
        
        # Paste background then icon
        qr_img_with_icon.paste(bg, bg_pos)
        qr_img_with_icon.paste(icon, (pos_x, pos_y), icon)
        
        return qr_img_with_icon
        
    except FileNotFoundError:
        print(f"Warning: Icon file not found: {icon_path}. Generating QR code without icon.")
        return qr_img
    except Exception as e:
        print(f"Warning: Could not add icon: {e}. Generating QR code without icon.")
        return qr_img


def create_qr_code(content: str, color: tuple, icon_path: str = None, output_file: str = "qrcode.png") -> str:
    """
    Create a QR code image with the given content and styling.
    """
    # Create QR code with high error correction (needed for icon overlay)
    qr = qrcode.QRCode(
        version=None,  # Auto-determine size
        error_correction=ERROR_CORRECT_H,  # High error correction for icon support
        box_size=10,
        border=4,
    )
    
    qr.add_data(content)
    qr.make(fit=True)
    
    # Create the QR code image
    qr_img = qr.make_image(fill_color=color, back_color=(255, 255, 255))
    
    # Convert to PIL Image if necessary
    if hasattr(qr_img, 'get_image'):
        qr_img = qr_img.get_image()
    
    # Convert to RGB mode for consistent handling
    if qr_img.mode != 'RGB':
        qr_img = qr_img.convert('RGB')
    
    # Add icon if specified
    if icon_path:
        qr_img = add_icon_to_qr(qr_img, icon_path)
    
    # Save the image
    qr_img.save(output_file)
    return output_file


def main():
    parser = argparse.ArgumentParser(
        description="Generate QR codes with contact information and custom styling.",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  %(prog)s --url https://example.com
  %(prog)s --name "John Doe" --email john@example.com --phone "+1234567890"
  %(prog)s --url https://example.com --icon logo.png --colour "#FF5733"
  %(prog)s --name "Jane" --affiliation "ACME Corp" --colour 10,30,91
        """
    )
    
    # Contact information arguments
    parser.add_argument('-w', '--www', '--url', dest='url',
                        help='URL/website address')
    parser.add_argument('-n', '--name',
                        help='Full name')
    parser.add_argument('-p', '--phone-number', dest='phone',
                        help='Phone number')
    parser.add_argument('-e', '--email',
                        help='Email address')
    parser.add_argument('-a', '--affiliation', '--institution', dest='affiliation',
                        help='Organization/Institution/Affiliation')
    parser.add_argument('-c', '--city',
                        help='City')
    parser.add_argument('-H', '--country',
                        help='Country (use -H to avoid conflict with -h/--help)')
    
    # Styling arguments
    parser.add_argument('-i', '--icon',
                        help='Path to icon/logo image to place at center of QR code')
    parser.add_argument('--colour', '--color', dest='colour',
                        help='QR code color (hex e.g., #FF5733 or RGB e.g., 10,30,91). Default: black')
    
    # Output argument
    parser.add_argument('-o', '--output', default='qrcode.png',
                        help='Output filename (default: qrcode.png)')
    
    args = parser.parse_args()
    
    # Check if at least one content argument is provided
    content_args = [args.url, args.name, args.phone, args.email, 
                    args.affiliation, args.city, args.country]
    
    if not any(content_args):
        parser.error("At least one of --url, --name, --phone-number, --email, "
                     "--affiliation, --city, or --country is required")
    
    # Build QR content
    content = build_qr_content(args)
    
    if not content:
        print("Error: Could not generate QR code content.", file=sys.stderr)
        sys.exit(1)
    
    # Parse color
    try:
        color = parse_color(args.colour)
    except ValueError as e:
        print(f"Error: {e}", file=sys.stderr)
        sys.exit(1)
    
    # Create QR code
    try:
        output_file = create_qr_code(content, color, args.icon, args.output)
        print(f"QR code successfully created: {output_file}")
        print(f"Content encoded:\n{content}")
    except Exception as e:
        print(f"Error creating QR code: {e}", file=sys.stderr)
        sys.exit(1)


if __name__ == "__main__":
    main()
