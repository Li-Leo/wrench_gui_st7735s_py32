# from pathlib import Path
# from PIL import Image

# INPUT_DIR = Path('input_images')
# OUTPUT_DIR = Path('output_arrays')

# def image_to_vertical_bytes(image_path):
#     img = Image.open(image_path)  # 不转换，直接读取
#     width, height = img.size
#     bytes_per_column = (height + 7) // 8

#     bitmap_data = []

#     for x in range(width):
#         for byte_index in range(bytes_per_column):
#             byte = 0
#             for bit in range(8):
#                 y = byte_index * 8 + bit
#                 if y < height:
#                     pixel = img.getpixel((x, y))
#                     # print(f"Processing pixel at ({x}, {y}): {pixel}")
#                     if pixel == 1:  # 黑色为 1，白色为 0（默认约定）
#                         byte |= (1 << bit)
#             bitmap_data.append(byte)

#     return bitmap_data, width, height, bytes_per_column


# def export_to_c_file(image_name, data, width, height, bytes_per_column):
#     array_name = f"{image_name}_data"
#     c_filename = OUTPUT_DIR / f"{image_name}.c"
#     h_filename = OUTPUT_DIR / f"{image_name}.h"

#     with c_filename.open('w') as c_file:
#         c_file.write(f'#include "{image_name}.h"\n\n')
#         c_file.write(f"// Width: {width}, Height: {height}, Vertical bytes per column: {bytes_per_column}\n")
#         c_file.write(f"const uint8_t {array_name}[] = {{\n")

#         for i, byte in enumerate(data):
#             if i % 12 == 0:
#                 c_file.write("\n    ")
#             c_file.write(f"0x{byte:02X}, ")

#         c_file.write("\n};\n")

#     with h_filename.open('w') as h_file:
#         h_file.write(f"#ifndef {image_name.upper()}_H\n")
#         h_file.write(f"#define {image_name.upper()}_H\n\n")
#         h_file.write("#include <stdint.h>\n\n")
#         h_file.write(f"extern const uint8_t {array_name}[];\n")
#         h_file.write(f"#define {image_name}_WIDTH {width}\n")
#         h_file.write(f"#define {image_name}_HEIGHT {height}\n\n")
#         h_file.write(f"#endif // {image_name.upper()}_H\n")


# def batch_process_images():
#     if not OUTPUT_DIR.exists():
#         OUTPUT_DIR.mkdir()

#     image_files = list(INPUT_DIR.glob('*.bmp')) + list(INPUT_DIR.glob('*.png')) + list(INPUT_DIR.glob('*.jpg'))

#     for image_file in image_files:
#         image_name = image_file.stem
#         print(f"Processing {image_file.name}...")

#         data, width, height, bytes_per_column = image_to_vertical_bytes(image_file)
#         export_to_c_file(image_name, data, width, height, bytes_per_column)

#     print("Batch processing completed.")


# if __name__ == "__main__":
#     batch_process_images()


from pathlib import Path
from PIL import Image

INPUT_DIR = Path('input_images')
OUTPUT_DIR = Path('output_arrays')
C_FILE = OUTPUT_DIR / 'image_data.c'
H_FILE = OUTPUT_DIR / 'image_data.h'

def image_to_vertical_bytes(image_path):
    img = Image.open(image_path)  # 已确认是单色图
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
                    if pixel == 1:  # 黑色为 1
                        byte |= (1 << bit)
            bitmap_data.append(byte)

    return bitmap_data, width, height, bytes_per_column


def batch_process_images():
    if not OUTPUT_DIR.exists():
        OUTPUT_DIR.mkdir()

    image_files = list(INPUT_DIR.glob('*.bmp')) + list(INPUT_DIR.glob('*.png')) + list(INPUT_DIR.glob('*.jpg'))

    with C_FILE.open('w') as c_file, H_FILE.open('w') as h_file:
        # 写入头文件保护
        h_file.write("#ifndef IMAGE_DATA_H\n#define IMAGE_DATA_H\n\n#include <stdint.h>\n\n")

        # 写入 C 文件头
        c_file.write('#include "image_data.h"\n\n')

        for image_file in image_files:
            image_name = image_file.stem
            print(f"Processing {image_file.name}...")

            data, width, height, bytes_per_column = image_to_vertical_bytes(image_file)
            array_name = f"{image_name}_data"

            # 写入 C 文件数组
            c_file.write(f"// {image_name}: Width={width}, Height={height}\n")
            c_file.write(f"const uint8_t {array_name}[] = {{\n")

            for i, byte in enumerate(data):
                if i % 12 == 0:
                    c_file.write("\n    ")
                c_file.write(f"0x{byte:02X}, ")

            c_file.write("\n};\n\n")

            # 写入 H 文件声明
            h_file.write(f"extern const uint8_t {array_name}[];\n")
            h_file.write(f"#define {image_name}_WIDTH {width}\n")
            h_file.write(f"#define {image_name}_HEIGHT {height}\n\n")

        # 结束头文件保护
        h_file.write("#endif // IMAGE_DATA_H\n")

    print("Batch processing completed.")


if __name__ == "__main__":
    batch_process_images()
