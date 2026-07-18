from PIL import Image, ImageDraw, ImageFont
from pathlib import Path
import subprocess
import time
import sys
import re

def generate_ch_img(ch_set, dir, width, height, font_name, font_style):

    with open('matrix_input', 'w', encoding='utf-16-le') as f:
        if font_name == 'dengxian':
            f.write('font:等线\n')
        elif font_name == 'Inconsolata':
            f.write('font:Inconsolata\n')
        elif font_name == 'LXGW':
            f.write('font:霞鹜文楷等宽\n')
        elif font_name == 'songti':
            f.write('font:宋体\n')

        f.write('style:'+ font_style + '\n')
        f.write('height:'+ f'{height}' + '\n')
        f.write('average_width:' + f'{width}' + '\n')
        f.write('output:' + str(dir) + '\n')

        text = ''.join(ch_set)
        f.write('text:' + text + '\n')

    res = subprocess.run(['type_matrix.exe', 'matrix_input'], shell=True)
    Path('matrix_input').unlink()


def read_char():

    with open('string_list.txt', 'r', encoding ='utf8') as f:
        char_set = set()
        for ch in f.read():
            if ch != '\n':
                char_set.add(ch)

    return char_set


def image_to_vertical_bytes(image_path):
    img = Image.open(image_path)  # mono picture
    width, height = img.size
    bytes_per_column = (height + 7) // 8

    bitmap_data = []

    for x in range(width):
        for byte_index in range(bytes_per_column):
            byte = 0
            for bit in range(8):
                y = byte_index * 8 + bit
                if y < height:
                    pixel = img.getpixel((x, y))
                    if pixel == 1:  # black: 1
                        byte |= (1 << bit)
            bitmap_data.append(byte)

    pixel_data_str = '    '

    for i, byte in enumerate(bitmap_data):
        if i and i % width == 0 :
            pixel_data_str += "\n    "
        pixel_data_str += f"0x{byte:02X}, "

    return pixel_data_str


