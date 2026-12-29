"""Empaqueta la interfaz de la Rev C para la DWIN de 8 MiB."""
import argparse
from pathlib import Path
import struct
import tempfile


def validate_icl(data, name, images, max_blocks):
    if (len(data) < 16 + 4 * images or data[:6] != b'DGUS_3'
            or data[14] + 1 != images or len(data) > max_blocks * 256 * 1024
            or int.from_bytes(data[8:12], 'big') != len(data) - 8):
        raise ValueError(f'{name} tiene una cabecera, capacidad o cantidad de imágenes inesperada')
    offsets = struct.unpack_from(f'>{images}I', data, 16)
    for index, (start, end) in enumerate(zip(offsets, (*offsets[1:], len(data)))):
        if (not 16 + 4 * images <= start < end <= len(data)
                or end - start < 12
                or data[start:start + 4] != bytes.fromhex('01e001e0')
                or data[start + 10:start + 12] != bytes.fromhex('ffd8')):
            raise ValueError(f'{name} imagen {index}: se esperaba JPEG de 480 × 480')


def display_file(data):
    if len(data) < 32 or data[:7] != b'\x14DGUS_2':
        raise ValueError('Cabecera inesperada en 14ShowFile.bin')
    count = data[16]
    start = int.from_bytes(data[17:20], 'big')
    end = int.from_bytes(data[20:24], 'big')
    if start < 32 or start + count * 32 != end or end > len(data):
        raise ValueError('Página 00 inválida en 14ShowFile.bin')
    controls = [data[i:i + 32] for i in range(start, end, 32)]
    modes = [c for c in controls if c[:2] == b'\x5a\x00' and c[6:8] == b'\x10\x04']
    if len(modes) != 1 or modes[0][20] != 28:
        raise ValueError('La página 00 necesita un Variable Icon en VP 1004 con biblioteca 28')
    controls.remove(modes[0])
    output = bytearray(data[:start] + modes[0] + b''.join(controls) + data[end:])
    # DGUS omits the effect background from this table. Identify the idle
    # page by its date controls instead of assuming row 02 is page 02.
    date_vps = {0x100C, 0x100D, 0x100E}
    for page in range(24, 16 + 8 * int.from_bytes(data[8:10], 'big'), 8):
        idle_start = int.from_bytes(data[page + 1:page + 4], 'big')
        idle_end = int.from_bytes(data[page + 4:page + 8], 'big')
        if not end <= idle_start <= idle_end <= len(data) or idle_end - idle_start != data[page] * 32:
            raise ValueError('Tabla de páginas inválida en 14ShowFile.bin')
        numbers = {int.from_bytes(data[pos + 6:pos + 8], 'big'): pos
                   for pos in range(idle_start, idle_end, 32)
                   if data[pos:pos + 2] == bytes.fromhex('5a10')}
        if date_vps <= numbers.keys():
            pos = numbers[0x100E]
            struct.pack_into('>HH', output, pos + 8, 13, 54)
            output[pos + 15] = 32
            output[pos + 17] = 4
            output[pos + 18] = 0
            break
    return bytes(output)


def touch_file(data):
    if not data.endswith(b'\xff\xff') or (len(data) - 2) % 32:
        raise ValueError('Formato inesperado en 13TouchFile.bin')
    records = [data[i:i + 32] for i in range(0, len(data) - 2, 32)]
    for page in [0, *range(2, 10)]:
        key = 0x31 if page == 0 else 0x30
        matches = [r for r in records if r[:2] == bytes([0, page])
                   and r[17:19] == b'\x20\x00' and r[20:22] == bytes([0, key])]
        if len(matches) != 1 or (page and matches[0][2:10] != bytes.fromhex('0000000001e001e0')):
            raise ValueError(f'Revisa la tecla {key:04X} en la página {page:02d}')
    return data


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--solo-fondos', action='store_true')
    parser.add_argument('--fuente', type=Path, help='Biblioteca ASCII 0 local para recuperación')
    args = parser.parse_args()
    root = Path(__file__).resolve().parent
    project = root / 'DWIN_SET'
    files = {}
    for name, images in [('24_fondo.ICL', 10), ('28_modos.ICL', 5)]:
        files[name] = (project / name).read_bytes()
        if name == '24_fondo.ICL' and len(files[name]) > 14 and files[name][14] == 10:
            images = 11
        validate_icl(files[name], name, images, max_blocks=4)
    if not args.solo_fondos:
        cfg = (project / 'T5LCFG.CFG').read_bytes()
        if len(cfg) != 114 or cfg[:5] != b'T5LC1' or cfg[8] != 24:
            raise ValueError('T5LCFG.CFG debe usar la biblioteca de fondos 24')
        files['T5LCFG.CFG'] = cfg
        files['13TouchFile.bin'] = touch_file((project / '13TouchFile.bin').read_bytes())
        files['14ShowFile.bin'] = display_file((project / '14ShowFile.bin').read_bytes())
        files['22_Config.bin'] = (project / '22_Config.bin').read_bytes()
    if args.fuente:
        font = args.fuente.read_bytes()
        if len(font) != 3082752:
            raise ValueError('Tamaño inesperado en la biblioteca ASCII 0')
        files['0_DWIN_ASC.HZK'] = font
    staging = root / 'salida_sd'
    staging.mkdir(exist_ok=True)
    target = Path(tempfile.mkdtemp(prefix='rev_c_', dir=staging)) / 'DWIN_SET'
    target.mkdir()
    for name, data in files.items():
        (target / name).write_bytes(data)
    print(target)


if __name__ == '__main__':
    main()
