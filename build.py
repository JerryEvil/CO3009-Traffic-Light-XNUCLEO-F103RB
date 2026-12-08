"""Build STM32F103RB traffic light firmware with arm-none-eabi-gcc."""
import argparse
from pathlib import Path
import shutil
import shlex
import subprocess


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--hw-test', action='store_true', help='Build HW_TEST_MODE=1')
    parser.add_argument('--debug', action='store_true', help='Build -O0 with debug symbols')
    args = parser.parse_args()

    root = Path(__file__).resolve().parent
    tool = shutil.which('arm-none-eabi-gcc')
    if tool is None:
        candidates = sorted(Path('C:/ST').glob(
            'STM32CubeIDE*/STM32CubeIDE/plugins/*gnu-tools*/tools/bin/arm-none-eabi-gcc.exe'
        ))
        if not candidates:
            parser.error('arm-none-eabi-gcc not found; add its toolchain bin directory to PATH')
        tool = candidates[-1]
    gcc = Path(tool).resolve()

    def bin_tool(name):
        return gcc.with_name(f'arm-none-eabi-{name}{gcc.suffix}')

    def run(*command):
        command = [str(arg) for arg in command]
        print('+', shlex.join(command), flush=True)
        subprocess.run(command, cwd=root, check=True)

    out = Path('Build' + ('HwTest' if args.hw_test else '') + ('Debug' if args.debug else ''))
    (root / out).mkdir(exist_ok=True)
    image = out / ('ProjectX_HwTest' if args.hw_test else 'ProjectX')
    arch = ['-mcpu=cortex-m3', '-mthumb']
    opt = ['-O0', '-g3'] if args.debug else ['-Os']
    flags = [*arch, '-std=c11', '-DSTM32F103xB', '-DUSE_HAL_DRIVER',
             f'-DHW_TEST_MODE={int(args.hw_test)}', *opt, '-ffunction-sections', '-fdata-sections']
    hal = Path('Drivers/STM32F1xx_HAL_Driver')
    includes = ['Core/Inc', hal / 'Inc', hal / 'Inc/Legacy', 'Drivers/CMSIS/Include',
                'Drivers/CMSIS/Device/ST/STM32F1xx/Include']
    inc_flags = ['-I' + Path(path).as_posix() for path in includes]

    # Enabled HAL modules
    modules = ('cortex', 'dma', 'flash', 'flash_ex', 'gpio', 'gpio_ex',
               'i2c', 'pwr', 'rcc', 'rcc_ex', 'tim', 'tim_ex')
    vendor = [hal / 'Src' / 'stm32f1xx_hal.c'] + [
        hal / 'Src' / f'stm32f1xx_hal_{m}.c' for m in modules
    ]
    core = sorted(f.relative_to(root) for f in (root / 'Core/Src').glob('*.c'))
    objs = []
    for sources, warn in ((core, ['-Wall', '-Wextra', '-Werror']), (vendor, ['-Wall'])):
        for source in sources:
            obj = out / (source.stem + '.o')
            run(gcc, *flags, *warn, *inc_flags, '-c', source, '-o', obj)
            objs.append(obj)

    startup = out / 'startup_stm32f103xb.o'
    run(gcc, *arch, *(('-g3',) if args.debug else ()), '-c',
        'Core/Startup/startup_stm32f103xb.s', '-o', startup)
    elf = image.with_suffix('.elf')
    run(gcc, *arch, '-TSTM32F103RBTX_FLASH.ld', '-Wl,--gc-sections',
        '-Wl,-Map=' + image.with_suffix('.map').as_posix(), '--specs=nano.specs',
        '--specs=nosys.specs', *objs, startup, '-o', elf)
    for fmt, ext in [('ihex', '.hex'), ('binary', '.bin')]:
        run(bin_tool('objcopy'), '-O', fmt, elf, image.with_suffix(ext))
    run(bin_tool('size'), elf)


if __name__ == '__main__':
    main()