def img_pixels_bytes(img):

    im = Image.open(img)
    im_data = im.getdata()

    # print(im.width, im.height, len(im_data))

    data = 0
    im_pixel_data_str = ''

    for i in range(im.height // 8):
        for j in range(im.width):
            for k in range(8):
                if im_data[j + k * im.width + i * 8 * im.width]:
                    data |= 1 << k
                else:
                    data |= 0 << k

            im_pixel_data_str += f"{data:#04x},"
            data = 0
        im_pixel_data_str += "\n"

    data = 0
    if (im.height % 8):
        for j in range(im.width):
            for k in range(8):
                if (k < im.height % 8):
                    value =  im_data[j + k * im.width + (im.height // 8) * 8 * im.width]
                    if value:
                        data |= 1 << k
                    else:
                        data |= 0 << k
                else:
                    data |= 0 << k
            im_pixel_data_str += f"{data:#04x},"
            data = 0

    im.close()
    
    return im_pixel_data_str


# generate C code files
# def generate_font_data_file(path, height, font_name, font_style):

#     count = 0
#     with open(f'{font_name.lower()}_{font_style}_{height}.c', 'w', encoding='utf8') as f:
        
#         f.write('#include "font_data.h"\n\n')
#         # f.write('#include "font_internal.h"\n\n')
        
#         for im in path.glob('*.bmp'):
#             chinese_ch = chr(int(im.stem, 16))
#             f.write('static const char font_' + im.stem +'[] = {//' + chinese_ch + '\n')
#             f.write(image_to_vertical_bytes(im) + '\n};\n\n')

#         f.write(f'const char_info_t {font_name.lower()}_{font_style}_{height}_char_set[] = {{\n')
#         for im in path.glob('*.bmp'):
#             img = Image.open(im)
#             utf8_encode_str  = str(chr(int(im.stem, 16)).encode('utf8')).strip('b')
#             unicode  = int(im.stem, 16)

#             chinese_ch = chr(int(im.stem, 16))
#             # print(str(chr(int(im.stem, 16))))
#             f.write('	{'  + f'{unicode:#06x}, font_{im.stem}, {img.width}, {img.height}' + '}, //' + chinese_ch + f' {utf8_encode_str}\n')
#             img.close()
#             count += 1
#         f.write('};\n')
#     return count


def trim_glyph_images(path, fallback_width):
    for bmp_file in path.glob('*.bmp'):
        with Image.open(bmp_file) as img:
            src = img.copy()

        width, height = src.size
        used_columns = []
        for x in range(width):
            has_pixel = False
            for y in range(height):
                if src.getpixel((x, y)) == 1:
                    has_pixel = True
                    break
            if has_pixel:
                used_columns.append(x)

        if not used_columns:
            continue

        left = max(0, used_columns[0] - 1)
        right = min(width - 1, used_columns[-1] + 1)
        trimmed = src.crop((left, 0, right + 1, height))
        trimmed.save(bmp_file)

def generate_font_data_file(path, height, font_name, font_style):
    count = 0
    bmp_list = sorted(path.glob('*.bmp'))
    output_file = f'{font_name.lower()}_{font_style}_{height}.c'

    with open(output_file, 'w', encoding='utf8') as f:
        f.write('#include "font_data.h"\n\n')

        # write pixel_data of each char
        for bmp_file in bmp_list:
            unicode_hex = bmp_file.stem
            try:
                unicode_val = int(unicode_hex, 16)
                char = chr(unicode_val)
                pixel_data = image_to_vertical_bytes(bmp_file)
                f.write(f"static const char font_{unicode_hex}[] = {{  // '{char}'\n")
                f.write(pixel_data + '\n};\n\n')
            except Exception as e:
                print(f"error processing {bmp_file.name}: {e}")
                continue

        # write char_info arrary
        f.write(f'const char_info_t {font_name.lower()}_{font_style}_{height}_char_set[] = {{\n')

        for bmp_file in bmp_list:
            unicode_hex = bmp_file.stem
            try:
                unicode_val = int(unicode_hex, 16)
                char = chr(unicode_val)
                utf8_encoded = char.encode('utf-8')
                utf8_comment = ''.join(f'\\x{b:02x}' for b in utf8_encoded)
                with Image.open(bmp_file) as img:
                    f.write(f'    {{0x{unicode_hex}, font_{unicode_hex}, {img.width}, {img.height}}}, '
                            f"  // '{char}'  {utf8_comment}\n")
                    count += 1
            except Exception as e:
                print(f"error in char info for {bmp_file.name}: {e}")
                continue

        f.write('};\n')

    return count


# def is_valid_line(line):
#     return re.match(r'^\s*(?!#)(\S+)', line) is not None

def is_valid_line(line):
    return not line.startswith('#') and line.strip()

def handle_font_declaration(line, font_img_dir):
    parts = line.lstrip(";").split(",")
    if len(parts) < 4:
        raise ValueError(f"invalid font declaration line: {line}")
    w = int(parts[0])
    h = int(parts[1])
    name = parts[2].strip()
    style = parts[3].strip()

    if font_img_dir.exists():
        for i in font_img_dir.glob('*.*'):
            i.unlink()
    else:
        font_img_dir.mkdir()

    print(f"[font declaration] width: {w}, height: {h}, name: {name}, style: {style}")
    return w, h, name, style


def handle_font_block_end(char_buffer, font_img_dir, w, h, name, style, out_file):
    char_set = set(ch for ch in char_buffer if ch != '\n' and ord(ch) != 0xfeff)

    generate_ch_img(char_set, font_img_dir, w, h, name, style)
    time.sleep(1)
    if w > 0:
        trim_glyph_images(font_img_dir, w)

    count = generate_font_data_file(font_img_dir, h, name, style)

    font_id = f"{name.lower()}_{style.lower()}_{h}"
    out_file.write(f"font_t {font_id}_font = {{\n")
    out_file.write(f"    .char_info = {font_id}_char_set,\n")
    out_file.write(f"    .total_count = {count},\n")
    out_file.write(f"    .height = {h}\n")
    out_file.write(f"}};\n\n")
    print(f"[font processed] {font_id} with {count} chars")


def process_font_list_file():
    font_img_dir = Path('font_img')
    char_buffer = ''
    w = 0
    h = 0
    name = ''
    style = ''

    with open('string_list.txt', 'r', encoding='utf8') as in_file, \
         open('font_info.h', 'w', encoding='utf8') as out_file:

        out_file.write('// font name, total count\n\n')
        out_file.write('#if 0\n\n')

        for line in in_file:
            line = line.strip().replace('\ufeff', '')
            if not is_valid_line(line):
                continue

            if line.startswith(';'):
                char_buffer = ''
                w, h, name, style = handle_font_declaration(line, font_img_dir)

            elif line.startswith('$$'):
                handle_font_block_end(char_buffer, font_img_dir, w, h, name, style, out_file)

            else:
                char_buffer += line

        out_file.write('#endif\n')


def process_line(line, out_file):
    line = line.rstrip()
    if not line or line.startswith('#'):
        return
    if line.startswith(';'):
        out_file.write(line + '\n')
    elif line.startswith('$$'):
        out_file.write('\n')
    else:
        byte_string = line.encode('utf-8')
        out_file.write('"')
        out_file.write(''.join(f'\\x{i:02x}' for i in byte_string))
        out_file.write('"  ')
        out_file.write(line + '\n')


def convert_to_utf8_string(in_path='string_list.txt', out_path='utf8_string.txt'):
    with open(in_path, 'r', encoding='utf8') as in_file, \
         open(out_path, 'w', encoding='utf8') as out_file:
        for line in in_file:
            process_line(line, out_file)


def move_c_files(src_dir: Path, dst_dir: Path):
    dst_dir.mkdir(parents=True, exist_ok=True)

    for file in src_dir.glob('*.c'):
        target = dst_dir / file.name
        if target.exists():
            target.unlink()
        file.rename(target)


def get_custom_or_default_dst(args, fallback_dir: Path):
    if len(args) > 1:
        return Path(args[1]).resolve()
    return fallback_dir


DEFAULT_DST_DIR = Path(__file__).parent.parent / 'usr' / 'src'


if __name__ == '__main__':
    process_font_list_file()
    convert_to_utf8_string()

    current_dir = Path(__file__).parent
    source_dir = current_dir
    destination_dir = get_custom_or_default_dst(sys.argv, DEFAULT_DST_DIR)
    print(f"moving .c files from {source_dir} to {destination_dir}")
    move_c_files(source_dir, destination_dir)
    print("done.")

